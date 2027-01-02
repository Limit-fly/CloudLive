#include "ui/Language.h"
#include "Stage.h"
#include "catalog/SearchScope.h"
#include "ui/Theme.h"
#include "ui/VolumeSlider.h"
#include <QApplication>
#include <QMouseEvent>
#include <QStyle>
#include <QDialog>
#include <QLineEdit>
#include <QScreen>
#include <QToolTip>

StreamBar::StreamBar(int site,QWidget *parent):QWidget(parent){
    setObjectName("streamBar");
    setAttribute(Qt::WA_StyledBackground);
    auto row=new QHBoxLayout(this);
    row->setContentsMargins(6,2,5,2);
    row->setSpacing(3);
    auto name=uiText(sites[site].name);
    grip=new QLabel("⠿  "+(site==0?QString(uiText("B站")):name));
    grip->setObjectName("streamGrip");
    grip->setCursor(Qt::OpenHandCursor);
    grip->setMinimumWidth(50);
    grip->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    row->addWidget(grip,1);
    auto button=[&](QString text,QString id){
        auto b=new QPushButton(text);
        b->setObjectName(id);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(26);
        b->setAccessibleName(name+text);
        row->addWidget(b);
        return b;
    };
    change=button(uiText("换房"),"roomChange");
    change->setToolTip(uiText("更换")+name+uiText("直播间，其他窗口继续播放"));
    mute=button(uiText("静音"),"roomMute");
    mute->setCheckable(true);
    level=new VolumeSlider;
    level->setAccessibleName(name+uiText("音量"));
    level->setObjectName("roomVolume");
    level->setCursor(Qt::PointingHandCursor);
    level->setRange(0,100);
    level->setMinimumWidth(38);level->setMaximumWidth(95);
    row->addWidget(level,2);
    percent=new QLabel;
    percent->setFixedWidth(36);
    row->addWidget(percent);
    connect(level,&QSlider::valueChanged,this,[this](int v){percent->setText(QString::number(v)+"%");});
    percent->setText("0%");
    chat=button(uiText("收起聊天"),"roomChat");
    chat->setCheckable(true);
    chat->setChecked(true);
    compose=button(uiText("发弹幕"),"compose");
    compose->setToolTip(uiText("打开")+name+uiText("聊天并定位到本房间的输入框"));
}
void StreamBar::sync(bool masterMuted,bool primary){
    chat->setText(chat->isChecked()?uiText("收起聊天"):uiText("展开聊天"));
    mute->setText(mute->isChecked()?uiText("恢复"):uiText("静音"));
    mute->setToolTip(masterMuted?uiText("全部静音中，解除全部静音后按此设置播放"):mute->isChecked()?uiText("恢复本窗口声音"):uiText("仅静音本窗口"));
    mute->setDisabled(masterMuted);
    if(masterMuted)mute->setText(uiText("全静音"));
    level->setToolTip(uiText("音量 ")+QString::number(level->value())+"%");
    grip->setStyleSheet(Theme::style(primary?"color:#df2945;font-weight:bold;":"color:#454959;font-weight:bold;"));
}

