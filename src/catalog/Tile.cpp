#include "ui/Theme.h"
#include "ui/Language.h"
#include "Catalog.h"
#include <QPainter>
#include <QPainterPath>
Tile::Tile(){
    setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    setCursor(Qt::PointingHandCursor);
    setMouseTracking(true);
}
void Tile::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    auto box=rect().adjusted(1,1,-1,-1);
    QPainterPath path;
    path.addRoundedRect(box,12,12);
    p.setClipPath(path);
    if(item.id.isEmpty()){
        if(!property("loading").toBool())return;
        p.fillRect(box,Qt::white);
        p.fillRect(box.adjusted(0,0,0,-39),Theme::color(QColor("#e9ebf1")));
        p.setPen(Qt::NoPen);p.setBrush(Theme::color(QColor("#e9ebf1")));
        p.drawRoundedRect(12,height()-25,width()*2/3,10,5,5);
        return;
    }
    p.fillRect(box,Qt::white);
    auto pic=box.adjusted(0,0,0,-39);
    p.fillRect(pic,Theme::color(QColor("#e5e8ef")));
    if(cover.isNull()&&!item.watched.isEmpty()){
        QLinearGradient bg(pic.topLeft(),pic.bottomRight());
        bg.setColorAt(0,QColor("#36394e"));bg.setColorAt(1,QColor("#64677f"));
        p.fillRect(pic,bg);
        p.setPen(Theme::color(QColor("#f7f7fc")));
        p.setFont(QFont("Microsoft YaHei UI",16,QFont::DemiBold));
        p.drawText(pic.adjusted(10,0,-10,0),Qt::AlignCenter,p.fontMetrics().elidedText(
            item.author.isEmpty()?uiText("房间 ")+item.id:item.author,Qt::ElideRight,pic.width()-20));
    }
    if(!cover.isNull()){
        QSize source=pic.size().scaled(cover.size(),Qt::KeepAspectRatio);
        QRect crop(QPoint(),source);
        crop.moveCenter(cover.rect().center());
        p.drawPixmap(pic,cover,crop);
    }
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::color(QColor(item.live?"#eb3549":"#6a7182")));
    p.drawRoundedRect(11,11,57,23,7,7);
    p.setPen(Qt::white);
    p.setFont(QFont("Microsoft YaHei UI",9,QFont::DemiBold));
    p.drawText(QRect(11,11,57,23),Qt::AlignCenter,property("badge").isValid()?property("badge").toString():(item.live?uiText("● 直播"):uiText("未开播")));
    QLinearGradient fade(0,pic.bottom()-48,0,pic.bottom());
    fade.setColorAt(0,Qt::transparent);
    fade.setColorAt(1,QColor(0,0,0,175));
    p.fillRect(pic,fade);
    p.drawText(pic.adjusted(13,0,-12,-8),Qt::AlignLeft|Qt::AlignBottom,p.fontMetrics().elidedText((cover.isNull()&&!item.watched.isEmpty()?QString():item.author)+(item.watched.isEmpty()?QString():"  "+item.watched.mid(5)),Qt::ElideRight,width()-26));
    p.setFont(QFont("Microsoft YaHei UI",11,QFont::DemiBold));
    p.setPen(underMouse()?Theme::color(QColor("#ed3348")):QColor("#242732"));
    p.drawText(QRect(13,pic.bottom()+1,width()-26,38),Qt::AlignVCenter|Qt::AlignLeft,p.fontMetrics().elidedText(item.title,Qt::ElideRight,width()-26));
    if(underMouse()||hasFocus()){
        p.setPen(QPen(Theme::color(QColor("#ef3649")),3));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }
}
