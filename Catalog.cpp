#include "Catalog.h"
#include "OperationLog.h"
#include "WatchHistory.h"
#include "Room.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QPixmapCache>
#include <QRegularExpression>
#include <QPointer>
#include <QGridLayout>
#include <QWheelEvent>

Catalog::Catalog(QWidget *parent):QWidget(parent){
    auto root=new QVBoxLayout(this);
    root->setContentsMargins(0,0,0,0);
    catalogBody=new QWidget(this);
    auto col=new QVBoxLayout(catalogBody);
    col->setContentsMargins(0,0,0,0);
    col->setSpacing(12);
    filters=new QHBoxLayout;
    root->addLayout(filters);
    root->addWidget(catalogBody,1);
    history=new HistoryPage(this);
    root->addWidget(history,1);
    history->hide();
    groups=new QWidget;
    auto row=new QHBoxLayout(groups);
    row->setContentsMargins(0,0,0,0);
    liveGroup=new QPushButton("正在直播");
    offlineGroup=new QPushButton("暂未开播");
    for(auto b:{liveGroup,offlineGroup}){
        b->setObjectName("filter");
        b->setCheckable(true);
        row->addWidget(b);
        connect(b,&QPushButton::clicked,this,[this,b]{displayGroup(b==liveGroup);});
    }
    row->addStretch();
    col->addWidget(groups);
    groups->hide();
    auto grid=new QGridLayout;
    grid->setSpacing(10);
    for(int c=0;c<Columns;c++)grid->setColumnStretch(c,1);
    for(int r=0;r<Rows;r++)grid->setRowStretch(r,1);
    col->addLayout(grid,1);
    for(int i=0;i<PageSize;i++){
        auto t=tiles[i]=new Tile;
        t->installEventFilter(this);
        grid->addWidget(t,i/Columns,i%Columns);
        connect(t,&QPushButton::clicked,this,[this,t]{if(!t->item.id.isEmpty())picked(t->item);});
    }
    auto foot=new QHBoxLayout;
    col->addLayout(foot);
    state=new QLabel;
    foot->addWidget(state,1);
    foot->addWidget(new QLabel("滚轮上下翻页"));
    auto refresh=new QPushButton("刷新列表");
    prev=new QPushButton("上一页");
    next=new QPushButton("下一页");
    for(auto b:{refresh,prev,next})foot->addWidget(b);
    connect(prev,&QPushButton::clicked,this,[this]{turnPage(-1);});
    connect(next,&QPushButton::clicked,this,[this]{turnPage(1);});
    connect(refresh,&QPushButton::clicked,this,[this]{if(term.isEmpty())refreshed.remove(key);fetch();});
    reader=new QWebView;
    reader->muteReader();
    // A directory has no playback surface. Park its native window outside the viewport.
    auto host=QWidget::createWindowContainer(reader,parent);
    host->setGeometry(-1800,0,1650,1700);
    host->show();
    connect(&timer,&QTimer::timeout,this,&Catalog::inspect);
    QPixmapCache::setCacheLimit(48*1024);
}
void Catalog::turnPage(int direction){
    const int target=page+direction;
    if(target<0||target*PageSize>=list.size())return;
    page=target;
    showPage();
}
bool Catalog::eventFilter(QObject *object,QEvent *event){
    if(event->type()!=QEvent::Wheel)return QWidget::eventFilter(object,event);
    wheelEvent(static_cast<QWheelEvent*>(event));
    return event->isAccepted();
}
void Catalog::wheelEvent(QWheelEvent *event){
    const bool pixels=!event->pixelDelta().isNull();
    const QPoint delta=pixels?event->pixelDelta():event->angleDelta();
    if(!delta.y()||qAbs(delta.x())>qAbs(delta.y())||event->modifiers()!=Qt::NoModifier){
        event->ignore();return;
    }
    event->accept();
    if(event->phase()==Qt::ScrollMomentum)return;
    if(!wheelClock.isValid()||wheelClock.elapsed()>350||event->phase()==Qt::ScrollBegin||
        (wheelUnits<0)!=(delta.y()<0))wheelUnits=0;
    wheelClock.start();
    wheelUnits+=delta.y();
    if(qAbs(wheelUnits)<(pixels?64:120))return;
    turnPage(wheelUnits<0?1:-1);
    wheelUnits=0;
}
void Catalog::cancelRequests(){
    ++epoch;
    cancelled->store(true);
    cancelled=std::make_shared<std::atomic_bool>(false);
}
void Catalog::cancel(){
    history->stop();
    cancelRequests();
    timer.stop();
    if(reader->isLoading()||reader->url().scheme()=="https"){
        reader->stop();
        reader->setUrl(QUrl("about:blank"));
    }
}
void Catalog::browse(int platform){
    site=platform;
    while(auto child=filters->takeAt(0)){
        delete child->widget();
        delete child;
    }
    int i=-2;
    if(directory[site].isEmpty())directory[site]=categories(site);
    auto choices=directory[site].mid(0,7);
    choices.prepend(Category{"关注","follow"});
    choices.prepend(Category{"观看历史","history"});
    for(const auto &c:choices){
        auto b=new QPushButton(c.name);
        b->setObjectName("filter");
        b->setCheckable(true);
        filters->addWidget(b);
        connect(b,&QPushButton::clicked,this,[this,i]{category(i);});
        ++i;
    }
    more=new QPushButton("全部分类");
    more->setCheckable(true);
    more->setObjectName("filter");
    more->setMaximumWidth(182);
    filters->addWidget(more);
    connect(more,&QPushButton::clicked,this,[this]{more->setChecked(term.isEmpty()&&selected[site]>=7);allCategories();});
    filters->addStretch();
    category(selected[site]);
}
void Catalog::category(int index){
    term.clear();
    if(resetSearch)resetSearch();
    more->setText(index>=7?more->fontMetrics().elidedText(directory[site].at(index).name+" · 全部分类",Qt::ElideRight,152):QString("全部分类"));
    selected[site]=index;
    for(int i=0;i<filters->count()-1;i++)
        static_cast<QPushButton*>(filters->itemAt(i)->widget())->setChecked(i==qMin(index+2,9));
    key=QString::number(site)+"/"+QString::number(index);
    fetch();
}

