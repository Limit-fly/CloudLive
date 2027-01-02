#include "WatchHistory.h"
#include "platforms/Platform.h"
#include <QtConcurrent>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QSaveFile>
#include <QCoreApplication>
#include <QRegularExpression>

QByteArray download(QUrl,QString);

namespace {
QString path(int site){
    return QCoreApplication::applicationDirPath()+"/History/"+sites[site].host+".json";
}
bool valid(const QString &id){
    static const QRegularExpression re("^[0-9]{1,20}$");
    return re.match(id).hasMatch();
}
QString coverUrl(QString value){
    if(value.startsWith("//"))value.prepend("https:");
    if(value.startsWith("http://"))value.replace(0,4,"https");
    const QUrl url(value);
    static const QRegularExpression cdn(R"(\.(hdslb\.com|biliimg\.com|douyucdn\.cn|douyinpic\.com|byteimg\.com|douyincdn\.com|douyustatic\.com|douyinstatic\.com)$)");
    if(url.scheme()!="https"||!url.userInfo().isEmpty()||url.port(443)!=443||!cdn.match(url.host()).hasMatch())return {};
    return url.adjusted(QUrl::RemoveQuery|QUrl::RemoveFragment).toString();
}
}

QList<Channel> WatchHistory::recent(int site){
    QList<Channel> rooms;
    QFile file(path(site));
    if(!file.open(QIODevice::ReadOnly)||file.size()>1024*1024)return rooms;
    QSet<QString> seen;
    for(const auto v:QJsonDocument::fromJson(file.readAll()).array()){
        auto row=v.toObject();
        QString id=row["id"].toString();
        if(!valid(id)||seen.contains(id))continue;
        seen.insert(id);
        rooms.append(Channel{id,row["title"].toString().left(160),row["author"].toString().left(80),
                             coverUrl(row["cover"].toString()),true,true,row["time"].toString()});
        if(rooms.size()>=60)break;
    }
    return rooms;
}
bool WatchHistory::record(int site,const Channel &room){
    if(!valid(room.id))return false;
    auto list=recent(site);
    auto current=room;
    for(int i=0;i<list.size();++i){
        if(list[i].id!=room.id)continue;
        auto last=list.takeAt(i);
        if(current.author.isEmpty())current.author=last.author;
        if(current.title.isEmpty()||current.title==sites[site].name)current.title=last.title;
        if(current.cover.isEmpty())current.cover=last.cover;
        break;
    }
    current.watched=QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm");
    list.prepend(current);
    QJsonArray rows;
    for(auto c:list.mid(0,60))
        rows.append(QJsonObject{{"id",c.id},{"title",c.title.left(160)},{"author",c.author.left(80)},
                               {"cover",coverUrl(c.cover).left(2048)},{"time",c.watched}});
    QSaveFile out(path(site));
    const auto bytes=QJsonDocument(rows).toJson(QJsonDocument::Compact);
    return QDir().mkpath(QFileInfo(out.fileName()).absolutePath())&&out.open(QIODevice::WriteOnly)&&
           out.write(bytes)==bytes.size()&&out.commit();
}
bool WatchHistory::clear(int site){
    return !QFile::exists(path(site))||QFile::remove(path(site));
}
int WatchHistory::lookup(int site,const QString &id){
    if(!valid(id)||site<0||site>2)return -1;
    const auto url=QStringList{"https://api.live.bilibili.com/room/v1/Room/room_init?id=",
        "https://www.douyu.com/betard/","https://live.douyin.com/"}.at(site)+id;
    return status(site,download(QUrl(url),sites[site].resolve().toString()),id);
}
int WatchHistory::status(int site,const QByteArray &bytes,const QString &id){
    if(site==2){
        // Match only this room's server-rendered metadata, never recommendations.
        auto text=QString::fromUtf8(bytes);
        text.replace("\\\"","\"");
        const auto begin=text.lastIndexOf(R"("roomStore":{"roomInfo":{"room":{)");
        if(begin<0)return -1;
        const auto data=text.mid(begin,100000);
        static const QRegularExpression webId(R"rx("web_rid":"(\d+)")rx");
        if(webId.match(data).captured(1)!=id)return -1;
        static const QRegularExpression status(R"rx("room":\{"id_str":"\d+","status":(\d+))rx");
        const auto code=status.match(data.left(256)).captured(1);
        return code=="2"?1:code=="4"?0:-1;
    }
    const auto root=QJsonDocument::fromJson(bytes).object();
    const auto row=root[site==0?"data":"room"].toObject();
    if(site==0){
        if(root["code"].toInt(-1)!=0)return -1;
        if(row["room_id"].toVariant().toString()!=id&&row["short_id"].toVariant().toString()!=id)return -1;
    }else if(row["room_id"].toVariant().toString()!=id)return -1;
    const auto code=row[site==0?"live_status":"show_status"].toVariant().toString();
    if(code=="0"||code=="2")return 0;
    if(code!="1")return -1;
    return site==1&&row["videoLoop"].toVariant().toInt()==1?0:1;
}
