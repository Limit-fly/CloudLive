#include "playback/Room.h"
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>

// Explicit, local-only playback regression. No titles, account details or screenshots on disk.
class PlaybackCheck final : public QObject {
    Catalog *catalog;
    Room **rooms;
    QComboBox *menu;
    std::function<void(int)> select;
    QFile file{"build/playback-check.log"};
    QTimer timer;
    QElapsedTimer clock;
    int n=-1,site=0,step=0,token=0,startRev=0;
    int darkChecks=0;
    bool busy=false,heard=false,minimized=false;
    qint64 first=-1,frames=0;
    QString goal;
    void log(QString text){
        file.write(QString("%1 %2 %3 %4\n").arg(n).arg(site).arg(step).arg(text).toUtf8());
        file.flush();
    }
    void reset(){
        ++token;darkChecks=0;busy=heard=false;first=-1;clock.restart();
    }
    void finish(){
        ++token;
        timer.stop();
        for(int i=0;i<3;i++)rooms[i]->stop();
        log("done");
        QTimer::singleShot(700,qApp,&QApplication::quit);
    }
    void checkMulti(){
        timer.stop();
        select(3);
        for(int j=0;j<3;j++)rooms[j]->configure(4,false);
        for(int sample=0;sample<2;sample++){
            QTimer::singleShot(6500+sample*3600,this,[this,sample]{
                for(int j=0;j<3;j++){
                    auto r=rooms[j];
                    if(!r->playing){log(QString("multi %1 %2 not ready").arg(j).arg(sample));continue;}
                    r->web->runJavaScript("window.cloudPlayer?.stat()",[this,j,sample](QVariant data){
                        const auto s=data.toList();
                        log(QString("multi %1 %2 frames=%3 visible=%4 muted=%5 audio=%6")
                            .arg(j).arg(sample).arg(s.value(3).toLongLong()).arg(s.value(4).toBool())
                            .arg(s.value(6).toBool()).arg(rooms[j]->web->audioActive()));
                    });
                }
            });
        }
        QTimer::singleShot(11500,this,[this]{finish();});
    }
    void next(){
        reset();
        if(++n==15){checkMulti();return;}
        site=n%3;step=-1;goal.clear();
        select(site);
    }
    void check(){
        auto r=rooms[site];
        if(r->window()->isMinimized()){
            if(!minimized){log("minimized");minimized=true;reset();}
            if(clock.elapsed()>60000){log("interrupted");qApp->exit(24);}
            return;
        }
        if(minimized){minimized=false;reset();log("restored");}
        if(clock.elapsed()>20000){
            log("timeout "+goal);
            next();return;
        }
        if(step<0){
            auto tile=catalog->tiles[site==2?n/3:14-n/3];
            if(!tile->isEnabled()||tile->item.id.isEmpty())return;
            auto c=tile->item;
            if(n==0)c.id="1775719573";
            if(n==1)c.id="12405960";
            if(n==2)c.id="67519530531";
            if(n==4)c.id="9263298";
            if(n==3)c.id="545068";
            if(n==6)c.id="6154037";
            if(n==12)c.id="30655190";
            catalog->picked(c);r->configure(4,false);
            startRev=r->revision();step=0;reset();log("start");return;
        }
        if(r->revision()-startRev>=3&&!r->playing&&r->web->url()==QUrl("about:blank")){
            log("stream stopped");next();return;
        }
        if(!r->playing||!r->web->isVisible()||busy)return;
        busy=true;
        r->web->runJavaScript(R"JS((()=>{
          const s=window.cloudPlayer?.stat(),q=window.cloudControls?.state();
          if(!s||!q)return null;
          return [s[3],s[4],s[5],s[6],q[1],q[2],q[3],!!document.querySelector('[data-cloud-picture]')];
        })())JS",[this,k=token,r](QVariant data){
            if(k!=token)return;
            busy=false;
            auto a=data.toList();
            if(a.size()!=8||!a[1].toBool()||a[2].toBool()||!a[5].toString().isEmpty()){
                first=-1;heard=false;return;
            }
            const auto count=a[0].toLongLong();
            heard|=r->web->audioActive();
            if(first<0||count<frames){first=clock.elapsed();frames=count;return;}
            if(clock.elapsed()-first<1700||count<=frames+2)return;
            auto info=a[6].toList();
            auto actual=a[4].toString();
            bool voice=a[7].toBool();
            if(!voice&&menu->count()<2&&clock.elapsed()<(site==1?15500:6500))return;
            if(!heard&&clock.elapsed()-first<3400)return;
            busy=true;
            r->web->preview([this,k,r,info,actual,voice,a](QImage im){
                if(k!=token)return;
                int low=255,high=0;
                for(int y=im.height()/5;y<im.height()*4/5;y+=13)
                  for(int x=im.width()/6;x<im.width()*2/3;x+=13){
                    int v=qGray(im.pixel(x,y));low=qMin(low,v);high=qMax(high,v);
                  }
                if((im.isNull()||(high<=27&&high-low<=5))&&darkChecks++<4){
                    log("dark or unavailable preview, checking again");
                    busy=false;first=-1;return;
                }
                const bool confirmed=goal.isEmpty()||(goal==actual&&info.value(2).toString().isEmpty());
                log(QString("goal=%1 actual=%2 size=%3x%4 contrast=%5 sound=%6 muted=%7 confirmed=%8 revision=%9")
                    .arg(goal,actual).arg(info.value(0).toInt()).arg(info.value(1).toInt())
                    .arg(high-low).arg(heard).arg(a[3].toBool()).arg(confirmed).arg(r->revision()-startRev));
                if(step>=2||voice||n<3||!confirmed){next();return;}
                QList<int> enabled;
                for(int j=0;j<menu->count();j++){
                    auto name=menu->itemData(j).toString();
                    if(!name.isEmpty()&&!name.contains("自动")&&name!=actual&&
                        menu->model()->flags(menu->model()->index(j,0)).testFlag(Qt::ItemIsEnabled))enabled.append(j);
                }
                if(enabled.isEmpty()){log("no alternative");next();return;}
                int j=step==0?enabled.last():enabled.first();
                goal=menu->itemData(j).toString();
                ++step;reset();menu->setCurrentIndex(j);menu->activated(j);
            });
        });
    }
public:
    PlaybackCheck(Catalog *cat,Room **rs,QComboBox *combo,std::function<void(int)> pick)
        :QObject(qApp),catalog(cat),rooms(rs),menu(combo),select(pick){
        QDir().mkpath("build");file.open(QIODevice::WriteOnly);
        connect(&timer,&QTimer::timeout,this,[this]{check();});
        connect(qApp,&QApplication::aboutToQuit,this,[this]{timer.stop();++token;});
        next();timer.start(240);
    }
};
void runPlaybackCheck(Catalog *cat,Room **rs,QComboBox *combo,std::function<void(int)> pick){
    new PlaybackCheck(cat,rs,combo,pick);
}
