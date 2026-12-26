#include "ui/Language.h"
#include "FullscreenControls.h"
#include "PlaybackBar.h"
#include "ui/PlayerCombo.h"
#include "Stage.h"
#include <QApplication>
#include <QHBoxLayout>
#include <QSignalBlocker>

FullscreenControls::FullscreenControls(Stage *s,QHBoxLayout *home,QWidget *group,PlaybackBar *player,QPushButton *master)
    :QWidget(s->window(),Qt::Tool|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint),
     stage(s),bar(home),controls(group),playback(player),mute(master),position(home->indexOf(group)){
    // An owned tool window stays above the native WebView surfaces without resizing them.
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_StyledBackground);
    setObjectName("transport");
    setProperty("floating",true);
    row=new QHBoxLayout(this);
    row->setSizeConstraint(QLayout::SetFixedSize);
    row->setContentsMargins(14,10,14,10);
    row->setSpacing(8);
    channels=new PlayerCombo;
    channels->setObjectName("controlChannel");
    channels->setAccessibleName(uiText("选择要调节的直播间"));
    channels->setToolTip(uiText("仅切换控制对象，不移动直播画面"));
    channels->setFixedWidth(116);
    row->addWidget(channels);
    channelMute=new QPushButton;
    channelMute->setObjectName("channelMute");
    channelMute->setCursor(Qt::PointingHandCursor);
    channelMute->setFixedSize(80,34);
    channelMute->setCheckable(true);
    row->addWidget(channelMute);
    connect(channels,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{
        if(channels->currentIndex()<0)return;
        const int i=platform();
        playback->bind(stage->rooms[i],i);
        syncChannel();
    });
    connect(channelMute,&QPushButton::clicked,this,[this]{
        stage->bars[platform()]->mute->click();
        syncChannel();
    });
    connect(master,&QPushButton::toggled,this,[this]{if(stage->immersive)syncChannel();});
}
int FullscreenControls::platform() const{
    return channels->currentData().toInt();
}
void FullscreenControls::syncChannel(){
    const bool off=stage->bars[platform()]->mute->isChecked();
    channelMute->setChecked(off);
    channelMute->setText(off?uiText("恢复本路"):uiText("本路静音"));
    channelMute->setEnabled(!mute->isChecked());
    channelMute->setToolTip(mute->isChecked()?uiText("请先恢复全部声音"):uiText("仅调节当前选中的直播间"));
}
void FullscreenControls::enter(){
    QSignalBlocker block(channels);
    channels->clear();
    for(int i:stage->order)channels->addItem(uiText(sites[i].name),i);
    channels->setVisible(stage->order.size()>1);
    channelMute->setVisible(stage->multi);
    syncChannel();
    // Keep the existing connections, quality request and per-room volume state.
    playback->floatingLayout(true);
    row->addWidget(controls);
    controls->show();
    outside.invalidate();
}
void FullscreenControls::leave(){
    hide();
    outside.invalidate();
    playback->floatingLayout(false);
    bar->insertWidget(position,controls);
    controls->show();
}
void FullscreenControls::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    setMask(popupRegion(rect(),20));
}
void FullscreenControls::track(const QPoint &cursor,bool active){
    const QPoint p=stage->mapFromGlobal(cursor);
    const bool edge=active&&stage->rect().contains(p)&&p.y()>=stage->height()-7;
    if(!isVisible()&&!edge)return;
    row->activate();
    const QPoint target=stage->mapToGlobal(QPoint((stage->width()-width())/2,stage->height()-height()-12));
    if(pos()!=target)move(target);
    if(!isVisible())show();
    const auto popup=QApplication::activePopupWidget();
    const bool interacting=(popup&&popup->objectName()=="choicePopup")||playback->draggingVolume()||
        mute->isDown()||channelMute->isDown();
    if(edge||(active&&frameGeometry().contains(cursor))||interacting)outside.invalidate();
    else if(!outside.isValid())outside.start();
    else if(outside.elapsed()>=3000)hide();
}
