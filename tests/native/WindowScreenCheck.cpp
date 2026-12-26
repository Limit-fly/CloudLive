#include "app/WindowScreen.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QScreen>
#include <QSettings>
#include <QTimer>
#include <QWidget>
#include <QWindow>

int checkWindowScreen(){
    QTemporaryDir dir;
    if(!dir.isValid())return 10;
    auto screens=QGuiApplication::screens();
    auto primary=QGuiApplication::primaryScreen();
    screens.removeAll(primary);
    if(screens.isEmpty())return 11;
    auto second=screens.first();
    for(int step=0;step<5;++step){
        QWidget window;
        window.setAttribute(Qt::WA_ShowWithoutActivating);
        window.setWindowTitle("云上直播 · 显示器位置测试");
        window.setMinimumSize(1060,650);
        QSettings settings(dir.filePath("screen.ini"),QSettings::IniFormat);
        if(step==4){
            settings.setValue("window/screen","disconnected");
            settings.setValue("window/serial","missing");
        }
        WindowScreen::show(window,settings);
        auto expected=step==0||step==4?primary:second;
        QTimer::singleShot(450,&window,[&]{
            if(!window.isMaximized()||window.windowHandle()->screen()!=expected||
               !expected->geometry().contains(window.frameGeometry().center())){
                qApp->exit(20+step);
                return;
            }
            if(step==0){
                window.showNormal();
                window.setGeometry(QRect(second->availableGeometry().topLeft()+QPoint(30,30),window.minimumSize()));
                window.showMaximized();
            }
            if(step==1)window.showMinimized();
            if(step==2)window.showFullScreen();
            QTimer::singleShot(450,&window,&QWidget::close);
        });
        const int result=qApp->exec();
        if(result)return result;
        if(settings.value("window/screen").toString()!=(step==4?primary:second)->name())return 30+step;
    }
    return 0;
}
