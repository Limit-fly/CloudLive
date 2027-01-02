#pragma once
#include "playback/Room.h"
#include <QTextEdit>
#include <QCache>
#include <QSet>
#include <QLineEdit>

class RoomChat final: public QWidget {
public:
    RoomChat(Room *source,int platform,QWidget *parent);
    void display(bool visible);
    void compose();
    void allowChat(bool allowed);
private:
    Room *room;
    int site,epoch=0;
    QString boundId;
    QVariantList lastFeed;
    QLabel *heading,*counter;
    int limit=0;
    bool updateCount();
    QTextEdit *history;
    QCache<QString,QImage> icons{256};
    QSet<QString> loadingIcons;
    bool insertIcon(QTextCursor &cursor,const QString &label,const QUrl &url);
    QLineEdit *draft;
    QPushButton *send,*emoji;
    QTimer refresh;
    int reading=-1,sendNumber=0;
    bool sending=false;
    void read();
    void pickEmoji(bool overlay);
    void submit();
    void submitDraft(bool replace);
    void finish(QString error);
};
