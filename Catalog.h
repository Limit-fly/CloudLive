#pragma once
#include <QWidget>
#include "Browser.h"
#include <QTimer>
#include <QElapsedTimer>
#include <QPushButton>
#include <QLabel>
#include <QButtonGroup>
#include <QHBoxLayout>
#include <functional>
#include <atomic>
#include <memory>

class HistoryPage;
struct Channel {
    QString id,title,author,cover;
    bool live=true,personal=false;
    QString watched;
};
struct Category { QString name,key,group; };
QList<Category> categories(int site);
class Tile : public QPushButton {
public:
    Channel item;
    QPixmap cover;
    Tile();
    void paintEvent(QPaintEvent*) override;
};

class Catalog : public QWidget {
public:
    explicit Catalog(QWidget *parent);
    std::function<void(Channel)> picked;
    void browse(int platform);
    void cancel();
    void category(int index);
    void search(QString keyword);
    QString query() const{return term;}
    std::function<void()> resetSearch;
    void allCategories();
    int onlineCount()const{return online.size();}
    int offlineCount()const{return offline.size();}
    bool viewingFollows()const{return term.isEmpty()&&selected[site]==-1;}
    bool viewingHistory()const{return term.isEmpty()&&selected[site]==-2;}
    bool loadedFollows=false;
    int channelCount() const {return list.size();}
    int imageCount() const;
    static constexpr int Columns=5, Rows=3, PageSize=Columns*Rows;
    Tile *tiles[PageSize];
    int currentPage()const{return page;}
    QPushButton *next;
    QWebView *reader;
private:
    QString term;
    friend class HistoryPage;
    HistoryPage *history;
    QWidget *catalogBody;
    QList<Category> directory[3];
    bool synced[3]={};
    QPushButton *more=nullptr;
    QList<Channel> localResults;
    void finishSearch();
    int site=0, selected[3]={},page=0,epoch=0,ticks=0;
    void wheelEvent(QWheelEvent *event) override;
    bool eventFilter(QObject *object,QEvent *event)override;
    void turnPage(int direction);
    int wheelUnits=0;
    QElapsedTimer wheelClock;
    QTimer timer;
    QHBoxLayout *filters;
    QWidget *groups;
    QPushButton *liveGroup,*offlineGroup;
    QList<Channel> online,offline;
    bool partial=false;
    void following();
    void inspectFollowing();
    void displayGroup(bool live);
    QLabel *state;
    QPushButton *prev;
    QList<Channel> list;
    QHash<QString,QList<Channel>> cache;
    QHash<QString,QElapsedTimer> refreshed;
    QList<Channel> incoming;
    QElapsedTimer loading;
    bool painted=false;
    QString key;
    void fetch();
    void inspect();
    void showPage();
    void complete(QList<Channel> result);
    std::shared_ptr<std::atomic_bool> cancelled=std::make_shared<std::atomic_bool>(false);
    void cancelRequests();
    void get(const QUrl &url,std::function<void(QByteArray)> callback,bool retry=false);
};

