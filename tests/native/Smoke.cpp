#include "Smoke.h"
#include <QDialog>
#include <QPointer>
#include "playback/Stage.h"
#include <QRegularExpression>
#include <QApplication>
#include <QFile>
#include <memory>
#include <QDateTime>
#include <QTextStream>
#include <QSlider>
#include <QComboBox>
#include <QWheelEvent>
#include <QStandardItemModel>

// Supply three currently offline numeric room IDs and one live Bilibili room.
void runResumeCheck(Catalog *cat,Room **rooms,std::function<void(int)> select,std::function<void(int,QString)> seed){
    const auto ids=qEnvironmentVariable("CLOUDLIVE_CHECK_ROOMS").split(',');
    auto timer=new QTimer(qApp);
    QObject::connect(timer,&QTimer::timeout,cat,[=,step=0,elapsed=QElapsedTimer()]() mutable {
        if(ids.size()!=4||ids.filter(QRegularExpression("^[0-9]{1,20}$")).size()!=4){qApp->exit(2);return;}
        if(step==0){
            QFile log("build/resume-check.log");log.open(QFile::WriteOnly);
            seed(0,ids[0]);select(0);seed(1,ids[1]);select(1);select(3);
            elapsed.start();++step;return;
        }
        if(elapsed.elapsed()>15000){qApp->exit(20+step);return;}
        if(step==1){
            if(elapsed.elapsed()<1700)return;
            if(!rooms[0]->active||!rooms[1]->active||cat->isVisible()){qApp->exit(3);return;}
        }else if(step<=4){
            int i=step-2;
            if(!cat->isVisible()||!cat->viewingFollows()||rooms[i]->active)return;
            select((i+1)%3);select(i);
            if(!cat->isVisible()||!cat->viewingFollows()||rooms[i]->active){qApp->exit(4);return;}
        }else if(!rooms[0]->playing||cat->isVisible()||elapsed.elapsed()<2500)return;
        QFile log("build/resume-check.log");log.open(QFile::Append);
        log.write(QByteArray::number(step)+" ok ms="+QByteArray::number(elapsed.elapsed())+"\n");
        if(step==5){qApp->quit();return;}
        int next=step==4?0:step-1;
        seed(next,ids[step-1]);elapsed.restart();select(next);++step;
    });
    timer->start(80);
}

