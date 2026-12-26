#include "WindowScreen.h"
#include <QApplication>
#include <QScreen>
#include <QSettings>
#include <QWidget>
#include <QWindow>

namespace {
QScreen *lastScreen(QSettings &settings){
    const QString name=settings.value("window/screen").toString();
    const QString serial=settings.value("window/serial").toString();
    QScreen *byName=nullptr,*bySerial=nullptr;
    int matches=0;
    for(auto screen:QGuiApplication::screens()){
        if(!name.isEmpty()&&screen->name()==name)byName=screen;
        if(!serial.isEmpty()&&screen->serialNumber()==serial){
            bySerial=screen;
            ++matches;
        }
    }
    if(matches==1)return bySerial;
    if(byName&&(serial.isEmpty()||byName->serialNumber().isEmpty()||byName->serialNumber()==serial))
        return byName;
    return QGuiApplication::primaryScreen();
}
}

void WindowScreen::show(QWidget &window,QSettings &settings){
    if(auto screen=lastScreen(settings)){
        // Place the normal window before maximizing so Windows picks the right monitor.
        const QRect work=screen->availableGeometry();
        window.winId();
        window.windowHandle()->setScreen(screen);
        QRect bounds(QPoint(),window.size().boundedTo(work.size()*0.9).expandedTo(window.minimumSize()));
        bounds.moveCenter(work.center());
        window.setGeometry(bounds);
    }
    QObject::connect(qApp,&QCoreApplication::aboutToQuit,&settings,[&window,&settings]{
        auto handle=window.windowHandle();
        if(!handle||!handle->screen())return;
        auto screen=handle->screen();
        settings.setValue("window/screen",screen->name());
        settings.setValue("window/serial",screen->serialNumber());
        settings.sync();
    });
    window.showMaximized();
}
