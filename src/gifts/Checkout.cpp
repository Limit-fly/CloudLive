#include "ui/Language.h"
#include "browser/Scripts.h"
#include "Gifts.h"
#include <QDialog>
#include "core/OperationLog.h"

#include <QScreen>
#include <QGuiApplication>

#include <QVBoxLayout>
#include <QPointer>
#include <QJsonArray>
#include <QJsonDocument>


void Gifts::openPanel(bool member,Room *room,int site,bool club){
    if(!room||!room->active||site<0||site>2)return;
    if(!member){openGift(room,site);return;}
    const auto label=club?uiText(site==0?"粉丝勋章":"粉丝团"):QStringList{uiText("大航海 · 舰长"),uiText("钻粉"),uiText("主播会员")}.at(site);
    const auto targetId=room->activeId().isEmpty()?room->current.id:room->activeId();
    const auto request=QJsonDocument(QJsonArray{club?"club":"member",targetId,"",sites[site].host,""}).toJson(QJsonDocument::Compact);
    QDialog dialog(window());
    const auto available=window()->screen()->availableGeometry().size()-QSize(52,84);
    const bool compact=club||site==2;
    const QSize preferred=compact?QSize(391,club?650:913):site==0?QSize(474,686):QSize(956,730);
    dialog.setMinimumSize(QSize(compact?290:440,410).boundedTo(available));
    dialog.resize(preferred.boundedTo(available));
    dialog.setObjectName("officialDialog");
    dialog.setWindowTitle(uiText(sites[site].name)+"  ·  "+label);
    auto layout=new QVBoxLayout(&dialog);
    const int margin=compact?8:14;
    layout->setContentsMargins(margin,compact?8:12,margin,compact?8:12);
    layout->setSpacing(compact?5:8);
    auto title=new QLabel;
    title->setTextFormat(Qt::PlainText);
    title->setWordWrap(true);
    title->setObjectName("site");
    title->setText(label+"    ·    "+uiText(sites[site].name)+"  /  "+(room->current.author.isEmpty()?uiText("房间 ")+room->current.id:room->current.author.left(18)));
    title->setToolTip(room->current.title.toHtmlEscaped());
    layout->addWidget(title);
    auto note=new QLabel(club?uiText("请核对加入条件与费用。加入粉丝团可能需要送礼或付费。"):uiText("请核对主播、等级、价格与自动续费条款。只有平台提供开通入口时才可操作。"));
    note->setWordWrap(true);
    // Keep a platform click from being shifted by a new line of status text.
    if(site==2&&!club)note->setFixedHeight(note->fontMetrics().lineSpacing()*3+4);
    layout->addWidget(note);
    auto status=new QLabel(uiText("正在载入")+uiText(sites[site].name)+uiText("的")+label+"…");
    status->setTextFormat(Qt::PlainText);
    status->setObjectName("site");
    status->setWordWrap(true);
    status->setAlignment(Qt::AlignCenter);
    layout->addWidget(status,1);
    auto web=new QWebView;
    web->muteReader();
    web->restrictCheckout(sites[site].host,club);
    auto container=QWidget::createWindowContainer(web,&dialog);
    const QRect loadingRect=club&&site==2?QRect(-1800,0,1540,910):QRect(-1800,0,1040,610);
    container->setGeometry(loadingRect);
    auto footer=new QHBoxLayout;
    auto info=new QLabel(uiText("如需充值，请直接前往平台官方网站。"));
    info->setWordWrap(compact);
    info->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    footer->addWidget(info,1);
    auto retry=new QPushButton(uiText("重新加载"));
    retry->setAutoDefault(false);
    footer->addWidget(retry);
    auto close=new QPushButton(uiText("返回直播"));
    close->setObjectName("accent");
    close->setAutoDefault(false);
    footer->addWidget(close);
    layout->addLayout(footer);
    connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);
    QElapsedTimer elapsed;
    int ticks=0;
    bool ready=false,inFlight=false,verified=false;
    int sent=0;
    int attempt=0;
    int review=0,previousDays=-1,shownDays=-1;
    QTimer watch;
    const auto script=club?QString("club"):QStringList{"commerce","diamonds","anchor"}.at(site);
    auto code=scriptText("webTheme")+";"+scriptText(script)+"("+QString::fromUtf8(request)+")";
    if(club)code=scriptText("webTheme")+";(()=>{const key=("+scriptText("club")+"\n)("+QString::fromUtf8(request)+");return key==='ready'?window.cloudClubSize:key})()";
    // Douyin defers the subscription controls until its live chat has mounted.
    if(site==2){
        auto init=QString("if(location.origin==='https://live.douyin.com'&&document.querySelector('video')&&!window.cloudPlayer&&!document.querySelector('[data-official]')){")
            +scriptText("player")+";"+scriptText("chat")+";"+scriptText("controls")
            +";window.cloudPlayer.watch(true);window.cloudChat.show(true,false);window.cloudControls.configure(0,false);}\n";
        code=init+"if(window.cloudPlayer&&document.querySelector('#chatroom')){"+code+"}";
    }
    connect(&watch,&QTimer::timeout,&dialog,[&]{
        ticks=int(elapsed.elapsed()/500);
        if(review&&web->isLoading()&&ticks<86)return;
        if(watch.interval()<400&&elapsed.elapsed()>6500)watch.setInterval(450);
        if(ticks>=(club?38:86)&&!ready){
            if(club){status->setText(uiText("该房间暂未显示粉丝团入口，请检查登录和关注状态。"));watch.stop();return;}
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
            if(result.toString()=="follow-required"&&ticks>=16){
                status->setText(club?uiText("请先关注主播，再查看粉丝团。"):uiText("请先关注主播，然后重新打开主播会员。关注后是否提供套餐由平台决定。"));
                if(ticks>=24)watch.stop();
                return;
            }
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
            const auto size=result.toList();
            if(club&&size.size()==2)result="ready";
            if(ready||!watch.isActive()||!QStringList{"ready","list","card","choose","guard","opening","anchor","diamonds"}.contains(result.toString()))return;
            if(result.toString()=="anchor"&&!review)note->setText(uiText("请核对主播、专属权益、套餐和扣费金额。确认后可能立即扣款。"));
            if(result.toString()=="guard")note->setText(uiText("请在大航海面板核对舰长等级、价格、时长和续费条款。"));
            if(site==1&&!club)note->setText(uiText("请核对主播、套餐及续费条款。连续包月可能自动续费，确认支付前请仔细阅读协议。"));
            ready=true;
            status->hide();
            layout->insertWidget(2,container,1);
            container->show();
            if(compact){
                const auto panel=club?QSize(size.value(0).toInt(),size.value(1).toInt()):QSize(375,807);
                auto center=dialog.geometry().center();
                // Re-evaluate height after wrapping the header and footer at the final width.
                for(int pass=0;pass<3&&panel.isValid();++pass){
                    layout->activate();
                    const int chrome=dialog.height()-container->height();
                    const double scale=qMin(1.,qMin((available.width()-2.*margin)/panel.width(),
                        qMax(1,available.height()-chrome)/double(panel.height())));
                    dialog.resize(qRound(scale*panel.width())+2*margin,qRound(scale*panel.height())+chrome);
                }
                const auto rect=window()->screen()->availableGeometry();
                auto bounds=dialog.frameGeometry();
                bounds.moveCenter(center);
                dialog.move(qBound(rect.left(),bounds.left(),qMax(rect.left(),rect.right()-bounds.width())),
                            qBound(rect.top(),bounds.top(),qMax(rect.top(),rect.bottom()-bounds.height())));
            }
            watch.stop();
        });
    });
    QTimer feedback;
    bool blocked=false;
    QString lastFeedback;
    connect(web,&QWebView::checkoutBlocked,&dialog,[&]{
        if(!ready)return;
        blocked=true;
        note->setText(uiText("平台要求跳转外部页面，当前窗口无法完成。请在官网核对订单，勿重复提交。"));
    });
    auto url=site==0?sites[0].resolve().resolved(QUrl("/blanc/"+targetId)):sites[site].resolve(targetId);
    bool polling=false;
    auto reloadMember=[&](int reason,int before){
        review=reason;previousDays=before;shownDays=-1;
        polling=false;
        ++attempt;
        lastFeedback.clear();
        if(!club&&!reason)note->setText(uiText("请核对主播、等级、价格与自动续费条款。只有平台提供开通入口时才可操作。"));
        retry->setText(uiText("重新加载"));
        blocked=ready=inFlight=verified=false;
        retry->setEnabled(true);
        ticks=0;
        layout->removeWidget(container);
        container->setGeometry(loadingRect);
        status->setText(uiText(reason?"正在刷新会员有效期…":"正在重新加载官方操作区…"));
        status->show();
        web->setUrl(url);
        elapsed.restart();watch.start(180);
    };
    connect(retry,&QPushButton::clicked,&dialog,[&]{reloadMember(review,previousDays);});
    if(site==2&&!club){
        connect(&feedback,&QTimer::timeout,&dialog,[&]{
            if(!ready||blocked||polling)return;
            polling=true;
            const auto probe=QString("window.cloudMemberFeedback?.(%1,%2)").arg(review).arg(previousDays);
            web->runJavaScript(probe,[&,guard=QPointer<QLabel>(note),version=attempt](QVariant state){
                if(!guard||version!=attempt)return;
                polling=false;
                if(blocked||!ready)return;
                const auto info=state.toList();
                if(info.size()!=4)return;
                const auto key=info.at(0).toString();
                const int refresh=info.at(1).toInt(),before=info.at(2).toInt(),days=info.at(3).toInt();
                if(key.isEmpty()||(key==lastFeedback&&!refresh&&shownDays==days))return;
                lastFeedback=key;
                shownDays=days;
                const QStringList results={"plans","pending","next","balance","failed","cancelled","opened","renewed","unknown","no-feedback","cashier","unsupported-sheet","paid","checking","paid-unverified","active"};
                const int step=results.indexOf(key);
                if(step<0)return;
                OperationLog::write("membership.feedback",site,elapsed.elapsed(),step);
                retry->setEnabled(key!="pending"&&key!="cashier"&&key!="checking"&&key!="paid");
                retry->setText(uiText(key=="no-feedback"||key=="unknown"||key=="unsupported-sheet"||key=="paid-unverified"?"核对会员":"重新加载"));
                if(key=="active")note->setText(uiText("当前主播会员已生效，剩余 %1 天。续费前请核对金额。").arg(days));
                if(key=="opened")note->setText(uiText("会员开通成功。请查看下方最新有效期。"));
                if(key=="renewed")note->setText(uiText("会员续费成功。请查看下方最新有效期。"));
                if(key=="checking")note->setText(uiText("正在核对会员状态，请勿重复提交。"));
                if(key=="paid")note->setText(uiText("支付成功，正在核实会员状态。请勿重复支付。"));
                if(key=="paid-unverified")note->setText(uiText("支付成功，暂未确认会员生效。请核对订单，勿重复支付。"));
                if(key=="unknown")note->setText(uiText("暂未确认会员生效，请核对会员有效期和订单，勿重复支付。"));
                if(key=="cancelled")note->setText(uiText("平台提示支付已取消。"));
                if(key=="no-feedback")note->setText(uiText("未收到抖音的支付提示。请点击「核对会员」重新读取有效期，并核对订单，勿重复提交。"));
                if(key=="plans")note->setText(uiText("请选择续费套餐并核对金额。点击下方确认续费可能立即扣款。"));
                if(key=="failed")note->setText(uiText("抖音提示操作异常，请查看平台提示并核对订单。"));
                if(key=="pending")note->setText(uiText("已点击确认，正在等待抖音返回结果，请勿重复提交。"));
                if(key=="cashier")note->setText(uiText("请核对抖音会员补差价金额和支付方式。扫码支付前请确认主播和套餐，勿重复提交。"));
                if(key=="unsupported-sheet")note->setText(uiText("无法核实新弹窗的来源，已阻止显示。请到抖音官网核对订单，勿重复提交。"));
                if(key=="next")note->setText(uiText("请在抖音官方窗口核对下一步操作。"));
                if(key=="balance")note->setText(uiText("抖音提示余额不足，请前往官网充值。"));
                if(refresh>=1&&refresh<=4){
                    OperationLog::write("membership.refresh",site,elapsed.elapsed(),refresh);
                    reloadMember(refresh,before);
                    return;
                }
                if(review&&days>=0){
                    if((key=="renewed"||key=="opened")&&days>previousDays&&days>0)
                        note->setText(note->text()+"  "+uiText("剩余 %1 天").arg(days));
                    OperationLog::write("membership.review",site,elapsed.elapsed(),step);
                }
            });
        });
        feedback.start(450);
    }
    web->setUrl(url);
    elapsed.start();watch.start(180);
    dialog.exec();
    watch.stop();
    delete container;
}
