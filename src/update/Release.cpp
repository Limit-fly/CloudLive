#include "Release.h"
#include "Update.h"
#include "app/Version.h"
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QVersionNumber>
#include <QUrl>
#include <QFile>
#include <QDir>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <qt_windows.h>
#include <wininet.h>

namespace Update {
namespace {
const QString api="https://api.github.com/repos/Limit-fly/CloudLive/releases/latest";
const QString base="https://github.com/Limit-fly/CloudLive/releases/download/";
const QString asset="CloudLive-Setup-x64.exe";
struct Handle {
    HINTERNET h;
    ~Handle(){if(h)InternetCloseHandle(h);}
};
QByteArray readUrl(QString url,int limit,Cancel cancel){
    Handle session{InternetOpenW(L"CloudLive Windows Updater",INTERNET_OPEN_TYPE_PRECONFIG,nullptr,nullptr,0)};
    if(!session.h)return {};
    DWORD timeout=limit>1048576?25000:8000;
    for(auto option:{INTERNET_OPTION_CONNECT_TIMEOUT,INTERNET_OPTION_RECEIVE_TIMEOUT,INTERNET_OPTION_SEND_TIMEOUT})
        InternetSetOptionW(session.h,option,&timeout,sizeof(timeout));
    for(int hop=0;hop<4&&!cancel->cancelled.load();++hop){
        const auto u=QUrl(url,QUrl::StrictMode);
        if(!u.isValid()||u.scheme()!="https"||u.port(443)!=443||!u.userInfo().isEmpty())return {};
        if(hop&&u.host()!="release-assets.githubusercontent.com"&&u.host()!="objects.githubusercontent.com"&&u.host()!="github.com")return {};
        Handle file{InternetOpenUrlW(session.h,url.toStdWString().c_str(),nullptr,0,
            INTERNET_FLAG_NO_AUTO_REDIRECT|INTERNET_FLAG_NO_COOKIES|INTERNET_FLAG_NO_AUTH|
            INTERNET_FLAG_NO_UI|INTERNET_FLAG_NO_CACHE_WRITE|INTERNET_FLAG_RELOAD,0)};
        DWORD code=0,len=sizeof(code);
        if(!file.h||!HttpQueryInfoW(file.h,HTTP_QUERY_STATUS_CODE|HTTP_QUERY_FLAG_NUMBER,&code,&len,nullptr))return {};
        if(code==301||code==302||code==303||code==307||code==308){
            wchar_t value[8192]={};len=sizeof(value)-sizeof(wchar_t);
            if(!HttpQueryInfoW(file.h,HTTP_QUERY_LOCATION,value,&len,nullptr))return {};
            url=QString::fromWCharArray(value);continue;
        }
        if(code!=200)return {};
        QByteArray data;
        char buf[65536];DWORD n=0;
        while(!cancel->cancelled.load()&&InternetReadFile(file.h,buf,sizeof(buf),&n)){
            if(!n)return data;
            if(data.size()+int(n)>limit)return {};
            data.append(buf,int(n));
            cancel->received.store(data.size());
        }
        return {};
    }
    return {};
}
Release parse(const QByteArray &bytes,QString current){
    Release result;
    const auto obj=QJsonDocument::fromJson(bytes).object();
    const auto tag=obj["tag_name"].toString();
    static const QRegularExpression semver("^v[0-9]{1,6}\\.[0-9]{1,6}\\.[0-9]{1,6}$");
    if(!semver.match(tag).hasMatch()||obj["draft"].toBool(true)||obj["prerelease"].toBool(true)){
        result.error="无法读取 GitHub 正式版本信息，请检查网络后重试。";return result;
    }
    if(QVersionNumber::fromString(tag.mid(1))<=QVersionNumber::fromString(current))return result;
    for(auto v:obj["assets"].toArray()){
        const auto a=v.toObject();
        if(a["name"].toString()!=asset||a["state"].toString()!="uploaded")continue;
        const auto url=base+tag+"/"+asset;
        if(a["browser_download_url"].toString()!=url)continue;
        const auto hash=a["digest"].toString();
        if(!QRegularExpression("^sha256:[0-9a-f]{64}$").match(hash).hasMatch())continue;
        const int size=a["size"].toInt();
        if(size<=0||size>128*1024*1024)continue;
        result.version=tag.mid(1);result.url=url;result.size=size;
        result.digest=hash.mid(7).toLatin1();return result;
    }
    result.error="新版本缺少可验证的更新包，请稍后重试。";
    return result;
}
bool matches(const QByteArray &data,const Release &r){
    return data.size()==r.size&&QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex()==r.digest;
}
}
Release check(Cancel cancel){
    return parse(readUrl(api,1048576,cancel),CLOUDLIVE_VERSION);
}
QString downloadPackage(const Release &r,Cancel cancel){
    if(r.url!=base+"v"+r.version+"/"+asset||!r.size)return {};
    auto data=readUrl(r.url,r.size,cancel);
    if(cancel->cancelled.load()||!matches(data,r))return {};
    const auto root=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/Updates";
    if(!QDir().mkpath(root))return {};
    QTemporaryDir dir(root+"/update-XXXXXX");
    if(!dir.isValid())return {};
    QFile file(dir.filePath(asset));
    if(!file.open(QIODevice::WriteOnly|QIODevice::NewOnly)||file.write(data)!=data.size()||!file.flush())return {};
    file.close();
    if(!file.open(QIODevice::ReadOnly)||!matches(file.readAll(),r)||cancel->cancelled.load())return {};
    dir.setAutoRemove(false);
    return file.fileName();
}
int test(bool online){
    const QByteArray payload="update fixture";
    const auto sha=QCryptographicHash::hash(payload,QCryptographicHash::Sha256).toHex();
    const auto fixture=QJsonDocument(QJsonObject{{"tag_name","v1.10.0"},{"draft",false},{"prerelease",false},
        {"assets",QJsonArray{QJsonObject{{"name",asset},{"state","uploaded"},{"size",payload.size()},
         {"digest","sha256:"+QString::fromLatin1(sha)},{"browser_download_url",base+"v1.10.0/"+asset}}}}}).toJson();
    auto r=parse(fixture,"1.9.0");
    if(r.version!="1.10.0"||!matches(payload,r)||matches("invalid",r))return 31;
    if(!parse(fixture,"1.10.0").version.isEmpty()||!parse(fixture,"2.0.0").version.isEmpty())return 32;
    for(auto bad:{"github.com","sha256:","uploaded","v1.10.0"})
        if(parse(QByteArray(fixture).replace(bad,"invalid"),"1.9.0").error.isEmpty())return 33;
    if(!online)return 0;
    auto cancel=std::make_shared<Transfer>();
    r=parse(readUrl(api,1048576,cancel),"0.0.0");
    if(r.version.isEmpty())return 34;
    auto path=downloadPackage(r,cancel);
    if(path.isEmpty())return 35;
    QFile::remove(path);QDir().rmdir(QFileInfo(path).absolutePath());return 0;
}
}
