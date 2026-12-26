#include "ui/Language.h"
#include "core/OperationLog.h"
#include "PlaybackBar.h"
#include "ui/PlayerCombo.h"
#include <QAbstractItemView>
#include <QJsonDocument>
#include <QJsonArray>
#include <QStandardItemModel>
#include <QPointer>
#include <QSignalBlocker>

#include "ui/VolumeSlider.h"
QString PlaybackBar::key(int i)const{return "playback/"+QString::number(i)+"/";}
PlaybackBar::PlaybackBar(QHBoxLayout *bar,bool testing):QObject(bar),test(testing){
    for(int i=0;i<3;i++){
        levels[i]=test?80:settings.value(key(i)+"volume",80).toInt();
        danmaku[i]=!test&&settings.value(key(i)+"comments",false).toBool();
    }
    slider=new VolumeSlider;
    slider->setObjectName("volume");
    slider->setAccessibleName(uiText("音量"));
    slider->setRange(0,100);
    slider->setFixedWidth(78);
    auto volumeGroup=new QWidget;
    volumeGroup->setObjectName("volumeGroup");
    volumeGroup->setFixedHeight(34);
    volumeRow=new QHBoxLayout(volumeGroup);
    volumeRow->setContentsMargins(0,0,0,0);
    volumeRow->setSpacing(5);
    bar->addWidget(volumeGroup);
    volumeRow->addWidget(slider);
    percent=new QLabel;
    percent->setFixedWidth(38);
    volumeRow->addWidget(percent);
    comments=new QPushButton(uiText("弹幕"));
    comments->setFixedHeight(34);
    comments->setCheckable(true);
    comments->setObjectName("filter");
    comments->setToolTip(uiText("显示画面上的滚动弹幕"));
    bar->addWidget(comments);
    quality=new PlayerCombo;
    quality->setObjectName("quality");
    quality->setAccessibleName(uiText("直播清晰度"));
    quality->setFixedWidth(136);
    quality->view()->setMinimumWidth(225);
    bar->addWidget(quality);
    connect(slider,&QSlider::valueChanged,this,[this]{apply();});
    connect(comments,&QPushButton::clicked,this,[this]{apply();});
    connect(quality,qOverload<int>(&QComboBox::activated),this,[this](int n){
        if(!current||n<0||quality->itemData(n).toString().isEmpty())return;
        ++revision;
        auto json=QJsonDocument(QJsonArray{quality->itemData(n).toString()}).toJson(QJsonDocument::Compact);
        OperationLog::write("quality.request",index);
        quality->setItemText(n,uiText("切换中…"));
        quality->setToolTip(uiText("正在等待平台和视频画面更新"));
        current->web->runJavaScript("window.cloudControls?.choose("+QString::fromUtf8(json)+"[0])");
    });
    auto timer=new QTimer(this);
    connect(timer,&QTimer::timeout,this,&PlaybackBar::updateMenu);
    timer->start(1200);
}
void PlaybackBar::floatingLayout(bool floating){
    volumeRow->setContentsMargins(floating?9:0,0,floating?7:0,0);
    percent->setFixedWidth(floating?43:38);
    slider->setFixedWidth(floating?122:78);
    quality->setFixedWidth(floating?186:136);
}
void PlaybackBar::linkLevel(int i,Room *room,QSlider *control){
    control->setValue(levels[i]);
    room->configure(levels[i],danmaku[i]);
    connect(control,&QSlider::valueChanged,this,[this,i,room,control](int value){
        control->setToolTip(QString(uiText("音量 %1%")).arg(value));
        if(levels[i]==value)return;
        levels[i]=value;
        if(index==i)slider->setValue(value);
        else{
            room->configure(value,danmaku[i]);
            if(!test)settings.setValue(key(i)+"volume",value);
        }
    });
    connect(slider,&QSlider::valueChanged,control,[this,i,control](int value){
        if(index==i)control->setValue(value);
    });
}
void PlaybackBar::apply(){
    if(!current)return;
    percent->setText(QString::number(slider->value())+"%");
    levels[index]=slider->value();
    danmaku[index]=comments->isChecked();
    current->configure(levels[index],danmaku[index]);
    if(!test){
        settings.setValue(key(index)+"volume",slider->value());
        settings.setValue(key(index)+"comments",comments->isChecked());
    }
}
void PlaybackBar::bind(Room *room,int platform){
    if(current==room && room)return;
    ++revision;
    current=room;
    index=platform;
    quality->clear();quality->addItem(uiText("清晰度 · 读取中"));quality->setEnabled(false);
    if(!room)return;
    QSignalBlocker block(slider);
    slider->setValue(levels[index]);
    comments->setChecked(danmaku[index]);
    apply();
    updateMenu();
}
void PlaybackBar::updateMenu(){
    if(!current||!current->playing||quality->view()->isVisible())return;
    current->web->runJavaScript("window.cloudControls?.state()",[this,guard=QPointer<PlaybackBar>(this),v=revision,generation=current->revision()](QVariant data){
        if(!guard||v!=revision||!current||generation!=current->revision()||quality->view()->isVisible())return;
        auto state=data.toList();
        if(state.size()<3)return;
        auto rows=state[0].toList();
        auto selected=state[1].toString();
        quality->clear();
        int match=-1;
        for(const auto &row:rows){
            auto values=row.toList();
            if(values.size()!=2)continue;
            auto title=values[0].toString();
            bool locked=values[1].toBool();
            quality->addItem(uiText(title)+(locked?uiText(" · 需登录"):""),title);
            if(locked)static_cast<QStandardItemModel*>(quality->model())->item(quality->count()-1)->setEnabled(false);
            if(title==selected)match=quality->count()-1;
        }
        quality->setEnabled(!rows.empty());
        const auto wanted=state[2].toString();
        const auto info=state.value(3).toList();
        const auto failed=info.value(2).toString();
        QString status;
        if(!wanted.isEmpty())status=uiText("切换中 · ")+wanted;
        else if(!failed.isEmpty())status=uiText("未确认 · ")+failed;
        else if(match<0)status=selected.isEmpty()?(rows.empty()?uiText("暂无清晰度选项"):uiText("选择清晰度")):selected;
        if(!status.isEmpty()){
            quality->insertItem(0,status);
            static_cast<QStandardItemModel*>(quality->model())->item(0)->setEnabled(false);
            match=0;
        }
        quality->setCurrentIndex(match);
        auto tip=QString(uiText("平台档位  %1")).arg(selected.isEmpty()?uiText("读取中"):selected);
        if(info.value(0).toInt()>0)tip+=QString(uiText("\n视频分辨率  %1 × %2")).arg(info[0].toInt()).arg(info[1].toInt());
        if(!wanted.isEmpty())tip+=uiText("\n正在切换  ")+wanted;
        if(!failed.isEmpty())tip+=uiText("\n未能确认  ")+failed+uiText("，请重新选择或点击「重试」刷新直播间");
        quality->setToolTip(tip);
    });
}
