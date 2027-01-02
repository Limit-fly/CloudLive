#include "ui/Language.h"
#include "browser/Scripts.h"
#include "core/OperationLog.h"
#include "Room.h"
#include "chat/EmojiCache.h"
#include <QFile>
#include "browser/Browser.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>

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
    web->setMediaMuted(true);
    web->playbackKey=[this](int key){return active&&playbackKey&&playbackKey(key);};
    surface=QWidget::createWindowContainer(web,this);
    reveal(false);
    surface->show();
    connect(web,&QWebView::loadingChanged,this,[this](const QWebViewLoadingInfo &info){
        using S=QWebViewLoadingInfo::LoadStatus;
        if(!active||info.url().host()!=site.host)return;
        if(info.status()==S::Failed)hint->setText(uiText(site.name)+uiText(" · 加载失败，请点击「重试」刷新直播间"));
        if(info.status()==S::Succeeded&&!ready)prepare();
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

    web->runJavaScript(scriptText("player")+";window.cloudPlayer?.watch(true)");
    if(site.host=="www.douyu.com")web->runJavaScript(scriptText("douyuBag"));
    web->runJavaScript(scriptText("webTheme")+";"+scriptText("chat"));
    web->runJavaScript(scriptText("emotes")+";"+scriptText("chatLimit")+";"+scriptText("chatFeed")+";"+scriptText("chatOverlay")+"("+scriptText("chatSend")+")");
    const int index=platformIndex(site.host);
    web->runJavaScript(EmojiCache::chatScript(EmojiCache::read(index)));
    web->runJavaScript(scriptText("controls"));
    allowChat(chatAllowed);
    configure(volume,comments);
    present(sound,chat,fill,bottom,overlay);
    if(!received)QTimer::singleShot(0,this,[this,v=generation]{
        if(active&&generation==v&&ready&&!received)poll();
    });
}
void Room::allowChat(bool allowed){
    chatAllowed=allowed;
    if(ready)web->runJavaScript(QString("window.cloudAllowChat?.(%1,%2)").arg(
        allowed?"true":"false",Language::english()?"true":"false"));
}
void Room::configure(int level,bool enabled){
    volume=level;
    if(level<=0)resetAudio();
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
    resetAudio();audioBytes=0;
    ++pictureToken;setPictureWarning(false);
    hint->clearCover();
    timer.stop();
    reveal(false);
    web->setMediaMuted(true);
    web->stop();
    // Unload the document, including MSE/WebRTC, chat connections and player timers.
    web->setUrl(QUrl("about:blank"));
}
void Room::start(Channel c){
    stop();
    OperationLog::write("room.start",platformIndex(site.host));
    current=c;
    active=true;
    opening.start();
    decodeFailure.invalidate();
    missing.invalidate();
    repaired=false;
    alternate=false;
    received=probePending=false;
    restarts=0;
    lastFrame=-1;
    stable.invalidate();
    progress.start();
    ++generation;
    hint->begin(c.cover,c.title);
    hint->setText(uiText(site.name)+uiText("   ·   正在连接直播…"));
    reveal(false);
    // Use the Bilibili room view directly, including for event landing pages.
    web->setUrl(site.host=="live.bilibili.com"
        ?site.resolve().resolved(QUrl("/blanc/"+c.id)):site.resolve(c.id));
    timer.start(70);
}
void Room::present(bool audible,bool showChat,bool cover,bool below,bool custom){
    overlay=custom;
    bottom=below;
    fill=cover;
    sound=audible;
    if(!sound)resetAudio();
    web->setMediaMuted(!playing||!sound);
    chat=showChat;
    if(!ready)return;
    web->runJavaScript(QString("window.cloudPlayer?.audio(%1);window.cloudChat?.show(%2,%3,%4,%5,%6)")
        .arg(sound?"true":"false",chat?"true":"false",fill?"true":"false",bottom?"true":"false",overlay?"true":"false",window()->property("immersive").toBool()?"true":"false"));
}
void Room::setPictureWarning(bool on){
    if(pictureWarning==on)return;
    pictureWarning=on;
    if(playbackStatusChanged)playbackStatusChanged();
}

// Decoded frames can advance behind a black composited layer. Sample in memory
// only on entry or a quality handover. A dark scene alone must not restart a room.
void Room::checkPicture(int token,int attempt){
    QTimer::singleShot(attempt==0?1700:1800,this,[this,token,attempt]{
        if(token!=pictureToken||!playing||!web->isVisible()||window()->isMinimized())return;
        QPointer<Room> guard(this);
        web->preview([this,guard,token,attempt](QImage image){
            if(!guard||token!=pictureToken||!playing||image.isNull()||window()->isMinimized())return;
            int lo=255,hi=0;
            for(int y=image.height()/5;y<image.height()*4/5;y+=19)
                for(int x=image.width()/5;x<image.width()*3/5;x+=19){
                    const int v=qGray(image.pixel(x,y));
                    lo=qMin(lo,v);hi=qMax(hi,v);
                }
            if(hi>27||hi-lo>5){
                if(attempt)OperationLog::write("room.picture_restored",platformIndex(site.host));
                setPictureWarning(false);
                return;
            }
            if(attempt==1){
                OperationLog::write("room.picture_repair",platformIndex(site.host));
                web->runJavaScript("window.cloudPlayer?.raisePicture()");
            }
            if(attempt==3){
                OperationLog::write("room.picture_stalled",platformIndex(site.host));
                setPictureWarning(true);
            }
            if(attempt<4)checkPicture(token,attempt+1);
        });
    });
}

void Room::resetAudio(){
    silentFor.invalidate();
    audioRetried=false;
    if(audioWarning){
        audioWarning=false;
        if(playbackStatusChanged)playbackStatusChanged();
    }
}
void Room::monitorAudio(const QVariantList &stats){
    if(!sound||volume<=0||!playing||stats[5].toBool()){
        resetAudio();
        return;
    }
    const double bytes=stats.value(16).toDouble();
    const bool stalled=bytes>0&&bytes==audioBytes;
    audioBytes=bytes;
    // A quiet broadcast still decodes audio. Silence alone must never force a reload.
    if(!stats[6].toBool()&&stats.value(15).toDouble()>0&&(!stalled||web->audioActive())){
        resetAudio();
        return;
    }
    if(!silentFor.isValid())silentFor.start();
    if(!audioRetried&&silentFor.elapsed()>3500){
        audioRetried=true;
        OperationLog::write("room.audio_repair",platformIndex(site.host));
        web->setMediaMuted(false);
        web->runJavaScript(QString("window.cloudPlayer?.volume(%1);window.cloudPlayer?.audio(true)").arg(volume/100.0));
    }
    if(!audioWarning&&silentFor.elapsed()>9500){
        audioWarning=true;
        OperationLog::write("room.audio_stalled",platformIndex(site.host));
        if(playbackStatusChanged)playbackStatusChanged();
    }
}
void Room::poll(){
    if(!active)return;
    if(window()->isMinimized()){
        resetAudio();
        decodeFailure.invalidate();
        progress.restart();
        missing.invalidate();
        return;
    }
    // Measure decoded frames, not just currentTime (audio can advance on a frozen video).
    if(!playing)hint->advance();
    if(!received&&opening.elapsed()>2800&&timer.interval()<160)timer.setInterval(160);
    const auto elapsed=progress.elapsed();
    if(!received&&elapsed>=8000&&site.host=="live.bilibili.com"&&!alternate){
        alternate=true;
        ++generation;
        probePending=ready=false;
        missing.invalidate();
        repaired=false;
        web->setUrl(site.resolve(current.id));
        return;
    }
    const bool noPicture=missing.isValid()&&missing.elapsed()>5000;
    const bool decodeError=decodeFailure.isValid()&&decodeFailure.elapsed()>2500;
    if(decodeError||noPicture||elapsed>=(received?10500:20000)){
        if(restarts<(decodeError?1:2)){
            const int next=restarts+1;
            OperationLog::write(decodeError?"room.decode_retry":noPicture?"room.video_retry":"room.reconnect",platformIndex(site.host),elapsed,next);
            retry();
            restarts=next;
            hint->setText(uiText(site.name)+(decodeError?QString(uiText("   ·   解码失败，正在重试")):QString(uiText("   ·   正在重新连接  %1 / 2")).arg(next)));
        }else{
            ++generation;
            timer.stop();
            OperationLog::write("room.failed",platformIndex(site.host),elapsed);
            web->setMediaMuted(true);
            playing=ready=false;
            reveal(false);
            web->stop();
            web->setUrl(QUrl("about:blank"));
            hint->setText(uiText(site.name)+(decodeError?uiText(" · 音视频解码失败，请点击「重试」刷新直播间"):uiText(" · 直播已中断或结束，请点击「重试」刷新直播间")));
        }
        return;
    }
    if(probePending)return;
    probePending=true;
    if(!ready){
        web->runJavaScript(QString("location.hostname==='%1' && document.body && (document.readyState!=='loading'||document.querySelector('video')) ? location.pathname : ''").arg(site.host),
            [guard=QPointer<Room>(this),this,v=generation](QVariant path){
                if(!guard||generation!=v)return;
                probePending=false;
                if(!ready&&path.toString().split('/').contains(current.id))prepare();
            });
        return;
    }
    web->runJavaScript("window.cloudPlayer?.stat(true)",[guard=QPointer<Room>(this),this,v=generation](QVariant data){
        if(!guard||generation!=v)return;
        probePending=false;
        const auto a=data.toList();
        if(a.size()<12){
            // A fast navigation can replace the document after the early probe.
            if(data.isNull())ready=false;
            return;
        }
        if(overlay&&chat&&a.value(13).toBool()&&emojiRequested)emojiRequested();
        if(chatVisibilityRequested){
            if(chat&&a[9].toBool())chatVisibilityRequested(false);
            else if(!chat&&!bottom&&!overlay&&a.value(18).toBool())chatVisibilityRequested(true);
        }
        const auto frames=a[3].toDouble();
        const bool ok=a[1].toInt()>0&&a[4].toBool()&&frames>0&&a[11].toInt()>=2;
        const bool paused=a[10].toBool()||window()->isMinimized()||!window()->isVisible();
        if(!paused&&!received&&site.host=="live.douyin.com"&&a.value(12).toInt()==3){
            if(!decodeFailure.isValid()){
                decodeFailure.start();
                OperationLog::write("room.decode_error",platformIndex(site.host),opening.elapsed());
            }
        }else decodeFailure.invalidate();
        if(ok&&!paused)monitorAudio(a);else resetAudio();
        if(paused){
            progress.restart();
            missing.invalidate();
            stable.invalidate();
            return;
        }
        if(ok){
            if(!playing||a.value(17).toBool()){
                setPictureWarning(false);
                checkPicture(++pictureToken);
            }
            if(repaired)OperationLog::write("room.video_restored",platformIndex(site.host),missing.elapsed());
            missing.invalidate();
            repaired=false;
            if(frames!=lastFrame){
                if(progress.elapsed()>3000)stable.invalidate();
                if(!stable.isValid())stable.start();
                if(stable.elapsed()>=120000)restarts=0;
                lastFrame=frames;
                progress.restart();
                if(!received&&frames>0){
                    OperationLog::write("room.first_frame",platformIndex(site.host),opening.elapsed());
                    received=true;timer.setInterval(650);
                    if(watched)watched(current);
                }
            }
        }else if(a.value(14).toBool()||received){
            if(!missing.isValid())missing.start();
            if(!repaired&&missing.elapsed()>=900){
                repaired=true;
                OperationLog::write("room.video_repair",platformIndex(site.host),missing.elapsed());
                web->runJavaScript("window.cloudPlayer?.repair()");
                present(sound,chat,fill,bottom,overlay);
            }
            // Keep the previous surface during short handovers and quality switches.
            if(playing&&missing.elapsed()<1500)return;
        }
        if(ok!=playing){
            if(!ok)hint->setText(uiText(site.name)+uiText("   ·   正在缓冲…"));
            playing=ok;reveal(ok);
            web->setMediaMuted(!ok||!sound);
        }
    });
}
