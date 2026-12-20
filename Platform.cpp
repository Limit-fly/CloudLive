#include "Platform.h"
#include <QRegularExpression>
const Platform sites[] = {{"哔哩哔哩","live.bilibili.com"}, {"斗鱼","www.douyu.com"}, {"抖音","live.douyin.com"}};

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
