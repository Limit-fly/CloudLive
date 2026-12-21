#pragma once
#include <QWidget>
#include <QElapsedTimer>
#include "Browser.h"
#include "RoomLoading.h"
#include <QTimer>
#include "Platform.h"
#include "Catalog.h"

class Room : public QWidget {
public:
    Room(int index,QWidget *parent);
    void start(Channel c);
    void stop();
    void retry();
    void present(bool sound,bool chat,bool fill=false,bool bottom=false,bool overlay=false);
    std::function<void(Channel)> watched;
    std::function<void()> chatCollapsed,emojiRequested;
    void configure(int volume,bool comments);
    std::function<bool(int)> playbackKey;
    void fullscreenChat(bool show){present(sound,show,true,false,true);}

    bool prepared()const{return ready;}
    int revision()const{return generation;}
    bool playing=false,active=false;
    QWebView *web;
    Channel current;
private:
    Platform site;
    int generation=0,restarts=0;
    QElapsedTimer progress,stable;
    bool received=false,probePending=false;
    int volume=80;
    bool comments=false,fill=false;
    bool bottom=false,overlay=false,sound=false,chat=false,ready=false,alternate=false;
    RoomLoading *hint;
    QWidget *surface=nullptr;
    double lastFrame=-1;
    void createSurface();
    QTimer timer;
    void reveal(bool show);
    void resizeEvent(QResizeEvent *) override;
    void poll();
    void prepare();
};
QString scriptText(QString name);


