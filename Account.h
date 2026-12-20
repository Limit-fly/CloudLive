#pragma once
#include <QWidget>
// True when the user confirms, or the isolated test renders the QR and interactive sign-in panel.
class Identity;
bool showAccount(QWidget *parent,int platform,bool test,Identity *identity=nullptr);


