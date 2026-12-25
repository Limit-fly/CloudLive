#include "platforms/Platform.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>

#include <QSet>

namespace {
QList<Channel> parseRooms(const QByteArray &bytes){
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
    return channels;
}
RoomListRequest rooms(const QString &id){
    if(id=="all")return {QUrl("https://api.live.bilibili.com/room/v1/room/get_user_recommend?page=1&page_size=36"),parseRooms};
    return {QUrl("https://live.bilibili.com/p/eden/area-tags?parentAreaId="+id)};
}

QList<Category> defaults(){
    return {{"推荐","all"},{"网游","2"},{"手游","3"},{"单机","6"},{"娱乐","1"},{"电台","5"},{"虚拟主播","9"},{"聊天室","14"},{"生活","10"},{"知识","11"},{"赛事","13"},{"互动玩法","15"},{"购物","16"}};
}
QList<Category> parseDirectory(QByteArray bytes){
    QList<Category> out;
    for(auto v:QJsonDocument::fromJson(bytes).object()["data"].toArray()){
        auto x=v.toObject();
        auto id=x["id"].toVariant().toString(),name=x["name"].toString();
        out.append(Category{name,id,"主分区"});
        for(auto child:x["list"].toArray()){
            auto c=child.toObject();
            out.append(Category{c["name"].toString(),id+"&areaId="+c["id"].toVariant().toString(),name});
        }
    }
    return out;
}
}

Platform bilibiliPlatform(){
    return {"哔哩哔哩","live.bilibili.com","bilibili",
        QUrl("https://api.bilibili.com/x/web-interface/nav"),
        QUrl("https://api.live.bilibili.com/xlive/web-ucenter/user/following?page=1&page_size=10"),
        QUrl("https://api.live.bilibili.com/room/v1/Area/getList"),
        "https://search.bilibili.com/live?keyword=%1",
        defaults,parseDirectory,rooms};
}
