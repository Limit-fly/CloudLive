#include "Browser.h"
#include "Scripts.h"
#include "account/LoginPopup.h"
#include <QPointer>
#include <QTimer>

#include <QJsonDocument>
#include <QJsonArray>
#include <qt_windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <QCoreApplication>
#include <vector>
#include <algorithm>
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

struct QWebView::State {
    bool silent=false,gift=false;
    std::vector<ComPtr<ICoreWebView2Frame2>> loginFrames;
    QString loginHost,checkoutHost;
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> view;
};
bool QtWebView::initialize(){
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    return installed();
}
bool QtWebView::installed(){
    LPWSTR version=nullptr;
    const auto result=GetAvailableCoreWebView2BrowserVersionString(nullptr,&version);
    const bool available=SUCCEEDED(result)&&version&&*version;
    CoTaskMemFree(version);
    return available;
}
QWebView::QWebView():d(new State){
    QTimer::singleShot(0,this,&QWebView::init);
}
QWebView::~QWebView(){
    if(d->controller)d->controller->Close();
}
void QWebView::resizeEvent(QResizeEvent*){
    if(!d->controller)return;
    RECT area{};
    GetClientRect(reinterpret_cast<HWND>(winId()),&area);
    if(!d->gift&&!d->checkoutHost.isEmpty() && area.right>0 && area.bottom>0){
        const double w=area.right/devicePixelRatio(),h=area.bottom/devicePixelRatio();
        double zoom=1.0;
        if(d->checkoutHost=="live.bilibili.com")zoom=qBound(.55,qMin(w/510.,h/680.),.88);
        if(d->checkoutHost=="www.douyu.com")zoom=qBound(.46,w/1360.,1.);
        // Keep Lynx at its own 375 x 807 layout instead of shrinking the
        // page to 44% and scaling the checkout frame back up with CSS.
        if(d->checkoutHost=="live.douyin.com")
            zoom=w>800?qBound(.55,w/1540.,1.):qBound(.35,qMin(w/375.,h/807.),1.);
        d->controller->put_ZoomFactor(zoom);
    }
    d->controller->put_Bounds(area);
}
void QWebView::fail(){
    busy=false;
    emit loadingChanged({current,QWebViewLoadingInfo::LoadStatus::Failed});
}
void QWebView::init(){
    QPointer<QWebView> self(this);
    auto path=qEnvironmentVariable("WEBVIEW2_USER_DATA_FOLDER").toStdWString();
    auto result=CreateCoreWebView2EnvironmentWithOptions(nullptr,path.c_str(),nullptr,
      Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
      [self](HRESULT hr,ICoreWebView2Environment* env)->HRESULT{
        if(!self)return S_OK;
        if(FAILED(hr)||!env){self->fail();return S_OK;}
        HRESULT start=env->CreateCoreWebView2Controller(reinterpret_cast<HWND>(self->winId()),
          Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
          [self,environment=ComPtr<ICoreWebView2Environment>(env)](HRESULT hr,ICoreWebView2Controller *controller)->HRESULT{
            if(!self)return S_OK;
            if(FAILED(hr)||!controller){self->fail();return S_OK;}
            self->d->controller=controller;
            auto &view=self->d->view;
            if(FAILED(controller->get_CoreWebView2(&view))){self->fail();return S_OK;}
            ComPtr<ICoreWebView2Settings> base;
            ComPtr<ICoreWebView2Settings4> settings;
            if(SUCCEEDED(view->get_Settings(&base))&&SUCCEEDED(base.As(&settings))){
                settings->put_IsPasswordAutosaveEnabled(FALSE);
                settings->put_IsGeneralAutofillEnabled(FALSE);
            }
            EventRegistrationToken token{};
            // A native WebView has its own keyboard focus, outside Qt shortcuts.
            controller->add_AcceleratorKeyPressed(Callback<ICoreWebView2AcceleratorKeyPressedEventHandler>(
                [self](ICoreWebView2Controller*,ICoreWebView2AcceleratorKeyPressedEventArgs *args)->HRESULT{
                    if(!self||!self->playbackKey)return S_OK;
                    UINT vk=0;
                    COREWEBVIEW2_KEY_EVENT_KIND kind{};
                    COREWEBVIEW2_PHYSICAL_KEY_STATUS status{};
                    args->get_KeyEventKind(&kind);
                    args->get_VirtualKey(&vk);
                    if((kind!=COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN&&kind!=COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN)||
                       (GetKeyState(VK_MENU)&0x8000)||
                       (vk!=VK_ESCAPE&&vk!=VK_F10&&vk!=VK_F11)||
                       (GetKeyState(VK_CONTROL)&0x8000)||(GetKeyState(VK_SHIFT)&0x8000))return S_OK;
                    args->get_PhysicalKeyStatus(&status);
                    if(!status.WasKeyDown&&self->playbackKey(vk==VK_ESCAPE?Qt::Key_Escape:vk==VK_F10?Qt::Key_F10:Qt::Key_F11))
                        args->put_Handled(TRUE);
                    return S_OK;
                }).Get(),&token);
            if(!self->d->checkoutHost.isEmpty()){
                if(self->d->checkoutHost=="live.douyin.com"&&!self->d->gift)
                    view->AddScriptToExecuteOnDocumentCreated(scriptText("walletReceipt").toStdWString().c_str(),nullptr);
                if(self->d->gift){
                    ComPtr<ICoreWebView2Controller2> transparent;
                    if(SUCCEEDED(self->d->controller.As(&transparent)))
                        transparent->put_DefaultBackgroundColor({255,255,255,255});
                }
                if(base){
                    base->put_AreDefaultContextMenusEnabled(FALSE);
                    base->put_AreDevToolsEnabled(FALSE);
                }
                view->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
                    [self](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs* e)->HRESULT{
                        e->put_Handled(TRUE);if(self)emit self->checkoutBlocked();return S_OK;
                    }).Get(),&token);
                view->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
                    [self](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs* e)->HRESULT{
                        LPWSTR uri=nullptr;e->get_Uri(&uri);
                        QUrl url(QString::fromWCharArray(uri));CoTaskMemFree(uri);
                        if(!self||url.scheme()!="https"||url.host()!=self->d->checkoutHost||
                            url.port(443)!=443||url.path()!=self->current.path()){
                            e->put_Cancel(TRUE);if(self)emit self->checkoutBlocked();
                        }
                        return S_OK;
                    }).Get(),&token);

            }
            if(self->d->silent){
                ComPtr<ICoreWebView2_8> media;
                if(SUCCEEDED(view.As(&media)))media->put_IsMuted(TRUE);
            }
            // Keep the room's original gift list request available after media fragments load.
            if(self->d->loginHost.isEmpty())
                view->AddScriptToExecuteOnDocumentCreated(
                    LR"(if(top===window && ['www.douyu.com','live.bilibili.com','live.douyin.com'].includes(location.hostname))performance.setResourceTimingBufferSize(3000))",nullptr);
            if(!self->d->loginHost.isEmpty()){
                if(self->d->loginHost=="www.douyu.com"){
                    ComPtr<ICoreWebView2_4> browser;
                    if(SUCCEEDED(view.As(&browser))){
                        browser->add_FrameCreated(Callback<ICoreWebView2FrameCreatedEventHandler>(
                            [self](ICoreWebView2*,ICoreWebView2FrameCreatedEventArgs *event)->HRESULT{
                                ComPtr<ICoreWebView2Frame> child;
                                ComPtr<ICoreWebView2Frame2> frame;
                                if(self && SUCCEEDED(event->get_Frame(&child)) && SUCCEEDED(child.As(&frame)))
                                    self->d->loginFrames.push_back(frame);
                                return S_OK;
                            }).Get(),&token);
                    }
                }
                if(base){
                    base->put_AreDefaultScriptDialogsEnabled(TRUE);
                    base->put_AreDefaultContextMenusEnabled(FALSE);
                    base->put_AreDevToolsEnabled(FALSE);
                }
                view->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
                    [self](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs *args)->HRESULT{
                        LPWSTR p=nullptr;
                        args->get_Uri(&p);
                        QUrl url(QString::fromWCharArray(p));
                        CoTaskMemFree(p);
                        if(!self || (url!=QUrl("about:blank") && (url.scheme()!="https" ||
                            url.host()!=self->d->loginHost || url.port(443)!=443)))args->put_Cancel(TRUE);else emit self->loginNavigating();
                        return S_OK;
                    }).Get(),&token);
                enableLoginPopups(view.Get(),environment.Get());
                ComPtr<ICoreWebView2_8> media;
                if(SUCCEEDED(view.As(&media)))media->put_IsMuted(TRUE);
            }
            view->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
                [self](ICoreWebView2 *v,ICoreWebView2NavigationCompletedEventArgs *e)->HRESULT{
                    if(!self)return S_OK;
                    BOOL success=FALSE;
                    e->get_IsSuccess(&success);
                    if(!success&&!self->d->loginHost.isEmpty()){
                        COREWEBVIEW2_WEB_ERROR_STATUS status{};
                        e->get_WebErrorStatus(&status);
                        if(status!=COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED){
                            self->busy=false;
                            emit self->loginError(int(status));
                        }
                        return S_OK;
                    }
                    LPWSTR source=nullptr;
                    v->get_Source(&source);
                    QUrl url(QString::fromWCharArray(source));
                    CoTaskMemFree(source);
                    if(!success||url.isEmpty()||(url.scheme()=="about"&&self->current.scheme()=="https"))return S_OK;
                    self->current=url;
                    self->busy=false;
                    emit self->loadingChanged({url,QWebViewLoadingInfo::LoadStatus::Succeeded});
                    return S_OK;
                }).Get(),&token);
            self->resizeEvent(nullptr);
            controller->put_IsVisible(TRUE);
            if(self->current.isValid())self->setUrl(self->current);
            return S_OK;
          }).Get());
        if(FAILED(start))self->fail();
        return S_OK;
      }).Get());
    if(FAILED(result))fail();
}
void QWebView::setUrl(QUrl url){
    current=url;
    busy=true;
    if(d->view&&FAILED(d->view->Navigate(url.toString(QUrl::FullyEncoded).toStdWString().c_str())))fail();
}
void QWebView::reload(){if(d->view)d->view->Reload();}
void QWebView::stop(){busy=false;if(d->view)d->view->Stop();}
void QWebView::setLoginHost(QString host){d->loginHost=host;}
void QWebView::restrictCheckout(QString host,bool gift){d->checkoutHost=host;d->gift=gift;}
void QWebView::muteReader(){d->silent=true;}
bool QWebView::audioActive() const{
    ComPtr<ICoreWebView2_8> media;
    BOOL muted=TRUE,playing=FALSE;
    return d->view&&SUCCEEDED(d->view.As(&media))&&
        SUCCEEDED(media->get_IsMuted(&muted))&&!muted&&
        SUCCEEDED(media->get_IsDocumentPlayingAudio(&playing))&&playing;
}
void QWebView::setMediaMuted(bool muted){
    if(muted==d->silent){
        ComPtr<ICoreWebView2_8> check;
        BOOL actual=FALSE;
        if(!d->view||FAILED(d->view.As(&check))||FAILED(check->get_IsMuted(&actual))||bool(actual)==muted)return;
    }
    d->silent=muted;
    ComPtr<ICoreWebView2_8> media;
    if(d->view&&SUCCEEDED(d->view.As(&media)))media->put_IsMuted(muted);
}
void QWebView::probeLoginControls(const QString &script){
    if(QCoreApplication::arguments().size()!=2 || QCoreApplication::arguments().value(1)!="--login-test")return;
    runLoginScript(script,[this](QString result){emit loginProbeResult(result);});
}
void QWebView::checkLoginQr(int revision){
    if(d->loginHost.isEmpty())return;
    runLoginScript(scriptText("loginQrState"),[this,revision](QString state){
        if(state=="expired"||state=="scanned"||state=="ready"||state=="verifying"||state=="updated"||state=="renewing")
            emit loginQrState(revision,state);
    });
}
void QWebView::runLoginScript(const QString &script,std::function<void(QString)> callback){
    auto report=[self=QPointer<QWebView>(this),callback](QVariant v){
        if(self&&!v.toString().isEmpty())callback(v.toString());
    };
    if(d->loginHost!="www.douyu.com"){runJavaScript(script,report);return;}
    // Douyu hosts its login UI on passport.douyu.com in a separate frame.
    auto &frames=d->loginFrames;
    frames.erase(std::remove_if(frames.begin(),frames.end(),[](const auto &f){
        BOOL destroyed=FALSE;
        return FAILED(f->IsDestroyed(&destroyed))||destroyed;
    }),frames.end());
    for(const auto &frame:frames){
        frame->ExecuteScript(script.toStdWString().c_str(),Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [report](HRESULT hr,LPCWSTR json)->HRESULT{
                if(SUCCEEDED(hr)&&json)
                    report(QJsonDocument::fromJson("["+QString::fromWCharArray(json).toUtf8()+"]").array().at(0).toString());
                return S_OK;
            }).Get());
    }
}
void QWebView::preview(std::function<void(QImage)> done){
    ComPtr<IStream> buffer;
    if(!d->view || FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&buffer))){done({});return;}
    QPointer<QWebView> self(this);
    auto handler=Callback<ICoreWebView2CapturePreviewCompletedHandler>(
        [buffer,self,done](HRESULT hr)->HRESULT{
            if(!self)return S_OK;
            HGLOBAL bytes=nullptr;
            QImage image;
            if(SUCCEEDED(hr)&&SUCCEEDED(GetHGlobalFromStream(buffer.Get(),&bytes))){
                if(auto p=static_cast<const uchar*>(GlobalLock(bytes))){
                    image=QImage::fromData(p,int(GlobalSize(bytes)),"PNG");
                    GlobalUnlock(bytes);
                }
            }
            done(image);
            return S_OK;
        });
    if(FAILED(d->view->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG,buffer.Get(),handler.Get())))done({});
}
void QWebView::runJavaScript(QString code,std::function<void(QVariant)> callback){
    if(!d->view){if(callback)callback({});return;}
    QPointer<QWebView> self(this);
    auto result=d->view->ExecuteScript(code.toStdWString().c_str(),Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
        [self,callback](HRESULT hr,LPCWSTR result)->HRESULT{
            if(!self||!callback)return S_OK;
            QVariant value;
            if(SUCCEEDED(hr)&&result){
                auto data=QJsonDocument::fromJson("["+QString::fromWCharArray(result).toUtf8()+"]");
                value=data.array().at(0).toVariant();
            }
            callback(value);
            return S_OK;
        }).Get());
    if(FAILED(result)&&callback)callback({});
}






