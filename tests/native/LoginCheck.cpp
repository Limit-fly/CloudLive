#include "browser/Scripts.h"
#include "playback/Room.h"
#include <QApplication>
#include <QTimer>
#include <memory>

// Offline, isolated test of the real layout filter. No site or credentials involved.
int checkLoginLayout(){
    auto web=new QWebView;
    web->setLoginHost("local.invalid");
    std::unique_ptr<QWidget> host(QWidget::createWindowContainer(web));
    host->resize(960,600);
    host->show();
    QObject::connect(web,&QWebView::loadingChanged,host.get(),[web](const QWebViewLoadingInfo &info){
        if(info.url()!=QUrl("about:blank"))return;
        auto filter=scriptText("login").arg("false");
        QString code=R"JS((()=>{
        if(window.location.href!=="about:blank")return 1;
        const run=(location)=>{THEME;return FILTER;};
        for(const [i,host] of ["live.bilibili.com","www.douyu.com","live.douyin.com"].entries()){
          const loc={hostname:host,host,protocol:"https:",pathname:"/"};
          document.body.innerHTML='<div id="outside"><button>unrelated</button></div><section style="width:750px;height:380px"><input></section>';
          const panel=document.querySelector("section");
          if(i===0)panel.className="bili-mini-login-wrapper";
          if(i===1){panel.id="login-passport-frame";panel.src="https://passport.douyu.com/";}
          if(i===2)panel.id="login-panel-new";
          const shown=run(loc);
          if(!shown[5]||getComputedStyle(document.querySelector("#outside")).visibility!=="hidden")return 10+i;
          const dropdown=document.createElement("select");
          dropdown.innerHTML="<option>选项</option>";
          panel.append(dropdown);
          if(getComputedStyle(dropdown).appearance!=="none")return 80+i;
          dropdown.remove();
          const input=panel.querySelector("input");
          input.focus();
          if(document.activeElement!==input)return 20+i;
          const overlay=document.createElement("div");
          overlay.className=["geetest_panel","yidun_popup","secsdk-captcha-wrapper"][i];
          overlay.style="position:fixed;inset:40px;background:white;z-index:999999";
          document.body.append(overlay);
          const state=run(loc);
          if(!state[4]||!state[5]||document.elementFromPoint(80,80)!==overlay)return 30+i;
          overlay.remove();
          if(!run(loc)[5])return 40+i;
          panel.remove();
          if(getComputedStyle(document.querySelector("#outside")).visibility!=="hidden")return 50+i;
        }
        return 0;
        })())JS";
        web->runJavaScript(code.replace("THEME",scriptText("webTheme")).replace("FILTER",filter),[](QVariant result){
            bool ok=false;
            int status=result.toInt(&ok);
            QCoreApplication::exit(ok?status:60);
        });
    });
    QTimer::singleShot(15000,qApp,[]{QCoreApplication::exit(61);});
    web->setUrl(QUrl("about:blank"));
    return QApplication::exec();
}
