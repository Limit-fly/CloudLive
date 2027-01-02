#include "ui/Language.h"
#include "playback/Stage.h"
#include "playback/Fullscreen.h"
#include "playback/FullscreenControls.h"
#include "history/WatchHistory.h"
#include "update/Update.h"
#include "Version.h"
#include "WindowScreen.h"
#include "Tray.h"
#include "ui/Theme.h"
#include "RuntimeDialog.h"
#include "core/OperationLog.h"
#include <QDesktopServices>
#include "SingleInstance.h"
#include "ui/PopupShape.h"
#include <QToolTip>
#include "ui/Header.h"
#include "catalog/SearchScope.h"
#include "Smoke.h"
#include "account/Account.h"
#include "account/Identity.h"
#include "account/FollowControls.h"
#include "playback/PlaybackBar.h"
#include "gifts/Gifts.h"
#include <QPointer>
#include <QtConcurrent>
#include "ui/PlayerCombo.h"
#include "browser/SessionStore.h"
#include <QMessageBox>
#include <QMenu>
#include <QToolButton>
#include <QApplication>
#include "browser/Browser.h"
#include <QFile>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QStandardPaths>
#include <QSettings>
#include <QDir>
#include <QUuid>
#include "Soak.h"

class NowPlaying final:public QLabel {
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);
        p.setPen(palette().windowText().color());
        QString summary=text();
        if(width()<125)summary=summary.section("   /   ",0,0);
        p.drawText(rect(),Qt::AlignLeft|Qt::AlignVCenter,fontMetrics().elidedText(summary,Qt::ElideRight,width()));
    }
};

