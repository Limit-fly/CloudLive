#pragma once
#include <QWindow>
#include <QImage>
#include <QUrl>
#include <QVariant>
#include <functional>
#include <memory>
namespace QtWebView {bool initialize(); bool installed();}
struct QWebViewLoadingInfo {
    enum class LoadStatus{Failed,Succeeded};
    QUrl address;
    LoadStatus result;
    QUrl url()const{return address;}
    LoadStatus status()const{return result;}
};
class QWebView:public QWindow{
    Q_OBJECT
public:
    QWebView();
    ~QWebView() override;
    std::function<bool(int)> playbackKey;
    void setUrl(QUrl);
    void reload();
    void stop();
    bool isLoading()const{return busy;}
    QUrl url()const{return current;}
    void runJavaScript(QString,std::function<void(QVariant)> cb={});
    void preview(std::function<void(QImage)>);
    void setLoginHost(QString);
    void muteReader();
    void setMediaMuted(bool muted);
    bool audioActive() const;
    void clearSiteSession(int site,std::function<void(bool)> done);
    void checkSiteLogout();
    void restrictCheckout(QString,bool gift=false);
    void probeLoginControls(const QString &script);
    void checkLoginQr(int revision);
signals:
    void checkoutBlocked();
    void loginNavigating();
    void loginError(int status);
    void loginProbeResult(QString result);
    void loginQrState(int revision,QString state);
    void loadingChanged(const QWebViewLoadingInfo &);
private:
    struct State;
    std::unique_ptr<State> d;
    QUrl current;
    bool busy=false;
    void init();
    void runLoginScript(const QString &script,std::function<void(QString)> report);
    void fail();
    void resizeEvent(QResizeEvent*)override;
};
