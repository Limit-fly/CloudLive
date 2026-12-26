#include "ui/Language.h"
#include "RuntimeDialog.h"
#include "browser/Browser.h"
#include "ui/PopupShape.h"
#include <QApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QFile>
#include <QLabel>
#include <QOperatingSystemVersion>
#include <QProcess>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>

bool showRuntimeDialog(bool preview){
    const bool legacy=QOperatingSystemVersion::current()<QOperatingSystemVersion::Windows10;
    QDialog box(nullptr,Qt::Dialog|Qt::FramelessWindowHint);
    box.setObjectName("updateBox");
    box.setWindowTitle(uiText("云上直播 · 播放环境"));
    box.setFixedWidth(480);
    auto layout=new QVBoxLayout(&box);
    layout->setContentsMargins(26,24,26,22);
    layout->setSpacing(16);
    auto title=new QLabel(uiText("需要 Microsoft Edge WebView2"),&box);
    title->setObjectName("updateTitle");
    layout->addWidget(title);
    auto info=new QLabel(&box);
    info->setWordWrap(true);
    info->setText(legacy?uiText("此系统需要预先安装兼容的 WebView2 Runtime 109。微软已停止提供旧系统的安全更新，建议升级 Windows。"):
        uiText("播放直播需要 WebView2 Runtime。点击「联网安装」将运行微软安装程序。也可从官网下载 x64 独立安装包，完成后重新检测。"));
    layout->addWidget(info);
    auto progress=new QProgressBar(&box);
    progress->setRange(0,0);
    progress->setFixedHeight(8);
    progress->hide();
    layout->addWidget(progress);
    auto row=new QHBoxLayout;
    layout->addLayout(row);
    auto button=[&](const QString &text){
        auto b=new QPushButton(text,&box);
        b->setFixedHeight(34);
        b->setAutoDefault(false);
        row->addWidget(b);
        return b;
    };
    auto cancel=button(uiText("退出"));
    auto site=button(uiText("微软官网"));
    auto retry=button(uiText("重新检测"));
    auto install=button(uiText("联网安装"));
    install->setObjectName("accent");
    install->setVisible(!legacy);
    auto fit=[&]{box.adjustSize();box.setMask(popupRegion(box.rect(),18));};
    QTemporaryDir dir;
    QProcess installer;
    auto check=[&]{
        if(QtWebView::installed()){box.accept();return;}
        info->setText(uiText("尚未检测到 WebView2。请检查网络，或在微软官网选择 Evergreen 独立安装程序（x64），安装后点击「重新检测」。"));
        fit();
    };
    QObject::connect(cancel,&QPushButton::clicked,&box,&QDialog::reject);
    QObject::connect(site,&QPushButton::clicked,&box,[]{
        QDesktopServices::openUrl(QUrl("https://developer.microsoft.com/microsoft-edge/webview2/#download"));
    });
    QObject::connect(retry,&QPushButton::clicked,&box,check);
    auto complete=[&]{
        progress->hide();
        for(auto b:{cancel,site,retry,install})b->setEnabled(true);
        check();
    };
    QObject::connect(&installer,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),&box,complete);
    QObject::connect(&installer,&QProcess::errorOccurred,&box,[&](QProcess::ProcessError e){
        if(e==QProcess::FailedToStart)complete();
    });
    QObject::connect(install,&QPushButton::clicked,&box,[&]{
        if(preview||legacy||installer.state()!=QProcess::NotRunning)return;
        const auto path=dir.filePath("MicrosoftEdgeWebview2Setup.exe");
        if(!dir.isValid()||(!QFile::exists(path)&&!QFile::copy(":/webview-setup",path))){
            info->setText(uiText("无法准备安装程序，请从微软官网下载 x64 独立安装包。"));fit();return;
        }
        info->setText(uiText("正在联网安装 WebView2，完成后会自动重新检测。"));
        progress->show();
        for(auto b:{cancel,site,retry,install})b->setEnabled(false);
        fit();
        installer.start(path,QStringList{"/silent","/install"});
    });
    fit();
    if(preview)QTimer::singleShot(150,&box,[&]{
        const bool ok=QFile(":/webview-setup").size()>100000&&box.isVisible()&&
            !box.mask().isEmpty()&&box.rect().contains(install->geometry())&&
            info->height()>=info->heightForWidth(info->width());
        box.grab().save("build/runtime-preview.png");
        box.done(ok?QDialog::Accepted:QDialog::Rejected);
    });
    return box.exec()==QDialog::Accepted;
}
