#include "OperationLog.h"
#include "app/Version.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

namespace OperationLog {
static bool enabled=false;
QString directory(){
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/Logs";
}
void start(){
    enabled=QDir().mkpath(directory());
    write("app.start");
}
// Record only fixed event labels and numbers. No URLs, account or message text.
void write(const char *event,int site,qint64 elapsed,int count,int remaining){
    if(!enabled)return;
    const auto root=directory()+"/operations";
    QFile f(root+".log");
    if(f.size()>=1024*1024){
        QFile::remove(root+".2.log");
        if(QFile::exists(root+".1.log")&&!QFile::rename(root+".1.log",root+".2.log"))return;
        if(!QFile::rename(f.fileName(),root+".1.log"))return;
    }
    if(!f.open(QIODevice::WriteOnly|QIODevice::Append))return;
    QByteArray line=QDateTime::currentDateTime().toString(Qt::ISODateWithMs).toUtf8()+" v"+CLOUDLIVE_VERSION+" "+event;
    if(site>=0&&site<3)line+=QByteArray(" platform=")+(site==0?"bilibili":site==1?"douyu":"douyin");
    if(elapsed>=0)line+=" ms="+QByteArray::number(elapsed);
    if(count>=0)line+=" count="+QByteArray::number(count);
    if(remaining>=0)line+=" remaining="+QByteArray::number(remaining);
    f.write(line+"\n");
}
}
