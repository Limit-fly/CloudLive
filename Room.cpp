#include "OperationLog.h"
#include "Room.h"
#include "EmojiCache.h"
#include <QFile>
#include "Browser.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>

QString scriptText(QString name){
    static QHash<QString,QString> scripts;
    if(scripts.contains(name))return scripts.value(name);
    QFile f(":/"+name+".js");
    if(!f.open(QFile::ReadOnly))return {};
    const auto source=QString::fromUtf8(f.readAll());
    scripts.insert(name,source);
    return source;
}
static int platformIndex(const QString &host){
    return host==sites[0].host?0:host==sites[1].host?1:2;
}
Room::Room(int index,QWidget *parent):QWidget(parent),site(sites[index]){
    setAttribute(Qt::WA_NativeWindow);
    hint=new RoomLoading(this);
    hint->setObjectName("hint");
    createSurface();
    connect(&timer,&QTimer::timeout,this,&Room::poll);
}
void Room::createSurface(){
    if(surface){
        web->playbackKey={};
        disconnect(web,nullptr,this,nullptr);
        surface->hide();
        surface->deleteLater();
    }
    web=new QWebView;
    web->playbackKey=[this](int key){return active&&playbackKey&&playbackKey(key);};
    surface=QWidget::createWindowContainer(web,this);
    reveal(false);
    surface->show();
    connect(web,&QWebView::loadingChanged,this,[this](const QWebViewLoadingInfo &info){
        using S=QWebViewLoadingInfo::LoadStatus;
        if(!active||info.url().host()!=site.host)return;
        if(info.status()==S::Failed)hint->setText(site.name+" · 加载失败，请重试");
        if(info.status()==S::Succeeded)prepare();
    });
}
void Room::retry(){
    if(!active)return;
    stop();
    createSurface();
    start(current);
}
void Room::prepare(){
    ready=true;

    web->runJavaScript(scriptText("player"));
    if(site.host=="www.douyu.com")web->runJavaScript(scriptText("douyuBag"));
    web->runJavaScript(scriptText("webTheme")+";"+scriptText("chat"));
    web->runJavaScript(scriptText("emotes")+";"+scriptText("chatLimit")+";"+scriptText("chatFeed")+";"+scriptText("chatOverlay")+"("+scriptText("chatSend")+")");
    const int index=platformIndex(site.host);
    web->runJavaScript(EmojiCache::chatScript(EmojiCache::read(index)));
    web->runJavaScript(scriptText("controls"));
    web->runJavaScript("window.cloudPlayer?.watch(true)");
    configure(volume,comments);
    present(sound,chat,fill,bottom,overlay);
}
void Room::configure(int level,bool enabled){
    volume=level;
    comments=enabled;
    if(ready)web->runJavaScript(QString("window.cloudControls?.configure(%1,%2)").arg(level).arg(enabled?"true":"false"));
}
void Room::reveal(bool show){
    surface->setGeometry(show?rect():QRect(-width()-64,0,width(),height()));
}
void Room::resizeEvent(QResizeEvent *e){
    QWidget::resizeEvent(e);
    hint->setGeometry(rect());
    reveal(playing);
}
void Room::stop(){
    if(!active)return;
    ++generation;
    OperationLog::write("room.stop",platformIndex(site.host));
    active=playing=ready=false;
    hint->clearCover();
    timer.stop();
    reveal(false);
    web->stop();
    // Unload the document, including MSE/WebRTC, chat connections and player timers.
    web->setUrl(QUrl("about:blank"));
}
void Room::start(Channel c){
    stop();
    OperationLog::write("room.start",platformIndex(site.host));
    current=c;
    active=true;
    alternate=false;
    received=probePending=false;
    restarts=0;
    lastFrame=-1;
    stable.invalidate();
    progress.start();
    ++generation;
    hint->begin(c.cover,c.title);
    hint->setText(site.name+"   ·   正在连接直播…");
    reveal(false);
    // Use the Bilibili room view directly, including for event landing pages.
    web->setUrl(site.host=="live.bilibili.com"
        ?site.resolve().resolved(QUrl("/blanc/"+c.id)):site.resolve(c.id));
    timer.start(180);
}
void Room::present(bool audible,bool showChat,bool cover,bool below,bool custom){
    overlay=custom;
    bottom=below;
    fill=cover;
    sound=audible;
    chat=showChat;
    if(!ready)return;
    web->runJavaScript(QString("window.cloudPlayer?.audio(%1);window.cloudChat?.show(%2,%3,%4,%5,%6)")
        .arg(sound?"true":"false",chat?"true":"false",fill?"true":"false",bottom?"true":"false",overlay?"true":"false",window()->property("immersive").toBool()?"true":"false"));
}
void Room::poll(){
    if(!active)return;
    // Measure decoded frames, not just currentTime (audio can advance on a frozen video).
    if(!playing)hint->advance();
    const auto elapsed=progress.elapsed();
    if(!received&&elapsed>=8000&&site.host=="live.bilibili.com"&&!alternate){
        alternate=true;
        ++generation;
        probePending=ready=false;
        web->setUrl(site.resolve(current.id));
        return;
    }
    if(elapsed>=(received?10500:20000)){
        if(restarts<2){
            const int next=restarts+1;
            retry();
            restarts=next;
            hint->setText(site.name+QString("   ·   正在重新连接  %1 / 2").arg(next));
        }else{
            ++generation;
            timer.stop();
            OperationLog::write("room.reconnect",platformIndex(site.host));
            playing=ready=false;
            reveal(false);
            web->stop();
            web->setUrl(QUrl("about:blank"));
            hint->setText(site.name+" · 直播已中断或结束，请重试或更换直播间");
        }
        return;
    }
    if(probePending)return;
    probePending=true;
    if(!ready){
        web->runJavaScript(QString("location.hostname==='%1' && document.querySelector('video') ? location.pathname : ''").arg(site.host),
            [guard=QPointer<Room>(this),this,v=generation](QVariant path){
                if(!guard||generation!=v)return;
                probePending=false;
                if(!ready&&path.toString().split('/').contains(current.id))prepare();
            });
        return;
    }
    web->runJavaScript("window.cloudPlayer?.stat()",[guard=QPointer<Room>(this),this,v=generation](QVariant data){
        if(!guard||generation!=v)return;
        probePending=false;
        const auto a=data.toList();
        if(a.size()<11)return;
        if(overlay&&chat&&a.value(13).toBool()&&emojiRequested)emojiRequested();
        if(chat&&a[9].toBool()&&chatCollapsed)chatCollapsed();
        const bool ok=a[1].toInt()>0&&a[4].toBool();
        if(a[10].toBool()||a[0].toString()=="hidden"){
            progress.restart();
            stable.invalidate();
        }else if(ok){
            const auto frames=a[3].toDouble();
            if(frames!=lastFrame){
                if(progress.elapsed()>3000)stable.invalidate();
                if(!stable.isValid())stable.start();
                if(stable.elapsed()>=120000)restarts=0;
                lastFrame=frames;
                progress.restart();
                if(!received&&frames>0){
                    OperationLog::write("room.first_frame",platformIndex(site.host));
                    received=true;timer.setInterval(650);
                    if(watched)watched(current);
                }
            }
        }
        if(ok!=playing){
            if(!ok)hint->setText(site.name+"   ·   正在缓冲…");
            playing=ok;reveal(ok);
        }
    });
}