void Catalog::search(QString keyword){
    keyword=keyword.trimmed();
    if(keyword.isEmpty()){category(selected[site]);return;}
    term=keyword;
    localResults.clear();
    auto consider=[this](const Channel &c){
        if(c.live&&(c.title.contains(term,Qt::CaseInsensitive)||c.author.contains(term,Qt::CaseInsensitive)))localResults.append(c);
    };
    for(auto c:list)consider(c);
    for(auto it=cache.constBegin();it!=cache.constEnd();++it)
        if(it.key().startsWith(QString::number(site)+"/"))for(auto c:it.value())consider(c);
    for(int i=0;i<filters->count()-1;i++)static_cast<QPushButton*>(filters->itemAt(i)->widget())->setChecked(false);
    fetch();
}
void Catalog::finishSearch(){
    bool remote=!list.isEmpty();
    for(auto c:localResults)
        if(std::none_of(list.begin(),list.end(),[&](const Channel &x){return x.id==c.id;}))list.append(c);
    auto rank=[this](const Channel &c){
        if(c.author.compare(term,Qt::CaseInsensitive)==0)return 0;
        if(c.author.contains(term,Qt::CaseInsensitive))return 1;
        if(c.title.contains(term,Qt::CaseInsensitive))return 2;
        return 3;
    };
    std::stable_sort(list.begin(),list.end(),[&](const Channel &a,const Channel &b){return rank(a)<rank(b);});
    complete(list);
    if(!remote)state->setText(list.isEmpty()?"未找到直播间或平台未返回结果，请换个关键词重试":"平台未返回结果，显示已加载的匹配直播间");
}
void Catalog::fetch(){
    cancel();
    wheelUnits=ticks=page=0;
    loading.start();
    painted=false;
    incoming.clear();
    list.clear();
    online.clear();offline.clear();loadedFollows=partial=false;
    groups->hide();
    catalogBody->setVisible(!viewingHistory());
    history->setVisible(viewingHistory());
    if(viewingHistory()){history->open(site);return;}
    if(!term.isEmpty()){
        showPage();
        state->setText("正在搜索"+sites[site].name+"直播间和主播…");
        auto q=QString::fromLatin1(QUrl::toPercentEncoding(term));
        QStringList urls={"https://search.bilibili.com/live?keyword="+q,"https://www.douyu.com/search/?kw="+q,
            "https://www.douyin.com/search/"+q+"?type=live"};
        reader->setUrl(QUrl(urls[site]));timer.start(350);return;
    }
    if(selected[site]<0){following();return;}
    // A room can be opened before the directory finishes scrolling. Reuse its
    // visible page immediately, but still complete partial or aged snapshots.
    list=cache.value(key);
    showPage();
    if(!list.isEmpty()){
        if(refreshed.contains(key)&&refreshed.value(key).elapsed()<60000)return;
        state->setText(state->text()+"  ·  正在刷新");
    }else{
        for(auto tile:tiles)tile->setProperty("loading",true);
        state->setText("正在获取"+sites[site].name+"直播间…");
    }
    auto id=directory[site][selected[site]].key;
    if(site==1||(site==0&&id=="all")){
        QTimer::singleShot(16000,this,[this,v=epoch]{
            if(v!=epoch)return;
            cancel();
            showPage();
            state->setText(list.isEmpty()?"获取直播间超时，请刷新列表或切换分类":"刷新超时，仍显示上次载入的直播间");
        });
    }
    if(site==0&&id=="all"){
        get(QUrl("https://api.live.bilibili.com/room/v1/room/get_user_recommend?page=1&page_size=36"),[this](QByteArray bytes){
            const auto rows=QJsonDocument::fromJson(bytes).object()["data"].toArray();
            QList<Channel> channels;
            QSet<QString> seen;
            for(auto row:rows){
                auto x=row.toObject();
                auto rid=x["roomid"].toVariant().toString();
                auto cover=x["system_cover"].toString();
                if(cover.isEmpty())cover=x["user_cover"].toString();
                if(rid.isEmpty()||seen.contains(rid)||cover.isEmpty()||x["title"].toString().isEmpty())continue;
                seen.insert(rid);
                channels.append(Channel{rid,x["title"].toString(),x["uname"].toString(),cover});
            }
            complete(channels);
        });
    }else if(site==1){
        get(QUrl("https://www.douyu.com/gapi/rkc/directory/mixList/"+id+"/1"),[this](QByteArray bytes){
            auto rows=QJsonDocument::fromJson(bytes).object()["data"].toObject()["rl"].toArray();
            QList<Channel> channels;
            QSet<QString> seen;
            for(auto row:rows){
                auto x=row.toObject();
                auto id=x["rid"].toVariant().toString();
                auto url=x["rs16"].toString();
                if(id.isEmpty()||seen.contains(id)||url.isEmpty()||x["rn"].toString().isEmpty())continue;
                seen.insert(id);
                channels.append(Channel{id,x["rn"].toString(),x["nn"].toString(),url});
            }
            complete(channels);
        });
    }else{
        auto url=site==0?"https://live.bilibili.com/p/eden/area-tags?parentAreaId="+id:"https://live.douyin.com/categorynew/4_"+id;
        QTimer::singleShot(0,this,[this,url,version=epoch]{
            if(version!=epoch)return;
            reader->setUrl(QUrl(url));
            timer.start(125);
        });
    }
}
void Catalog::inspect(){
    bool searching=!term.isEmpty();
    if(searching&&ticks>=36){finishSearch();return;}
    if(!searching&&selected[site]<0){inspectFollowing();return;}
    ++ticks;
    if(!searching){
        if(loading.elapsed()>15600){complete(incoming);return;}
        if(ticks==16)timer.setInterval(300);
    }
    const QStringList hosts={"search.bilibili.com","www.douyu.com","www.douyin.com"};
    if(reader->url().host()!=(searching?hosts[site]:sites[site].host))return;
    const auto script=searching?scriptText("search"):
        "location.origin==='https://"+sites[site].host+"' ? ("+scriptText("catalog").trimmed()+") : null";
    reader->runJavaScript(script,[guard=QPointer<Catalog>(this),this,version=epoch](QVariant result){
        if(!guard||version!=epoch||!timer.isActive())return;
        auto &target=term.isEmpty()?incoming:list;
        auto rows=QJsonDocument::fromJson(result.toString().toUtf8()).array();
        for(auto row:rows){
            auto obj=row.toObject();
            QString id=obj["id"].toString();
            if(!QRegularExpression("^[0-9]{2,20}$").match(id).hasMatch())continue;
            auto existing=std::find_if(target.begin(),target.end(),[&](const Channel &c){return c.id==id;});
            if(existing!=target.end()){
                if(!obj["cover"].toString().isEmpty())existing->cover=obj["cover"].toString();
                continue;
            }
            target.append(Channel{id,obj["title"].toString(),obj["author"].toString(),obj["cover"].toString()});
        }
        if(!term.isEmpty()){
            if(!list.isEmpty()&&ticks>=11)finishSearch();
            return;
        }
        // Paint the first page immediately while the directory reader scrolls for more.
        // Slow pages used to be cached permanently after returning just 15 cards.
        if(incoming.size()>=2*PageSize||(loading.elapsed()>=8100&&incoming.size()>=PageSize)){
            complete(incoming);
        }else if(incoming.size()>=PageSize&&list.isEmpty()){
            list=incoming;
            cache.insert(key,list);
            refreshed.remove(key);
            showPage();
        }
    });
}
void Catalog::complete(QList<Channel> result){
    cancel();
    if(term.isEmpty()&&result.isEmpty()&&!list.isEmpty()){
        showPage();
        state->setText("刷新未返回数据，仍显示上次载入的直播间");
        return;
    }
    list=result;
    if(term.isEmpty()&&!list.isEmpty()){
        cache.insert(key,list);
        refreshed[key].start();
    }
    page=qMin(page,qMax(0,(list.size()-1)/PageSize));
    showPage();
}
int Catalog::imageCount() const{
    int n=0;for(auto t:tiles)if(!t->cover.isNull())++n;
    return n;
}
void Catalog::showPage(){
    cancelRequests();
    if(!painted&&!list.isEmpty()&&loading.isValid()){
        painted=true;
        OperationLog::write("catalog.visible",site,loading.elapsed(),list.size());
    }
    int count=(list.size()+PageSize-1)/PageSize;
    prev->setEnabled(page>0);
    next->setEnabled(page+1<count);
    state->setText(count?QString("共 %1 个直播间    ·    第 %2 / %3 页").arg(list.size()).arg(page+1).arg(count):"暂无可用直播间，请刷新或更换分类");
    if(loadedFollows)state->setText((partial?QString("部分关注  ·  "):QString())+
        (count?QString("已关注 %1 人    ·    第 %2 / %3 页").arg(online.size()+offline.size()).arg(page+1).arg(count):"该分组暂无主播"));
    for(int i=0;i<PageSize;i++){
        auto t=tiles[i];
        t->setProperty("loading",false);
        t->cover={};
        t->item=list.value(page*PageSize+i);
        t->setAccessibleName(t->item.title);
        t->setToolTip(t->item.title);
        t->setEnabled(t->item.live&&!t->item.id.isEmpty());
        t->update();
        if(t->item.id.isEmpty())continue;
        auto url=QUrl(t->item.cover);
        auto host=url.host();
        if(url.scheme()!="https"||!(host.endsWith(".hdslb.com")||host.endsWith(".douyucdn.cn")||host.endsWith(".douyinpic.com")||host.endsWith(".byteimg.com")||host.endsWith(".douyincdn.com")||host.endsWith(".douyustatic.com")||host.endsWith(".douyinstatic.com")))continue;
        if(QPixmapCache::find(t->item.cover,&t->cover))continue;
        // A quick wheel gesture can pass several pages. Load only the settled page.
        QTimer::singleShot(page==0?0:90,this,[this,t,url,version=epoch]{
          if(version!=epoch)return;
          get(url,[t](QByteArray data){
            QPixmap image;
            if(image.loadFromData(data)){
                t->cover=image.scaled(680,420,Qt::KeepAspectRatio,Qt::SmoothTransformation);
                QPixmapCache::insert(t->item.cover,t->cover);
            }
            t->update();
          });
        });
    }
}


