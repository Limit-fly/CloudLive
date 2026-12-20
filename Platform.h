#pragma once
#include <QUrl>
struct Platform {
    QString name, host;
    QUrl resolve(QString input = {}) const;
};
extern const Platform sites[3];
