#pragma once
#include "Room.h"
#include <QSlider>
#include <QComboBox>
#include <QSettings>
class PlaybackBar:public QObject {
    QSlider *slider;
    QLabel *percent;
    QHBoxLayout *volumeRow;
    QPushButton *comments;
    QComboBox *quality;
    Room *current=nullptr;
    QSettings settings;
    bool test;
    int index=-1,revision=0;
    int levels[3]={};
    bool danmaku[3]={};
    QString key(int i)const;
    void updateMenu();
    void apply();
public:
    PlaybackBar(QHBoxLayout *bar,bool testing);
    void floatingLayout(bool floating);
    bool draggingVolume()const{return slider->isSliderDown();}
    void bind(Room *room,int platform);
    void linkLevel(int i,Room *room,QSlider *control);
};
