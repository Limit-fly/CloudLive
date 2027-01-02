#include "ui/Language.h"
#include "browser/Scripts.h"
#include "RoomChat.h"
#include <QScrollBar>
#include <QtConcurrent>
#include "EmojiCache.h"
#include <QMessageBox>
#include <QToolTip>
#include <QJsonDocument>
#include <QJsonArray>
#include <QPointer>

RoomChat::RoomChat(Room *source,int platform,QWidget *parent):QWidget(parent),room(source),site(platform){
    setObjectName("roomChat");
    setAttribute(Qt::WA_StyledBackground);
    auto col=new QVBoxLayout(this);
    col->setContentsMargins(7,2,7,5);
    col->setSpacing(3);
    heading=new QLabel;
    heading->setObjectName("chatHeading");
    heading->setTextFormat(Qt::PlainText);
    heading->setFixedHeight(19);
    heading->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    col->addWidget(heading);
    history=new QTextEdit;
    history->setAcceptRichText(false);
    history->setReadOnly(true);
    history->document()->setMaximumBlockCount(100);
    history->setAccessibleName(uiText(sites[site].name)+uiText("聊天消息"));
    history->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    history->setWordWrapMode(QTextOption::WrapAnywhere);
    history->setMinimumHeight(14);
    history->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    history->document()->setDocumentMargin(2);
    history->setPlaceholderText(uiText("等待直播间消息…"));
    col->addWidget(history,1);
    auto row=new QHBoxLayout;
    row->setSpacing(6);
    draft=new QLineEdit;
    draft->setObjectName("roomDraft");
    draft->setAccessibleName(uiText(sites[site].name)+uiText("弹幕输入"));
    draft->setPlaceholderText(uiText("发给")+uiText(sites[site].name)+(Language::english()?"…":"直播间…"));
    draft->setFixedHeight(28);
    emoji=new QPushButton("☺");
    emoji->setObjectName("emojiChoose");
    emoji->setAccessibleName(uiText("免费表情"));
    emoji->setToolTip(uiText("免费表情"));
    emoji->setFixedSize(28,28);
    emoji->setFocusPolicy(Qt::NoFocus);
    emoji->setCursor(Qt::PointingHandCursor);
    row->addWidget(emoji);
    connect(emoji,&QPushButton::clicked,this,[this]{pickEmoji(false);});
    room->emojiRequested=[this]{pickEmoji(true);};
    row->addWidget(draft,1);
    counter=new QLabel(draft);
    counter->setObjectName("draftCount");
    counter->setAccessibleName(uiText("发言字数"));
    counter->setAlignment(Qt::AlignCenter);
    auto inside=new QHBoxLayout(draft);
    inside->setContentsMargins(0,0,10,0);
    inside->addStretch();
    inside->addWidget(counter);
    draft->setMinimumWidth(72);
    send=new QPushButton(uiText("发送"));
    send->setObjectName("roomSend");
    send->setAccessibleName(uiText(sites[site].name)+uiText("发送弹幕"));
    send->setFixedSize(58,28);
    send->setEnabled(false);
    send->setCursor(Qt::PointingHandCursor);
    row->addWidget(send);
    col->addLayout(row);
    connect(draft,&QLineEdit::textChanged,this,[this]{updateCount();});
    connect(draft,&QLineEdit::returnPressed,this,&RoomChat::submit);
    connect(send,&QPushButton::clicked,this,&RoomChat::submit);
    connect(&refresh,&QTimer::timeout,this,&RoomChat::read);
    allowChat(false);
    hide();
}
void RoomChat::allowChat(bool allowed){
    draft->setEnabled(allowed);emoji->setEnabled(allowed);
    draft->setPlaceholderText(allowed?uiText("发给")+uiText(sites[site].name)+(Language::english()?"…":"直播间…"):uiText("登录后发言"));
    updateCount();
}
bool RoomChat::updateCount(){
    const auto text=draft->text();
    int used=text.size();
    if(site==0)for(auto ch:text)if(ch.unicode()>127)++used;
    const bool over=limit>0&&used>limit;
    const auto label=QString::number(used)+"/"+(limit?QString::number(limit):QString("…"));
    if(counter->text()!=label){
        counter->setText(label);
        counter->setStyleSheet(QString("background:transparent;border:none;padding:0;")+(over?"color:#da2142;font-weight:bold;font-size:12px":"color:#757c90;font-size:12px"));
        draft->setTextMargins(0,0,counter->sizeHint().width()+4,0);
        counter->setToolTip(over?QString(uiText("超出 %1 个计数单位，草稿已保留")).arg(used-limit):
            !limit?uiText("正在读取平台发言上限"):site==0?uiText("英文计 1，汉字计 2，常见表情计 4"):uiText("汉字和英文计 1，常见表情计 2"));
    }
    send->setEnabled(draft->isEnabled()&&room->chatAllowed&&!sending&&limit>0&&!over&&!text.trimmed().isEmpty());
    return send->isEnabled();
}
void RoomChat::display(bool visible){
    if(visible&&boundId!=room->current.id){
        ++epoch;boundId=room->current.id;
        const auto author=room->current.author;
        heading->setText(uiText(sites[site].name)+"  ·  "+(author.isEmpty()?QString(uiText("直播聊天")):author));
        heading->setToolTip(room->current.title);
        reading=-1;sending=false;
        draft->setReadOnly(false);
        draft->clear();send->setText(uiText("发送"));
        history->clear();lastFeed.clear();limit=0;updateCount();
    }
    setVisible(visible);
    if(!visible)refresh.stop();
    else if(!refresh.isActive()){refresh.start(850);read();}
}
void RoomChat::compose(){
    draft->setFocus(Qt::ShortcutFocusReason);
    QTimer::singleShot(0,draft,[this]{if(isVisible())draft->setFocus(Qt::ShortcutFocusReason);});
}
bool RoomChat::insertIcon(QTextCursor &cursor,const QString &label,const QUrl &url){
    const auto key=EmojiCache::key(site,url);
    if(key.isEmpty())return false;
    if(auto img=icons.object(key)){
        if(img->isNull())return false;
        const QUrl id("chat-icon:"+QFileInfo(key).fileName());
        history->document()->addResource(QTextDocument::ImageResource,id,*img);
        QTextImageFormat format;
        format.setName(id.toString());
        format.setWidth(21);format.setHeight(21);
        format.setVerticalAlignment(QTextCharFormat::AlignMiddle);
        format.setToolTip(label.toHtmlEscaped());
        format.setProperty(QTextFormat::ImageAltText,label);
        cursor.insertImage(format);
        return true;
    }
    if(loadingIcons.size()>=16||loadingIcons.contains(key))return false;
    loadingIcons.insert(key);
    auto watcher=new QFutureWatcher<QImage>(this);
    connect(watcher,&QFutureWatcher<QImage>::finished,this,[this,watcher,key]{
        loadingIcons.remove(key);
        icons.insert(key,new QImage(watcher->result()));
        watcher->deleteLater();
        // Redraw from the next feed snapshot without replacing the draft.
        lastFeed.clear();
    });
    static QThreadPool pool;
    pool.setMaxThreadCount(3);
    watcher->setFuture(QtConcurrent::run(&pool,EmojiCache::image,key,url,"https://"+sites[site].host+"/"));
    return false;
}
void RoomChat::read(){
    if(reading==room->revision()||!room->active||!room->prepared()||boundId!=room->current.id)return;
    reading=room->revision();
    room->web->runJavaScript("[window.cloudChatLimit?.('')?.[1],window.cloudReadChat?.()]",[this,guard=QPointer<RoomChat>(this),id=epoch,v=reading](QVariant result){
        if(!guard||id!=epoch||reading!=v)return;
        reading=-1;
        if(room->revision()!=v)return;
        if(!isVisible())return;
        const auto payload=result.toList();
        if(payload.size()!=2)return;
        if(limit!=payload[0].toInt()){limit=payload[0].toInt();updateCount();}
        if(history->textCursor().hasSelection())return;
        const auto lines=payload[1].toList();
        if(lines.isEmpty()||lines==lastFeed)return;
        auto bar=history->verticalScrollBar();
        const int old=bar->value();
        const bool end=old>=bar->maximum()-2;
        int overlap=qMin(lastFeed.size(),lines.size());
        while(overlap>0){
            int i=0;
            for(;i<overlap&&lastFeed.at(lastFeed.size()-overlap+i)==lines.at(i);++i){}
            if(i==overlap)break;
            --overlap;
        }
        if(!overlap)history->clear();
        QTextCursor cursor(history->document());
        cursor.movePosition(QTextCursor::End);
        cursor.beginEditBlock();
        auto insert=[&](QString text,QString ink,bool nick){
            QColor color(ink);
            if(!color.isValid())color=QColor(nick?"#728099":"#292e3a");
            // Light names on a dark website need a darker shade on our white dock.
            else if(qGray(color.rgb())>164)color=color.darker(qGray(color.rgb())*100/135);
            QTextCharFormat format;
            format.setForeground(color);
            format.setFontWeight(nick?QFont::DemiBold:QFont::Normal);
            cursor.insertText(text,format);
        };
        for(int i=overlap;i<lines.size();++i){
            const auto line=lines.at(i).toList();
            if(line.size()!=3)continue;
            if(!cursor.atStart())cursor.insertBlock();
            if(!line[0].toString().isEmpty())insert(line[0].toString()+"：",line[1].toString(),true);
            for(const auto &value:line[2].toList()){
                const auto part=value.toList();
                if(part.size()==3&&insertIcon(cursor,part[0].toString(),QUrl(part[2].toString())))continue;
                if(part.size()>=2)insert(part[0].toString(),part[1].toString(),false);
            }
        }
        cursor.endEditBlock();
        lastFeed=lines;
        bar->setValue(end?bar->maximum():old);
    });
}
void RoomChat::finish(QString error){
    sending=false;
    draft->setReadOnly(false);send->setText(uiText("发送"));
    if(error.isEmpty())draft->clear();
    else if(isVisible())QToolTip::showText(send->mapToGlobal(QPoint(0,0)),error,send,{},5000);
    updateCount();
}
void RoomChat::submit(){submitDraft(false);}
void RoomChat::submitDraft(bool replace){
    auto text=draft->text().trimmed();
    if(!updateCount()||!isVisible()||boundId!=room->current.id)return;
    if(!room->active||!room->prepared()){finish(uiText("直播间正在连接，草稿已保留"));return;}
    if(!room->playing||room->web->isLoading()){
        finish(uiText("请等待当前直播间加载完成"));return;
    }
    // Both Bilibili and Douyu may redirect a numeric room to a short alias.
    const auto target=room->activeId();
    if(target.isEmpty()){finish(uiText("直播间地址已变化，请重新选房"));return;}
    sending=true;draft->setReadOnly(true);send->setEnabled(false);send->setText(uiText("提交中"));
    const auto args=QJsonDocument(QJsonArray{sites[site].host,target,text,replace}).toJson(QJsonDocument::Compact);
    const auto id=epoch;
    const int action=++sendNumber;
    QTimer::singleShot(6500,this,[this,id,action]{
        if(epoch==id&&action==sendNumber&&sending)finish(uiText("提交结果未知，请核对消息后再操作"));
    });
    const auto revision=room->revision();
    room->web->runJavaScript(scriptText("chatSend")+"("+QString::fromUtf8(args)+")",
        [this,guard=QPointer<RoomChat>(this),id,revision,action,text](QVariant result){
        if(!guard||epoch!=id||action!=sendNumber||!sending)return;
        if(revision!=room->revision()||result.toString().isEmpty()){finish(uiText("未能确认提交，请先核对聊天记录"));return;}
        if(result.toString()=="draft-conflict"){
            finish(uiText("网页里另有草稿，未发送"));
            if(!isVisible())return;
            const auto answer=QMessageBox::question(this,uiText("网页已有草稿"),uiText("要用当前内容替换网页草稿并发送吗？取消将保留两份草稿。"),
                                                     QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel);
            if(guard&&answer==QMessageBox::Yes&&epoch==id&&revision==room->revision()&&draft->text().trimmed()==text)submitDraft(true);
            return;
        }
        if(result.toString()!="submitted"){finish(result.toString());return;}
        QTimer::singleShot(900,this,[this,guard,id,revision,action]{
            if(epoch!=id)return;
            if(revision!=room->revision()){finish(uiText("直播间已重连，请核对消息"));return;}
            room->web->runJavaScript("window.cloudChatSubmitted?.()",[this,guard,id,action](QVariant cleared){
                if(guard&&epoch==id&&action==sendNumber)finish(cleared.toBool()?QString():QString(uiText("平台尚未确认提交，请先检查发言权限和聊天记录")));
            });
        });
    });
}
