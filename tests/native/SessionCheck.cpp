#include "browser/SessionStore.h"
#include <QApplication>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include "browser/Browser.h"
#include <QWidget>
#include <memory>

// An isolated loopback-only fixture. No third-party site or real login is queried.
int SessionStore::check(bool write){
    QTcpServer server;
    if(!server.listen(QHostAddress::LocalHost,0))return 20;
    auto web=new QWebView;
    std::unique_ptr<QWidget> view(QWidget::createWindowContainer(web));
    view->resize(360,140);
    view->show();
    QObject::connect(&server,&QTcpServer::newConnection,&server,[&]{
        auto s=server.nextPendingConnection();
        QObject::connect(s,&QTcpSocket::readyRead,s,[=]{
            if(!s->peek(16384).contains("\r\n\r\n"))return;
            const auto request=s->readAll();
            const bool test=request.startsWith("GET /probe ");
            const bool restored=request.contains("CloudLiveProbe=local-test");
            QByteArray response="HTTP/1.1 200 OK\r\nConnection: close\r\nCache-Control: no-store\r\n";
            if(test&&write)response+="Set-Cookie: CloudLiveProbe=local-test; Max-Age=600; HttpOnly; SameSite=Strict; Path=/\r\n";
            s->write(response+"Content-Type: text/html\r\n\r\n<title>CloudLive session check</title>");
            s->disconnectFromHost();
            if(test)QTimer::singleShot(3500,qApp,[=]{QCoreApplication::exit(write||restored?0:21);});
        });
    });
    QTimer::singleShot(200,[&]{web->setUrl(QUrl(QString("http://127.0.0.1:%1/probe").arg(server.serverPort())));});
    QTimer::singleShot(15000,qApp,[]{QCoreApplication::exit(22);});
    return QApplication::exec();
}
