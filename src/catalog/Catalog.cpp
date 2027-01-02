#include "ui/Language.h"
#include "platforms/Platform.h"
#include "browser/Browser.h"
#include "browser/Scripts.h"
#include "Catalog.h"
#include "core/OperationLog.h"
#include "history/WatchHistory.h"


#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QPixmapCache>
#include <QBuffer>
#include <QImageReader>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QThreadPool>
#include <QRegularExpression>
#include <QPointer>
#include <QSet>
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
    liveGroup=new QPushButton(uiText("正在直播"));
    offlineGroup=new QPushButton(uiText("暂未开播"));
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
    foot->addWidget(new QLabel(uiText("滚轮上下翻页")));
    auto refresh=new QPushButton(uiText("刷新列表"));
    prev=new QPushButton(uiText("上一页"));
    next=new QPushButton(uiText("下一页"));
    for(auto b:{refresh,prev,next})foot->addWidget(b);
    connect(prev,&QPushButton::clicked,this,[this]{turnPage(-1);});
    connect(next,&QPushButton::clicked,this,[this]{turnPage(1);});
    connect(refresh,&QPushButton::clicked,this,[this]{if(term.isEmpty())refreshed.remove(key);if(viewingFollows())invalidateFollows(site);fetch();});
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
    if(target<0)return;
    if(target*PageSize>=list.size()){
        if(feed&&!list.isEmpty()){
            waitingPage=true;
            extend();
        }
        return;
    }
    waitingPage=false;
    page=target;
    showPage();
    if(feed&&(page+2)*PageSize>=list.size())extend();
}
void Catalog::extend(){
    if(!timer.isActive()){
        loading.restart();ticks=0;lastAddition.invalidate();
        goal=list.size()+2*PageSize;
        timer.start(160);
    }
    if(waitingPage){
        next->setEnabled(false);
        state->setText(uiText("正在加载更多直播间…"));
    }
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
    feed=waitingPage=false;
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
    choices.prepend(Category{uiText("关注"),"follow"});
    choices.prepend(Category{uiText("观看历史"),"history"});
    for(const auto &c:choices){
        auto b=new QPushButton(uiText(c.name));
        b->setObjectName("filter");
        b->setCheckable(true);
        filters->addWidget(b);
        connect(b,&QPushButton::clicked,this,[this,i]{category(i);});
        ++i;
    }
    more=new QPushButton(uiText("全部分类"));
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
    more->setText(index>=7?more->fontMetrics().elidedText(uiText(directory[site].at(index).name)+uiText(" · 全部分类"),Qt::ElideRight,152):QString(uiText("全部分类")));
    selected[site]=index;
    for(int i=0;i<filters->count()-1;i++)
        static_cast<QPushButton*>(filters->itemAt(i)->widget())->setChecked(i==qMin(index+2,9));
    key=QString::number(site)+"/"+QString::number(index);
    fetch();
}

