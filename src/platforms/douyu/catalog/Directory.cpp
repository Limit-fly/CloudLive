#include "platforms/Platform.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>

#include <QSet>

namespace {
QList<Channel> parseRooms(const QByteArray &bytes){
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
    return channels;
}
RoomListRequest rooms(const QString &id){
    return {QUrl("https://www.douyu.com/gapi/rkc/directory/mixList/"+id+"/1"),parseRooms};
}

QList<Category> defaults(){
    return {{"推荐","0_0"},{"英雄联盟","2_1"},{"王者荣耀","2_181"},{"CS2","2_6"},{"三角洲行动","2_4133"},{"DOTA2","2_3"},{"和平精英","2_350"},{"星秀","2_1008"},{"户外","2_124"},{"颜值","2_201"}};
}
QList<Category> parseDirectory(QByteArray bytes){
    QList<Category> out;
    for(auto v:QJsonDocument::fromJson(bytes).object()["data"].toArray()){
        auto x=v.toObject();
        int n=x["online_room"].toVariant().toInt();
        out.append(Category{x["game_name"].toString(),"2_"+x["cate_id"].toVariant().toString(),n?QString("%1 个直播间").arg(n):"暂无直播"});

    }
    std::stable_partition(out.begin(),out.end(),[](const Category &c){return c.group!="暂无直播";});
    return out;
}
}

Platform douyuPlatform(){
    return {"斗鱼","www.douyu.com","douyu",
        QUrl("https://www.douyu.com/directory/all"),
        QUrl("https://www.douyu.com/directory/myFollow"),
        QUrl("https://www.douyu.com/api/v1/game"),
        "https://www.douyu.com/search/?kw=%1",
        defaults,parseDirectory,rooms};
}
