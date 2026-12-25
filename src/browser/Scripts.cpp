#include "Scripts.h"
#include <QFile>
#include <QHash>

QString scriptText(QString name){
    static QHash<QString,QString> scripts;
    if(scripts.contains(name))return scripts.value(name);
    QFile f(":/"+name+".js");
    if(!f.open(QFile::ReadOnly))return {};
    const auto source=QString::fromUtf8(f.readAll());
    scripts.insert(name,source);
    return source;
}
