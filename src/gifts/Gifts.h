#pragma once
#include "playback/Room.h"
#include <QListWidget>
#include <QPushButton>
#include <QJsonObject>
#include <QCache>
#include <QSet>

class Gifts: public QWidget {
public:
    Gifts();
    void bind(Room *room,int site);
    void openPanel(bool member,Room *target,int platform,bool club=false);
private:
    Room *room=nullptr;
    int site=-1,revision=-1,serial=0;
    QElapsedTimer elapsed;
    bool started=false,pending=false;
    QLabel *balance,*message;
    QListWidget *list;
    QPushButton *bag,*confirmGift,*cancelGift;
    QWidget *bill;
    QLabel *billTitle,*billDetails;
    void createBill();
    void hideBill();
    QTimer clickDelay;
    QPersistentModelIndex clicked;
    bool sending=false;
    void setSending(bool active);
    QTimer timer;
    QJsonObject data;
    QCache<QString,QPixmap> images{160};
    QSet<QString> loading,retried;
    void openGift(Room*,int);
    void refresh();
    void poll();
    void display();
    void stop();
    void icons();
    void selected();
    static double amount(QString,QString);
    void submitGift(QPersistentModelIndex index,int count);

};
