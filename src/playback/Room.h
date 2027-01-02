#pragma once
#include <QWidget>
#include <QElapsedTimer>
#include "browser/Browser.h"
#include "RoomLoading.h"
#include <QTimer>
#include "platforms/Platform.h"
#include "catalog/Catalog.h"

class Room : public QWidget {
public:
    Room(int index,QWidget *parent);
    void start(Channel c);
    void stop();
    void retry();
    void present(bool sound,bool chat,bool fill=false,bool bottom=false,bool overlay=false);
    std::function<void(Channel)> watched;
    std::function<void(bool)> chatVisibilityRequested;
    std::function<void()> emojiRequested;
    void configure(int volume,bool comments);
    std::function<bool(int)> playbackKey;
    void fullscreenChat(bool show){present(sound,show,true,false,true);}

    // Some public room numbers redirect to a canonical numeric address.
    // Bind interactive controls to the loaded address on this platform.
    QString activeId()const{
        if(!active||!web)return {};
        const auto url=web->url();
        if(url.scheme()!="https"||url.host()!=site.host||url.port(443)!=443)return {};
        auto path=url.path();
        if(path.endsWith('/'))path.chop(1);
        if(site.host=="live.bilibili.com"&&path.startsWith("/blanc/"))path.remove(0,6);
        const QString id=path.mid(1);
        for(const auto ch:id)if(ch<'0'||ch>'9')return {};
        return id==current.id||site.host!="live.douyin.com"?id:QString();
    }
    bool prepared()const{return ready;}
    int revision()const{return generation;}
    bool playing=false,active=false,chatAllowed=false;
    void allowChat(bool allowed);
    bool audioWarning=false,pictureWarning=false;
    std::function<void()> playbackStatusChanged;
    QWebView *web;
    Channel current;
private:
    Platform site;
    int generation=0,restarts=0;
    QElapsedTimer progress,stable,opening,missing,decodeFailure;
    bool repaired=false,audioRetried=false;
    QElapsedTimer silentFor;
    double audioBytes=0;
    void monitorAudio(const QVariantList &stats);
    void resetAudio();
    int pictureToken=0;
    void checkPicture(int token,int attempt=0);
    void setPictureWarning(bool on);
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