bool Catalog::matches(const Channel &c)const{
    if(!c.live)return false;
    if(scope==1)return c.title.contains(term,Qt::CaseInsensitive);
    if(scope==2)return c.author.contains(term,Qt::CaseInsensitive);
    return c.id==term||c.title.contains(term,Qt::CaseInsensitive)||c.author.contains(term,Qt::CaseInsensitive);
}
void Catalog::search(QString keyword,int mode){
    scope=mode;
    keyword=keyword.trimmed();
    if(keyword.isEmpty()){category(selected[site]);return;}
    term=keyword;
    localResults.clear();
    QSet<QString> seen;
    auto consider=[this,&seen](const Channel &c){
        if(matches(c)&&!seen.contains(c.id)){seen.insert(c.id);localResults.append(c);}
    };
    for(const auto &c:qAsConst(list))consider(c);
    for(const auto &c:qAsConst(online))consider(c);
    for(const auto &c:qAsConst(recent[site].live))consider(c);
    for(auto it=cache.constBegin();it!=cache.constEnd();++it)
        if(it.key().startsWith(QString::number(site)+"/"))for(auto c:it.value())consider(c);
    for(int i=0;i<filters->count()-1;i++)static_cast<QPushButton*>(filters->itemAt(i)->widget())->setChecked(false);
    fetch();
}
void Catalog::finishSearch(){
    const bool remote=!incoming.isEmpty();
    list=incoming;
    for(auto c:localResults)
        if(std::none_of(list.begin(),list.end(),[&](const Channel &x){return x.id==c.id;}))list.append(c);
    auto rank=[this](const Channel &c){
        if(scope==1)return c.title.compare(term,Qt::CaseInsensitive)==0?0:1;
        if(c.author.compare(term,Qt::CaseInsensitive)==0)return 0;
        if(c.author.contains(term,Qt::CaseInsensitive))return 1;
        if(c.title.contains(term,Qt::CaseInsensitive))return 2;
        return 3;
    };
    std::stable_sort(list.begin(),list.end(),[&](const Channel &a,const Channel &b){return rank(a)<rank(b);});
    complete(list);
    if(!remote)state->setText(list.isEmpty()?uiText("未找到直播间或平台未返回结果，请换个关键词重试"):uiText("平台未返回结果，显示已加载的匹配直播间"));
}
void Catalog::fetch(){
    cancel();
    wheelUnits=ticks=page=0;
    loading.start();
    painted=false;
    incoming.clear();lastAddition.invalidate();
    list.clear();
    online.clear();offline.clear();loadedFollows=partial=false;
    groups->hide();
    catalogBody->setVisible(!viewingHistory());
    history->setVisible(viewingHistory());
    if(viewingHistory()){history->open(site);return;}
    if(!term.isEmpty()){
        list=localResults;
        showPage();
        state->setText(uiText("正在搜索")+uiText(sites[site].name)+uiText("直播间和主播…"));
        auto q=QString::fromLatin1(QUrl::toPercentEncoding(term));
        reader->setUrl(QUrl(sites[site].searchUrl.arg(q)));timer.start(105);return;
    }
    if(selected[site]<0){following();return;}
    // A room can be opened before the directory finishes scrolling. Reuse its
    // visible page immediately, but still complete partial or aged snapshots.
    feed=site==2;
    goal=2*PageSize;
    list=cache.value(key);
    showPage();
    if(!list.isEmpty()){
        if(!feed&&refreshed.contains(key)&&refreshed.value(key).elapsed()<60000)return;
        state->setText(state->text()+uiText("  ·  正在刷新"));
    }else{
        for(auto tile:tiles)tile->setProperty("loading",true);
        state->setText(uiText("正在获取")+uiText(sites[site].name)+uiText("直播间…"));
    }
    auto id=directory[site][selected[site]].key;
    const auto request=sites[site].roomList(id);
    if(request.parse){
        QTimer::singleShot(16000,this,[this,v=epoch]{
            if(v!=epoch)return;
            cancel();
            showPage();
            state->setText(list.isEmpty()?uiText("获取直播间超时，请刷新列表或切换分类"):uiText("刷新超时，仍显示上次载入的直播间"));
        });
        get(request.url,[this,request](QByteArray bytes){
            complete(request.parse(bytes));
        });
    }else{
        reader->setUrl(request.url);
        timer.start(125);
    }
}
void Catalog::inspect(){
    bool searching=!term.isEmpty();
    if(searching&&(loading.elapsed()>=9000||(lastAddition.isValid()&&lastAddition.elapsed()>=650))){finishSearch();return;}
    if(!searching&&selected[site]<0){inspectFollowing();return;}
    ++ticks;
    if(!searching){
        if(feed&&(loading.elapsed()>12000||(lastAddition.isValid()&&lastAddition.elapsed()>4800))){
            timer.stop();
            if(list.isEmpty()){complete(incoming);return;}
            if(waitingPage)state->setText(uiText("暂无更多结果，可点击重试"));
            waitingPage=false;next->setEnabled(true);return;
        }
        if(!feed&&loading.elapsed()>15600){complete(incoming);return;}
        if(ticks==16)timer.setInterval(300);
    }
    const auto searchHost=QUrl(sites[site].searchUrl.arg("")).host();
    if(reader->url().host()!=(searching?searchHost:sites[site].host))return;
    const auto script=searching?"location.origin==='https://"+searchHost+"' ? ("+sites[site].script("search").trimmed()+") : null":
        "location.origin==='https://"+sites[site].host+"' ? ("+sites[site].script("catalog").trimmed()+") : null";
    reader->runJavaScript(script,[guard=QPointer<Catalog>(this),this,version=epoch](QVariant result){
        if(!guard||version!=epoch||!timer.isActive())return;
        auto &target=incoming;
        const auto before=target.size();
        bool changed=false;
        auto rows=QJsonDocument::fromJson(result.toString().toUtf8()).array();
        for(auto row:rows){
            auto obj=row.toObject();
            QString id=obj["id"].toString();
            if(!QRegularExpression("^[0-9]{1,20}$").match(id).hasMatch())continue;
            auto existing=std::find_if(target.begin(),target.end(),[&](const Channel &c){return c.id==id;});
            if(existing!=target.end()){
                if(existing->cover.isEmpty()&&!obj["cover"].toString().isEmpty()){
                    existing->cover=obj["cover"].toString();changed=true;
                }
                continue;
            }
            Channel c{id,obj["title"].toString(),obj["author"].toString(),obj["cover"].toString()};
            if(term.isEmpty()||scope==0||matches(c))target.append(c);
        }
        if(before!=target.size()||(!term.isEmpty()&&!rows.isEmpty()&&!lastAddition.isValid()))lastAddition.start();
        if(!term.isEmpty()){
            if(before!=target.size()&&page==0){
                list=incoming;
                for(const auto &c:qAsConst(localResults))
                    if(std::none_of(incoming.begin(),incoming.end(),[&](const Channel &x){return x.id==c.id;}))list.append(c);
                showPage();
            }
            return;
        }
        if(feed){
            if(before!=target.size()||changed){
                if(page>0&&incoming.size()<=page*PageSize)return;
                list=incoming;
                cache.insert(key,list.mid(0,2*PageSize));
                if(waitingPage&&list.size()>(page+1)*PageSize){++page;waitingPage=false;}
                showPage();
            }
            if(!waitingPage&&list.size()>=goal&&lastAddition.isValid()&&lastAddition.elapsed()>500)timer.stop();
            return;
        }
        // Paint the first page immediately while the directory reader scrolls for more.
        // Slow pages used to be cached permanently after returning just 15 cards.
        if(incoming.size()>=2*PageSize||(loading.elapsed()>=8100&&incoming.size()>=PageSize)){
            complete(incoming);
        }else if((incoming.size()>=PageSize&&list.size()<PageSize)||
                 (list.isEmpty()&&incoming.size()>=Columns&&loading.elapsed()>=550)){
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
        state->setText(uiText("刷新未返回数据，仍显示上次载入的直播间"));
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
    bool repaint=!feed||!painted;
    for(int i=0;!repaint&&i<PageSize;++i){
        auto c=list.value(page*PageSize+i);
        const auto &old=tiles[i]->item;
        repaint=old.id!=c.id||old.cover!=c.cover||old.title!=c.title||old.author!=c.author;
    }
    if(repaint)cancelRequests();
    if(!painted&&!list.isEmpty()&&loading.isValid()){
        painted=true;
        OperationLog::write("catalog.visible",site,loading.elapsed(),list.size());
    }
    int count=(list.size()+PageSize-1)/PageSize;
    prev->setEnabled(page>0);
    const bool more=feed&&count&&page+1>=count;
    next->setText(more?uiText("加载更多"):uiText("下一页"));
    next->setEnabled(page+1<count||(more&&!waitingPage));
    state->setText(count?QString(uiText("共 %1 个直播间    ·    第 %2 / %3 页")).arg(list.size()).arg(page+1).arg(count):uiText("暂无可用直播间，请刷新或更换分类"));
    if(loadedFollows)state->setText((partial?QString(uiText("部分关注  ·  ")):QString())+
        (count?QString(uiText("已关注 %1 人    ·    第 %2 / %3 页")).arg(online.size()+offline.size()).arg(page+1).arg(count):uiText("该分组暂无主播")));
    if(!repaint)return;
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
          get(url,[this,t,version](QByteArray data){
            if(data.isEmpty())return;
            // Image decoding and scaling must not stall the UI during a page change.
            static QThreadPool images;
            images.setMaxThreadCount(3);
            auto task=new QFutureWatcher<QImage>(this);
            connect(task,&QFutureWatcher<QImage>::finished,this,[this,task,t,version]{
                task->deleteLater();
                if(epoch!=version||task->result().isNull())return;
                t->cover=QPixmap::fromImage(task->result());
                QPixmapCache::insert(t->item.cover,t->cover);
                t->update();
            });
            task->setFuture(QtConcurrent::run(&images,[data,stop=cancelled]()mutable{
                if(stop->load())return QImage{};
                QBuffer input(&data);input.open(QIODevice::ReadOnly);
                QImageReader decoder(&input);
                auto size=decoder.size();
                if(size.isEmpty()||qint64(size.width())*size.height()>32000000)return QImage{};
                if(size.width()>680||size.height()>420)decoder.setScaledSize(size.scaled(680,420,Qt::KeepAspectRatio));
                return decoder.read();
            }));
          });
        });
    }
}
