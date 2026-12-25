#include "Platform.h"
#include <QRegularExpression>
#include "browser/Scripts.h"
Platform bilibiliPlatform();
Platform douyuPlatform();
Platform douyinPlatform();
const Platform sites[]={bilibiliPlatform(),douyuPlatform(),douyinPlatform()};

QString Platform::script(const QString &module) const{
    const auto adapter=scriptText(key+"/"+module);
    if(adapter.isEmpty())return {};
    if(module=="identity")return adapter;
    return scriptText(module).replace("CLOUD_PLATFORM_ADAPTER",adapter);
}

QUrl Platform::resolve(QString input) const {
    input = input.trimmed();
    static const QRegularExpression room("^[a-zA-Z0-9_-]*$");
    if (room.match(input).hasMatch()) return QUrl("https://" + host + "/" + input);
    QUrl url = QUrl::fromUserInput(input);
    if (url.host()=="douyu.com") url.setHost("www.douyu.com");
    if (!url.isValid() || url.host()!=host || !url.userInfo().isEmpty()
        || url.port()!=-1 || (url.scheme()!="http" && url.scheme()!="https")) return {};
    url.setScheme("https");
    return url;
}
