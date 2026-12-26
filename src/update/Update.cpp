#include "ui/Language.h"
#include "core/OperationLog.h"
#include "Update.h"
#include "Release.h"
#include "app/Version.h"
#include "ui/PopupShape.h"
#include <QtConcurrent>
#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <QSettings>
#include <QProcess>
#include <QTimer>
#include <qt_windows.h>

namespace Update {
namespace {
bool installed(){
    // QSettings(path, NativeFormat) may create an empty uninstall key on read.
    const auto key=LR"(Software\Microsoft\Windows\CurrentVersion\Uninstall\Limit-fly.CloudLive_is1)";
    wchar_t value[32768]={};
    DWORD bytes=sizeof(value);
    if(RegGetValueW(HKEY_CURRENT_USER,key,L"InstallLocation",RRF_RT_REG_SZ,nullptr,value,&bytes)!=ERROR_SUCCESS)return false;
    const auto registered=QString::fromWCharArray(value);
    return !registered.isEmpty()&&QDir(registered)==QDir(QCoreApplication::applicationDirPath());
}
void discard(QString path){
    if(!path.isEmpty()&&QFile::remove(path))QDir().rmdir(QFileInfo(path).absolutePath());
}
class Updater final:public QObject {
    QWidget *window;
    QDialog *box;
    QLabel *heading,*detail;
    QProgressBar *progress;
    QTimer progressTimer;
    QPushButton *accept,*later;
    QAction *manual;
    Cancel cancel;
    Release latest;
    bool busy=false,explicitCheck=false;
    void show(QString title,QString text,bool offer=false){
        heading->setText(title);
        detail->setText(text);
        accept->setVisible(offer);
        later->setText(offer?uiText("稍后再说"):busy?uiText("取消下载"):uiText("知道了"));
        progress->setVisible(busy);
        if(!busy)progressTimer.stop();
        box->adjustSize();
        box->setMask(popupRegion(box->rect(),18));
        box->move(window->mapToGlobal(window->rect().center())-box->rect().center());
        box->open();
        later->setFocus();
    }
    void setBusy(bool on){
        busy=on;manual->setEnabled(!on);
        manual->setText(on?uiText("正在检查更新…"):uiText("检查更新"));
    }
    void startDownload(){
        if(busy||latest.version.isEmpty())return;
        setBusy(true);
        cancel=std::make_shared<Transfer>();
        progress->setRange(0,latest.size);
        progress->setValue(0);
        progressTimer.start(180);
        show(uiText("正在下载 ")+latest.version,uiText("下载后将校验文件，验证通过后自动更新并重新启动。"));
        auto task=new QFutureWatcher<QString>(this);
        connect(task,&QFutureWatcher<QString>::finished,this,[this,task,flag=cancel]{
            task->deleteLater();
            const auto exe=task->result();
            if(flag->cancelled.load()){discard(exe);return;}
            setBusy(false);
            if(exe.isEmpty()){
                show(uiText("更新未完成"),uiText("下载中断或文件校验失败。当前版本没有更改，请稍后重试。"));return;
            }
            QSettings().sync();
            const QString target=QDir::toNativeSeparators(QCoreApplication::applicationDirPath());
            const QStringList args={"/SILENT","/NORESTART","/SUPPRESSMSGBOXES",
                installed()?"/CLOUDUPDATE=installed":"/CLOUDUPDATE=portable","/DIR="+target};
            if(!QProcess::startDetached(exe,args,QFileInfo(exe).absolutePath())){
                discard(exe);
                show(uiText("无法启动更新"),uiText("请检查目录权限和安全软件设置，当前版本没有更改。"));return;
            }
            progressTimer.stop();
            box->accept();
            QCoreApplication::quit();
        });
        task->setFuture(QtConcurrent::run(downloadPackage,latest,cancel));
    }
public:
    Updater(QWidget *parent,QMenu *menu):QObject(parent),window(parent){
        manual=menu->addAction(uiText("检查更新"));
        box=new QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint);
        box->setObjectName("updateBox");
        box->setWindowTitle(uiText("云上直播 · 检查更新"));
        box->setFixedWidth(420);
        auto col=new QVBoxLayout(box);
        col->setContentsMargins(25,23,25,21);col->setSpacing(14);
        heading=new QLabel;heading->setObjectName("updateTitle");
        col->addWidget(heading);
        detail=new QLabel;detail->setWordWrap(true);detail->setTextFormat(Qt::PlainText);
        detail->setFixedWidth(370);
        col->addWidget(detail);
        progress=new QProgressBar;
        progress->setTextVisible(false);
        progress->setFixedHeight(8);
        col->addWidget(progress);
        connect(&progressTimer,&QTimer::timeout,this,[this]{
            const int done=cancel->received.load();
            progress->setValue(done);
            heading->setText(done>=latest.size?uiText("正在校验文件…"):QString(uiText("正在下载  v%1    %2%")).arg(latest.version).arg(done*100LL/latest.size));
        });
        auto buttons=new QHBoxLayout;
        buttons->addStretch();
        later=new QPushButton(uiText("稍后再说"));
        accept=new QPushButton(uiText("立即更新"));accept->setObjectName("accent");
        for(auto b:{later,accept}){
            b->setAutoDefault(false);b->setCursor(Qt::PointingHandCursor);
            b->setFixedSize(108,34);buttons->addWidget(b);
        }
        col->addLayout(buttons);
        connect(accept,&QPushButton::clicked,this,[this]{startDownload();});
        connect(later,&QPushButton::clicked,box,&QDialog::reject);
        connect(box,&QDialog::rejected,this,[this]{progressTimer.stop();if(cancel)cancel->cancelled.store(true);setBusy(false);});
        connect(manual,&QAction::triggered,this,[this]{run(true);});
        QTimer::singleShot(1700,this,[this]{if(!explicitCheck)run(false);});
    }
    ~Updater() override{if(cancel)cancel->cancelled.store(true);}
    void run(bool user){
        if(busy)return;
        explicitCheck=user;
        setBusy(true);
        cancel=std::make_shared<Transfer>();
        auto task=new QFutureWatcher<Release>(this);
        connect(task,&QFutureWatcher<Release>::finished,this,[this,task,user]{
            task->deleteLater();
            setBusy(false);
            latest=task->result();
            OperationLog::write(!latest.error.isEmpty()?"update.failed":latest.version.isEmpty()?"update.current":"update.available");
            if(!latest.error.isEmpty()){
                if(user)show(uiText("检查更新失败"),latest.error);
            }else if(latest.version.isEmpty()){
                if(user)show(uiText("已是最新版本"),QString(uiText("云上直播  v%1")).arg(CLOUDLIVE_VERSION));
            }else{
                show(uiText("发现新版本  v")+latest.version,
                     QString(uiText("当前版本 v%1  ·  %2  ·  %3 MB\n\n更新将暂停播放并重启，保留登录数据、观看历史及设置。请先保存未发送的消息。"))
                     .arg(CLOUDLIVE_VERSION,installed()?uiText("安装版"):uiText("绿色版")).arg(latest.size/1048576.0,0,'f',1),true);
            }
        });
        task->setFuture(QtConcurrent::run(check,cancel));
    }
};
}
void attach(QWidget *parent,QMenu *menu){
    new Updater(parent,menu);
    // Remove only completed downloads left by our own installer.
    const QDir root(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/Updates");
    for(const auto &d:root.entryInfoList({"update-??????"},QDir::Dirs|QDir::NoSymLinks)){
        const auto file=d.absoluteFilePath()+"/CloudLive-Setup-x64.exe";
        if(QFileInfo(file).lastModified().secsTo(QDateTime::currentDateTime())>86400)discard(file);
    }
}
}
