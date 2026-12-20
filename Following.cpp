#include "Catalog.h"
#include "Room.h"
#include <QPointer>
#include <QRegularExpression>
#include <QSet>

void Catalog::following(){
    showPage();
    state->setText("正在同步关注列表…");
    const QStringList urls={
        "https://api.live.bilibili.com/xlive/web-ucenter/user/following?page=1&page_size=10",
        "https://www.douyu.com/directory/myFollow",
        "https://www.douyin.com/follow"};
    reader->setUrl(QUrl(urls[site]));
    timer.start(500);
}

void Catalog::inspectFollowing(){
    if(site==2&&ticks==26){
        ++epoch;
        state->setText("抖音关注加载较慢，正在重新连接…");
        reader->reload();
    }
    if(++ticks>65){
        cancel();
        state->setText("关注列表加载超时，请检查登录状态后刷新");
        return;
    }
    const QStringList hosts={"api.live.bilibili.com","www.douyu.com","www.douyin.com"};
    if(reader->url().host()!=hosts[site])return;
    const QString js="location.origin==='https://"+hosts[site]+"' ? ("+scriptText("following")+") : null";
    reader->runJavaScript(js,[this,guard=QPointer<Catalog>(this),version=epoch](QVariant result){
        if(!guard||version!=epoch||!timer.isActive())return;
        auto data=result.toMap();
        if(data.isEmpty())return;
        if(site==2&&data.contains("error")&&ticks<=26)return;
        cancel();
        if(data.contains("error")){
            state->setText(data["error"].toString()=="guest"?"请登录后查看关注列表":"关注同步失败，请稍后刷新");
            return;
        }
        partial=data["partial"].toBool();
        QSet<QString> ids;
        for(auto row:data["items"].toList()){
            auto o=row.toMap();
            bool live=o["live"].toBool();
            QString id=o["id"].toString();
            if(live&&!QRegularExpression("^[0-9]{1,20}$").match(id).hasMatch()){partial=true;continue;}
            if(!live)id="offline-"+QString::number(offline.size());
            if(ids.contains(id))continue;
            ids.insert(id);
            auto author=o["author"].toString().left(80);
            auto title=o["title"].toString().left(160);
            (live?online:offline).append(Channel{id,live&&!title.isEmpty()?title:author,
                live?author:QString(),o["cover"].toString(),live,true});
        }
        loadedFollows=true;
        liveGroup->setText(QString("正在直播  %1").arg(online.size()));
        offlineGroup->setText(QString("暂未开播  %1").arg(offline.size()));
        groups->show();
        displayGroup(!online.isEmpty()||offline.isEmpty());
    });
}

void Catalog::displayGroup(bool live){
    page=0;
    liveGroup->setChecked(live);
    offlineGroup->setChecked(!live);
    list=live?online:offline;
    showPage();
}
