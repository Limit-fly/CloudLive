#pragma once
#include <QDialog>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QSlider>
#include <QScrollBar>
#include <QStandardItemModel>
#include "gifts/Gifts.h"
#include "ui/PlayerCombo.h"

// Run against the separate test profile. Never click a platform payment or send control.
inline void runSoak(QWidget *win,Catalog *cat,Room **rooms,Gifts *tray,QButtonGroup *tabs,
                    QCheckBox **checks,PlayerCombo *primary,QPushButton *mute){
    auto clock=std::make_shared<QElapsedTimer>();clock->start();
    QDir().mkpath("build");
    QFile out("build/soak.log");out.open(QFile::WriteOnly);out.close();
    auto log=[clock](QString line){
        QFile f("build/soak.log");
        if(f.open(QFile::Append))f.write((QString::number(clock->elapsed())+" "+line+"\n").toUtf8());
    };
    auto at=[win](int ms,std::function<void()> act){QTimer::singleShot(ms,Qt::PreciseTimer,win,act);};
    auto button=[=](QString text){
        for(auto b:win->findChildren<QPushButton*>())if(b->isVisible()&&b->isEnabled()&&b->text()==text){
            log("click "+text);b->click();return;
        }
        log("missing "+text);
    };
    auto snapshot=[=](QString id){
        win->grab().scaledToWidth(qMin(1240,win->width()),Qt::SmoothTransformation).save("build/view-"+id+".png");
    };
    auto list=tray->findChild<QListWidget*>();
    auto timer=new QTimer(win);
    QObject::connect(timer,&QTimer::timeout,win,[=,visible=false,count=0,shown=false,playing=0]()mutable{
        int state=0;
        for(int i=0;i<3;i++)if(rooms[i]->playing)state|=1<<i;
        if(state!=playing){log("playing "+QString::number(state));playing=state;}
        if(tray->isVisible()&&list->count()>0&&!visible){log("items "+QString::number(list->count()));visible=true;}
        if(!tray->isVisible())visible=false;
        auto d=tray->findChild<QDialog*>();
        if(d&&d->isVisible()&&d->width()>1){
            if(!shown){
                auto box=list->visualItemRect(list->currentItem());
                auto pt=list->viewport()->mapToGlobal(box.center());
                log(QString("popup %1x%2 delta=%3 gap=%4").arg(d->width()).arg(d->height()).arg(d->geometry().center().x()-pt.x()).arg(list->viewport()->mapToGlobal(box.topLeft()).y()-d->geometry().bottom()));
                shown=true;
            }
        }else shown=false;
        if(++count%12)return;
        for(int i=0;i<3;i++){
            auto r=rooms[i];if(!r->active)continue;
            r->web->runJavaScript("(()=>{let s=window.cloudPlayer?.stat(),v=document.querySelector('video[data-cloud-video]');return [s?.[1],s?.[2],s?.[3],s?.[4],s?.[5],v?.readyState,v?.error?.code,document.querySelectorAll('video').length]})()",
              [=,rev=r->revision()](QVariant v){if(r->revision()==rev)log(QString("video %1 %2 ").arg(i).arg(rev)+QString::fromUtf8(QJsonDocument::fromVariant(v).toJson(QJsonDocument::Compact)));});
        }
        for(auto w:win->findChildren<QAbstractButton*>()){
            if(!w->isVisible()||w->window()!=win||w->text().isEmpty())continue;
            auto b=QRect(w->mapTo(win,QPoint()),w->size());
            if(!win->rect().contains(b)||w->width()<w->fontMetrics().horizontalAdvance(w->text()))log("clip "+w->objectName()+" "+w->text().left(10));
        }
    });
    mute->setChecked(true);
    timer->start(200);
    win->showNormal();win->resize(1150,710);
    for(int n=0;n<6;n++){
        int site=n%3,base=n<3?n*40000:120000+(n-3)*21000;
        at(base+100,[=]{log("tab "+QString::number(site));tabs->button(site)->click();if(!cat->isVisible())button("选直播间");});
        at(base+6800,[=]{
            if(n==0)snapshot("catalog");
            auto tile=cat->tiles[n<3?0:2];
            log("room "+QString::number(site)+" "+tile->item.id);
            if(!tile->item.id.isEmpty())tile->click();
            else{
                log("directory delayed");
                at(1800,[=]{
                    if(!tile->item.id.isEmpty())tile->click();
                    else cat->picked(Channel{QStringList{"5050","100","209648516809"}.at(site),"备用直播间",{},{}});
                });
            }
        });
        if(n>=3)continue;
        at(base+12900,[=]{button("显示礼物");});
        at(base+15300,[=]{button("弹幕");button("隐藏聊天");});
        at(base+16500,[=]{button("完整画面");snapshot("player"+QString::number(site));});
        at(base+17600,[=]{button("铺满画面");button("显示聊天");button("我的背包");});
        at(base+18300,[=]{button("直播间礼物");});
        at(base+19400,[=]{
            int row=qMin(4,list->count()-1);
            for(int j=0;j<list->count();j++)if(list->item(j)->text()==QStringList{"小花花","弱鸡","跑车"}[site])row=j;
            if(row<0){log("no gifts");return;}
            list->setCurrentRow(row);list->scrollToItem(list->currentItem(),QAbstractItemView::PositionAtCenter);
            log("selected "+list->currentItem()->text());list->itemClicked(list->currentItem());
        });
        at(base+32000,[=]{
            if(auto d=tray->findChild<QDialog*>())d->close();
            log("selectedAfter "+QString::number(list->currentRow()));button("刷新");
        });
        at(base+33400,[=]{button("收起礼物");win->findChild<QSlider*>("volume")->setValue(0);mute->click();mute->click();button("重试");});
    }
    for(int j=0;j<3;j++)at(183000+j*9500,[=]{log("resume "+QString::number(j));tabs->button(j)->click();});
    at(212000,[=]{tabs->button(3)->click();checks[0]->click();checks[1]->click();log("multi");});
    at(229000,[=]{win->resize(1060,650);button("隐藏聊天");snapshot("multi");});
    at(237000,[=]{primary->activated(1);button("显示聊天");});
    at(248000,[=]{button("选直播间");});
    at(250000,[=]{button("取消选台");});
    at(305000,[=]{checks[1]->click();});
    at(315000,[=]{checks[0]->click();});
    for(int i=0;i<3;i++){
        at(320000+i*24000,[=]{tabs->button(i)->click();});
        at(327000+i*24000,[=]{
            at(14000,[=]{
                auto d=qobject_cast<QDialog*>(qApp->activeModalWidget());
                if(!d||d->objectName()!="officialDialog"){log("missing membership dialog");return;}
                for(auto b:d->findChildren<QPushButton*>())if(b->text()=="返回直播"){
                    log("member "+QString::number(i)+" "+QString::number(d->width())+"x"+QString::number(d->height()));
                    b->click();return;
                }
            });
            button(QStringList{"开通舰长","开通钻粉","主播会员"}[i]);
        });
    }
    at(392000,[=]{log("end");qApp->quit();});
}
