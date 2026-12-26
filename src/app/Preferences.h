#pragma once
#include <functional>
class QWidget;
class QMenu;
class QSettings;
void addPreferences(QMenu *menu,QWidget &window,QSettings &settings,std::function<void()> changed={});
