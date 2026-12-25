#pragma once
#include <QByteArray>
#include <QString>
#include <atomic>
#include <memory>

namespace Update {
struct Transfer {
    std::atomic_bool cancelled{false};
    std::atomic_int received{0};
};
using Cancel=std::shared_ptr<Transfer>;
struct Release {
    QString version,url,error;
    QByteArray digest;
    int size=0;
};
Release check(Cancel cancel);
QString downloadPackage(const Release &release,Cancel cancel);
}
