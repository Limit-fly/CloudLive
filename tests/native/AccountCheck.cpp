#include "account/Identity.h"
#include "playback/Room.h"
#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QStandardItemModel>
#include <memory>
#include <QDialog>
#include <QListWidget>
#include <QScrollBar>
#include <QPersistentModelIndex>

namespace {
void report(int site,QString message){
    QFile f("account-check.log");
    if(f.open(QFile::Append))f.write((sites[site].name+" "+message+"\n").toUtf8());
}
struct Check {
    int step=0,phase=0,ticks=0;
    bool failed=false;
    QPersistentModelIndex gift;
    int scroll=0;
    QString rooms[3],target;
};
}
// Opt in only. No display names, room IDs, URLs or credentials in the report.
void runAccountCheck(Catalog *catalog,Room **rooms,Identity *identity,QComboBox *quality,std::function<void(int)> select){
    QFile f("account-check.log");
    if(f.open(QFile::WriteOnly))f.close();
    auto s=std::make_shared<Check>();
    auto timer=new QTimer(qApp);
    QObject::connect(timer,&QTimer::timeout,qApp,[=]{
        const int order[]={2,1,0,2,1,0};
        if(s->step==6){timer->stop();qApp->exit(s->failed?41:0);return;}
        int i=order[s->step];
        auto r=rooms[i];
        ++s->ticks;
        auto advance=[&]{++s->step;s->ticks=s->phase=0;s->target.clear();};
        if(s->phase==0){
            select(i);
            if(s->step<3)catalog->category(-1);
            s->phase=1;
            return;
        }
        if(s->step>=3){
            if((!r->playing||!identity->matches(i))&&s->ticks<40)return;
            if(!identity->matches(i)||!r->playing||r->current.id!=s->rooms[i])s->failed=true;
            report(i,QString("revisit nickname=%1 sameRoom=%2 playing=%3").arg(identity->matches(i))
                .arg(!s->rooms[i].isEmpty()&&r->current.id==s->rooms[i]).arg(r->playing));
            advance();return;
        }
        if(s->phase>=7){
            auto win=quality->window();
            auto click=[win](const QString &label){
                for(auto b:win->findChildren<QPushButton*>()){
                    if(b->window()==win&&b->isVisible()&&b->isEnabled()&&b->text()==label){
                        b->click();return true;
                    }
                }
                return false;
            };
            auto tray=win->findChild<QWidget*>("giftTray");
            auto list=tray->findChild<QListWidget*>();
            if(s->phase==7){
                click("显示礼物");s->phase=8;s->ticks=0;return;
            }
            if(s->phase==8){
                auto matches=list->findItems("弱鸡",Qt::MatchExactly);
                if(matches.isEmpty()&&s->ticks<25)return;
                if(matches.isEmpty()){report(i,"gift not listed");click("收起礼物");advance();return;}
                list->setCurrentItem(matches.first());list->scrollToItem(matches.first(),QAbstractItemView::PositionAtCenter);
                s->gift=list->currentIndex();s->scroll=list->horizontalScrollBar()->value();
                // Only opens CloudLive's Qt preview. Never click any WebView controls.
                list->itemClicked(list->currentItem());
                s->phase=9;s->ticks=0;return;
            }
            auto dialog=tray->findChild<QDialog*>();
            if((!dialog||dialog->width()<2)&&s->ticks<32)return;
            if(dialog&&dialog->width()>1&&s->gift.isValid()){
                const auto card=list->visualRect(s->gift);
                const auto pt=list->viewport()->mapToGlobal(card.topLeft());
                const auto box=dialog->geometry();
                const auto gap=pt.y()-box.bottom();
                const auto dx=box.center().x()-(pt.x()+card.width()/2);
                dialog->close();
                report(i,QString("gift gap=%1 delta=%2 retained=%3").arg(gap).arg(dx)
                  .arg(s->gift==list->currentIndex()&&s->scroll==list->horizontalScrollBar()->value()));
            }else report(i,"gift unavailable");
            click("收起礼物");advance();return;
        }
        if(s->phase==1){
            if((!identity->matches(i)&&s->ticks<38)||(!catalog->loadedFollows&&s->ticks<67))return;
            if(!identity->matches(i)||!catalog->loadedFollows)s->failed=true;
            report(i,QString("nickname=%1 following=%2 live=%3 offline=%4").arg(identity->matches(i))
                .arg(catalog->loadedFollows).arg(catalog->onlineCount()).arg(catalog->offlineCount()));
            if(!catalog->onlineCount()){catalog->category(0);s->phase=2;s->ticks=0;return;}
            s->phase=2;
        }
        if(s->phase==2){
            if(!catalog->channelCount()){if(s->ticks>28){s->failed=true;advance();}return;}
            s->rooms[i]=catalog->tiles[0]->item.id;
            catalog->tiles[0]->click();s->phase=3;s->ticks=0;return;
        }
        auto model=static_cast<QStandardItemModel*>(quality->model());
        if(s->phase==3||s->phase==4){
            int original=-1,other=-1;
            for(int j=0;j<quality->count();j++){
                auto text=quality->itemData(j).toString();
                if(!model->item(j)->isEnabled()||text.isEmpty())continue;
                if(text.contains("原画")){if(original<0)original=j;}
                else if(!text.contains("自动"))other=j;
            }
            if(r->playing&&original>=0){
                if(s->phase==3&&quality->currentIndex()==original&&other>=0){
                    quality->activated(other);s->phase=4;s->ticks=0;return;
                }
                if(s->phase==4&&(s->ticks<12||quality->currentIndex()==original&&s->ticks<20))return;
                report(i,QString("switchingToOriginal fromOther=%1").arg(quality->currentIndex()!=original));
                s->target=quality->itemData(original).toString();
                quality->activated(original);s->phase=5;s->ticks=0;return;
            }
            if(s->ticks>=40){
                s->failed=true;
                report(i,QString("no-original playing=%1 choices=%2").arg(r->playing).arg(quality->count()));
                advance();
            }
            return;
        }
        if(s->phase==5&&s->ticks>=12&&(r->playing||s->ticks>=42)){
            s->phase=6;
            r->web->runJavaScript("[window.cloudControls?.state()[1],window.cloudPlayer?.stat()[1],window.cloudPlayer?.stat()[3]]",
              [=](QVariant v){
                auto state=v.toList();
                auto goal=s->target;
                QTimer::singleShot(1500,r,[=]{
                    r->web->runJavaScript("[window.cloudControls?.state()[1],window.cloudPlayer?.stat()[1],window.cloudPlayer?.stat()[3]]",[=](QVariant result){
                        auto x=result.toList();
                        bool good=x.value(0).toString()==goal&&x.value(1).toInt()>0&&x.value(2).toInt()>state.value(2).toInt();
                        if(!good&&s->ticks<65){s->phase=5;return;}
                        if(!good)s->failed=true;
                        report(i,QString("original=%1 width=%2 frameProgress=%3")
                          .arg(x.value(0).toString()==goal&&goal.contains("原画")).arg(x.value(1).toInt())
                          .arg(x.value(2).toInt()>state.value(2).toInt()));
                        if(s->phase==6&&i==1){s->phase=7;s->ticks=0;}
                        else if(s->phase==6){++s->step;s->phase=s->ticks=0;}
                    });
                });
            });
        }else if(s->phase==6&&s->ticks>76){s->failed=true;advance();}
    });
    timer->start(500);
}
