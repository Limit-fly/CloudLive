#include "app/Tray.h"
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QMenu>
#include <QLineEdit>
#include <QSlider>
#include "ui/Language.h"
#include "ui/Theme.h"
#include <QPushButton>
#include <QSettings>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTemporaryDir>
#include <QTimer>

int checkTray(){
    QTemporaryDir dir;
    if(!dir.isValid())return 10;
    QSettings prefs(dir.filePath("tray.ini"),QSettings::IniFormat);
    QWidget window;
    window.setWindowTitle("云上直播 · 托盘测试");
    window.resize(600,340);
    window.setWindowIcon(qApp->style()->standardIcon(QStyle::SP_ComputerIcon));
    QMenu account(&window);
    attachTray(window,prefs,&account);
    auto icon=window.findChild<QSystemTrayIcon*>();
    if(!icon||!icon->isVisible())return 11;
    window.show();
    auto choose=[&](QString label,bool remember){
        QTimer::singleShot(120,&window,[=]{
            auto box=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if(!box)return;
            if(auto check=box->findChild<QCheckBox*>())check->setChecked(remember);
            if(qEnvironmentVariableIsSet("CLOUDLIVE_TRAY_PREVIEW"))box->grab().save("build/tray-dialog.png");
            for(auto button:box->findChildren<QPushButton*>())
                if(button->text()==label){button->click();return;}
            box->reject();
        });
        window.close();
    };
    QTimer::singleShot(8000,qApp,[]{qApp->exit(99);});
    int result=12;
    QTimer::singleShot(250,&window,[&]{
        choose("取消",true);
        if(window.isHidden()||prefs.contains("window/closeAction")){qApp->exit(13);return;}
        choose("最小化到托盘",false);
        if(!window.isHidden()||prefs.contains("window/closeAction")){qApp->exit(14);return;}
        auto settingsAction=icon->contextMenu()->findChild<QAction*>("settingsAction");
        if(!settingsAction){qApp->exit(20);return;}
        for(int i=0;i<3;i++){
            QTimer::singleShot(150,&window,[i]{
                auto box=qobject_cast<QDialog*>(QApplication::activeModalWidget());
                if(!box)return;
                auto select=[&](QString text){
                    for(auto button:box->findChildren<QPushButton*>())
                        if(button->text()==text){button->click();return;}
                };
                auto startup=box->findChild<QCheckBox*>("startup");
                if(startup)startup->setChecked(i==0);
                if(i==0){
                    select("English");select("自定义");
                    auto field=box->findChild<QLineEdit*>("hexColor");
                    if(field){field->setText("#2470c2");field->textEdited(field->text());}
                }else if(i==1)select("System");
                else{select("简体中文");select("Classic");}
                if(qEnvironmentVariableIsSet("CLOUDLIVE_TRAY_PREVIEW"))
                    box->grab().save(QString("build/prefs%1.png").arg(i));
                select(i==0?"保存":"Save");
            });
            settingsAction->trigger();
            if(!window.isHidden()||Language::english()!=(i!=2)){qApp->exit(21+i);return;}
            if(prefs.value("ui/theme")!=QStringList{"custom","system","classic"}.at(i)){qApp->exit(24+i);return;}
            QSettings run(prefs.fileName()+".startup",QSettings::IniFormat);
            if(run.contains("CloudLive")!=(i==0)){qApp->exit(29);return;}
            if(i==0&&prefs.value("ui/color")!="#2470c2"){qApp->exit(27);return;}
        }
        icon->contextMenu()->actions().first()->trigger();
        if(window.isHidden()){qApp->exit(15);return;}
        choose("最小化到托盘",true);
        if(!window.isHidden()||prefs.value("window/closeAction").toInt()!=1){qApp->exit(16);return;}
        icon->activated(QSystemTrayIcon::Trigger);
        if(window.isHidden()){qApp->exit(17);return;}
        window.close();
        if(!window.isHidden()){qApp->exit(18);return;}
        icon->activated(QSystemTrayIcon::DoubleClick);
        account.actions().first()->menu()->actions().first()->trigger();
        choose("退出程序",true);
        result=window.isHidden()&&prefs.value("window/closeAction").toInt()==2?0:19;
    });
    const int exitCode=qApp->exec();
    return exitCode?exitCode:result;
}
