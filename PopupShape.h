#pragma once
#include <QWidget>
#include <QMenu>
#include <QPainterPath>
#include <QEvent>
#include <QApplication>

// A native clip also works on Windows without desktop composition.
inline QRegion popupRegion(const QRect &rect,int radius){
    QPainterPath path;
    path.addRoundedRect(QRectF(rect),radius,radius);
    return QRegion(path.toFillPolygon().toPolygon());
}
class PopupShape final:public QObject{
public:
    using QObject::QObject;
    bool eventFilter(QObject *obj,QEvent *event)override{
        if(event->type()!=QEvent::Resize&&event->type()!=QEvent::Show)return false;
        auto w=qobject_cast<QWidget*>(obj);
        if(!w||!w->isWindow()||w->size().isEmpty())return false;
        if(w->windowType()==Qt::ToolTip&&event->type()==QEvent::Show){
            const bool floating=qApp->property("immersiveTips").toBool();
            if(w->property("floating").toBool()!=floating){
                w->setProperty("floating",floating);
                w->setAttribute(Qt::WA_TranslucentBackground);
                w->setStyleSheet(floating?"QToolTip{background:rgba(19,21,31,192);color:white;border:1px solid rgba(255,255,255,112);border-radius:7px;padding:5px 8px;}":QString());
            }
        }
        if(qobject_cast<QMenu*>(w)||w->objectName()=="choicePopup"||w->windowType()==Qt::ToolTip){
            auto mask=popupRegion(w->rect(),w->windowType()==Qt::ToolTip?7:13);
            if(mask!=w->mask())w->setMask(mask);
        }
        return false;
    }
};