int main(int argc,char **argv){
    if(argc==2&&(QByteArray(argv[1])=="--update-test"||QByteArray(argv[1])=="--update-network-test")){
        QCoreApplication core(argc,argv);
        return Update::test(QByteArray(argv[1])=="--update-network-test");
    }
    QCoreApplication::setApplicationVersion(CLOUDLIVE_VERSION);
    SingleInstance instance;
    if(!instance.acquire())return 0;
    QCoreApplication::setApplicationName("CloudLive");
    auto path=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if(path.isEmpty())return 10;
    const QByteArray option=argc==2?QByteArray(argv[1]):QByteArray();
    if(option=="--screen-check"||option=="--tray-check"){
        QApplication app(argc,argv);
        if(option=="--tray-check"){
            QFile css(":/theme.qss");
            if(css.open(QFile::ReadOnly))app.setStyleSheet(QString::fromUtf8(css.readAll()));
            extern int checkTray();
            return checkTray();
        }
        extern int checkWindowScreen();
        return checkWindowScreen();
    }
    const bool layoutCheck=option=="--layout-check";
    const bool catalogCheck=option=="--catalog-check";
    const bool resumeCheck=option=="--resume-check";
    const bool webChatCheck=option=="--webchat-check";
    const bool playbackCheck=option=="--playback-check";
    const bool accountCheck=playbackCheck||option=="--account-check"||option=="--identity-check";
    const bool sessionCheck=option=="--session-write"||option=="--session-read";
    const bool networkTest=option=="--audit"||option=="--audit-switch";

    if(option=="--chat-ui-test")path+="/ChatLayoutCheck";
    if(option=="--auth-ui-test")path+="/LoginLayoutCheck";
    if(option=="--logout-check")path+="/LogoutCheck-"+QUuid::createUuid().toString(QUuid::Id128);
    if(sessionCheck)path+="/SessionCheck";
    if(catalogCheck||resumeCheck||layoutCheck||option=="--exercise"||option=="--soak"||option=="--test"||option=="--login-test")path+="/TestProfile";
    if(networkTest){
        path=QDir::current().absoluteFilePath("build/guest-"+QUuid::createUuid().toString(QUuid::Id128));
        auto log=QDir::toNativeSeparators(QDir::current().absoluteFilePath("build/traffic.json"));
        qputenv("WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",("--log-net-log=\""+log+"\" --net-log-capture-mode=Default").toLocal8Bit());
    }
    // Prefer the original default profile. Reuse an older installation in place
    // when it was the only one used, without copying or merging credentials.
    QString profile=path+"/Browser";
    if((option.isEmpty()||accountCheck||webChatCheck) && !QFileInfo::exists(profile+"/EBWebView/Local State")
       && !QFileInfo(path+"/Legacy").isSymLink()
       && QFileInfo::exists(path+"/Legacy/Browser/EBWebView/Local State"))
        profile=path+"/Legacy/Browser";
    bool efs=false;
    const auto error=networkTest?QString():SessionStore::protect(profile,efs);
    if(!error.isEmpty()){
        if(option.isEmpty()){
            QApplication failure(argc,argv);
            QMessageBox::critical(nullptr,uiText("登录数据保护"),error+uiText("。为保护登录数据，未打开浏览器。请确认目录位于支持 EFS 的 NTFS 卷，并关闭其他实例后重试。"));
        }else{
            QFile log("session-error.log");
            if(log.open(QFile::WriteOnly))log.write(error.toUtf8());
        }
        return 11;
    }
    QCoreApplication::setOrganizationName("CloudLive");
    qputenv("WEBVIEW2_USER_DATA_FOLDER",profile.toLocal8Bit());
    const bool runtimeReady=QtWebView::initialize();
    QApplication app(argc,argv);
    app.installEventFilter(new PopupShape(&app));
    app.setProperty("efsEnabled",efs);
    QFile css(":/theme.qss");
    if(css.open(QFile::ReadOnly))app.setStyleSheet(QString::fromUtf8(css.readAll()));
    if(option.isEmpty())Language::setEnglish(QSettings().value("ui/language").toString()=="en");
    if(option=="--runtime-ui-test")return showRuntimeDialog(true)?0:14;
    if(!runtimeReady&&!showRuntimeDialog(false))return 12;




    if(option=="--chat-ui-test"){extern int checkChatControls();return checkChatControls();}
    if(option=="--auth-ui-test"){extern int checkLoginLayout();return checkLoginLayout();}
    if(option=="--logout-check"){
        QWebView w;
        QObject::connect(&w,&QWebView::loadingChanged,&w,[&]{w.checkSiteLogout();});
        w.setUrl(QUrl("about:blank"));
        QTimer::singleShot(15000,&app,[]{QCoreApplication::exit(77);});
        return app.exec();
    }
    if(sessionCheck)return SessionStore::check(option=="--session-write");
    if(option=="--protect-profile"){

        const QString old=path+"/CloudLive/Browser";
        if(QFileInfo::exists(old+"/EBWebView/Default/Network/Cookies")){
            bool protectedOld=false;
            if(QFileInfo(path+"/CloudLive").isSymLink() ||
               !SessionStore::protect(old,protectedOld).isEmpty() || !protectedOld)return 14;
        }

        return efs?0:13;
    }
    const bool loginTest=option=="--login-test";
    const bool audit=app.arguments().contains("--audit")||app.arguments().contains("--audit-switch");
    const bool test=catalogCheck||resumeCheck||layoutCheck||webChatCheck||option=="--exercise"||option=="--soak"||accountCheck||loginTest||app.arguments().contains("--test")||audit;

    QSettings config;
    if(!test){
        Language::setEnglish(config.value("ui/language").toString()=="en");
        Theme::apply(config);
        Theme::watch(config);
    }
    if(layoutCheck)Language::setEnglish(true);
    QWidget window;
    window.setWindowTitle(audit?uiText("网络流量测试中 · 完成后自动关闭"):uiText("云上直播  ·  CloudLive  v")+QCoreApplication::applicationVersion());
    if(!efs&&!audit)window.setWindowTitle(window.windowTitle()+uiText("  ·  系统未启用 EFS"));
    window.setMinimumSize(1060,650);
    auto body=new QVBoxLayout(&window);
    body->setContentsMargins(18,12,18,14);
    body->setSpacing(12);
    auto header=new QWidget;
    auto top=new QHBoxLayout(header);
    top->setContentsMargins(0,0,0,0);
    auto stage=new Stage;
    auto cat=stage->catalog;
    if(!test||layoutCheck)cat->startWithFollowing();
    if(!test)for(int i=0;i<3;++i)stage->rooms[i]->watched=[i](Channel c){
        WatchHistory::record(i,c);
    };
    auto bottom=new QWidget;
    bottom->setObjectName("transport");
    auto bar=new QHBoxLayout(bottom);
    bar->setContentsMargins(8,7,8,7);
    bar->setSpacing(5);
    body->addWidget(header);
    auto center=new QVBoxLayout;
    center->setSpacing(8);
    app.setProperty("previewGifts",test);
    auto gifts=new Gifts;
    center->addWidget(stage,1);
    center->addWidget(gifts);
    body->addLayout(center,1);
    body->addWidget(bottom);
    const QIcon appIcon(":/CloudLive.ico");
    app.setWindowIcon(appIcon);
    window.setWindowIcon(appIcon);
    auto button=[](QHBoxLayout *row,QString text){
        auto b=new QPushButton(text);
        b->setCursor(Qt::PointingHandCursor);
        row->addWidget(b);
        return b;
    };
    QButtonGroup tabs;
    for(int i=0;i<4;i++){
        auto b=button(top,i==3?uiText("多屏同看"):uiText(sites[i].name));
        b->setObjectName("tab");
        if(i<3){
            b->setIcon(platformTabIcon(i));
            b->setIconSize(QSize(20,20));
        }
        b->setCheckable(true);
        tabs.addButton(b,i);
    }
    top->addStretch();
    Fullscreen fullscreen(&window,stage,header,bottom,gifts,body);
    fullscreen.addButtons(top);
    auto searchBox=new QLineEdit;
    searchBox->setPlaceholderText(uiText("搜索直播间或主播"));
    searchBox->setAccessibleName(uiText("搜索直播间或主播"));
    searchBox->setObjectName("roomSearch");
    searchBox->setClearButtonEnabled(true);
    searchBox->setMaxLength(80);
    searchBox->setMinimumWidth(118);
    searchBox->setMaximumWidth(245);
    searchBox->setFixedHeight(36);
    auto submit=searchBox->addAction(headerIcon(Symbol::Search),QLineEdit::LeadingPosition);
    submit->setToolTip(uiText("搜索当前平台"));
    auto scope=searchScope(searchBox);
    top->addWidget(scope);
    top->addWidget(searchBox,3);
    QCheckBox *checks[3];
    for(int i=0;i<3;i++){
        checks[i]=new QCheckBox(uiText(sites[i].name));
        top->addWidget(checks[i]);
    }
    auto cancel=button(top,uiText("取消选台"));
    auto pick=button(bar,uiText("选直播间"));
    auto label=new NowPlaying;
    label->setTextFormat(Qt::PlainText);
    label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    bar->addWidget(label,1);
    auto primary=new PlayerCombo;
    primary->setFixedWidth(144);
    bar->addWidget(primary);
    auto controls=new QWidget;
    controls->setObjectName("playbackControls");
    auto controlsRow=new QHBoxLayout(controls);
    controlsRow->setContentsMargins(0,0,0,0);
    controlsRow->setSpacing(bar->spacing());
    bar->addWidget(controls);
    auto mute=button(controlsRow,uiText("静音"));
    mute->setObjectName("masterMute");
    auto playback=new PlaybackBar(controlsRow,test);
    auto actions=new QHBoxLayout;
    actions->setSpacing(controlsRow->spacing());
    controlsRow->insertLayout(controlsRow->indexOf(controls->findChild<QWidget*>("volumeGroup"))+1,actions);
    FollowControls *relations[3];
    for(int i=0;i<3;++i){
        auto follow=button(actions,uiText("关注主播"));
        auto club=button(actions,uiText("粉丝团"));
        follow->setFixedHeight(34);club->setFixedHeight(34);
        club->setObjectName("fanClub");
        relations[i]=new FollowControls(follow,club,stage->rooms[i]);
        relations[i]->invalidate=[cat,i]{cat->invalidateFollows(i);};
        QObject::connect(club,&QPushButton::clicked,&window,[&,i]{
            if(stage->rooms[i]->active)gifts->openPanel(true,stage->rooms[i],i,true);
        });
    }
    auto floating=new FullscreenControls(stage,bar,controls,playback,mute);
    fullscreen.setControls(floating);
    auto retry=button(bar,uiText("重试"));
    auto login=button(top,uiText("账号登录"));
    auto identity=test&&!accountCheck&&option!="--test"?nullptr:new Identity(&window,login);
    Identity *secondary[3]={};
    bool checked[3]={};
    auto access=[&](int i,bool allowed){
        checked[i]=true;
        stage->rooms[i]->allowChat(allowed);
        stage->chats[i]->allowChat(allowed);
        stage->bars[i]->compose->setEnabled(allowed);
    };
    for(auto strip:stage->bars)strip->compose->setEnabled(false);
    if(identity)identity->changed=access;
    login->setMaximumWidth(252);
    login->setEnabled(!audit);
    login->setToolTip(efs?uiText("登录会话由当前 Windows 用户的 EFS 保护"):uiText("当前系统不支持 EFS，仅使用 WebView2 默认保护"));

    auto member=button(bar,uiText("开通舰长"));
    member->setObjectName("membership");
    auto giftToggle=button(bar,uiText("礼物"));
    giftToggle->setCheckable(true);
    giftToggle->setObjectName("filter");
    auto chatStyle=button(bar,uiText("网页聊天"));
    chatStyle->setObjectName("filter");
    chatStyle->setFixedHeight(34);
    auto chat=button(bar,uiText("隐藏聊天"));
    chat->setToolTip(uiText("显示或隐藏聊天栏  Ctrl+H"));
    chat->setObjectName("chatToggle");
    auto fit=button(bar,uiText("完整画面"));
    for(auto b:{pick,mute,chat,fit,retry,member,giftToggle})b->setFixedHeight(34);
    fit->setToolTip(uiText("切换等比铺满和完整显示"));
    fit->setCheckable(true);
    fit->setChecked(true);
    mute->setCheckable(true);
    mute->setChecked(accountCheck);
    chat->setCheckable(true);
    chat->setChecked(true);


    int tab=0,lead=0,picker=-1;
    QList<int> enabled;
    Channel last[3];
    bool resume[3]={};
    bool ended[3]={};
    if(!test){
        for(auto id:config.value("layout").toStringList()){
            int i=id.toInt();
            if(i>=0&&i<3&&!enabled.contains(i)){
                last[i].id=config.value("room"+id).toString();
                last[i].title=config.value("title"+id).toString();
                if(!last[i].id.isEmpty())enabled.append(i);
            }
        }
    }
    auto save=[&]{
        if(test)return;
        QStringList ids;
        for(auto i:enabled){
            auto k=QString::number(i);
            ids.append(k);
            config.setValue("room"+k,last[i].id);
            config.setValue("title"+k,last[i].personal?sites[i].name:last[i].title);
        }
        config.setValue("layout",ids);
    };
    if(!test){
        stage->restoreSplits(config.value("split/two",.5).toDouble(),config.value("split/three",.6).toDouble(),config.value("split/rows",.5).toDouble());
        stage->saveSplits=[&]{
            config.setValue("split/two",stage->two);
            config.setValue("split/three",stage->three);
            config.setValue("split/rows",stage->rows);
        };
    }
    bool singleChat=true;
    bool overlayChat=!test&&config.value("chat/overlay",true).toBool();
    auto updateRoomLabel=[&]{
        if(picker>=0)return;
        for(int i:stage->order){
            if(stage->rooms[i]->pictureWarning){
                label->setText(uiText(sites[i].name)+uiText(" · 画面持续偏黑，请选中该直播间并点击「重试」刷新"));
                return;
            }
            if(stage->rooms[i]->audioWarning){
                label->setText(uiText(sites[i].name)+uiText(" · 声音异常，请选中该直播间并点击「重试」刷新"));
                return;
            }
        }
        label->setText(uiText(sites[lead].name)+"   /   "+last[lead].title);
    };
    for(int i=0;i<3;i++)stage->rooms[i]->playbackStatusChanged=updateRoomLabel;
    auto render=[&]{
        const bool multi=tab==3;
        fullscreen.setPlaying(picker<0);
        stage->multi=multi;
        chat->setChecked(multi?stage->bars[lead]->chat->isChecked():singleChat);
        scope->setVisible(!multi||picker>=0);
        searchBox->setVisible(!multi||picker>=0);
        if(picker<0)searchBox->clear();
        auto &order=stage->order;
        order.clear();
        if(picker<0){
            order.append(lead);
            if(multi)for(int i:enabled)if(i!=lead)order.append(i);
        }
        // Stop every unselected stream before loading a directory or opening a room.
        for(int i=0;i<3;i++){
            auto r=stage->rooms[i];
            if(!order.contains(i))r->stop();
            checks[i]->setVisible(multi&&(picker<0||enabled.isEmpty()));
            checks[i]->setChecked(enabled.contains(i)||(enabled.isEmpty()&&picker==i));
            checks[i]->setEnabled(enabled.isEmpty()?picker!=i:enabled.size()>1||!enabled.contains(i));
        }
        cat->setVisible(picker>=0);
        bottom->setVisible(picker<0&&!stage->immersive);
        giftToggle->setVisible(picker<0);
        if(picker>=0)giftToggle->setChecked(false);
        giftToggle->setText(giftToggle->isChecked()?uiText("收起礼物"):uiText("显示礼物"));
        member->setText(QStringList{uiText("开通舰长"),uiText("开通钻粉"),uiText("主播会员")}.at(lead));
        giftToggle->setShortcut(QKeySequence("Ctrl+G"));
        if(!giftToggle->isChecked())gifts->bind(nullptr,-1);
        cancel->setVisible(picker>=0&&((multi&&!enabled.isEmpty())||(!multi&&!ended[tab]&&!last[tab].id.isEmpty())));
        pick->setText(multi?uiText("主画面换房"):uiText("选直播间"));
        primary->clear();
        for(int i:order)primary->addItem(uiText("主画面 · ")+uiText(i==0&&Language::english()?QString("B站"):sites[i].name),i);
        primary->setVisible(order.size()>1);
        stage->arrange();
        if(identity)identity->select(picker>=0?picker:lead);
        else login->setText(uiText(sites[picker>=0?picker:lead].name)+(Language::english()?" · Sign in":"登录"));
        chatStyle->setVisible(!multi&&picker<0);
        chatStyle->setText(overlayChat?uiText("切到网页"):uiText("透明聊天"));
        chatStyle->setToolTip(overlayChat?uiText("切换到平台原生聊天栏"):uiText("切换到画面右侧的透明聊天"));
        chat->setText(chat->isChecked()?uiText("隐藏聊天"):uiText("显示聊天"));
        chat->setShortcut(QKeySequence("Ctrl+H"));
        fit->setVisible(!chat->isChecked()||(!multi&&overlayChat));
        fit->setText(fit->isChecked()?uiText("铺满画面"):uiText("完整画面"));
        mute->setText(multi?(mute->isChecked()?uiText("恢复全部"):uiText("全部静音")):(mute->isChecked()?uiText("取消静音"):uiText("静音")));
        chat->setToolTip(multi?uiText("显示或隐藏主画面聊天栏  Ctrl+H"):uiText("显示或隐藏聊天栏  Ctrl+H"));
        if(picker>=0){
            for(auto control:relations)control->bind(nullptr,-1);
            playback->bind(nullptr,-1);
            cat->browse(picker);
            return;
        }
        cat->cancel();
        updateRoomLabel();
        label->setToolTip(label->text().toHtmlEscaped());
        for(int i:order){
            auto r=stage->rooms[i];
            if(identity&&multi&&i!=lead&&!checked[i]){
                if(!secondary[i]){
                    secondary[i]=new Identity(&window,nullptr);
                    secondary[i]->changed=[&](int j,bool ok){
                        if(!checked[j]&&tab==3&&lead!=j)access(j,ok);
                    };
                }
                if(!secondary[i]->checking())secondary[i]->select(i,true);
            }
            if(!r->active||r->current.id!=last[i].id)r->start(last[i]);
            if(multi&&!stage->immersive)stage->chats[i]->display(stage->bars[i]->chat->isChecked());
            auto strip=stage->bars[i];
            if(multi)strip->sync(mute->isChecked(),lead==i);
            if(stage->immersive){
                r->present(!mute->isChecked()&&(!multi||!strip->mute->isChecked()),fullscreen.chatVisible(i),true,false,true);
                continue;
            }
            const bool visible=multi?strip->chat->isChecked():singleChat;
            r->present(!mute->isChecked()&&(!multi||!strip->mute->isChecked()),visible,lead==i&&(!visible||(!multi&&overlayChat))&&!fit->isChecked(),multi,!multi&&overlayChat);
        }
        for(int i=0;i<3;++i)relations[i]->bind(order.contains(i)?stage->rooms[i]:nullptr,i,multi);
        const int controlled=stage->immersive?floating->platform():lead;
        playback->bind(stage->rooms[controlled],controlled);
        if(giftToggle->isChecked()&&!stage->immersive)gifts->bind(stage->rooms[lead],lead);
    };
    fullscreen.restore=render;
    // Check only restored single rooms. A slow status request never gates playback.
    int restoreToken=0;
    auto checkRestored=[&]{
        const int token=++restoreToken;
        if(tab==3||picker>=0)return;
        const int i=tab;
        auto room=stage->rooms[i];
        const QString id=last[i].id;
        auto w=new QFutureWatcher<int>(&window);
        QElapsedTimer clock;clock.start();
        QObject::connect(w,&QFutureWatcher<int>::finished,&window,[&,token,i,room,id,w,clock,revision=room->revision()]{
            w->deleteLater();
            if(token!=restoreToken||tab!=i||picker>=0||!room->active||
               room->revision()!=revision||room->current.id!=id||w->result()!=0)return;
            OperationLog::write("room.offline",i,clock.elapsed());
            resume[i]=false;ended[i]=true;picker=i;
            cat->preferFollowing(i);
            render();
        });
        static QThreadPool probes;
        w->setFuture(QtConcurrent::run(&probes,[i,id]{return WatchHistory::lookup(i,id);}));
    };
    auto select=[&](int index){
        OperationLog::write(index==3?"view.multi":"view.platform",index);
        tab=index;
        tabs.button(index)->setChecked(true);
        if(tab<3){lead=tab;picker=resume[tab]&&!last[tab].id.isEmpty()?-1:tab;}
        else{
            if(enabled.isEmpty()&&!last[lead].id.isEmpty())enabled.append(lead);
            if(!enabled.isEmpty())lead=enabled.first();
            picker=enabled.isEmpty()?lead:-1;
            save();
        }
        render();
        checkRestored();
    };
    auto include=[&](int i){
        if(enabled.contains(i)){
            if(enabled.size()==1)return;
            enabled.removeOne(i);
            if(lead==i)lead=enabled.first();
        }else if(last[i].id.isEmpty()&&picker<0&&!enabled.isEmpty()){
            auto choice=stage->chooseRoom(i);
            if(!choice.id.isEmpty()){
                last[i]=choice;ended[i]=false;resume[i]=true;enabled.append(i);
            }
        }else if(last[i].id.isEmpty())picker=i;
        else enabled.append(i);
        save();
        render();
    };
    for(int i=0;i<3;i++)QObject::connect(checks[i],&QCheckBox::clicked,[&,i]{include(i);});
    cat->picked=[&](Channel c){
        if(picker<0||!c.live)return;
        last[picker]=c;
        ended[picker]=false;
        resume[picker]=true;
        lead=picker;
        if(tab==3&&!enabled.contains(lead))enabled.append(lead);
        if(tab==3){enabled.removeOne(lead);enabled.prepend(lead);}
        picker=-1;
        save();
        render();
    };
    QObject::connect(&tabs,&QButtonGroup::idClicked,[&](int index){
        const bool same=tab==index;
        select(index);
        if(same&&picker>=0&&cat->viewingFollows()){cat->invalidateFollows(picker);cat->category(-1);}
        if(same&&identity&&!identity->checking())identity->select(picker>=0?picker:lead,true);
    });
    QObject::connect(primary,qOverload<int>(&QComboBox::activated),[&](int index){
        lead=primary->itemData(index).toInt();
        enabled.removeOne(lead);
        enabled.prepend(lead);
        save();render();
    });
    QObject::connect(pick,&QPushButton::clicked,[&]{
        if(tab==3){stage->bars[lead]->change->click();return;}
        resume[lead]=false;picker=lead;render();
    });
    QObject::connect(cancel,&QPushButton::clicked,[&]{if(tab<3)resume[lead]=true;picker=-1;render();checkRestored();});
    QObject::connect(mute,&QPushButton::clicked,render);
    QObject::connect(member,&QPushButton::clicked,[&]{
        if(picker<0)gifts->openPanel(true,stage->rooms[lead],lead);
    });
    QObject::connect(giftToggle,&QPushButton::clicked,render);
    stage->exchange=[&](int a,int b){
        if(tab!=3||picker>=0||!enabled.contains(a)||!enabled.contains(b))return;
        enabled.swapItemsAt(enabled.indexOf(a),enabled.indexOf(b));
        lead=enabled.first();save();render();
    };
    QObject::connect(chatStyle,&QPushButton::clicked,[&]{
        overlayChat=!overlayChat;
        singleChat=true;
        if(!test)config.setValue("chat/overlay",overlayChat);
        render();
    });
    QObject::connect(chat,&QPushButton::clicked,[&](bool on){
        if(tab==3)stage->bars[lead]->chat->setChecked(on);
        else singleChat=on;
        render();
    });
    QObject::connect(fit,&QPushButton::clicked,render);
    for(int i=0;i<3;++i){
        auto strip=stage->bars[i];
        QObject::connect(strip->change,&QPushButton::clicked,[&,i]{
            if(tab!=3||picker>=0||!enabled.contains(i))return;
            auto choice=stage->chooseRoom(i);
            if(choice.id.isEmpty()||choice.id==last[i].id)return;
            if(i==lead){
                giftToggle->setChecked(false);
                gifts->bind(nullptr,-1);
                playback->bind(nullptr,-1);
            }
            last[i]=choice;ended[i]=false;resume[i]=true;
            save();render();
        });
        playback->linkLevel(i,stage->rooms[i],strip->level);
        QObject::connect(strip->chat,&QPushButton::clicked,render);
        QObject::connect(strip->mute,&QPushButton::clicked,render);
        QObject::connect(strip->compose,&QPushButton::clicked,[&,i,strip]{
            if(!strip->chat->isChecked())strip->chat->click();
            stage->chats[i]->compose();
        });
        stage->rooms[i]->chatVisibilityRequested=[&,i](bool visible){
            if(picker>=0)return;
            if(stage->immersive){if(!visible)fullscreen.closeChat(i);return;}
            if(tab!=3&&lead==i&&chat->isChecked()!=visible)chat->click();
        };
    }
    auto menu=new QMenu(&window);
    auto signIn=menu->addAction(headerIcon(Symbol::Account),uiText("登录账号"));
    auto refreshStatus=menu->addAction(headerIcon(Symbol::Refresh),uiText("刷新登录状态"));
    if(!test){
        OperationLog::start();
        QObject::connect(&app,&QApplication::aboutToQuit,[]{OperationLog::write("app.exit");});
        Update::attach(&window,menu);
        attachTray(window,config,menu,[&]{
            window.setWindowTitle(uiText("云上直播  ·  CloudLive  v")+QCoreApplication::applicationVersion()+(efs?QString():uiText("  ·  系统未启用 EFS")));
            for(int i=0;i<3;++i){
                stage->bars[i]->grip->setText("⠿  "+uiText(i==0?QString("B站"):sites[i].name));
                stage->chats[i]->allowChat(stage->rooms[i]->chatAllowed);
                stage->rooms[i]->allowChat(stage->rooms[i]->chatAllowed);
            }
            if(picker<0||cat->query().isEmpty())render();
        });
        auto logs=menu->addAction(uiText("打开日志目录"));
        QObject::connect(logs,&QAction::triggered,[]{QDesktopServices::openUrl(QUrl::fromLocalFile(OperationLog::directory()));});
    }
    menu->addSeparator();
    auto signOut=menu->addAction(headerIcon(Symbol::Exit,QColor("#dd3048")),uiText("退出登录"));
    auto arrow=accountChevron(login,menu);
    arrow->setVisible(identity!=nullptr);
    auto currentSite=[&]{return picker>=0?picker:lead;};
    cat->resetSearch=[&]{searchBox->clear();};
    auto doSearch=[&]{
        auto query=searchBox->text().trimmed();
        if(query.isEmpty()){searchBox->setFocus();return;}
        if(picker<0){picker=lead;render();searchBox->setText(query);}
        cat->search(query,scope->currentIndex());
    };
    QObject::connect(scope,qOverload<int>(&QComboBox::activated),[&](int){
        if(!searchBox->text().trimmed().isEmpty())doSearch();
        else searchBox->setFocus();
    });
    QObject::connect(searchBox,&QLineEdit::returnPressed,doSearch);
    QObject::connect(submit,&QAction::triggered,doSearch);
    QObject::connect(searchBox,&QLineEdit::textEdited,[&](QString text){
        if(text.isEmpty()&&picker>=0&&!cat->query().isEmpty())cat->search({});
    });
    auto openMenu=[&]{
        int i=currentSite();
        signOut->setText(Language::english()?"Sign out of "+uiText(sites[i].name):"退出"+sites[i].name+"登录");
        signOut->setVisible(identity->hasName(i));
        signIn->setVisible(!identity->hasName(i));
        menu->popup(login->mapToGlobal(QPoint(login->width()-menu->sizeHint().width(),login->height()+6)));
    };
    QObject::connect(arrow,&QToolButton::clicked,openMenu);
    auto openAccount=[&]{
        const int site=picker>=0?picker:lead;
        OperationLog::write("login.open",site);
        cat->invalidateFollows(site);
        bool opened=showAccount(&window,site,loginTest,identity);
        if(identity&&!identity->signedIn(site))identity->select(site,true);
        if(picker>=0&&cat->viewingFollows())cat->category(-1);
        if(picker>=0&&cat->viewingHistory())cat->category(-2);
        if(loginTest){
            QFile results("login-test.log");
            if(results.open(QFile::Append))results.write((uiText(sites[site].name)+(opened?" qt-qr-and-panel\n":" missing\n")).toUtf8());
        }else if(opened && picker<0){
            stage->rooms[site]->start(last[site]);
            render();
        }
    };
    QObject::connect(login,&QPushButton::clicked,[&]{
        if(identity&&identity->hasName(currentSite()))openMenu();
        else openAccount();
    });
    QObject::connect(signIn,&QAction::triggered,openAccount);
    QObject::connect(refreshStatus,&QAction::triggered,[&]{
        OperationLog::write("login.refresh",currentSite());
        cat->invalidateFollows(currentSite());
        identity->select(currentSite(),true);
        if(picker>=0&&cat->viewingFollows())cat->category(-1);
    });
    QObject::connect(signOut,&QAction::triggered,[&]{
        const int i=currentSite();
        if(QMessageBox::question(&window,uiText("退出登录"),
            uiText("仅退出云上直播中的")+uiText(sites[i].name)+uiText("账号？其他平台和外部浏览器不受影响。当前平台的页面将重新加载。"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        cat->invalidateFollows(i);
        const bool follows=picker>=0&&cat->viewingFollows();
        const bool history=picker>=0&&cat->viewingHistory();
        if(history)cat->cancel();
        if(follows)cat->cancel();
        if(picker<0){
            gifts->bind(nullptr,-1);
            stage->rooms[i]->stop();
        }
        window.setEnabled(false);
        login->setText(uiText("正在退出…"));
        identity->logout(i,[&,i,follows,history](bool ok){
            OperationLog::write(ok?"logout.done":"logout.failed",i);
            window.setEnabled(true);
            if(picker<0)render();
            else if(follows)cat->category(-1);
            else if(history)cat->category(-2);
            if(!ok)QMessageBox::warning(&window,uiText("退出登录"),uiText("未能确认会话已清除，请刷新登录状态再试。"));
        });
    });
    QObject::connect(retry,&QPushButton::clicked,[&]{stage->rooms[lead]->retry();render();});
    if(playbackCheck){
        overlayChat=true;
        window.setAttribute(Qt::WA_ShowWithoutActivating);
        window.resize(1200,740);
        window.show();
    }else if(test)window.showMaximized();
    else WindowScreen::show(window,config);
    instance.attach(&window);
    if(catalogCheck){
        select(2);
        runCatalogCheck(cat);
        return app.exec();
    }
    if(resumeCheck){
        mute->setChecked(true);
        runResumeCheck(cat,stage->rooms,[&](int i){tabs.button(i)->click();},[&](int i,QString id){
            last[i]=Channel{id,id};resume[i]=true;ended[i]=false;
            if(!enabled.contains(i))enabled.append(i);
        });
        return app.exec();
    }
    if(playbackCheck){
        extern void runPlaybackCheck(Catalog*,Room**,QComboBox*,std::function<void(int)>);
        mute->setChecked(false);
        runPlaybackCheck(cat,stage->rooms,window.findChild<QComboBox*>("quality"),[&](int i){
            if(i==3){
                enabled.clear();
                for(int j=0;j<3;j++)if(!last[j].id.isEmpty())enabled.append(j);
                if(!enabled.isEmpty())select(3);
            }else{
                resume[i]=false;
                tabs.button(i)->click();
            }
        });
        return app.exec();
    }
    if(option=="--identity-check"){
        QDir().mkpath("build");
        QFile f("build/identity-check.log");f.open(QFile::WriteOnly);f.close();
        int step=0,ticks=0;
        QTimer probe;
        QObject::connect(&probe,&QTimer::timeout,&window,[&]{
            const int i=step%3;
            if(!ticks++)identity->select(i,true);
            if(ticks<82&&!identity->matches(i))return;
            QFile out("build/identity-check.log");out.open(QFile::Append);
            out.write(QByteArray::number(i)+" "+(identity->matches(i)?"nickname":login->text().contains(uiText("登录"))?"guest":"unknown")+" "+QByteArray::number(ticks*250)+"ms\n");
            ticks=0;if(++step==6)app.quit();
        });
        probe.start(250);return app.exec();
    }
    if(option!="--soak")select(0);
    if(layoutCheck){
        extern void checkPlayerLayout(Catalog*,std::function<void(int)>);
        mute->setChecked(true);
        checkPlayerLayout(cat,[&](int i){
            if(i==3){enabled.clear();for(int j=0;j<3;j++)if(!last[j].id.isEmpty())enabled.append(j);}
            select(i);
        });
    }else if(option=="--soak")runSoak(&window,cat,stage->rooms,gifts,&tabs,checks,primary,mute);
    else if(option=="--exercise")runExercise(cat,stage->rooms,[&](int i){tabs.button(i)->click();});
    else if(accountCheck){
        extern void runAccountCheck(Catalog*,Room**,Identity*,QComboBox*,std::function<void(int)>);
        runAccountCheck(cat,stage->rooms,identity,window.findChild<QComboBox*>("quality"),[&](int i){tabs.button(i)->click();});
    }else if(loginTest){
        QTimer::singleShot(600,&window,[&]{
            QFile log("login-test.log");
            if(log.open(QFile::WriteOnly))log.close();
            for(int i=0;i<3;i++){
                tabs.button(i)->click();
                login->click();
            }
            app.quit();
        });
    }
    else if(audit)runAudit(cat,stage->rooms,[&](int i){tabs.button(i)->click();},
                     [&](int i){checks[i]->click();});
    else if(test)runSmoke(cat,stage->rooms,[&](int i){tabs.button(i)->click();},
                     [&](int i){checks[i]->click();},chat);
    return app.exec();
}
