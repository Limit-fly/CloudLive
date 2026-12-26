#include "ui/Language.h"
#include "Fullscreen.h"
#include "FullscreenControls.h"
#include "Stage.h"
#include "ui/PopupShape.h"
#include "core/OperationLog.h"
#include <QApplication>
#include <QScreen>
#include <QShortcut>
#include <QWindow>

Fullscreen::Fullscreen(QWidget *w,Stage *s,QWidget *h,QWidget *b,QWidget *g,QVBoxLayout *layout)
    :window(w),header(h),bottom(b),gifts(g),stage(s),body(layout){
    exitButton=new QPushButton(uiText("退出全屏   Esc"),window);
    exitButton->setWindowFlags(Qt::Tool|Qt::FramelessWindowHint|Qt::WindowDoesNotAcceptFocus|Qt::NoDropShadowWindowHint);
    exitButton->setAttribute(Qt::WA_TranslucentBackground);
    exitButton->setAttribute(Qt::WA_ShowWithoutActivating);
    exitButton->setObjectName("exitFullscreen");
    exitButton->setCursor(Qt::PointingHandCursor);
    exitButton->setFixedSize(138,36);
    exitButton->setMask(popupRegion(exitButton->rect(),18));
    connect(exitButton,&QPushButton::clicked,this,[this]{leave();});
    for(auto key:{Qt::Key_Escape,Qt::Key_F10,Qt::Key_F11}){
        auto shortcut=new QShortcut(QKeySequence(key),window);
        shortcut->setAutoRepeat(false);
        if(key==Qt::Key_Escape){escape=shortcut;escape->setEnabled(false);}
        connect(shortcut,&QShortcut::activated,this,[this,key]{toggle(key);});
    }
    for(auto r:stage->rooms)r->playbackKey=[this](int key){
        if(!playing||(!mode&&key==Qt::Key_Escape))return false;
        // WebView2 must finish the synchronous accelerator event before resizing.
        QTimer::singleShot(0,this,[this,key]{toggle(key);});
        return true;
    };
    connect(&poll,&QTimer::timeout,this,&Fullscreen::track);
}
void Fullscreen::addButtons(QHBoxLayout *row){
    auto make=[&](QString label,QString hint,int key){
        auto button=new QPushButton(label);
        button->setObjectName("screenMode");
        button->setFixedHeight(34);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(hint+uiText("\n底部唤出控制栏，右侧唤出聊天，顶部中央或 Esc 退出"));
        row->addWidget(button);
        connect(button,&QPushButton::clicked,this,[this,key]{toggle(key);});
        return button;
    };
    workArea=make(uiText("界面全屏"),uiText("保留任务栏  F10"),Qt::Key_F10);
    desktop=make(uiText("软件全屏"),uiText("覆盖任务栏  F11"),Qt::Key_F11);
    setPlaying(false);
}
void Fullscreen::setPlaying(bool on){
    playing=on;
    if(!on&&mode)leave();
    desktop->setVisible(on);
    workArea->setVisible(on);
}
void Fullscreen::toggle(int key){
    if(!playing||stage->order.isEmpty()||QApplication::activeModalWidget()||QApplication::activePopupWidget())return;
    if(key==Qt::Key_Escape||key==mode){leave();return;}
    auto screen=window->windowHandle()->screen();
    if(!mode){
        maximized=window->isMaximized();
        previous=maximized?window->normalGeometry():window->geometry();
        escape->setEnabled(true);
        margins=body->contentsMargins();
        spacing=body->spacing();
        minimum=window->minimumSize();
        hadGifts=!gifts->isHidden();
        stage->immersive=true;
        window->setProperty("immersive",true);
        qApp->setProperty("immersiveTips",true);
        header->hide();bottom->hide();gifts->hide();
        controls->enter();
        body->setContentsMargins(0,0,0,0);
        body->setSpacing(0);
        window->setMinimumSize(1,1);
        window->setWindowFlag(Qt::FramelessWindowHint,true);
        for(int i:stage->order)stage->rooms[i]->fullscreenChat(false);
        poll.start(50);
    }
    exitButton->hide();
    controls->hide();
    mode=key;
    if(mode==Qt::Key_F11)window->showFullScreen();
    else{
        window->showNormal();
        window->setGeometry(screen->availableGeometry());
    }
    window->activateWindow();
    body->activate();
    stage->arrange();
    OperationLog::write(mode==Qt::Key_F11?"screen.desktop":"screen.workarea");
}
void Fullscreen::leave(){
    if(!mode)return;
    poll.stop();exitButton->hide();
    controls->leave();
    mode=0;
    stage->immersive=false;
    window->setProperty("immersive",false);
    qApp->setProperty("immersiveTips",false);
    for(int i=0;i<3;++i){open[i]=blocked[i]=false;outside[i].invalidate();}
    escape->setEnabled(false);
    window->showNormal();
    window->hide();
    window->setWindowFlag(Qt::FramelessWindowHint,false);
    body->setContentsMargins(margins);
    body->setSpacing(spacing);
    window->setMinimumSize(minimum);
    header->show();
    bottom->setVisible(playing);
    gifts->setVisible(playing&&hadGifts);
    if(previous.isValid())window->setGeometry(previous);
    window->showNormal();
    if(maximized)window->showMaximized();
    window->activateWindow();
    if(playing&&restore)restore();
    OperationLog::write("screen.exit");
}
void Fullscreen::closeChat(int site){
    if(!open[site])return;
    open[site]=false;
    blocked[site]=true;
    outside[site].invalidate();
    stage->rooms[site]->fullscreenChat(false);
}
void Fullscreen::track(){
    const QPoint cursor=QCursor::pos();
    const QPoint local=stage->mapFromGlobal(cursor);
    const bool active=QGuiApplication::applicationState()==Qt::ApplicationActive&&!QApplication::activeModalWidget();
    controls->track(cursor,active);
    const bool atTop=active&&stage->rect().contains(local)&&qAbs(local.x()-stage->width()/2)<90&&
        local.y()<(exitButton->isVisible()?60:8);
    if(atTop&&!exitButton->isVisible()){
        exitButton->move(stage->mapToGlobal(QPoint((stage->width()-exitButton->width())/2,10)));
        exitButton->show();
    }else if(!atTop)exitButton->hide();
    for(int i:stage->order){
        auto r=stage->rooms[i];
        const QPoint p=r->mapFromGlobal(cursor);
        const bool inside=active&&r->rect().contains(p);
        const bool edge=inside&&p.x()>=r->width()-6;
        if(!edge)blocked[i]=false;
        if(!open[i]&&edge&&!blocked[i]){
            open[i]=true;
            r->fullscreenChat(true);
        }
        if(!open[i])continue;
        // Match the overlay panel's clamp and max-width in chat.js.
        const int width=qMin(qRound(.48*r->width()),qBound(265,qRound(.26*r->width()),372));
        const auto popup=QApplication::activePopupWidget();
        const bool picking=popup&&popup->property("overlaySite").isValid()&&popup->property("overlaySite").toInt()==i;
        if(picking||(inside&&p.x()>=r->width()-width))outside[i].invalidate();
        else if(!outside[i].isValid())outside[i].start();
        else if(outside[i].elapsed()>=3000)closeChat(i);
    }
}
