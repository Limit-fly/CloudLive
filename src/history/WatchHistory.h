#pragma once
#include "catalog/Catalog.h"
#include <QScrollArea>
#include <QGridLayout>

namespace WatchHistory {
bool record(int site,const Channel &room);
QList<Channel> recent(int site);
bool clear(int site);
int status(int site,const QByteArray &bytes,const QString &id);
int lookup(int site,const QString &id);
}

class HistoryPage final:public QWidget {
public:
    explicit HistoryPage(Catalog *owner);
    void open(int platform);
    void stop();
private:
    struct Entry { Channel room; int state; Tile *card; };
    Catalog *catalog;
    int site=0,generation=0,next=0,pending=0;
    bool syncing=false,cloud=false;
    QList<Entry> entries;
    QLabel *summary,*titles[3];
    QPushButton *clearButton,*account,*local;
    QString message;
    int syncTicks=0;
    void load();
    QScrollArea *scroll;
    QGridLayout *grid;
    QTimer syncTimer,redraw;
    void add(Channel room,int status);
    void checkNext();
    void arrange();
    void syncBili();
};
