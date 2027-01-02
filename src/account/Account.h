#pragma once
#include <QWidget>
// True on confirmed sign-in, or when the isolated test renders both sign-in views.
class Identity;
bool showAccount(QWidget *parent,int platform,bool test,Identity *identity=nullptr);


