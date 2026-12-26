#include "ui/Language.h"
#include "browser/Scripts.h"
#include "Gifts.h"
#include <QDialog>


#include <QScreen>
#include <QGuiApplication>

#include <QVBoxLayout>
#include <QPointer>
#include <QJsonArray>
#include <QJsonDocument>


void Gifts::openPanel(bool member,Room *room,int site){
    if(!room||!room->active||site<0||site>2)return;
    if(!member){openGift(room,site);return;}
    const auto label=QStringList{uiText("大航海 · 舰长"),uiText("钻粉"),uiText("主播会员")}.at(site);
    const auto request=QJsonDocument(QJsonArray{"member","","",sites[site].host,""}).toJson(QJsonDocument::Compact);
    QDialog dialog(window());
    const auto available=window()->screen()->availableGeometry().size()-QSize(52,84);
    const QSize preferred=site==0?QSize(474,686):site==2?QSize(452,820):QSize(956,730);
    dialog.setMinimumSize(QSize(440,410).boundedTo(available));
    dialog.resize(preferred.boundedTo(available));
    dialog.setObjectName("officialDialog");
    dialog.setWindowTitle(uiText(sites[site].name)+"  ·  "+label);
    auto layout=new QVBoxLayout(&dialog);
    layout->setContentsMargins(14,12,14,12);
    layout->setSpacing(8);
    auto title=new QLabel;
    title->setTextFormat(Qt::PlainText);
    title->setWordWrap(true);
    title->setObjectName("site");
    title->setText(label+"    ·    "+uiText(sites[site].name)+"  /  "+(room->current.author.isEmpty()?uiText("房间 ")+room->current.id:room->current.author.left(18)));
    title->setToolTip(room->current.title.toHtmlEscaped());
    layout->addWidget(title);
    auto note=new QLabel(uiText("请核对主播、等级、价格与自动续费条款。只有平台提供开通入口时才可操作。"));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto status=new QLabel(uiText("正在载入")+uiText(sites[site].name)+uiText("的")+label+"…");
    status->setTextFormat(Qt::PlainText);
    status->setObjectName("site");
    status->setWordWrap(true);
    status->setAlignment(Qt::AlignCenter);
    layout->addWidget(status,1);
    auto web=new QWebView;
    web->muteReader();
    web->restrictCheckout(sites[site].host);
    auto container=QWidget::createWindowContainer(web,&dialog);
    container->setGeometry(-1800,0,1040,610);
    auto footer=new QHBoxLayout;
    footer->addWidget(new QLabel(uiText("如需充值，请直接前往平台官方网站。")));
    footer->addStretch();
    auto retry=new QPushButton(uiText("重新加载"));
    retry->setAutoDefault(false);
    footer->addWidget(retry);
    auto close=new QPushButton(uiText("返回直播"));
    close->setObjectName("accent");
    close->setAutoDefault(false);
    footer->addWidget(close);
    layout->addLayout(footer);
    connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);
    int ticks=0;
    bool ready=false,inFlight=false,verified=false;
    int sent=0;
    int attempt=0;
    QTimer watch;
    const auto script=QStringList{"commerce","diamonds","anchor"}.at(site);
    auto code=scriptText("webTheme")+";"+scriptText(script)+"("+QString::fromUtf8(request)+")";
    // Douyin defers the subscription controls until its live chat has mounted.
    if(site==2){
        auto init=QString("if(location.origin==='https://live.douyin.com'&&document.querySelector('video')&&!window.cloudPlayer&&!document.querySelector('[data-official]')){")
            +scriptText("player")+";"+scriptText("chat")+";"+scriptText("controls")
            +";window.cloudPlayer.watch(true);window.cloudChat.show(true,false);window.cloudControls.configure(0,false);}\n";
        code=init+"if(window.cloudPlayer&&document.querySelector('#chatroom')){"+code+"}";
    }
    connect(&watch,&QTimer::timeout,&dialog,[&]{
        if(++ticks>=86&&!ready){
            status->setText(verified?uiText("已打开主播栏的“加会员”，但专属会员面板没有加载完成，请重试。"):site==2?uiText("主播栏未显示“加会员”。请检查登录状态与当前主播是否提供会员服务。"):uiText("该房间暂未提供此操作入口，或平台组件未加载成功。请检查登录和网络后重试。"));
            watch.stop();return;
        }
        if(inFlight&&ticks-sent<8)return;
        if(inFlight)++attempt;
        sent=ticks;
        inFlight=true;
        web->runJavaScript(code,[&,version=attempt,guard=QPointer<QDialog>(&dialog)](QVariant result){
            if(!guard||attempt!=version)return;
            inFlight=false;
            if(result.toString()=="diamond-loading"){
                status->setText(uiText("正在载入斗鱼钻粉套餐与开通协议…"));
                return;
            }
            if(result.toString()=="verified"){
                verified=true;
                status->setText(uiText("正在加载主播专属权益和会员套餐…"));
                return;
            }
            if(result.toString()=="opening"){
                status->setText(uiText("正在载入大航海的舰长选项…"));
                if(ticks<46)return;
            }
            if(ready||!watch.isActive()||!QStringList{"ready","list","card","choose","guard","opening","anchor","diamonds"}.contains(result.toString()))return;
            if(result.toString()=="anchor")note->setText(uiText("请核对主播、专属权益、套餐和扣费金额。确认后可能立即扣款。"));
            if(result.toString()=="guard")note->setText(uiText("请在大航海面板核对舰长等级、价格、时长和续费条款。"));
            if(site==1)note->setText(uiText("请核对主播、套餐及续费条款。连续包月可能自动续费，确认支付前请仔细阅读协议。"));
            ready=true;
            status->hide();
            layout->insertWidget(2,container,1);
            container->show();
            watch.stop();
        });
    });
    QTimer feedback;
    bool blocked=false;
    connect(web,&QWebView::checkoutBlocked,&dialog,[&]{
        if(!ready)return;
        blocked=true;
        note->setText(uiText("平台要求跳转外部页面，当前窗口无法完成。请在官网核对订单，勿重复提交。"));
    });
    if(site==2){
        connect(&feedback,&QTimer::timeout,&dialog,[&]{
            if(!ready||blocked)return;
            web->runJavaScript("window.cloudMemberState?.()",[&,guard=QPointer<QLabel>(note),version=attempt](QVariant state){
                if(!guard||version!=attempt||blocked)return;
                const auto key=state.toString();
                if(key=="reported")note->setText(uiText("平台提示操作成功，请在会员页核实有效期。"));
                if(key=="failed")note->setText(uiText("抖音提示操作异常，请查看平台提示并核对订单。"));
                if(key=="pending")note->setText(uiText("已点击确认，正在等待抖音返回结果，请勿重复提交。"));
                if(key=="next")note->setText(uiText("请在抖音官方窗口核对下一步操作。"));
                if(key=="unknown")note->setText(uiText("未能核实开通结果，请先查看抖音会员状态或订单，勿重复提交。"));
                if(key=="balance")note->setText(uiText("抖音提示余额不足，请前往官网充值。"));
            });
        });
        feedback.start(450);
    }
    auto url=site==0?sites[0].resolve().resolved(QUrl("/blanc/"+room->current.id)):sites[site].resolve(room->current.id);
    connect(retry,&QPushButton::clicked,&dialog,[&]{
        ++attempt;
        blocked=ready=inFlight=verified=false;
        ticks=0;
        layout->removeWidget(container);
        container->setGeometry(-1800,0,1040,610);
        status->setText(uiText("正在重新加载官方操作区…"));
        status->show();
        web->setUrl(url);
        watch.start(500);
    });
    web->setUrl(url);
    watch.start(500);
    dialog.exec();
    watch.stop();
    delete container;
}