static void mark(QString phase, Room **rooms){
    QFile f("build/phases.txt");
    if(!f.open(QFile::Append))return;
    QTextStream out(&f);
    out<<QDateTime::currentMSecsSinceEpoch()<<" "<<phase;
    for(int i=0;i<3;i++)out<<" "<<int(rooms[i]->active&&rooms[i]->playing);
    out<<"\n";
}
void runAudit(Catalog *cat,Room **rooms,std::function<void(int)> select,std::function<void(int)> include){
    QFile f("build/phases.txt");
    if(!f.open(QFile::WriteOnly))return;
    mark("catalog-B",rooms);
    auto at=[=](int t,QString name,std::function<void()> action){
        QTimer::singleShot(1000*t,Qt::PreciseTimer,qApp,[=]{
            mark(name,rooms);
            action();
        });
    };
    if(qApp->arguments().contains("--audit-switch")){
        at(1,"catalog-Y",[=]{select(1);});
        at(4,"play-Y",[=]{cat->picked(Channel{"999","斗鱼测试",{}, {}});});
        at(16,"catalog-D",[=]{select(2);});
        at(25,"play-D",[=]{
            auto id=cat->tiles[0]->item.id;
            cat->picked(Channel{id.isEmpty()?"725644733082":id,"抖音测试",{},{}});
        });
        at(43,"switch-from-D",[=]{select(0);});
        at(55,"catalog-D2",[=]{select(2);});
        at(56,"multi-D",[=]{select(3);});
        at(61,"add-Y",[=]{include(1);});
        at(71,"remove-Y",[=]{include(1);});
        at(84,"end",[]{qApp->quit();});
        return;
    }
    for(int i=0;i<3;i++){
        if(i)at(i*26,"catalog-"+QString("BYD").mid(i,1),[=]{select(i);});
        at(10+i*26,"play-"+QString("BYD").mid(i,1),[=]{
            QString id=QStringList{"7734200","6867600","725644733082"}[i];
            if(i==2&&!cat->tiles[0]->item.id.isEmpty())id=cat->tiles[0]->item.id;
            cat->picked(Channel{id,"流量测试 · "+id,{},{}});
        });
    }
    at(78,"multi-D",[=]{select(3);});
    at(80,"multi-DB",[=]{include(0);});
    at(85,"multi-DBY",[=]{include(1);});
    at(103,"remove-B",[=]{include(0);});
    at(116,"remove-Y",[=]{include(1);});
    at(129,"add-B",[=]{include(0);});
    at(142,"remove-D",[=]{include(2);});
    at(155,"leave-multi",[=]{select(1);});
    at(169,"end",[]{qApp->quit();});
}
static void logResult(QString line){
    QFile f("check.log");
    if(f.open(QFile::Append))f.write((line+"\n").toUtf8());
}
void runSmoke(Catalog *cat,Room **rooms,std::function<void(int)> select,std::function<void(int)> include,QPushButton *chat){
    // Optional isolated pass for providers whose menus load after the normal sample.
    bool single=false;
    int site=qEnvironmentVariableIntValue("CLOUDLIVE_TEST_QUALITY",&single);
    const bool webChatCheck=qApp->arguments().contains("--webchat-check");
    if(webChatCheck&&qEnvironmentVariableIsSet("CLOUDLIVE_TEST_TILES")){
        for(int i=0;i<3;++i){
            const auto id=qEnvironmentVariable(QString("CLOUDLIVE_TEST_ROOM_%1").arg(i).toLatin1().constData());
            if(!QRegularExpression("^[0-9]{2,20}$").match(id).hasMatch()){QTimer::singleShot(0,[]{qApp->exit(2);});return;}
            QTimer::singleShot(500+i*700,Qt::PreciseTimer,qApp,[=]{select(i);cat->picked(Channel{id,"测试房间",{},{}});});
        }
        QTimer::singleShot(2900,Qt::PreciseTimer,qApp,[=]{select(3);include(0);include(1);});
        for(int t:{9,14,19}){
            QTimer::singleShot(t*1000,Qt::PreciseTimer,qApp,[=]{
                for(int i=0;i<3;++i){
                    auto r=rooms[i];
                    for(auto w:QApplication::topLevelWidgets()){
                        if(w->objectName()!="followOverlay"||!w->isVisible()||
                            !QRect(r->mapToGlobal(QPoint()),r->size()).contains(w->frameGeometry()))continue;
                        auto button=w->findChild<QPushButton*>();
                        logResult(QString("tile %1 %2 %3 %4").arg(t).arg(i).arg(button->text()).arg(button->isEnabled()));
                    }
                    r->web->runJavaScript(R"JS((()=>{
                       const q=s=>document.querySelector(s);
                       const cols=['#head-info-vm .followed','#head-info-vm .not-yet-follow','[class*="fansClubBox__"]','[class*="firstRowContainer__"] [class*="follow__"]','[class*="followButton__"]','.__leftContainer button','[data-e2e=live-followbutton]'];
                       return JSON.stringify([innerWidth,cols.map(s=>{let e=q(s);return e&&[e.offsetWidth,e.textContent.trim().match(/已关注|关注|粉丝团/)?.[0],e.children.length]})]);
                    })())JS",[t,i](QVariant x){logResult(QString("tileDom %1 %2 ").arg(t).arg(i)+x.toString());});
                }
            });
        }
        QTimer::singleShot(15700,Qt::PreciseTimer,qApp,[=]{chat->window()->showNormal();chat->window()->resize(1200,760);});
        QTimer::singleShot(21000,qApp,&QApplication::quit);return;
    }
    if(webChatCheck&&qEnvironmentVariableIsSet("CLOUDLIVE_TEST_PANELS")){
        // Read-only integration probe. Only navigation buttons are used.
        const auto modes=qEnvironmentVariable("CLOUDLIVE_TEST_PANELS");
        int at=400;
        for(auto mode:modes){
            const bool member=mode=='m';
            const int i=member?2:mode.digitValue();
            if(i<0||i>2)continue;
            const auto id=qEnvironmentVariable(QString("CLOUDLIVE_TEST_ROOM_%1").arg(i).toLatin1().constData());
            if(!QRegularExpression("^[0-9]{2,20}$").match(id).hasMatch())continue;
            QTimer::singleShot(at,Qt::PreciseTimer,qApp,[=]{
                if(!rooms[i]->active){select(i);cat->picked(Channel{id,"测试房间",{},{}});}
            });
            QTimer::singleShot(at+3500,Qt::PreciseTimer,qApp,[=]{
                for(auto b:chat->window()->findChildren<QPushButton*>(member?"membership":"fanClub"))
                    if(b->isVisible()&&rooms[i]->active){b->click();break;}
            });
            for(int offset:{11500,16200})QTimer::singleShot(at+offset,Qt::PreciseTimer,qApp,[=]{
                auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget());
                if(!dlg||dlg->objectName()!="officialDialog"){logResult("panel missing");return;}
                for(auto w:QGuiApplication::allWindows()){
                    auto v=qobject_cast<QWebView*>(w);
                    if(!v||v==rooms[i]->web||v->url().host()!=sites[i].host)continue;
                    const auto tag=QString("panel %1 %2 popup=%3x%4 view=%5x%6 ").arg(mode).arg(offset).arg(dlg->width()).arg(dlg->height()).arg(v->width()).arg(v->height());
                    v->runJavaScript(R"JS((()=>{
                      const f=document.querySelector('iframe[data-club-panel],iframe[data-anchor-detail]');
                      if(!f)return JSON.stringify(['loading',document.readyState,!!window.cloudClub,!!window.cloudMemberState,!!document.querySelector('#chatroom'),[...document.querySelectorAll('.__leftContainer button')].map(e=>[e.offsetWidth,e.textContent.trim().replace(/[^粉丝团点亮灯牌钻石加关注入G+0-9]/g,'').slice(0,15)]),[...document.querySelectorAll('iframe[src^="blob:"]')].map(e=>[e.offsetWidth,e.offsetHeight])]);
                      const d=f.contentDocument,r=f.getBoundingClientRect(),box=e=>{const b=e.getBoundingClientRect();return [String(e.className).slice(0,34),b.x,b.y,b.width,b.height].map(i=>typeof i==='number'?Math.round(i):i)};
                      const blocks=d?[...d.querySelectorAll('body *')].filter(e=>e.offsetWidth>=235&&e.offsetHeight>245).slice(0,9).map(box):[];
                      return JSON.stringify([innerWidth,innerHeight,box(f),!!window.cloudMemberState,document.elementFromPoint(innerWidth/2,innerHeight/2)===f,blocks]);
                    })())JS",[tag](QVariant x){logResult(tag+x.toString());});
                    if(offset==16200&&v->width()<900&&qEnvironmentVariableIsSet("CLOUDLIVE_CAPTURE_PANELS"))v->preview([mode](QImage im){if(!im.isNull())im.save(QString("build/panel-%1.png").arg(mode));});
                }
            });
            QTimer::singleShot(at+17300,Qt::PreciseTimer,qApp,[]{
                auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget());
                if(dlg&&dlg->objectName()=="officialDialog")dlg->reject();
            });
            at+=18000;
        }
        QTimer::singleShot(at,qApp,&QApplication::quit);
        return;
    }
    if(webChatCheck&&qEnvironmentVariableIsSet("CLOUDLIVE_TEST_DOUYIN_FOLD")){
        select(2);
        QTimer::singleShot(7000,[=]{
            auto id=qEnvironmentVariable("CLOUDLIVE_TEST_ROOM_2");
            if(QRegularExpression("^[0-9]{2,20}$").match(id).hasMatch())
                cat->picked(Channel{id,"直播间回归测试",{},{}});
            else cat->tiles[0]->click();
        });
        // Exercise the actual icon, including hits on the SVG path, without typing or sending.
        auto passed=std::make_shared<int>(0);
        for(int n=0;n<6;++n)QTimer::singleShot(15500+n*2400,Qt::PreciseTimer,qApp,[=]{
            const bool fold=n%2==0;
            const QString script=fold?R"JS((()=>{
                const p=document.querySelector('#chatroom[data-cloud-chat]');
                const icon=p?.querySelector('svg path[d^="M12 17.75H4"]');
                if(!icon||!p.querySelector('[contenteditable=true]'))return;
                window.cloudTestEditor=p.querySelector('[contenteditable=true]');
                icon.dispatchEvent(new MouseEvent('click',{bubbles:true,cancelable:true}));
            })())JS":R"JS((()=>{const r=document.querySelector('#cloud-chat-reopen')?.getBoundingClientRect();
                if(r){const b=document.elementFromPoint(r.x+r.width/2,r.y+r.height/2);if(b?.id==='cloud-chat-reopen')b.click();}
            })())JS";
            rooms[2]->web->runJavaScript(script);
            QTimer::singleShot(1750,[=]{
                rooms[2]->web->runJavaScript(R"JS((()=>{
                    const p=document.querySelector('#chatroom[data-cloud-chat]');
                    const handle=document.querySelector('#cloud-chat-reopen'),r=handle?.getBoundingClientRect();
                    const hit=r&&document.elementFromPoint(r.x+r.width/2,r.y+r.height/2)===handle;
                    const e=p?.querySelector('[contenteditable=true]');
                    if(!e||e!==window.cloudTestEditor||p.innerText.includes("已退出直播间"))return 'editor lost';
                    if(p.hasAttribute('data-cloud-below'))return hit?'hidden':'no handle';
                    const plane=[...p.querySelectorAll('i')].find(i=>getComputedStyle(i).maskImage.includes('8RiEQiT8QveawuGqN2pYw'));
                    if(plane&&(getComputedStyle(plane).visibility!=='hidden'||getComputedStyle(plane).pointerEvents!=='none'))return 'plane visible';
                    const send=p.querySelector('#chatInput .webcast-chatroom___send-btn,#chatInput [data-e2e=chat-send],#chatInput button[type=submit]');
                    if(!send||!send.getBoundingClientRect().width||getComputedStyle(send).visibility==='hidden')return 'send missing';
                    e.focus({preventScroll:true});
                    return !handle&&e===document.activeElement&&e.getBoundingClientRect().width>0?'shown':'not editable';
                })())JS",[=](QVariant result){
                    bool ok=chat->isChecked()!=fold&&result.toString()==(fold?"hidden":"shown");
                    if(ok)++*passed;
                    logResult(QString("douyin-fold %1 %2 ok=%3").arg(n).arg(result.toString()).arg(ok));
                });
            });
        });
        QTimer::singleShot(31500,[=]{qApp->exit(*passed==6?0:83);});
        return;
    }
    if(!webChatCheck&&single&&site>=0&&site<3){
        select(site);
        auto q=chat->window()->findChild<QComboBox*>("quality");
        QTimer::singleShot(7000,[=]{cat->tiles[0]->click();});
        QTimer::singleShot(18000,[=]{
            for(int j=q->count()-1;j>=0;--j){
                auto item=static_cast<QStandardItemModel*>(q->model())->item(j);
                if(!q->isEnabled()||!item->isEnabled()||j==q->currentIndex()||!q->itemData(j).isValid())continue;
                auto goal=q->itemData(j).toString();
                q->activated(j);
                QTimer::singleShot(6500,[=]{
                    rooms[site]->web->runJavaScript("[window.cloudControls?.state()[1],window.cloudPlayer?.stat()[1]]",
                        [goal](QVariant value){
                            auto state=value.toList();
                            QFile f("quality-test.log");
                            if(f.open(QFile::WriteOnly))f.write((goal+" / "+state.value(0).toString()+" / "+state.value(1).toString()+"px").toUtf8());
                            qApp->exit(state.value(0).toString()==goal&&state.value(1).toInt()>0?0:32);
                        });
                });
                return;
            }
            qApp->exit(31);
        });
        QTimer::singleShot(30000,[]{qApp->exit(33);});
        return;
    }
    QFile f("check.log");
    if(!f.open(QFile::WriteOnly))return;
    for(int i=0;i<3;i++){
        int at=i*20000;
        if(!webChatCheck)QTimer::singleShot(at+13900,Qt::PreciseTimer,qApp,[=]{
            auto window=chat->window();
            window->findChild<QSlider*>("volume")->setValue(37);
            for(auto b:window->findChildren<QPushButton*>())if(b->text()=="弹幕")b->click();
        });
        if(!webChatCheck)for(int offset:{15800,19300})QTimer::singleShot(at+offset,Qt::PreciseTimer,qApp,[=]{
            auto q=chat->window()->findChild<QComboBox*>("quality");
            rooms[i]->web->runJavaScript(R"JS(JSON.stringify([window.cloudControls?.state(),
                document.querySelector('[data-cloud-video]')?.volume,
                document.querySelector('#cloud-comments')?.childElementCount]))JS",[i,offset](QVariant value){
                logResult(QString("controls %1 %2 ").arg(i).arg(offset)+value.toString());
            });
            if(offset==15800&&q->isEnabled()){
                for(int j=q->count()-1;j>=0;--j){
                    if(!q->itemData(j).isValid()||j==q->currentIndex()||
                       !static_cast<QStandardItemModel*>(q->model())->item(j)->isEnabled())continue;
                    logResult("choose "+q->itemText(j));
                    q->activated(j);
                    break;
                }
            }
        });
        if(i)QTimer::singleShot(at,[=]{select(i);});
        // Only focus an existing editor. Never type or submit a live message.
        for(int delay:{18000,19000})QTimer::singleShot(at+delay,[=]{
            rooms[i]->web->runJavaScript(R"JS((()=>{
                const p=document.querySelector('[data-cloud-chat]:not([data-cloud-below])');
                if(!p)return 'missing';
                const e=[...p.querySelectorAll('textarea.chat-input,.ChatSend-txt,[contenteditable=true],textarea')]
                    .find(n=>n.offsetHeight&&!n.disabled&&!n.readOnly);
                const s=getComputedStyle(p),r=p.getBoundingClientRect();
                const corners=['TopLeft','TopRight','BottomLeft','BottomRight'].every(k=>s['border'+k+'Radius']==='0px');
                const stable=corners&&Math.abs(r.right-innerWidth)<1&&r.top===0&&r.height===innerHeight&&
                    p.clientHeight===p.offsetHeight&&p.clientWidth===p.offsetWidth&&p.scrollLeft===0&&p.scrollTop===0;
                const result=[+stable,r.left,r.width,r.height,+(!!e),+(!!e&&e===document.activeElement),
                    e?.getBoundingClientRect().bottom??0];
                if(e&&e!==document.activeElement)e.focus({preventScroll:true});
                return result.join(' ');
            })())JS",[i,delay](QVariant v){logResult(QString("webchat %1 %2 ").arg(i).arg(delay)+v.toString());});
        });
        QTimer::singleShot(at+15000,chat,&QPushButton::click);
        QTimer::singleShot(at+17000,chat,&QPushButton::click);
        QTimer::singleShot(at+9500,[=]{
            logResult(QString("list %1 count %2 images %3").arg(i).arg(cat->channelCount()).arg(cat->imageCount()));
            auto tile=cat->tiles[0];
            auto first=tile->item.id;
            auto wheel=[&](int dy){
                QPoint p=tile->rect().center();
                QWheelEvent event(p,tile->mapToGlobal(p),QPoint(),QPoint(0,dy),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
                QApplication::sendEvent(tile,&event);
            };
            wheel(-120);
            bool moved=cat->currentPage()==1&&tile->item.id!=first;
            wheel(120);wheel(120);
            logResult(QString("wheel %1 down=%2 back=%3").arg(i).arg(moved).arg(cat->currentPage()==0&&tile->item.id==first));
            const auto room=qEnvironmentVariable(QString("CLOUDLIVE_TEST_ROOM_%1").arg(i).toLatin1().constData());
            if(QRegularExpression("^[0-9]{2,20}$").match(room).hasMatch()){
                if(webChatCheck){
                    auto timing=std::make_shared<QElapsedTimer>();
                    timing->start();
                    auto timer=new QTimer(chat);
                    timer->setInterval(80);
                    QObject::connect(timer,&QTimer::timeout,chat,[=]{
                        auto volume=chat->window()->findChild<QWidget*>("volumeGroup");
                        for(auto b:chat->window()->findChildren<QPushButton*>()){
                            if(!b->isVisible()||!b->isEnabled()||
                                (b->text()!="关注主播"&&b->text()!="取消关注"))continue;
                            const auto dx=b->mapToGlobal(QPoint()).x()-volume->mapToGlobal(QPoint(volume->width(),0)).x();
                            logResult(QString("relation %1 time=%2 dx=%3").arg(i).arg(timing->elapsed()).arg(dx));
                            timer->stop();break;
                        }
                        if(timing->elapsed()>9300)timer->stop();
                        if(!timer->isActive())timer->deleteLater();
                    });
                    timer->start();
                }
                logResult("room "+room);
                cat->picked(Channel{room,"直播间回归测试",{},{}});
            }else{
                logResult("room "+cat->tiles[0]->item.id);
                cat->tiles[0]->click();
            }
        });
    }
    QTimer::singleShot(60500,[=]{select(3);});
    QTimer::singleShot(74500,chat,&QPushButton::click);
    QTimer::singleShot(78000,chat,&QPushButton::click);
    QTimer::singleShot(63000,[=]{include(0);});
    QTimer::singleShot(72000,[=]{include(1);});
    QTimer::singleShot(89000,[=]{include(0);});
    QTimer::singleShot(92000,[=]{include(1);});
    QTimer::singleShot(95000,[=]{
        select(0);
        for(auto b:chat->window()->findChildren<QPushButton*>())
            if(b->text()=="选直播间"&&b->isVisible())b->click();
    });
    for(int t:{16,18,28,36,38,48,56,58,62,71,76,82,87,91,94,98}){
        QTimer::singleShot(t*1000,[=]{
            if(webChatCheck&&(t==18||t==38||t==58||t==71||t==82||t==98)){
                int count=0,matched=0,buttons=0;
                for(auto w:QApplication::topLevelWidgets()){
                    if(w->objectName()!="followOverlay"||!w->isVisible())continue;
                    count++;
                    for(int i=0;i<3;i++){
                        auto r=rooms[i];
                        if(r->active&&QRect(r->mapToGlobal(QPoint()),r->size()).contains(w->frameGeometry()))matched++;
                    }
                    for(auto b:w->findChildren<QPushButton*>())if(b->isEnabled()&&b->isVisible())buttons++;
                    if(t==82&&count==1&&qEnvironmentVariableIsSet("CLOUDLIVE_CAPTURE_PANELS"))w->grab().save("build/overlay-check.png");
                }
                if(t==18&&qEnvironmentVariableIsSet("CLOUDLIVE_CAPTURE_PANELS"))chat->window()->findChild<QWidget*>("transport")->grab().save("build/bar-check.png");
                logResult(QString("overlays %1 count=%2 anchored=%3 buttons=%4").arg(t).arg(count).arg(matched).arg(buttons));
            }
            if(t==16||t==36||t==56||t==76)
                logResult(QString("restore %1 visible=%2").arg(t).arg(chat->isVisible()&&chat->isEnabled()&&chat->text()=="显示聊天"));
            if(t==48&&cat->isVisible())cat->reader->runJavaScript(
                "JSON.stringify([location.origin==='https://live.douyin.com',Array.from(document.querySelectorAll('video,audio')).filter(e=>!e.paused).length])",
                [](QVariant v){logResult("foreground-directory 48 "+v.toString());});
            cat->reader->runJavaScript("JSON.stringify([location.href==='about:blank',performance.getEntriesByType('resource').length])",[t](QVariant v){
                logResult(QString("catalog %1 ").arg(t)+v.toString());
            });
            for(int i=0;i<3;i++){
                auto stage=static_cast<Stage*>(rooms[i]->parentWidget());
                auto dock=stage->chats[i];
                logResult(QString("dock %1 %2 visible=%3 overlap=%4").arg(t).arg(i).arg(dock->isVisible())
                    .arg(dock->isVisible()&&dock->geometry().intersects(rooms[i]->geometry())));
                auto prefix=QString("%1 %2 ").arg(t).arg(i);
                rooms[i]->web->runJavaScript(R"JS(JSON.stringify([
                    location.hostname,window.cloudPlayer?.stat()?.slice(0,7),window.cloudChat?.stat(),
                    document.querySelectorAll('video,audio').length,location.href==='about:blank',
                    performance.getEntriesByType('resource').length,innerWidth
                ]))JS",[prefix](QVariant v){logResult(prefix+v.toString());});
            }
        });
    }
    QTimer::singleShot(100000,qApp,&QApplication::quit);
}

