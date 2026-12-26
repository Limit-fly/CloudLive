#include "ui/Theme.h"
#pragma once
#include <QComboBox>
#include <QTimer>
#include "PopupShape.h"
#include <QPainter>
#include <QListView>
#include <QStyledItemDelegate>

// Keep the active choice visible while the mouse previews another row.
class ChoiceRow final : public QStyledItemDelegate {
    QComboBox *owner;
public:
    explicit ChoiceRow(QComboBox *box):QStyledItemDelegate(box),owner(box){}
    QSize sizeHint(const QStyleOptionViewItem &opt,const QModelIndex &idx)const override{
        return {opt.fontMetrics.horizontalAdvance(idx.data().toString())+46,34};
    }
    void paint(QPainter *p,const QStyleOptionViewItem &o,const QModelIndex &idx)const override{
        const bool floating=owner->window()->property("floating").toBool();
        const bool enabled=o.state&QStyle::State_Enabled;
        const bool active=owner->currentIndex()==idx.row();
        const bool hover=enabled&&(o.state&(QStyle::State_Selected|QStyle::State_MouseOver));
        const QRect row=o.rect.adjusted(0,1,0,-1);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        if(floating)p->setBrush(active&&enabled?QColor(229,37,67,216):hover?QColor(255,255,255,44):QColor(Qt::transparent));
        else p->setBrush(Theme::color(QColor(active&&enabled?"#ffedf0":hover?"#f5f5f8":"#ffffff")));
        p->drawRoundedRect(row,8,8);
        QColor ink(!enabled?"#999ba6":active||hover?"#d92541":"#363642");
        ink=Theme::color(ink);
        if(floating)ink=enabled?QColor(Qt::white):QColor("#c4c5cd");
        p->setPen(ink);
        auto area=row.adjusted(10,0,-30,0);
        p->drawText(area,Qt::AlignVCenter|Qt::AlignLeft,o.fontMetrics.elidedText(idx.data().toString(),Qt::ElideRight,area.width()));
        if(active&&enabled){
            auto c=QPointF(row.right()-15,row.center().y());
            p->setPen(QPen(ink,1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            p->drawPolyline(QPolygonF()<<c+QPointF(-5,0)<<c+QPointF(-1,4)<<c+QPointF(5,-4));
        }
        p->restore();
    }
};

// Draw the complete closed control, including the chevron, as a single capsule.
class PlayerCombo final : public QComboBox {
public:
    PlayerCombo(){
        setFixedHeight(34);
        setCursor(Qt::PointingHandCursor);
        auto menu=new QListView(this);
        menu->setObjectName("playerChoices");
        menu->setMouseTracking(true);
        menu->setCursor(Qt::PointingHandCursor);
        menu->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        menu->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        menu->setMinimumWidth(190);
        setMaxVisibleItems(8);
        setView(menu);
        setItemDelegate(new ChoiceRow(this));
        menu->installEventFilter(this);
    }
    void showPopup() override{
        auto popup=view()->window();
        if(popup!=window()&&popup->objectName()!="choicePopup"){
            popup->setObjectName("choicePopup");
            popup->setWindowFlag(Qt::NoDropShadowWindowHint);
            popup->setWindowFlag(Qt::FramelessWindowHint);
            // This same native popup moves between normal and fullscreen playback.
            popup->setAttribute(Qt::WA_TranslucentBackground);
            if(auto frame=qobject_cast<QFrame*>(popup))frame->setFrameShape(QFrame::NoFrame);
        }
        const bool floating=window()->property("floating").toBool();
        if(popup!=window()){
            popup->setStyleSheet(floating?
                "QFrame#choicePopup{background:transparent;border:none;}"
                "#playerChoices{background:rgba(19,21,31,190);border:1px solid rgba(255,255,255,108);border-radius:13px;padding:6px;}"
                "#playerChoices QScrollBar,#playerChoices #qt_scrollarea_vcontainer{background:transparent;}":
                "QFrame#choicePopup{background:white;border:none;}");
            view()->viewport()->setAutoFillBackground(!floating);
        }
        QComboBox::showPopup();
        // Qt updates the native container mask inside showPopup.
        if(popup!=window()&&popup->isVisible()){
            const auto clip=[popup]{if(popup->isVisible())popup->setMask(popupRegion(popup->rect(),13));};
            clip();
            QTimer::singleShot(0,popup,clip);
        }
        update();
    }
protected:
    bool eventFilter(QObject *obj,QEvent *e)override{
        if(e->type()==QEvent::Hide||e->type()==QEvent::Show)update();
        return QComboBox::eventFilter(obj,e);
    }
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        bool open=view()->isVisible();
        bool hot=isEnabled()&&(open||underMouse()||hasFocus());
        QColor ink(!isEnabled()?"#999ba6":hot?"#de2946":"#393943");
        if(window()->property("floating").toBool()){
            ink=isEnabled()?QColor(Qt::white):Theme::color(QColor("#d1d2d9"));
            p.setPen(hot?Theme::color(QColor("#ff91a4")):QColor(255,255,255,115));
            p.setBrush(hot?QColor(66,27,42,200):QColor(19,21,31,172));
        }else{
            p.setPen(Theme::color(QColor(hot?"#ffbdc7":"#e5e6eb")));
            p.setBrush(Theme::color(QColor(hot?"#fff4f6":"#f8f9fb")));
        }
        QRectF box=QRectF(rect()).adjusted(.5,.5,-.5,-.5);
        p.drawRoundedRect(box,box.height()/2,box.height()/2);
        p.setPen(ink);
        auto area=rect().adjusted(13,0,-30,0);
        p.drawText(area,Qt::AlignVCenter|Qt::AlignLeft,fontMetrics().elidedText(currentText(),Qt::ElideRight,area.width()));
        p.setPen(QPen(ink,1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        const QPointF c(width()-17,height()/2.);
        if(open){p.translate(c);p.rotate(180);p.translate(-c);}
        p.drawPolyline(QPolygonF()<<c+QPointF(-4,-2)<<c+QPointF(0,2)<<c+QPointF(4,-2));
    }
};
