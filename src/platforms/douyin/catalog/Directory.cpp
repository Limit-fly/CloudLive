#include "platforms/Platform.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>

#include <QSet>

namespace {
RoomListRequest rooms(const QString &id){
    if(id=="feed")return {QUrl("https://live.douyin.com/")};
    return {QUrl("https://live.douyin.com/categorynew/4_"+id)};
}

QList<Category> defaults(){
    return {{"推荐","feed"},{"游戏","103"},{"聊天","101"},{"音乐","102"},{"二次元","104"},{"舞蹈","105"},{"文化","106"},{"生活","107"},{"运动","108"},
        {"三角洲行动","103_1_1011032","游戏"},{"王者荣耀","103_1_1010045","游戏"},
        {"和平精英","103_1_1010032","游戏"},{"无畏契约","103_1_1010017","游戏"},
        {"英雄联盟","103_1_1010014","游戏"},{"火影忍者手游","103_1_1010042","游戏"},
        {"QQ飞车端游","103_1_1010146","游戏"},{"金铲铲之战","103_1_1010055","游戏"},
        {"CSGO","103_1_1010003","游戏"},{"穿越火线","103_1_1010037","游戏"}};
}
QList<Category> parseDirectory(QByteArray bytes){
    QList<Category> out;
    bytes.replace("\\\"","\"");
    const QByteArray marker="\"categoryData\":";
    int p=bytes.indexOf(marker+"[");
    if(p<0)return {};
    p+=marker.size();
    int depth=0;
    for(int j=p;j<bytes.size();++j){
        if(bytes[j]=='[')++depth;
        if(bytes[j]==']'&&!--depth){bytes=bytes.mid(p,j-p+1);break;}
    }
    for(auto v:QJsonDocument::fromJson(bytes).array()){
        auto root=v.toObject()["partition"].toObject();
        auto id=root["id_str"].toString();
        auto name=root["title"].toString();
        out.append(Category{name,id,"频道"});
        for(auto sub:v.toObject()["sub_partition"].toArray()){
            auto item=sub.toObject()["partition"].toObject();
            out.append(Category{item["title"].toString(),id+"_"+QString::number(item["type"].toInt())+"_"+item["id_str"].toString(),name});
        }
    }
    return out;
}
}

Platform douyinPlatform(){
    return {"抖音","live.douyin.com","douyin",
        QUrl("https://live.douyin.com/categorynew/4_103"),
        QUrl("https://www.douyin.com/follow"),
        QUrl("https://live.douyin.com/categorynew/4_103"),
        "https://www.douyin.com/search/%1?type=live",
        defaults,parseDirectory,rooms};
}
