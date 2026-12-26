#include "ui/Theme.h"
#include "ui/Language.h"
#include "browser/Scripts.h"
#include "core/OperationLog.h"
#include <memory>
#include <QScrollBar>
#include "Gifts.h"
#include "ui/PopupShape.h"
#include <QApplication>
#include <QDialog>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QIntValidator>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QScreen>
#include <QUuid>
#include <QVBoxLayout>

void Gifts::createBill(){
    bill=new QWidget(this);
    bill->setObjectName("giftBill");
    bill->setAttribute(Qt::WA_StyledBackground);
    bill->setFixedHeight(list->height());
    bill->setStyleSheet(Theme::style(
        "#giftBill{background:#fff5f6;border:1px solid #ffd8de;border-radius:12px;}"
        "#giftBill QLabel{color:#34343e;font-size:13px;}"
        "#giftBill #billTitle{color:#bd2641;font-size:16px;font-weight:bold;}"
        "#giftBill QPushButton{background:white;color:#454550;border:1px solid #e6dee0;"
        "border-radius:16px;padding:0 16px;font-size:13px;}"
        "#giftBill QPushButton:hover{background:#ffe4e9;}"
        "#giftBill #confirmGift{background:#e6324e;color:white;border:0;}"
        "#giftBill #confirmGift:hover{background:#c8213d;}"));
    auto row=new QHBoxLayout(bill);
    row->setContentsMargins(18,8,18,8);
    row->setSpacing(10);
    auto details=new QVBoxLayout;
    row->addLayout(details,1);
    billTitle=new QLabel;
    billTitle->setObjectName("billTitle");
    billDetails=new QLabel;
    for(auto label:{billTitle,billDetails}){
        label->setTextFormat(Qt::PlainText);
        label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        details->addWidget(label);
    }
    cancelGift=new QPushButton(uiText("取消"));
    confirmGift=new QPushButton(uiText("确认赠送"));
    confirmGift->setObjectName("confirmGift");
    for(auto button:{cancelGift,confirmGift}){
        button->setFixedHeight(34);
        button->setAutoDefault(false);
        button->setCursor(Qt::PointingHandCursor);
        row->addWidget(button);
    }
    cancelGift->setShortcut(QKeySequence(Qt::Key_Escape));
    bill->hide();
}

void Gifts::hideBill(){
    bill->hide();
    list->show();
}

