#include "ui/Language.h"
#include "core/OperationLog.h"
#include "WatchHistory.h"
#include "platforms/Platform.h"
#include <QScrollBar>
#include <QPointer>
#include <QRegularExpression>
#include <QPixmapCache>
#include <QDateTime>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <QtConcurrent>

QByteArray download(QUrl,QString);

HistoryPage::HistoryPage(Catalog *owner):QWidget(owner),catalog(owner){
    setObjectName("historyPage");
    auto col=new QVBoxLayout(this);
    col->setContentsMargins(0,4,0,0);
    auto bar=new QHBoxLayout;
    local=new QPushButton(uiText("本机记录"));
    account=new QPushButton(uiText("B站账号历史"));
    for(auto b:{local,account}){
        b->setCheckable(true);b->setObjectName("filter");bar->addWidget(b);
        connect(b,&QPushButton::clicked,this,[this,b]{cloud=b==account;load();});
    }
    summary=new QLabel;
    summary->setMinimumHeight(32);
    bar->addWidget(summary,1);
    clearButton=new QPushButton(uiText("清除本机记录"));
    clearButton->setObjectName("historyClear");
    clearButton->setCheckable(true);
    auto refresh=new QPushButton(uiText("刷新状态"));
    bar->addWidget(clearButton);bar->addWidget(refresh);
    connect(refresh,&QPushButton::clicked,this,[this]{load();});
    connect(clearButton,&QPushButton::clicked,this,[this]{
        if(cloud)return;
        if(clearButton->isChecked()){
            clearButton->setText(uiText("再次点击确认清除"));
            QTimer::singleShot(4500,this,[this,v=generation]{
                if(generation==v){clearButton->setChecked(false);clearButton->setText(uiText("清除本机记录"));}
            });
            return;
        }
        const bool cleared=WatchHistory::clear(site);
        OperationLog::write(cleared?"history.cleared":"history.clear_failed",site);
        if(cleared)load();
        else summary->setText(uiText("清除失败，请检查目录写入权限"));
    });
    col->addLayout(bar);
    scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);
    auto content=new QWidget;
    grid=new QGridLayout(content);
    grid->setAlignment(Qt::AlignTop);
    grid->setContentsMargins(0,0,6,6);
    grid->setSpacing(9);
    for(int i=0;i<5;i++)grid->setColumnStretch(i,1);
    for(auto &t:titles){
        t=new QLabel(content);
        t->setObjectName("historySection");t->setFixedHeight(30);
    }
    scroll->setWidget(content);
    col->addWidget(scroll,1);
    redraw.setSingleShot(true);
    connect(&redraw,&QTimer::timeout,this,&HistoryPage::arrange);
    connect(&syncTimer,&QTimer::timeout,this,&HistoryPage::syncBili);
}
void HistoryPage::stop(){
    ++generation;
    syncTimer.stop();redraw.stop();
    if(syncing){catalog->reader->stop();catalog->reader->setUrl(QUrl("about:blank"));}
    syncing=false;
    for(auto e:entries){e.card->hide();e.card->deleteLater();}
    entries.clear();
}
void HistoryPage::open(int platform){
    site=platform;cloud=false;load();
}
void HistoryPage::load(){
    OperationLog::write("history.load",site);
    stop();
    next=pending=syncTicks=0;
    message.clear();
    account->setVisible(site==0);
    local->setVisible(site==0);
    local->setChecked(!cloud);account->setChecked(cloud);
    clearButton->setVisible(!cloud);
    clearButton->setText(uiText("清除本机记录"));clearButton->setChecked(false);
    scroll->verticalScrollBar()->setValue(0);
    if(cloud){
        syncing=true;
        message=uiText("正在读取 B 站账号历史…");
        catalog->reader->setUrl(QUrl("https://api.live.bilibili.com/xlive/web-ucenter/v1/history/get_history_by_uid?page=1&page_size=60"));
        syncTimer.start(400);
    }else{
        for(auto c:WatchHistory::recent(site))add(c,-1);
        clearButton->setEnabled(!entries.isEmpty());
        if(!QFileInfo(QCoreApplication::applicationDirPath()).isWritable())message=uiText("程序目录不可写，无法保存新记录");
        else if(entries.isEmpty())message=uiText("暂无本机记录，播放直播后会自动记录");
    }
    arrange();
    if(!cloud)checkNext();
}
void HistoryPage::syncBili(){
    if(++syncTicks>30){
        syncing=false;syncTimer.stop();catalog->reader->setUrl(QUrl("about:blank"));
        message=uiText("账号历史读取超时，请尝试刷新");arrange();return;
    }
    catalog->reader->runJavaScript(R"JS((()=>{
      if(location.origin!=='https://api.live.bilibili.com'||!location.pathname.endsWith('/get_history_by_uid'))return null;
      try{
        const d=JSON.parse(document.querySelector('pre')?.textContent||document.body.innerText);
        if(d.code!==0||!Array.isArray(d.data?.list))return {error:true};
        return {items:d.data.list.slice(0,60).map(x=>[String(x.roomid),x.title,x.uname,x.user_cover||x.face,+x.live_status])};
      }catch{return null}
    })())JS",[this,guard=QPointer<HistoryPage>(this),v=generation](QVariant result){
        if(!guard||v!=generation||!syncing||result.toMap().isEmpty())return;
        syncTimer.stop();syncing=false;catalog->reader->setUrl(QUrl("about:blank"));
        auto map=result.toMap();
        for(auto item:map["items"].toList()){
            auto a=item.toList();if(a.size()!=5)continue;
            add(Channel{a[0].toString(),a[1].toString(),a[2].toString(),a[3].toString(),true,true},a[4].isNull()?-1:int(a[4].toInt()==1));
        }
        message=map.contains("error")?uiText("请登录 B 站或稍后重试"):entries.isEmpty()?uiText("账号暂无观看历史"):uiText("账号记录请在 B 站管理");
        arrange();
    });
}
void HistoryPage::add(Channel c,int status){
    static const QRegularExpression id("^[0-9]{1,20}$");
    if(!id.match(c.id).hasMatch())return;
    for(auto &e:entries)if(e.room.id==c.id)return;
    if(c.title.isEmpty())c.title=c.author.isEmpty()?uiText("直播间 ")+c.id:c.author;
    auto card=new Tile;
    card->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    card->setFixedHeight(qBound(132,(height()-155)/3,222));
    card->setAccessibleName(c.title);
    card->setToolTip((c.title+"\n"+c.author+"  "+c.watched).toHtmlEscaped());
    connect(card,&QPushButton::clicked,this,[this,c,v=generation]{
        if(generation==v&&catalog->picked)catalog->picked(c);
    });
    entries.append({c,status,card});
    QUrl url(c.cover);
    static const QRegularExpression cdn(R"(\.(hdslb\.com|biliimg\.com|douyucdn\.cn|douyinpic\.com|byteimg\.com|douyincdn\.com|douyustatic\.com|douyinstatic\.com)$)");
    if(url.scheme()!="https"||!cdn.match(url.host()).hasMatch()||url.port(443)!=443||!url.userInfo().isEmpty())return;
    if(QPixmapCache::find(c.cover,&card->cover))return;
    catalog->get(url,[guard=QPointer<Tile>(card),key=c.cover](QByteArray bytes){
        if(!guard)return;
        QPixmap pic;
        if(pic.loadFromData(bytes)){
            guard->cover=pic.scaled(600,360,Qt::KeepAspectRatio,Qt::SmoothTransformation);
            QPixmapCache::insert(key,guard->cover);
            guard->update();
        }
    });
}
void HistoryPage::checkNext(){
    static QThreadPool pool;
    pool.setMaxThreadCount(4);
    while(pending<4&&next<entries.size()){
        const int index=next++;
        const auto id=entries[index].room.id;
        const auto url=QStringList{"https://api.live.bilibili.com/room/v1/Room/room_init?id=",
             "https://www.douyu.com/betard/","https://live.douyin.com/"}.at(site)+id;
        ++pending;
        auto w=new QFutureWatcher<int>(this);
        connect(w,&QFutureWatcher<int>::finished,this,[this,w,index,v=generation]{
            w->deleteLater();if(generation!=v)return;
            --pending;entries[index].state=w->result();
            if(!redraw.isActive())redraw.start(160);
            checkNext();
        });
        w->setFuture(QtConcurrent::run(&pool,[s=site,id,url]{
            return WatchHistory::status(s,download(QUrl(url),sites[s].resolve().toString()),id);
        }));
    }
}
void HistoryPage::arrange(){
    while(auto item=grid->takeAt(0))delete item;
    const int cardHeight=qBound(132,(height()-155)/3,222);
    for(int i=0;i<grid->rowCount();++i)grid->setRowMinimumHeight(i,0);
    int row=0;
    for(int i=0;i<3;++i){
        const int state=1-i;
        int count=0;
        for(auto &e:entries)if(e.state==state)++count;
        titles[i]->setVisible(count>0||(!entries.isEmpty()&&i<2));
        if(titles[i]->isHidden())continue;
        titles[i]->setText(QStringList{uiText("正在直播"),uiText("暂未开播"),uiText("状态待确认")}[i]+"   "+QString::number(count));
        grid->setRowMinimumHeight(row,30);
        grid->addWidget(titles[i],row++,0,1,5);
        int n=0;
        for(auto &e:entries)if(e.state==state){
            e.card->item=e.room;
            e.card->item.live=state==1;
            e.card->setProperty("badge",state<0?QVariant(uiText("待确认")):QVariant());
            e.card->setFixedHeight(cardHeight);
            grid->setRowMinimumHeight(row+n/5,cardHeight);
            grid->addWidget(e.card,row+n/5,n%5);++n;
            e.card->show();e.card->update();
        }
        row+=(n+4)/5;
    }
    scroll->widget()->setMinimumHeight(grid->minimumSize().height());
    const int left=entries.size()-next+pending;
    summary->setText(!message.isEmpty()?message:left>0?QString(uiText("正在检查开播状态，剩余 %1 间")).arg(left):
        QString(uiText("最近观看 %1 间  ·  仅保留最近 60 间")).arg(entries.size()));
}
