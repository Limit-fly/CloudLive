#include "ui/Language.h"
#include "platforms/Platform.h"
#include "browser/Browser.h"
#include "browser/Scripts.h"
#include "Catalog.h"

#include <QPointer>
#include <QRegularExpression>
#include <QSet>

void Catalog::following(){
    const auto &snapshot=recent[site];
    if(snapshot.age.isValid()&&snapshot.age.elapsed()<15000){
        online=snapshot.live;offline=snapshot.away;showFollowing();return;
    }
    showPage();
    state->setText(uiText("正在同步关注列表…"));
    reader->setUrl(sites[site].followingUrl);
    timer.start(160);
}

void Catalog::inspectFollowing(){
    if(loading.elapsed()>3000&&timer.interval()<400)timer.setInterval(450);
    if(site==2&&loading.elapsed()>=13000&&ticks>=0){
        ticks=-1;
        ++epoch;
        state->setText(uiText("抖音关注加载较慢，正在重新连接…"));
        reader->reload();
    }
    if(loading.elapsed()>32500){
        cancel();
        state->setText(uiText("关注列表加载超时，请检查登录状态后刷新"));
        return;
    }
    const auto host=sites[site].followingUrl.host();
    if(reader->url().host()!=host)return;
    const QString js="location.origin==='https://"+host+"' ? ("+sites[site].script("following")+") : null";
    reader->runJavaScript(js,[this,guard=QPointer<Catalog>(this),version=epoch](QVariant result){
        if(!guard||version!=epoch||!timer.isActive())return;
        auto data=result.toMap();
        if(data.isEmpty())return;
        if(site==2&&data.contains("error")&&ticks>=0)return;
        cancel();
        if(data.contains("error")){
            state->setText(data["error"].toString()=="guest"?uiText("请登录后查看关注列表"):uiText("关注同步失败，请稍后刷新"));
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
                live?author:QString(),o["cover"].toString(),live,true,{},true});
        }
        if(!partial){
            recent[site].live=online;recent[site].away=offline;
            recent[site].age.start();
        }
        showFollowing();
    });
}
void Catalog::showFollowing(){
    loadedFollows=true;
    liveGroup->setText(QString(uiText("正在直播  %1")).arg(online.size()));
    offlineGroup->setText(QString(uiText("暂未开播  %1")).arg(offline.size()));
    groups->show();
    displayGroup(!online.isEmpty()||offline.isEmpty());
}

void Catalog::displayGroup(bool live){
    page=0;
    liveGroup->setChecked(live);
    offlineGroup->setChecked(!live);
    list=live?online:offline;
    showPage();
}
