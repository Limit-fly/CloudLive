#include "ui/Theme.h"
#pragma once
#include "Language.h"
#include <QPushButton>
#include <QPainter>
#include <QToolButton>
#include <QLineEdit>
#include <QMenu>
#include <QHBoxLayout>

inline QIcon platformTabIcon(int site){
    if(site==0)return QIcon(":/icons/bilibili.png");
    if(site==1)return QIcon(":/icons/douyu.png");
    // The white music note needs a dark tile on both normal and selected tabs.
    QPixmap tile(40,40);
    tile.fill(Qt::transparent);
    QPainter p(&tile);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#17181c"));
    p.drawRoundedRect(QRectF(0,0,40,40),11,11);
    p.drawPixmap(4,4,QPixmap(":/icons/douyin.png"));
    p.end();
    return QIcon(tile);
}

enum class Symbol { Account, Down, Up, Refresh, Exit, Search };
inline QIcon headerIcon(Symbol symbol,QColor color=QColor("#666b7b")){
    QPixmap pm(60,60);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.scale(3,3);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color,1.7,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    switch(symbol){
    case Symbol::Account:
        p.drawEllipse(QPointF(10,6.5),3.3,3.3);
        p.drawArc(QRectF(3,12,14,10),0,180*16);
        break;
    case Symbol::Up:case Symbol::Down:
        if(symbol==Symbol::Up){p.translate(20,20);p.rotate(180);}
        p.drawLine(5,8,10,13);p.drawLine(10,13,15,8);break;
    case Symbol::Refresh:
        p.drawArc(QRectF(3,3,14,14),50*16,305*16);
        p.drawLine(15,2,15,6);p.drawLine(15,6,11,6);break;
    case Symbol::Exit:
        p.drawLine(9,3,3,3);p.drawLine(3,3,3,17);p.drawLine(3,17,9,17);
        p.drawLine(8,10,18,10);p.drawLine(14,6,18,10);p.drawLine(14,14,18,10);break;
    case Symbol::Search:
        p.drawEllipse(QRectF(2.5,2.5,11.5,11.5));p.drawLine(13,13,17,17);break;
    }
    p.end();
    pm.setDevicePixelRatio(3);
    return QIcon(pm);
}

inline QToolButton *accountChevron(QPushButton *button,QMenu *menu){
    button->setObjectName("accountPill");
    button->setIcon(headerIcon(Symbol::Account,Theme::color(QColor("#de334a"))));
    button->setFixedHeight(36);
    auto row=new QHBoxLayout(button);
    row->setContentsMargins(0,0,4,0);
    auto arrow=new QToolButton(button);
    arrow->setObjectName("accountArrow");
    arrow->setIcon(headerIcon(Symbol::Down));
    arrow->setFixedSize(28,28);
    arrow->setCursor(Qt::PointingHandCursor);
    arrow->setAccessibleName(uiText("账号菜单"));
    arrow->setToolTip(uiText("管理当前平台账号"));
    row->addStretch();row->addWidget(arrow);
    menu->setWindowFlag(Qt::FramelessWindowHint);
    menu->setWindowFlag(Qt::NoDropShadowWindowHint);
    menu->setObjectName("accountMenu");
    QObject::connect(menu,&QMenu::aboutToShow,arrow,[arrow]{arrow->setIcon(headerIcon(Symbol::Up));});
    QObject::connect(menu,&QMenu::aboutToHide,arrow,[arrow]{arrow->setIcon(headerIcon(Symbol::Down));});
    return arrow;
}
