#include "ui/Theme.h"
#include "ui/Language.h"
#include "RoomChat.h"
#include "ui/PopupShape.h"
#include <QApplication>
#include <QDialog>
#include <QListWidget>
#include <QVBoxLayout>
#include <QFrame>
#include <QScreen>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QPointer>
#include <QJsonArray>
#include <QJsonDocument>
#include "EmojiCache.h"
#include <QPixmapCache>
#include <QtConcurrent>



namespace {
class EmojiTile final:public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p,const QStyleOptionViewItem &opt,const QModelIndex &index)const override{
        p->save();
        const QRect icon(opt.rect.x()+(opt.rect.width()-32)/2,opt.rect.y()+2,32,32);
        const bool floating=opt.widget&&opt.widget->window()->property("floating").toBool();
        const bool hot=opt.state&(QStyle::State_MouseOver|QStyle::State_Selected);
        if(hot){
            p->setRenderHint(QPainter::Antialiasing);
            p->setPen(Qt::NoPen);
            p->setBrush(floating?QColor(225,35,66,190):Theme::color(QColor("#ffedf0")));
            p->drawRoundedRect(icon,8,8);
        }
        qvariant_cast<QIcon>(index.data(Qt::DecorationRole)).paint(p,icon);
        p->setFont(opt.font);
        p->setPen(floating?QColor(Qt::white):QColor(hot?"#cd233e":"#424655"));
        const auto text=opt.fontMetrics.elidedText(index.data().toString(),Qt::ElideRight,opt.rect.width()-2);
        p->drawText(opt.rect.adjusted(0,34,0,0),Qt::AlignCenter,text);
        p->restore();
    }
};
class EmojiPicker final:public QDialog {
    QLabel *hint=new QLabel;
    QFrame *tabs=new QFrame;
    QListWidget *grid=new QListWidget;
    QTimer timer;
    QPointer<Room> room;
    int site,revision,tries=0,active=0;
    QVariantList groups;
    QSet<QString> loading;
    void paintEvent(QPaintEvent *event)override{
        if(!property("floating").toBool()){QDialog::paintEvent(event);return;}
        // Translucent top-level dialogs skip the usual Qt background pass.
        QStyleOption opt;
        opt.initFrom(this);
        QPainter painter(this);
        style()->drawPrimitive(QStyle::PE_Widget,&opt,&painter,this);
    }
    void page(int index){
        if(index<0||index>=groups.size())return;
        grid->clear();
        const auto items=groups[index].toList().value(1).toList();
        for(const auto &v:items){
            const auto row=v.toList();
            if(row.size()!=3)continue;
            auto item=new QListWidgetItem(row[0].toString(),grid);
            item->setData(Qt::UserRole,row[1]);
            item->setData(Qt::UserRole+1,row[2]);
            item->setToolTip(row[0].toString().toHtmlEscaped());
            item->setTextAlignment(Qt::AlignCenter);
            item->setSizeHint(QSize(54,56));
        }
        hint->setText(QString(uiText("免费表情   ·   %1 个     点击插入草稿")).arg(grid->count()));
        grid->scrollToTop();
        QTimer::singleShot(0,this,[this]{icons();});
    }
    void icons(){
        if(!room||!isVisible()||active>=5)return;
        for(int i=0;i<grid->count()&&active<5;++i){
            auto item=grid->item(i);
            if(!item->icon().isNull()||item->data(Qt::UserRole+2).toBool()||
               !grid->visualItemRect(item).intersects(grid->viewport()->rect()))continue;
            const QUrl url(item->data(Qt::UserRole+1).toString());
            const auto key=EmojiCache::key(site,url);
            if(key.isEmpty()||loading.contains(key))continue;
            QPixmap pix;
            if(QPixmapCache::find(key,&pix)){item->setIcon(pix);continue;}
            loading.insert(key);++active;
            auto w=new QFutureWatcher<QImage>(this);
            connect(w,&QFutureWatcher<QImage>::finished,this,[this,w,key]{
                --active;loading.remove(key);w->deleteLater();
                auto pix=QPixmap::fromImage(w->result());
                if(!pix.isNull())QPixmapCache::insert(key,pix);
                for(int i=0;i<grid->count();i++){
                    auto it=grid->item(i);
                    if(EmojiCache::key(site,QUrl(it->data(Qt::UserRole+1).toString()))!=key)continue;
                    if(!pix.isNull())it->setIcon(pix);
                    else it->setData(Qt::UserRole+2,true);
                }
                icons();
            });
            static QThreadPool pool;
            pool.setMaxThreadCount(5);
            w->setFuture(QtConcurrent::run(&pool,EmojiCache::image,key,url,room->web->url().adjusted(QUrl::RemovePath|QUrl::RemoveQuery|QUrl::RemoveFragment).toString()+"/"));
        }
    }
    void poll(){
        if(!room||!room->active||revision!=room->revision()){close();return;}
        if(!groups.isEmpty()||tries>=50)return;
        ++tries;
        groups=room->property("freeEmojiList").toList();
        if(!groups.isEmpty())populate();
        else if(tries>=50)hint->setText(uiText("未获取到免费表情，请稍后重新打开"));
    }
    void request(){
        if(!groups.isEmpty()&&!EmojiCache::due(site))return;
        if(room->findChild<QTimer*>("emojiLoad"))return;
        auto job=new QTimer(room);
        job->setObjectName("emojiLoad");
        connect(job,&QTimer::timeout,job,[source=room,index=site,version=revision,job,attempt=0]()mutable{
            if(!source||!source->active||source->revision()!=version||++attempt>48){
                job->deleteLater();return;
            }
            if(job->property("pending").toBool())return;
            job->setProperty("pending",true);
            source->web->runJavaScript("window.cloudFreeEmotes?.()",[source,index,version,guard=QPointer<QTimer>(job)](QVariant result){
                if(!guard||!source||!source->active||source->revision()!=version)return;
                guard->setProperty("pending",false);
                const auto fresh=result.toList();
                if(fresh.isEmpty())return;
                guard->stop();guard->deleteLater();
                source->setProperty("freeEmojiList",fresh);
                EmojiCache::store(index,fresh);
                source->web->runJavaScript(EmojiCache::chatScript(fresh));
                EmojiCache::prefetch(index,fresh);
            });
        });
        job->start(200);
    }
    void populate(){
        auto strip=new QHBoxLayout(tabs);
        strip->setContentsMargins(3,3,3,3);
        strip->setSpacing(1);
        for(int i=0;i<groups.size();++i){
            auto button=new QPushButton(groups[i].toList().value(0).toString(),tabs);
            button->setCheckable(true);
            button->setAutoExclusive(true);
            button->setAutoDefault(false);
            button->setFocusPolicy(Qt::NoFocus);
            button->setFixedHeight(26);
            button->setCursor(Qt::PointingHandCursor);
            button->setChecked(i==0);
            strip->addWidget(button);
            connect(button,&QPushButton::clicked,this,[this,i]{page(i);});
        }
        tabs->setVisible(groups.size()>1);
        layout()->activate();
        const int rows=groups.size()>1?4:5;
        grid->setGridSize(QSize(54,qMax(56,grid->viewport()->height()/rows)));
        page(0);
    }
public:
    EmojiPicker(Room *source,int index,std::function<void(QString)> insert):QDialog(source->window(),Qt::Popup|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint),room(source),site(index),revision(source->revision()){
        setAttribute(Qt::WA_DeleteOnClose);
        setObjectName("emojiPopup");
        if(source->window()->property("immersive").toBool()){
            setAttribute(Qt::WA_TranslucentBackground);
            setProperty("floating",true);
            setProperty("overlaySite",index);
            grid->viewport()->setAutoFillBackground(false);
        }
        setFixedSize(366,334);
        setMask(popupRegion(rect(),15));
        auto col=new QVBoxLayout(this);
        col->setContentsMargins(13,9,13,10);
        auto row=new QHBoxLayout;col->addLayout(row);
        hint->setText(uiText("正在读取免费表情…"));
        row->addWidget(hint,1);
        auto closeButton=new QPushButton("×");closeButton->setFixedSize(26,26);
        row->addWidget(closeButton);
        connect(closeButton,&QPushButton::clicked,this,&QDialog::reject);
        tabs->setObjectName("emojiStrip");
        tabs->setFixedHeight(32);
        closeButton->setAutoDefault(false);
        closeButton->setFocusPolicy(Qt::NoFocus);
        grid->viewport()->setCursor(Qt::PointingHandCursor);
        closeButton->setCursor(Qt::PointingHandCursor);
        col->addWidget(tabs);tabs->hide();
        col->addWidget(grid,1);
        grid->setItemDelegate(new EmojiTile(grid));
        grid->setMouseTracking(true);
        grid->setViewMode(QListView::IconMode);grid->setMovement(QListView::Static);
        grid->setResizeMode(QListView::Adjust);grid->setIconSize(QSize(32,32));
        grid->setGridSize(QSize(54,56));grid->setUniformItemSizes(true);
        grid->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        connect(grid->verticalScrollBar(),&QScrollBar::valueChanged,this,[this]{icons();});
        connect(grid,&QListWidget::itemClicked,this,[this,insert](QListWidgetItem *it){
            const QString code=it->data(Qt::UserRole).toString();
            if(room&&room->active&&room->revision()==revision&&!code.isEmpty()&&code.size()<70)insert(code);
            close();
        });
        connect(&timer,&QTimer::timeout,this,[this]{poll();});
        timer.start(230);
    }
    void openAt(QPoint point){
        auto screen=QGuiApplication::screenAt(point);
        auto area=(screen?screen:QGuiApplication::primaryScreen())->availableGeometry();
        move(qBound(area.left(),point.x()-width()/2,area.right()-width()+1),
             qBound(area.top(),point.y()-height()-8,area.bottom()-height()+1));
        show();
        groups=EmojiCache::read(site);
        request();
        if(!groups.isEmpty())populate();
        poll();
    }
};
}

void RoomChat::pickEmoji(bool overlay){
    if(!room->chatAllowed||!room->active||!room->prepared()||(!overlay&&sending))return;
    auto popup=new EmojiPicker(room,site,[this,guard=QPointer<RoomChat>(this),overlay](QString value){
        if(!guard)return;
        if(overlay){
            auto arg=QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact);
            room->web->runJavaScript("window.cloudInsertEmoji?.("+QString::fromUtf8(arg)+"[0])");
        }else if(room->chatAllowed&&isVisible()&&!sending){
            draft->insert(value);compose();
        }
    });
    popup->openAt(overlay?room->mapToGlobal({room->width()-175,room->height()-44}):draft->mapToGlobal({0,0}));
}
