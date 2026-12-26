#pragma once
#include <QColor>
class QSettings;
namespace Theme {
QColor color(QColor original);
QColor systemAccent();
QString style(QString css);
void apply(QSettings &settings);
void watch(QSettings &settings);
}
