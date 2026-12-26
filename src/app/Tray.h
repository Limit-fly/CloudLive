#pragma once
#include <functional>
class QWidget;
class QSettings;
class QMenu;

void attachTray(QWidget &window,QSettings &settings,QMenu *account,std::function<void()> changed={});
