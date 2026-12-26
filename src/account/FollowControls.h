#pragma once
#include "browser/Scripts.h"
#include "FollowOverlay.h"
#include "core/OperationLog.h"
#include "playback/Room.h"
#include "ui/Language.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>
#include <QToolTip>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>

// One controller follows the selected main view. A change of room invalidates
// outstanding reads and any unopened confirmation for the previous host.
class FollowControls final:public QObject {
    QPushButton *button,*club;
    FollowOverlay *overlay;
    QElapsedTimer initial,firstResult;
    bool multi=false,confirmed=false;
    Room *room=nullptr;
    QWebView *profile=nullptr;
    QWidget *surface=nullptr;
    QTimer timer;
    int site=-1,revision=-1,serial=0,tries=0;
    bool reading=false,clicked=false;
    QString state,goal,profileUrl;
    void closeProfile(){
        if(surface)surface->deleteLater();
        surface=nullptr;profile=nullptr;profileUrl.clear();clicked=false;
    }
    void paint(){
        button->setEnabled(goal.isEmpty()&&confirmed);
        button->setChecked(state=="on");
        button->setText(uiText(!goal.isEmpty()?"处理中…":state=="on"?"取消关注":state=="off"?"关注主播":"查看关注"));
        const auto who=room->current.author.isEmpty()?room->current.id:room->current.author;
        button->setToolTip((button->text()+" · "+who).toHtmlEscaped());
        club->setText(uiText(site==0?"粉丝勋章":"粉丝团"));
        club->setToolTip((club->text()+" · "+who).toHtmlEscaped());
        overlay->follow->setText(button->text());
        overlay->follow->setChecked(button->isChecked());
        overlay->follow->setEnabled(button->isEnabled());
        overlay->club->setText(club->text());
        overlay->display(multi);
    }
    void finish(bool ok,bool reload=false){
        ++serial;reading=false;
        closeProfile();
        if(invalidate)invalidate();
        if(ok)state=goal;
        confirmed=ok&&!reload;
        goal.clear();tries=0;initial.restart();paint();
        timer.start(140);
        if(reload)room->retry();
        if(!ok)QMessageBox::information(button->window(),uiText("主播关注"),uiText("未能确认关注状态，请检查登录和平台关注列表。未重复提交。"));
    }
    void query(QString action="state"){
        if(!room||!room->active)return;
        if(room->revision()!=revision){bind(room,site,multi);return;}
        if(!goal.isEmpty()&&++tries>40){finish(false);return;}
        if(reading||room->activeId().isEmpty())return;
        reading=true;
        QJsonArray args=profile?QJsonArray{profileUrl,action}:QJsonArray{sites[site].host,room->activeId(),action};
        const auto code=scriptText(profile?"removeFollow":"relation")+"("+QString::fromUtf8(QJsonDocument(args).toJson(QJsonDocument::Compact))+")";
        (profile?profile:room->web)->runJavaScript(code,[this,guard=QPointer<FollowControls>(this),version=serial,action](QVariant value){
            if(!guard||version!=serial)return;
            reading=false;
            if(!room||!room->active||room->revision()!=revision)return;
            const auto s=value.toString();
            if(goal.isEmpty()){
                if(s=="on"||s=="off"){
                    if(!firstResult.isValid())firstResult.start();
                    // Headers can briefly show a generic follow button while
                    // the authenticated relationship is still arriving.
                    if(s=="off"&&firstResult.elapsed()<(room->current.fromFollowing?1000:300)){
                        timer.start(120);return;
                    }
                    if(!confirmed)OperationLog::write("follow.ready",site,initial.elapsed());
                    confirmed=true;state=s;
                    timer.start(firstResult.elapsed()<5500?320:5000);
                }else{
                    confirmed=false;
                    timer.start(initial.elapsed()<5500?140:900);
                }
                paint();return;
            }
            if(action=="unfollow"&&site==2&&!profile&&s.contains(QRegularExpression("^https://www\\.douyin\\.com/user/[a-zA-Z0-9_-]+$"))){
                profileUrl=s;
                profile=new QWebView;
                profile->muteReader();
                profile->restrictCheckout("www.douyin.com");
                surface=QWidget::createWindowContainer(profile,button->window());
                surface->setGeometry(-1800,0,1440,900);surface->show();
                profile->setUrl(QUrl(s));return;
            }
            if(profile&&!clicked&&s=="on"){clicked=true;query("unfollow");return;}
            if(s=="removed"&&goal=="off"){finish(true,true);return;}
            if(s==goal&&(!profile||clicked)){finish(true,profile!=nullptr);return;}
        });
    }
    void activate(){
        if(!room||!room->active||!goal.isEmpty()||!confirmed||room->revision()!=revision)return;
        if(state.isEmpty()){
            query();
            QToolTip::showText(button->mapToGlobal(QPoint(0,button->height())),uiText("请等待当前直播间加载完成"),button);
            return;
        }
        const auto version=serial;
        if(state=="on"){
            const auto name=room->current.author.isEmpty()?room->current.id:room->current.author;
            if(QMessageBox::question(button->window(),uiText("取消关注"),
               uiText("确定取消关注此主播吗？")+"\n"+name.toHtmlEscaped(),
               QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(serial!=version||!room||state!="on")return;
        }
        ++serial;reading=false;tries=0;
        if(invalidate)invalidate();
        goal=state=="on"?"off":"on";
        paint();timer.start(400);
        query(goal=="on"?"follow":"unfollow");
    }
public:
    std::function<void()> invalidate;
    FollowControls(QPushButton *button,QPushButton *club,Room *source):QObject(source),button(button),club(club),overlay(new FollowOverlay(source)){
        connect(overlay->follow,&QPushButton::clicked,this,[this]{overlay->follow->setChecked(state=="on");activate();});
        connect(overlay->club,&QPushButton::clicked,club,&QPushButton::click);
        button->setObjectName("filter");button->setCheckable(true);
        connect(button,&QPushButton::clicked,this,[this]{this->button->setChecked(state=="on");activate();});
        connect(&timer,&QTimer::timeout,this,[this]{query();});
    }
    void bind(Room *next,int index,bool tiled=false){
        multi=tiled;
        button->setVisible(next&&!multi);club->setVisible(next&&!multi);
        if(!next)overlay->display(false);
        if(room==next&&(!next||revision==next->revision())){if(next)paint();return;}
        ++serial;timer.stop();reading=false;closeProfile();
        room=next;site=index;goal.clear();state.clear();
        if(!room)return;
        revision=room->revision();confirmed=false;firstResult.invalidate();
        if(room->current.fromFollowing)state="on";
        initial.start();paint();timer.start(140);
        query();
    }
};
