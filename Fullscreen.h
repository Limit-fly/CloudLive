#pragma once
#include <QTimer>
#include <QElapsedTimer>
#include <QBoxLayout>
#include <QPushButton>
#include <functional>
class Stage;
class FullscreenControls;
class QShortcut;

class Fullscreen final : public QObject {
public:
    Fullscreen(QWidget *window,Stage *stage,QWidget *header,QWidget *bottom,QWidget *gifts,QVBoxLayout *body);
    void setControls(FullscreenControls *panel){controls=panel;}
    void addButtons(QHBoxLayout *row);
    void setPlaying(bool on);
    bool chatVisible(int site)const{return open[site];}
    void closeChat(int site);
    std::function<void()> restore;
private:
    QWidget *window,*header,*bottom,*gifts;
    Stage *stage;
    FullscreenControls *controls=nullptr;
    QVBoxLayout *body;
    QPushButton *desktop,*workArea,*exitButton;
    QTimer poll;
    QElapsedTimer outside[3];
    bool open[3]={},blocked[3]={},playing=false,hadGifts=false;
    int mode=0,spacing=0;
    QMargins margins;
    QSize minimum;
    QRect previous;
    bool maximized=false;
    QShortcut *escape=nullptr;
    void toggle(int key);
    void leave();
    void track();
};
