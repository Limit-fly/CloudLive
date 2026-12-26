#include "ui/Language.h"
#include "Tray.h"
#include "Preferences.h"
#include "ui/PopupShape.h"
#include <QCheckBox>
#include <QCloseEvent>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QVBoxLayout>

namespace {
constexpr auto preference="window/closeAction";
enum Choice { Ask, ToTray, Exit };

class Tray final:public QObject {
    QWidget &window;
    QSettings &settings;
    QSystemTrayIcon icon;
    QMenu menu;
    bool asking=false;

    void restore(){
        if(window.isMinimized())window.setWindowState(window.windowState()&~Qt::WindowMinimized);
        window.show();
        QWidget *target=QApplication::activeModalWidget();
        if(!target)target=&window;
        target->raise();
        target->activateWindow();
    }
    void save(int choice){
        settings.setValue(preference,choice);
        settings.sync();
    }
    void addSettings(QMenu *parent){
        auto choices=parent->addMenu(uiText("关闭窗口时"));
        const QStringList labels={uiText("每次询问"),uiText("最小化到托盘"),uiText("退出程序")};
        for(int i=0;i<labels.size();++i){
            auto action=choices->addAction(labels[i]);
            connect(action,&QAction::triggered,this,[this,i]{save(i);});
        }
        connect(choices,&QMenu::aboutToShow,this,[this,choices]{
            const QStringList labels={uiText("每次询问"),uiText("最小化到托盘"),uiText("退出程序")};
            int saved=settings.value(preference,Ask).toInt();
            for(int i=0;i<labels.size();++i)
                choices->actions()[i]->setText((saved==i?"✓  ":"    ")+labels[i]);
        });
    }
    int prompt(){
        QDialog box(&window,Qt::Dialog|Qt::FramelessWindowHint);
        box.setObjectName("updateBox");
        box.setWindowTitle(uiText("云上直播 · 关闭窗口"));
        auto layout=new QVBoxLayout(&box);
        layout->setContentsMargins(24,22,24,22);
        layout->setSpacing(14);
        auto title=new QLabel(uiText("关闭云上直播"), &box);
        title->setObjectName("updateTitle");
        layout->addWidget(title);
        layout->addWidget(new QLabel(uiText("最小化到托盘后，直播仍会播放并使用流量。"), &box));
        auto remember=new QCheckBox(uiText("记住我的选择"),&box);
        remember->setObjectName("rememberClose");
        layout->addWidget(remember);
        auto buttons=new QHBoxLayout;
        buttons->setSpacing(10);
        layout->addLayout(buttons);
        auto add=[&](QString label,int result,int width){
            auto button=new QPushButton(label,&box);
            button->setMinimumSize(width,36);
            button->setAutoDefault(false);
            if(result==ToTray)button->setObjectName("accent");
            buttons->addWidget(button);
            connect(button,&QPushButton::clicked,&box,[&box,result]{box.done(result);});
        };
        add(uiText("取消"),Ask,72);
        add(uiText("退出程序"),Exit,98);
        add(uiText("最小化到托盘"),ToTray,Language::english()?156:126);
        box.adjustSize();
        box.setFixedSize(box.size());
        box.setMask(popupRegion(box.rect(),18));
        const int result=box.exec();
        if(result!=Ask&&remember->isChecked())save(result);
        return result;
    }
    bool eventFilter(QObject *source,QEvent *event)override{
        if(source!=&window||event->type()!=QEvent::Close||qApp->isSavingSession())return false;
        if(asking){event->ignore();return true;}
        if(!icon.isVisible()||!QSystemTrayIcon::isSystemTrayAvailable())return false;
        int choice=settings.value(preference,Ask).toInt();
        if(choice!=ToTray&&choice!=Exit){
            asking=true;
            choice=prompt();
            asking=false;
        }
        if(choice==Exit)return false;
        event->ignore();
        if(choice==ToTray)window.hide();
        return true;
    }
public:
    Tray(QWidget &w,QSettings &s,QMenu *account,std::function<void()> changed):QObject(&w),window(w),settings(s),icon(this){
        menu.addAction(uiText("显示主窗口"),this,[this]{restore();});
        addSettings(&menu);
        addPreferences(&menu,window,settings,changed);
        addSettings(account);
        menu.addSeparator();
        menu.addAction(uiText("退出程序"),qApp,&QCoreApplication::quit);
        icon.setIcon(window.windowIcon());
        icon.setToolTip("CloudLive");
        icon.setContextMenu(&menu);
        connect(&icon,&QSystemTrayIcon::activated,this,[this](QSystemTrayIcon::ActivationReason reason){
            if(reason==QSystemTrayIcon::Trigger||reason==QSystemTrayIcon::DoubleClick)restore();
        });
        icon.show();
        window.installEventFilter(this);
    }
    ~Tray()override{icon.hide();icon.setContextMenu(nullptr);}
};
}
void attachTray(QWidget &window,QSettings &settings,QMenu *account,std::function<void()> changed){
    if(QSystemTrayIcon::isSystemTrayAvailable())new Tray(window,settings,account,changed);
    addPreferences(account,window,settings,changed);
}
