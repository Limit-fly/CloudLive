#pragma once
#include "chat/RoomChat.h"
#include <QSlider>

class StreamBar final: public QWidget {
public:
    explicit StreamBar(int platform,QWidget *parent);
    QLabel *grip,*percent;
    QPushButton *chat,*compose,*mute,*change;
    QSlider *level;
    void sync(bool masterMuted,bool primary);
};

class Stage final:public QWidget{
public:
    explicit Stage(QWidget *parent=nullptr);
    Room *rooms[3];
    StreamBar *bars[3];
    RoomChat *chats[3];
    Catalog *catalog;
    QList<int> order;
    bool multi=false,immersive=false;
    std::function<void(int,int)> exchange;
    void arrange();
    Channel chooseRoom(int site);
    void restoreSplits(double two,double three,double rows);
    double two=.5,three=.6,rows=.5;
    std::function<void()> saveSplits;
protected:
    void resizeEvent(QResizeEvent*)override{arrange();}
    bool eventFilter(QObject*,QEvent*)override;
private:
    QWidget *divider,*rowDivider;
    int drag=-1,over=-1;
    QPoint origin;
    QRect slotsBySite[3];
    void highlight(int site);
};
