#pragma once
#include <QVariant>
#include <QImage>

namespace EmojiCache {
QString chatScript(const QVariantList &groups);
QVariantList read(int site);
bool due(int site);
void store(int site,const QVariantList &groups);
QString key(int site,QUrl url);
QImage image(const QString &path,QUrl url,QString origin);
void prefetch(int site,const QVariantList &groups);
}