void Gifts::openGift(Room *target,int platform){
    const QPersistentModelIndex index=list->currentIndex();
    if(!target||target!=room||platform!=site||!index.isValid()||sending)return;
    auto dialog=new QDialog(this,Qt::Popup|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto &popup=*dialog;
    popup.setObjectName("giftQuantity");
    popup.setStyleSheet(Theme::style(
        "#giftQuantity{background:#fff;} #giftQuantity QPushButton,#giftQuantity QLineEdit{"
        "border:0;background:#f3f4f7;border-radius:12px;padding:0;color:#333441;font-size:15px;}"
        "#giftQuantity QPushButton:hover{background:#ffe5ea;color:#e53249;}"
        "#giftQuantity QPushButton#give{background:#ec364e;color:white;font-size:13px;}"
        "#giftQuantity QPushButton#give:hover{background:#d02542;}"));
    auto &row=*new QHBoxLayout(dialog);
    row.setContentsMargins(8,8,8,8);
    row.setSpacing(5);
    auto button=[&](QString label,int width){
        auto b=new QPushButton(label,&popup);
        b->setAutoDefault(false);
        b->setFixedSize(width,30);
        row.addWidget(b);
        return b;
    };
    auto minus=button("−",30);
    auto edit=new QLineEdit("1",&popup);
    edit->setAccessibleName(uiText("赠送数量"));
    edit->setValidator(new QIntValidator(1,9999,edit));
    edit->setAlignment(Qt::AlignCenter);
    edit->setFixedSize(54,30);
    row.addWidget(edit);
    auto plus=button("+",30);
    auto give=button(uiText("赠送"),57);
    give->setObjectName("give");
    connect(minus,&QPushButton::clicked,edit,[edit]{edit->setText(QString::number(qMax(1,edit->text().toInt()-1)));});
    connect(plus,&QPushButton::clicked,edit,[edit]{edit->setText(QString::number(qMin(9999,edit->text().toInt()+1)));});
    connect(give,&QPushButton::clicked,dialog,[edit,dialog]{if(edit->hasAcceptableInput())dialog->accept();});
    connect(list->model(),&QAbstractItemModel::modelAboutToBeReset,&popup,&QDialog::reject);
    popup.adjustSize();
    popup.setMask(popupRegion(popup.rect(),13));
    auto card=list->visualRect(index);
    auto top=list->viewport()->mapToGlobal(card.topLeft());
    auto screen=QGuiApplication::screenAt(top);
    auto area=(screen?screen:QGuiApplication::primaryScreen())->availableGeometry();
    int y=top.y()-popup.height()-4;
    popup.move(qBound(area.left(),top.x()+(card.width()-popup.width())/2,area.right()-popup.width()+1),
               y<area.top()?top.y()+card.height():y);
    edit->selectAll();
    edit->setFocus();
    connect(dialog,&QDialog::accepted,this,[this,index,edit]{submitGift(index,edit->text().toInt());});
    popup.show();
}

void Gifts::submitGift(QPersistentModelIndex index,int count){
    if(sending||!isVisible()||!room||!room->active||room->revision()!=revision||
       !index.isValid()||index!=list->currentIndex()||count<1||count>9999)return;
    const bool stock=bag->isChecked();
    const auto price=index.data(Qt::UserRole).toString();
    if(qApp->property("previewGifts").toBool()){
        message->setText(QString(uiText("测试预览 × %1")).arg(count));return;
    }
    if(stock){
        if(price.section(' ',-1).toInt()<count){message->setText(uiText("库存不足或数量未知，请刷新背包"));return;}
    }else{
        const auto unit=price.section(' ',-1);
        const auto cost=amount(price,unit),wallet=amount(data.value("balance").toString(),unit);
        if(cost<0||wallet<0){message->setText(uiText("无法核实价格或余额，请刷新"));return;}
        if(cost*count>wallet+1e-7){message->setText(uiText("余额不足，请前往官网充值"));return;}
    }
    const auto url=room->web->url();
    if(url.host()!=sites[site].host||url.scheme()!="https")return;
    const auto key=QUuid::createUuid().toString(QUuid::WithoutBraces);
    QJsonArray order{url.host(),data.value("path").toString(url.path()),stock?"bag":"store",index.data(Qt::UserRole+1).toString(),
        index.data().toString(),index.data(Qt::UserRole+2).toString(),price,count,key};
    QString init=scriptText("giftSheet")+"("+QString::fromUtf8(QJsonDocument(order).toJson(QJsonDocument::Compact))+")";
    const bool fishBag=stock&&site==1;
    if(fishBag){
        // Invalidate outstanding catalog reads before accepting the order's newer snapshot.
        timer.stop();
        ++serial;
        if(started)room->web->runJavaScript("window.cloudGifts?.stop()");
        pending=started=false;
    }
    OperationLog::write(stock?"bag.order":"store.order",site,-1,count);
    setSending(true);
    message->setText(QString(uiText("正在核对 %1 × %2")).arg(index.data().toString()).arg(count));
    auto poller=new QTimer(this);
    poller->setInterval(fishBag?55:210);
    QPointer<QTimer> guard(poller);
    QElapsedTimer elapsedOrder;
    elapsedOrder.start();
    struct State {bool busy=false,ready=false,submitted=false,confirming=false,decided=false,accept=false;};
    auto state=std::make_shared<State>();
    const auto unit=price.section(' ',-1);
    const auto total=QString::number(qRound64(amount(price,unit)*100)*count/100.0,'f',2);
    const auto heading=QString(uiText("斗鱼消费确认    %1 %2")).arg(total,unit);
    const auto description=QString(uiText("房间 %1    ·    %2 × %3    ·    未成年人禁止打赏"))
            .arg(room->current.id,index.data().toString()).arg(count);
    auto decide=[this,guard,state,token=serial](bool accept){
        if(!guard||!guard->isActive()||token!=serial||!state->confirming||state->decided||!bill->isVisible())return;
        state->decided=true;
        state->accept=accept;
        bill->setEnabled(false);
        message->setText(accept?uiText("正在核对并确认…"):uiText("正在取消…"));
    };
    connect(cancelGift,&QPushButton::clicked,poller,[decide]{decide(false);});
    connect(confirmGift,&QPushButton::clicked,poller,[decide]{decide(true);});
    connect(poller,&QTimer::timeout,this,[this,guard,index,fishBag,count,token=serial,init,elapsedOrder,state,key,heading,description]()mutable{
        if(token!=serial||!room||room->revision()!=revision){
            guard->deleteLater();
            if(token==serial)setSending(false);
            return;
        }
        bool expired=elapsedOrder.elapsed()>(state->confirming?60000:12000);
        if(expired||((!state->submitted||state->confirming)&&(!index.isValid()||!isVisible()||index!=list->currentIndex()))){
            room->web->runJavaScript("window.cloudOrder?.cancel()");
            OperationLog::write(state->submitted?"gift.unverified":"gift.cancelled",site,elapsedOrder.elapsed(),count);
            if(fishBag&&state->submitted){data.remove("bag");display();}
            message->setText(state->confirming&&!state->accept?uiText("已取消待确认赠送"):state->submitted?uiText("已尝试提交，请核对库存，勿重复赠送"):uiText("未赠送，请检查房间和礼物状态"));
            setSending(false);
            guard->stop();guard->deleteLater();return;
        }
        if(state->busy)return;
        state->busy=true;
        if(state->decided){
            if(!state->accept){
                room->web->runJavaScript("window.cloudOrder?.cancel()");
                guard->stop();guard->deleteLater();
                setSending(false);
                message->setText(uiText("已取消赠送"));
                return;
            }
            state->decided=false;
            state->confirming=false;
            hideBill();
            init="window.cloudOrder?.confirm('"+key+"')";
            elapsedOrder.restart();
        }
        const bool commit=state->ready&&!state->submitted;
        if(commit)state->submitted=true;
        const QString code=!init.isEmpty()?init:commit?"window.cloudOrder?.step(true)":"window.cloudOrder?.step(false)";
        init.clear();
        room->web->runJavaScript(code,[this,guard,token,state,fishBag,count,elapsedOrder,commit,heading,description](QVariant v){
            if(!guard||!guard->isActive()||token!=serial)return;
            state->busy=false;
            const auto reply=v.toMap();
            const QString status=reply.isEmpty()?v.toString():reply.value("status").toString();
            if(commit&&v.isValid()&&(status=="ready"||status.isEmpty()))state->submitted=false;
            state->ready=status=="ready";
            if(status=="confirming"){
                if(state->confirming||state->accept)return;
                state->confirming=true;
                billTitle->setText(heading);
                billDetails->setText(description);
                billDetails->setToolTip(description);
                list->hide();
                bill->setEnabled(true);
                bill->show();
                cancelGift->setFocus(Qt::OtherFocusReason);
                message->setText(uiText("请核对下方订单，超时自动取消"));
                return;
            }
            if(status=="confirmed"){message->setText(uiText("已确认，等待斗鱼回执…"));return;}
            if(status=="submitted"){OperationLog::write("gift.submitted",site,elapsedOrder.elapsed(),count);message->setText(uiText("已请求赠送，正在等待平台确认…"));return;}
            if(state->ready||status=="preparing"||status.isEmpty())return;
            guard->stop();guard->deleteLater();
            setSending(false);
            if(fishBag){
                const auto rows=QJsonValue::fromVariant(reply.value("bag"));
                const bool verified=rows.isArray()&&reply.contains("remaining");
                OperationLog::write(verified?"bag.verified":state->submitted?"bag.unverified":"bag.rejected",
                                    site,elapsedOrder.elapsed(),count,verified?reply.value("remaining").toInt():-1);
                const int scroll=list->horizontalScrollBar()->value();
                if(verified)data.insert("bag",rows);
                else data.remove("bag");
                display();
                list->horizontalScrollBar()->setValue(scroll);
            }else{
                const bool ok=status.startsWith(uiText("库存已减少"))||status.startsWith(uiText("余额已减少"))||status.contains(uiText("赠送成功"));
                OperationLog::write(ok?"gift.verified":"gift.stopped",site,elapsedOrder.elapsed(),count);
                if(ok)refresh();
            }
            message->setText(status);
        });
    });
    poller->start();
}
