#pragma once
#include <QString>
namespace SessionStore {
    QString protect(const QString &root,bool &efs);
    int check(bool write);
}
