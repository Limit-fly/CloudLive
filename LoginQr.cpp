#include "LoginQr.h"
#include <QVector>
#include <cmath>

QImage loginQr(const QImage &frame,const QRectF &panel){
    auto image=frame.copy(QRectF(panel.x()*frame.width(),panel.y()*frame.height(),
        panel.width()*frame.width(),panel.height()*frame.height()).toAlignedRect()).convertToFormat(QImage::Format_Grayscale8);
    struct Mark{int x,y;double unit;int lines;};
    QVector<Mark> marks;
    for(int y=0;y<image.height();y++){
        auto row=image.constScanLine(y);
        int runs[5]={},start=0;
        for(int x=1;x<image.width();x++){
            if((row[x]<135)==(row[x-1]<135))continue;
            for(int i=0;i<4;i++)runs[i]=runs[i+1];
            runs[4]=x-start;start=x;
            if(row[x]<135 || !runs[0])continue;
            double u=(runs[0]+runs[1]+runs[2]+runs[3]+runs[4])/7.;
            if(u<1.6 || std::abs(runs[2]-3*u)>u)continue;
            bool match=true;
            for(int i:{0,1,3,4})if(std::abs(runs[i]-u)>u*0.6)match=false;
            if(!match)continue;
            int cx=qRound(x-3.5*u);
            bool found=false;
            for(auto &m:marks)if(y-m.y<4*u && std::abs(m.x-cx)<u && std::abs(m.unit-u)<u*.35){
                ++m.lines;found=true;break;
            }
            if(!found && marks.size()<512)marks.append(Mark{cx,y,u,1});
        }
    }
    QVector<Mark> corners;
    for(auto m:marks)if(m.lines>=m.unit*1.5){
        m.y+=m.lines/2;
        corners.append(m);
    }
    for(auto a:corners)for(auto b:corners){
        int side=b.x-a.x;
        if(side<75 || side<14*a.unit || side>100*a.unit || std::abs(b.y-a.y)>a.unit ||
           std::abs(a.unit-b.unit)>a.unit*.3)continue;
        for(auto c:corners){
            if(std::abs(c.x-a.x)>a.unit || std::abs(c.y-a.y-side)>a.unit ||
               std::abs(a.unit-c.unit)>a.unit*.3)continue;
            int margin=std::ceil(4.3*qMax(a.unit,qMax(b.unit,c.unit)));
            QRect square(a.x-margin,a.y-margin,side+2*margin,side+2*margin);
            if(!image.rect().contains(square))continue;
            return image.copy(square);
        }
    }
    return {};
}
