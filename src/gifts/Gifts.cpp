#include "ui/Theme.h"
#include "ui/Language.h"
#include "browser/Scripts.h"
#include "core/OperationLog.h"
#include <QApplication>
#include "Gifts.h"
#include <QButtonGroup>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QScrollBar>
#include <QTextDocument>
#include <QVBoxLayout>

#include <QtConcurrent>
#include <QImageReader>
#include <QBuffer>
#include <QMessageBox>
#include <QRegularExpression>
#include <QStyledItemDelegate>
#include <QPainter>
QByteArray download(QUrl,QString);

class GiftCard:public QStyledItemDelegate{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem&,const QModelIndex&)const override{return {103,92};}
    void paint(QPainter *p,const QStyleOptionViewItem &o,const QModelIndex &i)const override{
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        bool selected=o.state&QStyle::State_Selected;
        QRect r=o.rect.adjusted(3,1,-3,-2);
        p->setBrush(Theme::color(QColor(selected?"#ffe8ec":o.state&QStyle::State_MouseOver?"#fff2f4":"#f7f8fb")));
        p->setPen(selected?QPen(Theme::color(QColor("#fa5265"))):QPen(Qt::NoPen));
        p->drawRoundedRect(r,12,12);
        auto pix=i.data(Qt::DecorationRole).value<QPixmap>();
        QRect picture(r.center().x()-21,r.y()+4,42,42);
        if(pix.isNull()){
            p->setPen(Theme::color(QColor("#dc485d")));
            p->drawText(picture,Qt::AlignCenter,i.data().toString().left(2));
        }else{
            auto size=pix.size().scaled(picture.size(),Qt::KeepAspectRatio);
            picture.setSize(size);picture.moveCenter({r.center().x(),r.y()+25});
            p->setRenderHint(QPainter::SmoothPixmapTransform);
            p->drawPixmap(picture,pix);
        }
        auto font=o.font;font.setPixelSize(13);p->setFont(font);
        p->setPen(QColor("#292934"));
        p->drawText(r.adjusted(2,46,-2,-21),Qt::AlignCenter,p->fontMetrics().elidedText(i.data().toString(),Qt::ElideRight,r.width()-5));
        font.setPixelSize(11);p->setFont(font);p->setPen(Theme::color(QColor("#db354e")));
        p->drawText(r.adjusted(0,65,0,-3),Qt::AlignCenter,i.data(Qt::UserRole).toString());
        p->restore();
    }
};
Gifts::Gifts(){
    setObjectName("giftTray");
    setAttribute(Qt::WA_StyledBackground);
    hide();
    auto layout=new QVBoxLayout(this);
    layout->setContentsMargins(12,7,12,5);
    layout->setSpacing(4);
    auto header=new QHBoxLayout;
    layout->addLayout(header);
    auto group=new QButtonGroup(this);
    auto store=new QPushButton(uiText("直播间礼物"));
    bag=new QPushButton(uiText("我的背包"));
    for(auto b:{store,bag}){
        b->setObjectName("filter");
        b->setCheckable(true);
        group->addButton(b);
        header->addWidget(b);
        connect(b,&QPushButton::clicked,this,[this]{
            if(sending)return;
            if(site==1&&room&&(bag->isChecked()||data.value("store").toArray().isEmpty())){refresh();return;}
            display();
        });
    }
    store->setChecked(true);
    balance=new QLabel;
    balance->setTextFormat(Qt::PlainText);
    balance->setObjectName("wallet");
    header->addWidget(balance);
    auto reload=new QPushButton(uiText("刷新"));
    header->addWidget(reload);
    message=new QLabel;
    message->setTextFormat(Qt::PlainText);
    message->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    header->addWidget(message,1);

    list=new QListWidget;
    list->setFlow(QListView::LeftToRight);
    list->setWrapping(false);
    list->setMouseTracking(true);
    list->setUniformItemSizes(true);
    list->setItemDelegate(new GiftCard(list));
    list->setFixedHeight(104);
    list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    layout->addWidget(list);
    createBill();
    layout->addWidget(bill);
    connect(list,&QListWidget::itemSelectionChanged,this,&Gifts::selected);
    connect(list->horizontalScrollBar(),&QScrollBar::valueChanged,this,&Gifts::icons);
    connect(reload,&QPushButton::clicked,this,&Gifts::refresh);
    clickDelay.setSingleShot(true);
    list->setToolTip(uiText("单击选择数量，双击直接赠送一个"));
    connect(list,&QListWidget::itemClicked,this,[this](QListWidgetItem *item){
        clickDelay.stop();
        if(sending||item!=list->currentItem())return;
        clicked=list->currentIndex();
        clickDelay.start(QApplication::doubleClickInterval()+20);
    });
    connect(&clickDelay,&QTimer::timeout,this,[this]{
        if(clicked.isValid()&&clicked==list->currentIndex()&&isVisible())openGift(room,site);
    });
    connect(list,&QListWidget::itemDoubleClicked,this,[this](QListWidgetItem *item){
        bool same=clickDelay.isActive()&&clicked.isValid()&&clicked==list->currentIndex();
        clickDelay.stop();
        if(same&&item==list->currentItem())submitGift(clicked,1);
    });

    connect(&timer,&QTimer::timeout,this,&Gifts::poll);
}
void Gifts::setSending(bool active){
    sending=active;
    if(!active)hideBill();
    for(auto b:findChildren<QPushButton*>(QString(),Qt::FindDirectChildrenOnly))b->setEnabled(!active);
    list->setEnabled(!active);
}
void Gifts::stop(){
    clickDelay.stop();
    if(sending&&room&&revision==room->revision())room->web->runJavaScript("window.cloudOrder?.cancel()");
    setSending(false);
    ++serial;
    timer.stop();
    if(started&&room&&room->revision()==revision)room->web->runJavaScript("window.cloudGifts?.stop()");
    pending=started=false;
    data={};
    retried.clear();
    list->clear();
    balance->clear();
}
void Gifts::bind(Room *next,int site){
    if(next==room&&(!room||revision==room->revision()))return;
    stop();
    room=next;
    setVisible(room!=nullptr);
    if(!room)return;
    this->site=site;

    refresh();
}
void Gifts::refresh(){
    stop();
    for(auto key:images.keys())if(images.object(key)->isNull())images.remove(key);
    revision=room->revision();
    elapsed.start();
    const bool backpack=site==1&&bag->isChecked();
    OperationLog::write(bag->isChecked()?"bag.open":"store.open",site);
    timer.start(backpack?60:120);
    display();
    poll();
}
void Gifts::poll(){
    if(!room->active){bind(nullptr,-1);return;}
    if(revision!=room->revision()){refresh();return;}
    if(sending)return;
    if(elapsed.elapsed()>45000){
        timer.stop();
        ++serial;
        if(started)room->web->runJavaScript("window.cloudGifts?.stop()");
        started=false;
        if(!list->count())display();
        return;
    }
    if(!room->prepared()||pending)return;
    QString bootstrap;
    if(!started){
        started=true;
        bootstrap="window.cloudReadBag="+QString(bag->isChecked()?"true":"false")+";"+scriptText("gifts")+"\n;";
    }
    pending=true;
    room->web->runJavaScript(bootstrap+"window.cloudGifts?.read()",[this,guard=QPointer<Gifts>(this),token=serial](QVariant value){
        if(!guard||token!=serial)return;
        pending=false;
        if(sending||room->revision()!=revision)return;
        if(value.toString()=="same")return;
        auto result=QJsonDocument::fromJson(value.toString().toUtf8()).object();
        if(result.isEmpty()){started=false;return;}
        if(result.value("done").toBool()){
            timer.stop();
            room->web->runJavaScript("window.cloudGifts?.stop()");
            started=false;
        }
        const bool inventory=result.value("bag").isArray();
        const bool failed=result.value("bagError").toBool();
        if((inventory||failed)&&!data.contains("bag")&&!data.contains("bagError"))
            OperationLog::write(failed?"bag.read_failed":"bag.loaded",site,elapsed.elapsed(),result.value("bag").toArray().size());
        if((site==1&&bag->isChecked())?(inventory||failed):!result.value("store").toArray().isEmpty())timer.setInterval(450);
        if(data!=result){
            const QString group=bag->isChecked()?"bag":"store";
            if(data.value(group)==result.value(group)&&!data.value(group).toArray().isEmpty()){
                data=result;
                balance->setText(uiText(sites[site].name)+"  ·  "+data.value("balance").toString(timer.isActive()?uiText("读取中…"):uiText("请登录后刷新")));
                selected();
                return;
            }
            const int scroll=list->horizontalScrollBar()->value();
            auto previous=list->selectedItems().value(0);
            const auto name=previous?previous->text():QString();
            data=result;
            display();
            if(!name.isEmpty()){
                const auto matches=list->findItems(name,Qt::MatchExactly);
                if(matches.size()==1)list->setCurrentItem(matches.first());
            }
            list->horizontalScrollBar()->setValue(scroll);
        }
    });
}
void Gifts::display(){
    if(!room)return;
    const QString status=timer.isActive()?uiText("读取中…"):uiText("请登录后刷新");
    balance->setText(uiText(sites[site].name)+"  ·  "+data.value("balance").toString(status));
    list->clear();
    const auto values=data.value(bag->isChecked()?"bag":"store");
    for(const auto &entry:values.toArray()){
        const auto row=entry.toArray();
        if(row.size()!=4)continue;
        const auto name=row.at(0).toString().simplified();
        auto item=new QListWidgetItem(name,list);
        item->setData(Qt::UserRole,row.at(1).toString());
        item->setData(Qt::UserRole+1,row.at(2).toString());
        item->setData(Qt::UserRole+2,row.at(3).toString());
        item->setToolTip(Qt::convertFromPlainText(name+"    "+row.at(1).toString()+uiText("\n单击选数量，双击直接送 1 个")));
    }
    selected();
    if(!list->count())message->setText(!bag->isChecked()?status:data.value("bagError").toBool()?
        uiText("背包读取失败，请检查登录后刷新"):values.isArray()?uiText("背包暂无礼物"):status);
    icons();
    QTimer::singleShot(0,this,&Gifts::icons);
}
void Gifts::icons(){
    if(!room||!list->count()||isHidden())return;
    const int start=qMax(0,list->horizontalScrollBar()->value()/103-1);
    for(int n=start;n<qMin(list->count(),start+list->width()/103+4);++n){
        auto item=list->item(n);
        if(item->data(Qt::DecorationRole).isValid())continue;
        const auto key=item->data(Qt::UserRole+2).toString();
        if(key.isEmpty()||loading.contains(key))continue;
        if(auto pix=images.object(key)){item->setData(Qt::DecorationRole,*pix);continue;}
        if(loading.size()>=6)break;
        QUrl url(key.startsWith("//")?"https:"+key:key);
        if(url.scheme()=="http")url.setScheme("https");
        if(url.scheme()!="https"||url.port(443)!=443||!url.userInfo().isEmpty())continue;
        static const QRegularExpression cdn(R"(\.(hdslb\.com|biliimg\.com|bilivideo\.com|douyucdn\.cn|douyu\.com|douyincdn\.com|douyinpic\.com|byteimg\.com|bytedance\.com|douyinstatic\.com|pstatp\.com|bytegoofy\.com|douyin\.com)$)");
        if(!cdn.match(url.host()).hasMatch())continue;
        loading.insert(key);
        auto w=new QFutureWatcher<QByteArray>(this);
        connect(w,&QFutureWatcher<QByteArray>::finished,this,[this,w,key,version=serial]{
            w->deleteLater();
            loading.remove(key);
            if(version==serial&&room){
                auto bytes=w->result();QBuffer stream(&bytes);stream.open(QIODevice::ReadOnly);
                QImageReader reader(&stream);
                auto size=reader.size();
                QPixmap pix;
                if(size.isValid()&&size.width()<=2048&&size.height()<=2048){
                    reader.setScaledSize(size.scaled(84,84,Qt::KeepAspectRatio));
                    pix=QPixmap::fromImage(reader.read());
                }
                if(pix.isNull()&&!retried.contains(key)){
                    retried.insert(key);
                    loading.insert(key);
                    QTimer::singleShot(900,this,[this,key]{loading.remove(key);icons();});
                }else images.insert(key,new QPixmap(pix));
            }
            icons();
        });
        static QThreadPool iconsPool;
        iconsPool.setMaxThreadCount(6);
        w->setFuture(QtConcurrent::run(&iconsPool,download,url,sites[site].resolve().toString()));
    }
}
double Gifts::amount(QString text,QString unit){
    auto m=QRegularExpression("(?:^|\\s)([\\d,.]+)\\s*"+QRegularExpression::escape(unit)+"(?:$|\\s)").match(text);
    bool valid=false;
    double v=m.captured(1).remove(',').toDouble(&valid);
    return valid?v:-1;
}
void Gifts::selected(){
    message->setText(uiText("单击选数量，双击直接送 1 个  ·  充值请前往官网"));
    if(!room||list->selectedItems().isEmpty())return;
    auto item=list->selectedItems().first();
    const auto price=item->data(Qt::UserRole).toString();
    if(!bag->isChecked()){
        const auto unit=price.section(' ',-1);
        const double cost=amount(price,unit),wallet=amount(data.value("balance").toString(),unit);
        if(cost<0||wallet<0){message->setText(uiText("无法核实价格或余额，请刷新"));return;}
        if(wallet<cost){message->setText(uiText("余额不足，请前往官网充值"));return;}
    }
    message->setText(item->text()+"  ·  "+price+uiText("  ·  单击选数量，双击送 1 个"));
}