Stage::Stage(QWidget *parent):QWidget(parent){
    setAttribute(Qt::WA_NativeWindow);
    for(int i=0;i<3;++i){
        rooms[i]=new Room(i,this);
        chats[i]=new RoomChat(rooms[i],i,this);
        bars[i]=new StreamBar(i,this);
        bars[i]->hide();
        bars[i]->grip->installEventFilter(this);
    }
    auto handle=[this](Qt::CursorShape shape){
        auto bar=new QWidget(this);
        bar->setObjectName("splitHandle");
        bar->setAttribute(Qt::WA_StyledBackground);
        bar->setCursor(shape);
        bar->setToolTip(uiText("拖动调整画面大小，双击恢复默认比例"));
        bar->installEventFilter(this);
        bar->hide();
        return bar;
    };
    divider=handle(Qt::SplitHCursor);
    rowDivider=handle(Qt::SplitVCursor);
    catalog=new Catalog(this);
}
void Stage::restoreSplits(double a,double b,double c){
    two=qBound(.2,a,.8);three=qBound(.2,b,.8);rows=qBound(.2,c,.8);
}
void Stage::arrange(){
    const int w=width(),h=height(),n=order.size(),gap=immersive?0:8;
    int minW=qMin(350,qMax(0,(w-gap)/2)),minH=qMin(165,qMax(0,(h-gap)/2));
    int x=qBound(minW,qRound((w-gap)*(n==2?two:three)),qMax(minW,w-gap-minW));
    int y=qBound(minH,qRound((h-gap)*rows),qMax(minH,h-gap-minH));
    catalog->setGeometry(rect());
    divider->setGeometry(x,0,gap,h);
    rowDivider->setGeometry(x+gap,y,qMax(0,w-x-gap),gap);
    divider->setVisible(!immersive&&n>1);
    rowDivider->setVisible(!immersive&&n==3);
    for(int i=0;i<3;++i){
        int pos=order.indexOf(i);
        QRect box(-w-80,0,w,h);
        if(pos>=0){
            if(n==1)box=rect();
            else if(!pos)box=QRect(0,0,x,h);
            else if(n==2)box=QRect(x+gap,0,w-x-gap,h);
            else box=QRect(x+gap,pos==1?0:y+gap,w-x-gap,pos==1?y:h-y-gap);
        }
        slotsBySite[i]=box;
        const bool header=!immersive&&multi&&pos>=0;
        if(header){
            bars[i]->percent->setVisible(box.width()>=405);
            bars[i]->setGeometry(box.x(),box.y(),box.width(),32);
            bars[i]->grip->setToolTip(n>1?uiText("拖到其他直播窗口交换位置"):uiText(sites[i].name));
            bars[i]->grip->setCursor(n>1?Qt::OpenHandCursor:Qt::ArrowCursor);
            box.adjust(0,32,0,0);
        }
        bars[i]->setVisible(header);
        const bool open=header&&bars[i]->chat->isChecked();
        if(open){
            const int height=qMin(220,qMax(qMin(94,box.height()/2),qRound(box.height()*.28)));
            chats[i]->setGeometry(box.left(),box.bottom()-height+1,box.width(),height);
            box.adjust(0,0,0,-height);
        }
        chats[i]->display(open);
        rooms[i]->setGeometry(box);
    }
}
void Stage::highlight(int site){
    if(site==over)return;
    auto mark=[&](int i,bool on){
        if(i<0)return;
        auto b=bars[i];
        b->setProperty("dropTarget",on);
        b->style()->unpolish(b);b->style()->polish(b);b->update();
    };
    mark(over,false);over=site;mark(over,true);
}
bool Stage::eventFilter(QObject *obj,QEvent *event){
    auto type=event->type();
    if(type==QEvent::UngrabMouse||type==QEvent::Hide){
        if(drag>=0&&obj==bars[drag]->grip){bars[drag]->grip->setCursor(Qt::OpenHandCursor);drag=-1;highlight(-1);}
        return false;
    }
    if(type!=QEvent::MouseButtonPress&&type!=QEvent::MouseButtonRelease&&type!=QEvent::MouseMove&&type!=QEvent::MouseButtonDblClick)return false;
    auto e=static_cast<QMouseEvent*>(event);
    if(!(e->buttons()&Qt::LeftButton)&&e->button()!=Qt::LeftButton)return false;
    QPoint point=mapFromGlobal(e->globalPos());
    if(obj==divider||obj==rowDivider){
        double &ratio=obj==rowDivider?rows:order.size()==2?two:three;
        if(type==QEvent::MouseButtonDblClick)ratio=(obj==divider&&order.size()==3)?.6:.5;
        else if(type==QEvent::MouseMove)ratio=qBound(.2,obj==rowDivider?(point.y()-4.)/qMax(1,height()-8):(point.x()-4.)/qMax(1,width()-8),.8);
        if(type==QEvent::MouseButtonRelease&&saveSplits)saveSplits();
        arrange();return true;
    }
    if(order.size()<2)return false;
    if(type==QEvent::MouseButtonPress){
        for(int i:order)if(obj==bars[i]->grip){drag=i;origin=point;bars[i]->grip->setCursor(Qt::ClosedHandCursor);}
    }else if(drag>=0){
        int destination=-1;
        if((origin-point).manhattanLength()>=QApplication::startDragDistance())
            for(int i:order)if(i!=drag&&slotsBySite[i].contains(point))destination=i;
        if(type==QEvent::MouseMove)highlight(destination);
        if(type==QEvent::MouseButtonRelease){
            int from=drag;drag=-1;highlight(-1);
            bars[from]->grip->setCursor(Qt::OpenHandCursor);
            if(destination>=0&&exchange)exchange(from,destination);
        }
    }
    return true;
}


Channel Stage::chooseRoom(int site){
    QDialog dialog(window());
    dialog.setWindowTitle(uiText("更换直播间 · ")+uiText(sites[site].name));
    dialog.resize(QSize(1180,740).boundedTo(window()->screen()->availableGeometry().size()-QSize(40,90)));
    auto column=new QVBoxLayout(&dialog);
    auto row=new QHBoxLayout;
    auto title=new QLabel(uiText(sites[site].name)+uiText("  /  更换直播间"));
    title->setObjectName("site");
    row->addWidget(title);row->addStretch();
    auto search=new QLineEdit;
    search->setPlaceholderText(uiText("搜索直播间或主播"));
    search->setClearButtonEnabled(true);
    search->setMinimumWidth(230);
    search->setMaxLength(80);
    auto scope=searchScope(search);
    row->addWidget(scope);row->addWidget(search);
    auto submit=new QPushButton(uiText("搜索"));
    auto cancel=new QPushButton(uiText("取消"));
    row->addWidget(submit);row->addWidget(cancel);
    column->addLayout(row);
    auto list=new Catalog(&dialog);
    column->addWidget(list,1);
    Channel result;
    list->resetSearch=[search]{search->clear();};
    list->picked=[&](Channel c){if(c.live&&!c.id.isEmpty()){result=c;dialog.accept();}};
    connect(submit,&QPushButton::clicked,&dialog,[=]{list->search(search->text(),scope->currentIndex());});
    connect(scope,qOverload<int>(&QComboBox::activated),&dialog,[=](int){
        if(!search->text().trimmed().isEmpty())submit->click();
        else search->setFocus();
    });
    connect(search,&QLineEdit::returnPressed,submit,&QPushButton::click);
    connect(search,&QLineEdit::textEdited,list,[list](QString s){if(s.isEmpty()&&!list->query().isEmpty())list->search({});});
    connect(cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
    list->browse(site);
    for(auto b:dialog.findChildren<QPushButton*>())b->setAutoDefault(false);
    dialog.exec();
    list->cancel();
    return result;
}