// Limit sign-out to one platform in this WebView2 profile. Never read cookie values.
namespace {
using CookieJar=ComPtr<ICoreWebView2CookieManager>;
const QStringList sessionDomains={"bilibili.com","douyu.com","douyin.com"};
using SessionResult=std::function<void(bool)>;
void siteCookies(CookieJar jar,int site,bool remove,SessionResult done){
    auto handler=Callback<ICoreWebView2GetCookiesCompletedHandler>(
        [jar,site,remove,done](HRESULT hr,ICoreWebView2CookieList *list)->HRESULT{
            UINT count=0;
            if(FAILED(hr)||!list||FAILED(list->get_Count(&count))){done(false);return S_OK;}
            const QString root=sessionDomains.at(site);
            bool found=false;
            for(UINT n=0;n<count;n++){
                ComPtr<ICoreWebView2Cookie> cookie;
                LPWSTR raw=nullptr;
                if(FAILED(list->GetValueAtIndex(n,&cookie))||!cookie||FAILED(cookie->get_Domain(&raw))){
                    done(false);return S_OK;
                }
                QString domain=QString::fromWCharArray(raw).toLower();
                CoTaskMemFree(raw);
                if(domain!=root&&!domain.endsWith("."+root))continue;
                found=true;
                if(remove&&FAILED(jar->DeleteCookie(cookie.Get()))){done(false);return S_OK;}
            }
            if(remove)QTimer::singleShot(350,qApp,[jar,site,done]{siteCookies(jar,site,false,done);});
            else done(!found);
            return S_OK;
        });
    if(FAILED(jar->GetCookies(L"",handler.Get())))done(false);
}
}
void QWebView::clearSiteSession(int site,SessionResult done){
    ComPtr<ICoreWebView2_2> view;
    CookieJar jar;
    if(site<0||site>=sessionDomains.size()||!d->view||FAILED(d->view.As(&view))||
       FAILED(view->get_CookieManager(&jar))||!jar){done(false);return;}
    siteCookies(jar,site,true,[guard=QPointer<QWebView>(this),done](bool ok){if(guard)done(ok);});
}

