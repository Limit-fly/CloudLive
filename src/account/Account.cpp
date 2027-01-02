#include "ui/Language.h"
#include "platforms/Platform.h"
#include "browser/Browser.h"
#include "browser/Scripts.h"
#include "Account.h"
#include "Identity.h"
#include "core/OperationLog.h"

#include "LoginQr.h"
#include <QDialog>
#include <QLabel>
#include <QBoxLayout>
#include <QPushButton>
#include <QApplication>
#include <QScreen>
#include <QFile>
#include <QRegularExpression>
#include <QElapsedTimer>

bool showAccount(QWidget *parent,int platform,bool test,Identity *identity){
    QDialog dialog(parent);
    const auto site=sites[platform];
    dialog.setWindowTitle(uiText(site.name)+uiText(" · 登录"));
    auto layout=new QVBoxLayout(&dialog);
    layout->setContentsMargins(18,14,18,14);
    auto top=new QHBoxLayout;
    layout->addLayout(top);
    auto title=new QLabel(uiText(site.name)+(Language::english()?" · Sign in":"登录"));
    title->setObjectName("loginTitle");
    top->addWidget(title);
    top->addStretch();
    auto mode=new QPushButton(uiText("全部登录方式"));
    top->addWidget(mode);
    auto area=new QWidget;
    layout->addWidget(area,1);
    auto code=new QLabel(area);
    code->setAlignment(Qt::AlignCenter);
    code->setObjectName("loginQr");
    auto hint=new QLabel;
    hint->setAlignment(Qt::AlignCenter);
    hint->setObjectName("loginHint");
    layout->addWidget(hint);
    auto buttons=new QHBoxLayout;
    layout->addLayout(buttons);
    auto retry=new QPushButton(uiText("重新加载"));
    auto done=new QPushButton(uiText("刷新登录状态"));
    done->setObjectName("accent");
    buttons->addWidget(retry);
    buttons->addWidget(done);
    auto security=new QLabel(qApp->property("efsEnabled").toBool()?uiText("登录会话已启用 Windows EFS 加密"):uiText("未启用 EFS，请勿在共享设备登录"));
    security->setAlignment(Qt::AlignCenter);
    layout->addWidget(security);
    for(auto b:{mode,retry,done})b->setAutoDefault(false);

    auto web=new QWebView;
    web->setLoginHost(site.host);
    area->setAttribute(Qt::WA_NativeWindow);
    auto surface=QWidget::createWindowContainer(web,area);
    const auto screen=parent->screen()->availableGeometry();
    const QSize full(qBound(680,screen.width()-80,1040),qBound(390,screen.height()-225,620));
    const auto path=QStringList{"p/eden/area-tags?parentAreaId=2","directory/all","categorynew/4_103"}[platform];
    const auto url=site.resolve().resolved(QUrl(path));
    QTimer poll;
    int probes=0;
    bool qrSeen=false;
    auto record=[&](QString status){
        if(!test)return;
        QFile file("login-test.log");
        if(file.open(QFile::Append))file.write((site.name+" "+status+"\n").toUtf8());
    };
    QObject::connect(web,&QWebView::loginProbeResult,&dialog,[&](QString result){
        if(result.size()<256 && result.contains(QRegularExpression("^[a-z,-]+$")))record(result);
    });
    int tries=0,epoch=0,missing=0;
    bool clicked=false,pending=false,shown=false,all=false,ready=false;
    QElapsedTimer qrAge,lastRefresh;
    int failures=0;
    bool waitingPhone=false,refreshing=false,expired=false;
    auto park=[&]{surface->setGeometry(-1500,0,full.width(),full.height());};
    auto display=[&](bool expanded){
        all=expanded;
        mode->setText(all?uiText("仅扫码"):uiText("全部登录方式"));
        area->setFixedSize(all?full:QSize(350,260));
        code->setGeometry(area->rect());
        layout->activate();
        dialog.setFixedSize(layout->sizeHint());
        dialog.move(screen.center()-dialog.rect().center());
        if(all&&ready){
            surface->setGeometry(area->rect());
            hint->setText(uiText("请完成平台验证，登录成功后窗口会自动关闭"));
        }else park();
    };
    auto reset=[&]{
        ++epoch;
        waitingPhone=expired=false;
        qrAge.invalidate();
        tries=missing=0;clicked=pending=shown=ready=false;
        done->setEnabled(false);
        code->setText(all?uiText("正在加载登录选项…"):uiText("正在获取二维码…"));
        hint->setText(uiText("请稍候"));
        park();
        web->setUrl(url);
        poll.start(550);
    };
    QObject::connect(mode,&QPushButton::clicked,&dialog,[&]{
        bool reuse=!all && ready && poll.isActive();
        if(!reuse)ready=false;
        display(!all);
        if(!reuse)reset();
        else done->setEnabled(true);
    });
    auto verify=[&]{
        if(test||!identity)return;
        if(identity->signedIn(platform)){dialog.accept();return;}
        done->setEnabled(false);
        hint->setText(uiText("正在更新登录状态…"));
        identity->select(platform,true);
        OperationLog::write("login.verify",platform);
    };
    QObject::connect(done,&QPushButton::clicked,&dialog,verify);
    QObject::connect(retry,&QPushButton::clicked,&dialog,[&]{
        failures=0;refreshing=false;reset();
    });
    QObject::connect(web,&QWebView::loginError,&dialog,[&](int status){
        ++epoch;
        poll.stop();
        ready=false;
        park();
        done->setEnabled(false);
        record("navigation-error "+QString::number(status));
        if(!shown&&!all&&!waitingPhone&&failures<2&&(status==7||status==9||status==13)){
            code->setText(uiText("连接失败，正在自动重试…"));
            QTimer::singleShot(1500*(++failures),&dialog,[&,version=epoch]{
                if(version==epoch&&!all&&!shown)reset();
            });
            return;
        }
        code->setText(status==7?uiText("连接超时"):status==13?uiText("域名解析失败"):
            status>0&&status<=5?uiText("证书验证失败"):uiText("无法连接登录服务"));
        hint->setText(QString(uiText("请检查网络及系统代理后重新加载（%1）")).arg(status));
        if(test)QTimer::singleShot(100,&dialog,&QDialog::reject);
    });
    QObject::connect(web,&QWebView::loginNavigating,&dialog,[&]{
        ++epoch;pending=ready=false;
        park();
        code->setText(uiText("正在更新登录状态…"));
    });
    QObject::connect(web,&QWebView::loginQrState,&dialog,[&](int revision,const QString &state){
        if(revision!=epoch||!poll.isActive()||all||!ready)return;
        if(state=="scanned"||state=="verifying"){
            if(!waitingPhone){
                waitingPhone=true;
                ++epoch;pending=false;
                code->setText(uiText(state=="scanned"?"请在手机上确认登录":"正在核对扫码状态…"));
                hint->setText(uiText("正在更新登录状态…"));
            }
            return;
        }
        if(state=="expired"||state=="renewing"){
            if(!expired){
                ++epoch;pending=false;expired=refreshing=true;
                code->setText(uiText("二维码已过期，正在自动刷新…"));
                hint->setText(uiText("请稍候"));
                OperationLog::write("login.qr_expired",platform,qrAge.isValid()?qrAge.elapsed():-1);
            }
            // Prefer the site's own refresh. A stuck prompt can reload only
            // the QR-only page, never the expanded form or a challenge.
            if(state=="expired"&&(!lastRefresh.isValid()||lastRefresh.elapsed()>15000)){
                lastRefresh.start();
                reset();
            }
            return;
        }
        if(state=="updated"||expired||waitingPhone){
            ++epoch;pending=waitingPhone=expired=false;
            refreshing=true;
            code->setText(uiText("二维码正在更新…"));
            hint->setText(uiText("请稍候"));
            tries=0;
        }
    });
    QObject::connect(&poll,&QTimer::timeout,&dialog,[&]{
        if(!shown && ++tries>55){
            poll.stop();
            park();
            code->setText(web->isLoading()?uiText("登录页面连接超时"):uiText("未获取到登录选项"));
            hint->setText(web->isLoading()?uiText("请检查网络及系统代理后重新加载"):uiText("可能已登录或平台暂不可用，请重新加载"));
            record(web->isLoading()?"load-timeout":"panel-timeout");
            return;
        }
        if((platform==1 && web->isLoading() && tries<10)||pending||web->url().host()!=site.host)return;
        web->runJavaScript(scriptText("webTheme")+";"+scriptText("login").arg(!shown&&(!clicked||tries==12||tries==20)?"true":"false"),
            [&,version=epoch](QVariant result){
                if(version!=epoch||!poll.isActive())return;
                if(result.toString()=="clicked")clicked=true;
                auto box=result.toList();
                if(box.size()!=6){
                    if(shown&&++missing>=3){
                        poll.stop();park();ready=false;
                        code->setText(uiText("登录面板已关闭"));
                        verify();
                    }
                    return;
                }
                missing=0;
                if(!ready){
                    ready=true;
                    record(box[4].toBool()?"verification-overlay":"panel-found");
                    if(all)display(true);
                }
                if(box[4].toBool()&&!all)display(true);
                if(!box[4].toBool())web->checkLoginQr(epoch);
                if(all){
                    shown=true;
                    done->setEnabled(true);
                    if(test && box[5].toBool() && surface->isVisible() && surface->geometry()==area->rect()){
                        ++probes;
                        if(probes==1||probes==4||probes==7||probes==10||probes==13)
                            web->probeLoginControls(scriptText("loginProbe").arg(probes==4||probes==10?0:probes==7?1:2));
                        if(probes==15){
                            if(qrSeen)dialog.accept();else dialog.reject();
                        }
                    }
                    return;
                }
                if(pending||waitingPhone||expired||(shown&&!refreshing&&++tries%6))return;
                pending=true;
                QRectF rect(box[0].toDouble(),box[1].toDouble(),box[2].toDouble(),box[3].toDouble());
                web->preview([&,rect,version](QImage frame){
                    if(version!=epoch||!poll.isActive())return;
                    pending=false;
                    if(all||waitingPhone||expired)return;
                    auto qr=loginQr(frame,rect);
                    if(qr.isNull()){
                        if(shown&&!refreshing)code->setText(uiText("正在核对扫码状态…"));
                        return;
                    }
                    if(!shown||refreshing){
                        OperationLog::write(refreshing?"login.qr_renewed":"login.qr_ready",platform);
                        qrAge.start();failures=0;refreshing=false;
                        if(!test)poll.setInterval(320);
                    }
                    shown=true;
                    code->setPixmap(QPixmap::fromImage(qr.scaled(208,208,Qt::KeepAspectRatio,Qt::FastTransformation)));
                    hint->setText(uiText("用")+uiText(site.name)+uiText("扫码，登录成功后窗口自动关闭"));
                    done->setEnabled(true);
                    if(test){qrSeen=true;record("qr-ready");mode->click();}
                });
            });
    });
    if(test)QTimer::singleShot(43500,&dialog,[&]{record("test-timeout");dialog.reject();});
    display(false);
    QTimer::singleShot(100,&dialog,reset);
    QTimer detect;
    if(identity&&!test){
        // The active dialog consumes the fresh result without waiting for another poll.
        QObject::connect(identity,&Identity::loginConfirmed,&dialog,[&](int siteIndex){
            if(siteIndex!=platform||!identity->signedIn(platform))return;
            detect.stop();
            poll.stop();
            ++epoch;
            OperationLog::write("login.auto_close",platform);
            dialog.accept();
        });
        QObject::connect(&detect,&QTimer::timeout,&dialog,[&]{
            if(!identity->checking()){
                if(shown)done->setEnabled(true);
                if(shown&&!poll.isActive()){
                    hint->setText(uiText("仍未确认登录，请稍候或重新加载"));
                }
                identity->select(platform,true);
            }
        });
        detect.start(platform==2?900:1800);
    }
    bool ok=dialog.exec()==QDialog::Accepted;
    poll.stop();
    web->stop();
    delete surface;
    return ok;
}