// Isolated manual-pause and stalled decoder checks. No account or checkout actions.
void runExercise(Catalog *cat,Room **rooms,std::function<void(int)> select){
    QFile out("build/exercise.log");out.open(QFile::WriteOnly);out.close();
    auto log=[](QString s){QFile f("build/exercise.log");if(f.open(QFile::Append))f.write((s+"\n").toUtf8());};
    auto at=[](int ms,std::function<void()> fn){QTimer::singleShot(ms,Qt::PreciseTimer,qApp,fn);};
    auto button=[=](QString title){
        for(auto b:cat->findChildren<QPushButton*>())if(b->isVisible()&&b->text()==title&&b->isEnabled()){
            b->click();log("clicked "+title);return;
        }
        log("missing "+title);
    };
    auto r=rooms[0];
    at(5500,[=]{cat->tiles[0]->click();});
    at(6000,[=]{cat->window()->grab().scaledToWidth(800,Qt::SmoothTransformation).save("build/loading.png");});
    auto pause=[=]{r->web->runJavaScript("document.querySelector('video[data-cloud-video]')?.click()");};
    auto sample=[=](QString phase){
        const int generation=r->revision();
        r->web->runJavaScript("[window.cloudPlayer?.pausedByUser(),window.cloudPlayer?.stat()[3]]",[=](QVariant v){
            log(phase+QString(" revision=%1 paused=%2 frames=%3").arg(generation).arg(v.toList().value(0).toBool()).arg(v.toList().value(1).toInt()));
        });
    };
    at(14500,pause);
    at(15500,[=]{sample("pause");});
    at(28000,[=]{sample("held");});
    at(29000,pause);
    at(33000,[=]{
        sample("resumed");
        // Freeze only the observation in the test document. Media and network remain untouched.
        r->web->runJavaScript("(()=>{const p=window.cloudPlayer;if(!p)return;const stat=p.stat,n=stat()[3];p.stat=()=>{const s=stat();s[3]=n;return s}})()");
    });
    at(53000,[=]{sample("recovered");});
    at(56000,[=]{sample("progress");});
    int base=57000;
    for(int i=0;i<3;++i){
        at(base,[=]{
            if(i)select(i);
            else for(auto b:cat->window()->findChildren<QPushButton*>())if(b->text()=="选直播间"&&b->isVisible())b->click();
        });
        at(base+7600,[=]{button("下一页");button("上一页");button("刷新列表");});
        base+=9000;
        auto choices=categories(i);
        for(int j=1;j<choices.size();++j){
            at(base,[=]{button(choices[j].name);});
            base+=900;
        }
        at(base,[=]{button("关注");});base+=1300;
        at(base,[=]{button(choices.first().name);});base+=1000;
    }
    at(base,[=]{log("done");qApp->quit();});
}