void QWebView::checkSiteLogout(){
    if(QCoreApplication::arguments().value(1)!="--logout-check")return;
    ComPtr<ICoreWebView2_2> view;
    CookieJar jar;
    if(!d->view||FAILED(d->view.As(&view))||FAILED(view->get_CookieManager(&jar))){
        QCoreApplication::exit(70);return;
    }
    for(auto root:sessionDomains){
        for(auto domain:{root,"."+root,"live."+root}){
            ComPtr<ICoreWebView2Cookie> probe;
            if(FAILED(jar->CreateCookie(L"CloudLiveTest",L"synthetic",domain.toStdWString().c_str(),L"/",&probe))||
               FAILED(jar->AddOrUpdateCookie(probe.Get()))){QCoreApplication::exit(71);return;}
        }
    }
    siteCookies(jar,1,false,[this,jar](bool missing){
        if(missing){QCoreApplication::exit(78);return;}
        clearSiteSession(1,[this,jar](bool ok){
            if(!ok){QCoreApplication::exit(72);return;}
            siteCookies(jar,0,false,[this,jar](bool absent){
                if(absent){QCoreApplication::exit(73);return;}
                siteCookies(jar,2,false,[this](bool absent){
                    if(absent){QCoreApplication::exit(74);return;}
                    clearSiteSession(0,[this](bool ok){
                        if(!ok){QCoreApplication::exit(75);return;}
                        clearSiteSession(2,[](bool ok){QCoreApplication::exit(ok?0:76);});
                    });
                });
            });
        });
    });
}
