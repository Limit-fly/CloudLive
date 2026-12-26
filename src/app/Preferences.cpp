#include "Preferences.h"
#include "ui/Language.h"
#include "ui/Theme.h"
#include "ui/VolumeSlider.h"
#include "ui/PopupShape.h"
#include <QCheckBox>
#include <QButtonGroup>
#include <QDialog>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>
#include <QScreen>
#include <QWindow>
#include <QSignalBlocker>

namespace {
QString command(){return "\""+QDir::toNativeSeparators(QCoreApplication::applicationFilePath())+"\"";}
void showPreferences(QWidget &window,QSettings &settings,const std::function<void()> &onChange){
    if(auto active=QApplication::activeModalWidget()){active->raise();active->activateWindow();return;}
    QDialog dialog(&window,Qt::Dialog|Qt::FramelessWindowHint);
    dialog.setObjectName("updateBox");
    dialog.setWindowTitle(uiText("设置"));
    dialog.setAttribute(Qt::WA_QuitOnClose,false);
    dialog.setFixedWidth(450);
    auto layout=new QVBoxLayout(&dialog);
    layout->setContentsMargins(24,22,24,22);
    layout->setSpacing(13);
    auto heading=new QLabel(uiText("设置"));
    heading->setObjectName("updateTitle");
    layout->addWidget(heading);
    // The tray test uses a temporary INI file and never modifies Windows startup.
    const bool isolated=settings.format()==QSettings::IniFormat;
    QSettings run(isolated?settings.fileName()+".startup":"HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                  isolated?QSettings::IniFormat:QSettings::NativeFormat);
    auto startup=new QCheckBox(uiText("开机启动"));
    startup->setObjectName("startup");
    startup->setToolTip(uiText("登录后自动启动云上直播"));
    const bool wasEnabled=run.value("CloudLive").toString().compare(command(),Qt::CaseInsensitive)==0;
    startup->setChecked(wasEnabled);
    layout->addWidget(startup);
    auto group=[&](QString title,QStringList choices,int selected){
        layout->addWidget(new QLabel(title));
        auto row=new QHBoxLayout;
        row->setSpacing(6);
        auto g=new QButtonGroup(&dialog);
        layout->addLayout(row);
        for(int i=0;i<choices.size();++i){
            auto b=new QPushButton(choices[i]);
            b->setObjectName("preference");
            b->setAutoDefault(false);
            b->setMinimumHeight(34);
            b->setCheckable(true);
            b->setChecked(i==selected);
            g->addButton(b,i);
            row->addWidget(b,1);
        }
        return g;
    };
    auto language=group(uiText("语言"),{"简体中文","English"},Language::english()?1:0);
    const QStringList modes={"classic","system","custom"};
    auto theme=group(uiText("主题色"),{uiText("默认红"),uiText("跟随系统"),uiText("自定义")},
                     qMax(0,modes.indexOf(settings.value("ui/theme").toString())));
    auto row=new QHBoxLayout;
    layout->addLayout(row);
    auto sample=new QLabel;
    sample->setFixedSize(64,34);
    auto hex=new QLineEdit;
    hex->setObjectName("hexColor");
    hex->setMaxLength(7);
    hex->setFixedSize(110,34);
    row->addWidget(sample);
    row->addWidget(hex);
    row->addStretch();
    auto sliders=new QWidget;
    sliders->setObjectName("rgb");
    auto rgb=new QVBoxLayout(sliders);
    rgb->setContentsMargins(0,0,0,0);
    QSlider *channel[3];
    for(int i=0;i<3;i++){
        auto line=new QHBoxLayout;
        line->addWidget(new QLabel(QString("RGB").mid(i,1)));
        auto slider=channel[i]=new VolumeSlider;
        slider->setRange(0,255);
        slider->setObjectName("rgbChannel");
        line->addWidget(slider);
        rgb->addLayout(line);
    }
    layout->addWidget(sliders);
    auto status=new QLabel;
    status->setWordWrap(true);status->setMinimumHeight(22);
    layout->addWidget(status);
    auto buttons=new QHBoxLayout;
    layout->addLayout(buttons);
    buttons->addStretch();
    auto cancel=new QPushButton(uiText("取消"));
    auto save=new QPushButton(uiText("保存"));
    save->setObjectName("accent");
    for(auto b:{cancel,save}){b->setFixedSize(106,36);b->setAutoDefault(false);buttons->addWidget(b);}
    QColor custom(settings.value("ui/color","#2876df").toString());
    if(!custom.isValid())custom=QColor("#2876df");
    auto preview=[&](QColor c,bool editing=false){
        sample->setStyleSheet("background:"+c.name()+";border:1px solid #dfe1e9;border-radius:15px;");
        if(!editing)hex->setText(c.name().toUpper());
        int v[]={c.red(),c.green(),c.blue()};
        for(int i=0;i<3;i++){QSignalBlocker block(channel[i]);channel[i]->setValue(v[i]);}
        status->clear();save->setEnabled(true);
    };
    auto modeChanged=[&]{
        int m=theme->checkedId();
        sliders->setEnabled(m==2);hex->setReadOnly(m!=2);
        preview(m==2?custom:m==1?Theme::systemAccent():QColor("#ef3649"));
    };
    for(auto b:theme->buttons())QObject::connect(b,&QAbstractButton::clicked,&dialog,modeChanged);
    for(auto slider:channel)QObject::connect(slider,&QSlider::valueChanged,&dialog,[&]{
        custom=QColor(channel[0]->value(),channel[1]->value(),channel[2]->value());preview(custom);
    });
    QObject::connect(hex,&QLineEdit::textEdited,&dialog,[&](QString code){
        if(!code.startsWith('#'))code.prepend('#');
        if(code.size()!=7||!QColor::isValidColor(code)){
            save->setEnabled(false);status->setText(uiText("请输入六位十六进制色值"));return;
        }
        custom=QColor(code);preview(custom,true);
    });
    modeChanged();
    QObject::connect(cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
    QObject::connect(save,&QPushButton::clicked,&dialog,[&]{
        if(startup->isChecked()!=wasEnabled){
            if(startup->isChecked())run.setValue("CloudLive",command());
            else if(run.value("CloudLive").toString().compare(command(),Qt::CaseInsensitive)==0)run.remove("CloudLive");
            run.sync();
            if(run.status()!=QSettings::NoError){status->setText(uiText("无法保存开机启动设置"));return;}
        }
        settings.setValue("ui/theme",modes[theme->checkedId()]);
        settings.setValue("ui/color",custom.name());
        settings.setValue("ui/language",language->checkedId()?"en":"zh");
        settings.sync();
        if(settings.status()!=QSettings::NoError){status->setText(uiText("无法保存设置"));return;}
        dialog.accept();
    });
    dialog.adjustSize();
    dialog.setFixedHeight(dialog.sizeHint().height());
    dialog.setMask(popupRegion(dialog.rect(),18));
    if(!window.isVisible()||window.isMinimized()){
        auto screen=QGuiApplication::screenAt(QCursor::pos());
        if(screen)dialog.move(screen->availableGeometry().center()-dialog.rect().center());
    }
    if(dialog.exec()==QDialog::Accepted){
        Theme::apply(settings);
        bool changed=Language::english()!=(language->checkedId()==1);
        Language::setEnglish(language->checkedId()==1);
        if(changed&&onChange)onChange();
    }
}
}
void addPreferences(QMenu *menu,QWidget &window,QSettings &settings,std::function<void()> changed){
    auto action=menu->addAction(uiText("设置"));
    action->setObjectName("settingsAction");
    QObject::connect(action,&QAction::triggered,&window,[&window,&settings,changed]{showPreferences(window,settings,changed);});
}
