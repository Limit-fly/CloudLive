#include "ui/Language.h"
#include "platforms/Platform.h"
#include "browser/Browser.h"
#include "browser/Scripts.h"
#include "Identity.h"
#include "core/OperationLog.h"

#include <QPushButton>
#include <QPointer>
#include <QRegularExpression>
#include <QCoreApplication>
#include <QFile>
#include <QDateTime>
Identity::Identity(QWidget *parent,QPushButton *btn):QObject(parent),button(btn),web(new QWebView){
    web->muteReader();
    auto hidden=QWidget::createWindowContainer(web,parent);
    hidden->setGeometry(-1200,0,960,640);
    hidden->show();
    timeout.setSingleShot(true);
    connect(&timeout,&QTimer::timeout,this,[this]{finish({});});
    connect(&poll,&QTimer::timeout,this,[this]{
        if(!pending||web->url().scheme()!="https")return;
        const auto host=sites[site].identityUrl.host();
        if(web->url().host()!=host)return;
        QPointer<Identity> guard(this);
        // The previous document may still be visible while a fresh check navigates.
        auto js=QString("location.origin==='https://%1' && new URLSearchParams(location.search).get('_')==='%2' ? (")
            .arg(host).arg(requestId)+sites[site].script("identity")+") : ''";
        if(site!=2)js=QString("location.origin==='https://%1' ? (").arg(host)+sites[site].script("identity")+") : ''";
        web->runJavaScript(js,[this,guard,id=epoch](QVariant v){
            if(guard&&pending&&id==epoch&&!v.toString().isEmpty())finish(v.toString());
        });
    });
}
bool Identity::matches(int i)const{
    if(!signedIn(i))return false;
    auto expected=uiText(sites[i].name)+" · "+names[i];
    return button->text()==button->fontMetrics().elidedText(expected,Qt::ElideRight,172).replace("&","&&");
}
void Identity::paint(){
    if(!button)return;
    auto label=names[site];
    if(label.isEmpty())label=pending?uiText("核对中…"):confirmed[site]?uiText("登录"):uiText("账号状态未知");
    else if(pending)label=uiText("刷新中 · ")+label;
    else if(!confirmed[site]&&!pending)label=uiText("待核实 · ")+label;
    auto text=uiText(sites[site].name)+" · "+label;
    button->setText(button->fontMetrics().elidedText(text,Qt::ElideRight,172).replace("&","&&"));
    button->setToolTip((text+(hasName(site)?uiText("  ·  点击管理账号"):uiText("  ·  点击登录，右侧菜单可刷新或退出"))).toHtmlEscaped());
}
void Identity::finish(QString value){
    if(QCoreApplication::arguments().value(1)=="--test"){
        QFile log("check.log");
        if(log.open(QFile::Append))log.write("identity "+QByteArray::number(site)+(value=="-"?" guest\n":value.isEmpty()?" unavailable\n":" confirmed\n"));
    }
    timeout.stop();
    poll.stop();
    pending=false;
    ++epoch;
    value.remove(QRegularExpression("[\\x00-\\x1f\\x{202a}-\\x{202e}\\x{2066}-\\x{2069}]"));
    if((value.isEmpty()||value=="-")&&retries>0){
        --retries;
        pending=true;
        web->stop();
        web->setUrl(QUrl("about:blank"));
        QTimer::singleShot(1800,this,[this,id=epoch]{if(epoch==id)request();});
        return;
    }
    confirmed[site]=!value.isEmpty();
    if(confirmed[site])names[site]=value=="-"?QString():value.left(64);
    OperationLog::write(!confirmed[site]?"account.unknown":hasName(site)?"account.signed_in":"account.guest",site);
    paint();
    web->stop();
    web->setUrl(QUrl("about:blank"));
    if(changed&&confirmed[site])changed(site,hasName(site));
    if(signedIn(site))emit loginConfirmed(site);
}
void Identity::select(int index,bool force){
    if(site==index&&!force)return;
    site=index;
    retries=force?1:0;
    request();
}
void Identity::request(){
    ++epoch;
    pending=true;
    paint();
    timeout.start(18000);
    poll.start(190);
    QTimer::singleShot(2900,this,[this,id=epoch]{if(pending&&id==epoch)poll.setInterval(500);});
    web->stop();
    QUrl url=sites[site].identityUrl;
    requestId=QString::number(QDateTime::currentMSecsSinceEpoch());
    url.setQuery("_="+requestId);
    web->setUrl(url);
    if(site==1)QTimer::singleShot(7800,this,[this,id=epoch]{
        if(pending&&epoch==id)web->setUrl(QUrl("https://www.douyu.com/directory/myFollow"));
    });
}

void Identity::logout(int index,std::function<void(bool)> done){
    if(index!=site){done(false);return;}
    ++epoch;
    timeout.stop();
    poll.stop();
    pending=false;
    web->stop();
    web->setUrl(QUrl("about:blank"));
    web->clearSiteSession(index,[this,index,done](bool ok){
        if(ok){
            names[index].clear();
            confirmed[index]=true;
            if(changed)changed(index,false);
        }
        if(site==index){
            paint();
            select(index,true);
        }
        done(ok);
    });
}
