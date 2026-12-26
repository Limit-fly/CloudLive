#include "app/Tray.h"
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QMenu>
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
