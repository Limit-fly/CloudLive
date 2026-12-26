#include "ui/Language.h"
#include "LoginPopup.h"
#include <QApplication>
#include <QDialog>
#include <QPointer>
#include <QUrl>
#include <QScreen>
#include <QRegularExpression>
#include <qt_windows.h>
#include <wrl.h>
#include <WebView2.h>

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

namespace {
bool authUrl(const QUrl &url){
    if(url==QUrl("about:blank"))return true;
    if(url.scheme()!="https"||url.port(443)!=443||!url.userInfo().isEmpty())return false;
    const QStringList hosts={"open.weixin.qq.com","graph.qq.com","xui.ptlogin2.qq.com",
        "ssl.ptlogin2.qq.com","oauth.open.weibo.com","api.weibo.com","passport.weibo.com",
        "passport.douyu.com","passport.bilibili.com","passport.douyin.com","sso.douyin.com",
        "security.bilibili.com","verify.zijieapi.com","t.captcha.qq.com","captcha.gtimg.com",
        "open.douyin.com","accounts.google.com","appleid.apple.com","auth.alipay.com"};
    if(hosts.contains(url.host()))return true;
    return QStringList{"www.douyu.com","live.douyin.com","live.bilibili.com"}.contains(url.host())
        && url.path().contains(QRegularExpression("(^|/)(oauth|callback|login|passport|verify)(/|$)",QRegularExpression::CaseInsensitiveOption));
}

class Authorization : public QDialog {
public:
    ComPtr<ICoreWebView2Controller> controller;
    explicit Authorization(QWidget *owner):QDialog(owner){
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowModality(Qt::WindowModal);
        setWindowTitle(uiText("第三方登录验证"));
        resize(QSize(800,640).boundedTo(screen()->availableGeometry().size()-QSize(60,90)));
    }
    ~Authorization(){if(controller)controller->Close();}
    void resizeEvent(QResizeEvent*)override{fit();}
    void fit(){
        RECT r{};
        if(controller && GetClientRect(reinterpret_cast<HWND>(winId()),&r))controller->put_Bounds(r);
    }
};
}
void enableLoginPopups(ICoreWebView2 *view,ICoreWebView2Environment *env){
    EventRegistrationToken token{};
    view->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
        [environment=ComPtr<ICoreWebView2Environment>(env)](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs *args)->HRESULT{
            args->put_Handled(TRUE);
            BOOL initiated=FALSE;
            args->get_IsUserInitiated(&initiated);
            LPWSTR p=nullptr;
            args->get_Uri(&p);
            QUrl url(QString::fromWCharArray(p));
            CoTaskMemFree(p);
            auto owner=QApplication::activeModalWidget();
            if(!initiated||!owner||(!url.isEmpty()&&!authUrl(url)))return S_OK;
            ComPtr<ICoreWebView2Deferral> deferral;
            if(FAILED(args->GetDeferral(&deferral)))return S_OK;
            QPointer<Authorization> popup=new Authorization(owner);
            auto request=ComPtr<ICoreWebView2NewWindowRequestedEventArgs>(args);
            auto result=environment->CreateCoreWebView2Controller(reinterpret_cast<HWND>(popup->winId()),
              Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                [popup,request,deferral](HRESULT hr,ICoreWebView2Controller *controller)->HRESULT{
                    ComPtr<ICoreWebView2> child;
                    if(!popup||FAILED(hr)||!controller||FAILED(controller->get_CoreWebView2(&child))){
                        if(popup)popup->deleteLater();
                        return deferral->Complete();
                    }
                    popup->controller=controller;
                    popup->fit();
                    ComPtr<ICoreWebView2Settings> base;
                    ComPtr<ICoreWebView2Settings4> settings;
                    if(SUCCEEDED(child->get_Settings(&base))&&SUCCEEDED(base.As(&settings))){
                        settings->put_IsPasswordAutosaveEnabled(FALSE);
                        settings->put_IsGeneralAutofillEnabled(FALSE);
                    }
                    EventRegistrationToken key{};
                    child->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
                        [popup](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs *e)->HRESULT{
                            LPWSTR address=nullptr;
                            e->get_Uri(&address);
                            QUrl target(QString::fromWCharArray(address));
                            CoTaskMemFree(address);
                            if(!popup||!authUrl(target))return e->put_Cancel(TRUE);
                            if(!target.host().isEmpty()){
                                popup->setWindowTitle(uiText("登录验证 · ")+target.host());
                                popup->show();
                            }
                            return S_OK;
                        }).Get(),&key);
                    child->add_WindowCloseRequested(Callback<ICoreWebView2WindowCloseRequestedEventHandler>(
                        [popup](ICoreWebView2*,IUnknown*)->HRESULT{if(popup)popup->close();return S_OK;}
                    ).Get(),&key);
                    child->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
                        [](ICoreWebView2*,ICoreWebView2NewWindowRequestedEventArgs *e)->HRESULT{return e->put_Handled(TRUE);}
                    ).Get(),&key);
                    if(FAILED(request->put_NewWindow(child.Get())))popup->deleteLater();
                    return deferral->Complete();
                }).Get());
            if(FAILED(result)){popup->deleteLater();deferral->Complete();}
            return S_OK;
        }).Get(),&token);
}