// Only the isolated test profile is used. Grab native controls, not account pages.
void checkPlayerLayout(Catalog *cat,std::function<void(int)> select){
    auto window=cat->window();
    auto sample=[window](QString name){
        window->grab().scaledToWidth(1150,Qt::SmoothTransformation).save("build/view-"+name+".png");
    };
    QTimer::singleShot(800,window,[=]{
        if(!cat->viewingFollows()){qApp->exit(61);return;}
        sample("following");
        cat->category(0);
    });
    for(int i=0;i<3;++i){
        if(i)QTimer::singleShot(i*11000,window,[=]{
            select(i);
            if(!cat->viewingFollows()){qApp->exit(62);return;}
            cat->category(0);
        });
        QTimer::singleShot(i*11000+7600,window,[=]{
            if(!cat->channelCount()){qApp->exit(64+i);return;}
            cat->tiles[0]->click();
        });
    }
    QTimer::singleShot(9700,window,[=]{sample("single");});
    QTimer::singleShot(32000,window,[=]{select(3);});
    QTimer::singleShot(37000,window,[=]{sample("multi");qApp->quit();});
}

void runCatalogCheck(Catalog *cat){
    auto timer=new QTimer(cat);
    QObject::connect(timer,&QTimer::timeout,cat,[=,step=0,clock=QElapsedTimer()]() mutable{
        if(!clock.isValid()){
            QFile out("build/catalog-check.log");out.open(QFile::WriteOnly);
            clock.start();
        }
        if(clock.elapsed()>22000){qApp->exit(100+step);return;}
        if(cat->channelCount()<46){
            if(cat->next->isEnabled()&&cat->channelCount())cat->next->click();
            return;
        }
        if(cat->imageCount()<10&&clock.elapsed()<18000)return;
        QFile out("build/catalog-check.log");out.open(QFile::Append);
        out.write(QByteArray::number(step)+" rooms="+QByteArray::number(cat->channelCount())+
                  " ms="+QByteArray::number(clock.elapsed())+"\n");
        if(step<2){
            cat->window()->grab().scaledToWidth(1150,Qt::SmoothTransformation).save("build/directory-"+QString::number(step)+".png");
            cat->category(++step);clock.restart();return;
        }
        const auto sample=cat->tiles[0]->item;
        for(int mode:{1,2}){
            auto word=mode==1?sample.title:sample.author;
            clock.restart();
            cat->search(word,mode);
            if(word.isEmpty()||!cat->channelCount()){qApp->exit(105+mode);return;}
            for(auto tile:cat->tiles)
                if(!tile->item.id.isEmpty()&&!(mode==1?tile->item.title:tile->item.author).contains(word,Qt::CaseInsensitive)){
                    qApp->exit(110+mode);return;
                }
            out.write("scope="+QByteArray::number(mode)+" ms="+QByteArray::number(clock.elapsed())+"\n");
        }
        qApp->quit();
    });
    timer->start(400);
}
