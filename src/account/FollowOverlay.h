#pragma once
#include "playback/Room.h"
#include <QApplication>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QPushButton>

// A native WebView sits above child widgets. Use an owned, non-activating
// window like the fullscreen controls, positioned relative to the video.
class FollowOverlay final:public QWidget {
    Room *video;
    bool requested=false;
    void sync(){
        if(!requested||!video->isVisible()||!video->active||video->window()->isMinimized()
           ||video->width()<width()+12||video->height()<height()+12){
            hide();return;
        }
        auto pos=video->mapToGlobal(QPoint(8,6));
        if(pos!=this->pos())move(pos);
        if(!isVisible())show();
    }
    bool eventFilter(QObject *,QEvent *e)override{
        if(requested)switch(e->type()){
        case QEvent::Move:case QEvent::Resize:case QEvent::Show:
        case QEvent::Hide:case QEvent::WindowStateChange:sync();break;
        default:break;
        }
        return false;
    }
public:
    QPushButton *follow,*club;
    explicit FollowOverlay(Room *r):QWidget(r->window(),Qt::Tool|Qt::FramelessWindowHint|
        Qt::WindowDoesNotAcceptFocus|Qt::NoDropShadowWindowHint),video(r){
        setObjectName("followOverlay");
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        auto row=new QHBoxLayout(this);
        row->setContentsMargins(2,2,2,2);row->setSpacing(2);
        auto make=[&]{
            auto b=new QPushButton(this);
            b->setFixedHeight(32);
            b->setCursor(Qt::PointingHandCursor);
            b->setFocusPolicy(Qt::NoFocus);
            auto shadow=new QGraphicsDropShadowEffect(b);
            shadow->setBlurRadius(4);shadow->setOffset(0,1);shadow->setColor(QColor(0,0,0,235));
            b->setGraphicsEffect(shadow);
            row->addWidget(b);
            return b;
        };
        follow=make();club=make();
        follow->setCheckable(true);
        for(auto w:{static_cast<QWidget*>(r),r->parentWidget(),r->window()})w->installEventFilter(this);
    }
    void display(bool on){
        if(!requested&&!on)return;
        requested=on;
        if(on){
            int width=0;
            for(auto b:{follow,club}){
                const int w=qMax(76,b->fontMetrics().horizontalAdvance(b->text())+24);
                b->setFixedWidth(w);width+=w;
            }
            setFixedSize(width+6,36);
        }
        sync();
    }
};
