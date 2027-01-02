#pragma once
#include <QObject>
#include <QTimer>
#include "browser/Browser.h"
class QPushButton;
class Identity: public QObject {
    Q_OBJECT
    QPushButton *button;
    QWebView *web;
    QTimer timeout,poll;
    QString names[3],requestId;
    int site=-1,epoch=0,retries=0;
    bool pending=false,confirmed[3]={};
    void paint();
    void finish(QString value);
    void request();
public:
    std::function<void(int,bool)> changed;
    bool matches(int i) const;
    bool signedIn(int i) const{return site==i&&confirmed[i]&&!pending&&!names[i].isEmpty();}
    Identity(QWidget *parent,QPushButton *btn);
    void select(int index,bool force=false);
    void logout(int index,std::function<void(bool)> done);
    bool hasName(int i)const{return !names[i].isEmpty();}
    bool checking()const{return pending;}
signals:
    void loginConfirmed(int platform);
};
