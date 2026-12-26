#include "ui/Theme.h"
#pragma once
#include <QSlider>
#include <QPainter>
class VolumeSlider final : public QSlider {
public:
    VolumeSlider():QSlider(Qt::Horizontal){setFixedHeight(26);setCursor(Qt::PointingHandCursor);}
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        qreal y=height()/2.0,x=8+(width()-16)*(value()-minimum())/qreal(qMax(1,maximum()-minimum()));
        p.setPen(QPen(Theme::color(QColor("#e4e5eb")),4,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(QPointF(8,y),QPointF(width()-8,y));
        auto ink=isEnabled()?Theme::color(QColor("#f03952")):QColor("#c4c8d4");
        p.setPen(QPen(ink,4,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(QPointF(8,y),QPointF(x,y));
        p.setPen(QPen(ink,2));
        p.setBrush(Qt::white);
        p.drawEllipse(QPointF(x,y),5.5,5.5);
    }
};
