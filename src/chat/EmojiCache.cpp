#include "EmojiCache.h"
#include "platforms/Platform.h"
#include <QtConcurrent>
#include <QBuffer>
#include <QImageReader>
#include <QSaveFile>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QCryptographicHash>
#include <QRegularExpression>

QByteArray download(QUrl,QString);

namespace EmojiCache {
static QString folder(int site){
    static const QString base=QCoreApplication::applicationDirPath()+"/EmojiCache/";
    return base+sites[site].host+"/";
}
static QString indexPath(int site){return folder(site)+"list.json";}
static void save(QString name,const QByteArray &data){
    QSaveFile out(name);
    if(out.open(QIODevice::WriteOnly)&&out.write(data)==data.size())out.commit();
}
QString chatScript(const QVariantList &groups){
    QVariantList entries;
    for(const auto &group:groups){
        for(const auto &item:group.toList().value(1).toList()){
            const auto row=item.toList();
            if(row.size()==3)entries.append(QVariant(QVariantList{row[1],row[2]}));
        }
    }
    return "window.cloudSetChatIcons?.("+QString::fromUtf8(QJsonDocument::fromVariant(entries).toJson(QJsonDocument::Compact))+");";
}
QVariantList read(int site){
    QFile file(indexPath(site));
    if(!file.open(QIODevice::ReadOnly)||file.size()>2000000)return {};
    return QJsonDocument::fromJson(file.readAll()).toVariant().toList();
}
bool due(int site){
    auto stamp=QFileInfo(indexPath(site)).lastModified();
    return !stamp.isValid()||stamp.secsTo(QDateTime::currentDateTime())>=86400;
}
void store(int site,const QVariantList &groups){
    if(groups.isEmpty()||!QDir().mkpath(folder(site)))return;
    save(indexPath(site),QJsonDocument::fromVariant(groups).toJson(QJsonDocument::Compact));
}
QString key(int site,QUrl url){
    static const QRegularExpression cdn(R"(\.(hdslb\.com|biliimg\.com|douyucdn\.cn|douyinpic\.com|douyincdn\.com|byteimg\.com|douyinstatic\.com|pstatp\.com|bytegoofy\.com)$)");
    if(url.scheme()!="https"||url.port(443)!=443||!url.userInfo().isEmpty()||!cdn.match(url.host()).hasMatch())return {};
    // Signed CDN query parameters expire independently of the image asset.
    if(site==2)url.setQuery(QString());
    return folder(site)+QCryptographicHash::hash(url.toEncoded(),QCryptographicHash::Sha256).toHex()+".png";
}
QImage image(const QString &path,QUrl url,QString origin){
    if(path.isEmpty())return {};
    QImageReader local(path,"png");
    if(local.size().isValid()&&local.size().width()<=64&&local.size().height()<=64){
        auto cached=local.read();
        if(!cached.isNull())return cached;
    }
    auto bytes=download(url,origin);
    QBuffer buffer(&bytes);buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    const auto size=reader.size();
    if(!size.isValid()||size.width()>1024||size.height()>1024)return {};
    reader.setScaledSize(size.scaled(64,64,Qt::KeepAspectRatio));
    auto result=reader.read();
    QSaveFile out(path);
    if(!result.isNull()&&out.open(QIODevice::WriteOnly)&&result.save(&out,"PNG"))out.commit();
    return result;
}
void prefetch(int site,const QVariantList &groups){
    static QThreadPool pool;
    pool.setMaxThreadCount(3);
    static const auto hook=QObject::connect(qApp,&QCoreApplication::aboutToQuit,[]{pool.clear();});
    Q_UNUSED(hook)
    const auto origin="https://"+sites[site].host+"/";
    for(const auto &g:groups){
        for(const auto &v:g.toList().value(1).toList()){
            const QUrl url(v.toList().value(2).toString());
            const auto path=key(site,url);
            if(path.isEmpty()||QFileInfo::exists(path))continue;
            QtConcurrent::run(&pool,[path,url,origin]{
                if(!QFileInfo::exists(path))image(path,url,origin);
            });
        }
    }
}
}
