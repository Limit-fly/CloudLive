#pragma once
#include <QUrl>
#include <QList>
struct Channel {
    QString id,title,author,cover;
    bool live=true,personal=false;
    QString watched;
    bool fromFollowing=false;
};
struct Category { QString name,key,group; };
struct RoomListRequest {
    QUrl url;
    // A null parser means the catalog reads the site-rendered cards.
    QList<Channel> (*parse)(const QByteArray &)=nullptr;
};
struct Platform {
    QString name,host,key;
    QUrl identityUrl,followingUrl,categoriesUrl;
    QString searchUrl;
    QList<Category> (*defaults)();
    QList<Category> (*parseDirectory)(QByteArray);
    RoomListRequest (*roomList)(const QString &);
    QString script(const QString &module) const;
    QUrl resolve(QString input = {}) const;
};
extern const Platform sites[3];
