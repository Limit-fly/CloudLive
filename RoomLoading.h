#pragma once
#include <QLabel>
#include <QPainter>
#include <QPixmapCache>

// Use only the directory's existing thumbnail. A loading cover must not start another stream.
class RoomLoading final: public QLabel {
    QPixmap cover;
    QString title;
    int phase=0;
public:
    explicit RoomLoading(QWidget *parent):QLabel(parent){}
    void begin(const QString &url,const QString &caption){
        cover={};
        if(!url.isEmpty())QPixmapCache::find(url,&cover);
        title=caption.simplified();
        phase=0;
        update();
    }
    void advance(){phase=(phase+1)%4;update(QRect(width()/2-37,height()/2-42,74,28));}
    void clearCover(){cover={};}
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor("#171820"));
        if(!cover.isNull()&&height()>0&&width()>0){
            auto source=QRect(QPoint(),size().scaled(cover.size(),Qt::KeepAspectRatio));
            source.moveCenter(cover.rect().center());
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            p.drawPixmap(rect(),cover,source);
            p.fillRect(rect(),QColor(12,13,21,193));
        }
        const int y=height()/2;
        if(height()>110&&text().endsWith("…")){
            for(int i=0;i<4;i++){
                const int h=4+((phase+i)%4)*2;
                p.setPen(QPen(QColor("#ff536b"),4,Qt::SolidLine,Qt::RoundCap));
                p.drawLine(width()/2-15+i*10,y-28-h,width()/2-15+i*10,y-28+h);
            }
        }
        p.setPen(Qt::white);
        p.drawText(rect().adjusted(14,0,-14,0),Qt::AlignCenter|Qt::TextWordWrap,text());
        if(height()>130&&text().endsWith("…")){
            QFont sub=font();sub.setPixelSize(12);p.setFont(sub);
            p.setPen(QColor("#d5d5dc"));
            p.drawText(QRect(14,y+16,width()-28,24),Qt::AlignCenter,p.fontMetrics().elidedText(title,Qt::ElideRight,qMax(1,width()-30)));
        }
    }
};
