#include "catalog/Catalog.h"
#include "platforms/Platform.h"
#include <QtConcurrent>
#include <qt_windows.h>
#include <wininet.h>

// Use Windows TLS and proxy configuration. Directory and thumbnail requests
// never send ambient browser cookies or credentials.
namespace {
// Let the Windows HTTP stack reuse connections on each worker. A failed
// request discards its session so a retry can pick up changed proxy settings.
struct WorkerSession {
    HINTERNET handle=nullptr;
    void reset(){
        if(handle)InternetCloseHandle(handle);
        handle=nullptr;
    }
    ~WorkerSession(){reset();}
    HINTERNET get(){
        if(!handle){
            handle=InternetOpenW(L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/109.0.0.0 Safari/537.36",
                INTERNET_OPEN_TYPE_PRECONFIG,nullptr,nullptr,0);
            if(handle){
                DWORD timeout=10000;
                InternetSetOptionW(handle,INTERNET_OPTION_CONNECT_TIMEOUT,&timeout,sizeof(timeout));
                InternetSetOptionW(handle,INTERNET_OPTION_RECEIVE_TIMEOUT,&timeout,sizeof(timeout));
            }
        }
        return handle;
    }
};
}
QByteArray download(QUrl url,QString origin){
    if(url.scheme()!="https")return {};
    thread_local WorkerSession connection;
    auto session=connection.get();
    if(!session)return {};
    auto headers=("Referer: "+origin+"\r\n").toStdWString();
    auto request=InternetOpenUrlW(session,url.toString(QUrl::FullyEncoded).toStdWString().c_str(),
        headers.c_str(),DWORD(headers.size()),INTERNET_FLAG_RELOAD|INTERNET_FLAG_NO_COOKIES|INTERNET_FLAG_NO_AUTH|
        INTERNET_FLAG_NO_CACHE_WRITE|INTERNET_FLAG_NO_UI|INTERNET_FLAG_NO_AUTO_REDIRECT,0);
    QByteArray out;
    if(request){
        DWORD code=0,len=sizeof(code);
        if(HttpQueryInfoW(request,HTTP_QUERY_STATUS_CODE|HTTP_QUERY_FLAG_NUMBER,&code,&len,nullptr)&&code==200){
            char block[32768];DWORD got=0;
            for(;;){
                if(!InternetReadFile(request,block,sizeof(block),&got)){out.clear();break;}
                if(!got)break;
                out.append(block,int(got));
                if(out.size()>8*1024*1024){out.clear();break;}
            }
        }
        InternetCloseHandle(request);
    }
    if(!request)connection.reset();
    return out;
}
void Catalog::get(const QUrl &url,std::function<void(QByteArray)> callback,bool retry){
    const bool directory=url.host()=="www.douyu.com"||url.host()=="api.live.bilibili.com";
    if(directory&&!retry){
        // Allow one bounded retry during a stalled TLS connection; the first successful
        // directory response advances epoch and invalidates the slower request.
        QTimer::singleShot(2800,this,[this,version=epoch,url,callback]{
            if(version==epoch)get(url,callback,true);
        });
    }
    auto w=new QFutureWatcher<QByteArray>(this);
    connect(w,&QFutureWatcher<QByteArray>::finished,this,[this,w,version=epoch,callback,directory]{
        w->deleteLater();
        if(version==epoch&&(!directory||!w->result().isEmpty()))callback(w->result());
    });
    // A stalled thumbnail batch must not block the next directory request.
    static QThreadPool directoryPool;
    auto pool=directory?&directoryPool:QThreadPool::globalInstance();
    w->setFuture(QtConcurrent::run(pool,[url,origin=sites[site].resolve().toString(),stop=cancelled]{
        return stop->load()?QByteArray():download(url,origin);
    }));
}
