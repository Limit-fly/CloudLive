#pragma once
#include "playback/Room.h"
void runCatalogCheck(Catalog*);
void runResumeCheck(Catalog*,Room**,std::function<void(int)>,std::function<void(int,QString)>);
void runAudit(Catalog *catalog,Room **rooms,std::function<void(int)> select,std::function<void(int)> include);
void runExercise(Catalog *,Room **,std::function<void(int)>);
void runSmoke(Catalog *catalog,Room **rooms,std::function<void(int)> select,std::function<void(int)> include,QPushButton *chat);
