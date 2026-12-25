#pragma once
#include <QElapsedTimer>
#include <QWidget>

class Stage;
class PlaybackBar;
class QHBoxLayout;
class QPushButton;
class PlayerCombo;

class FullscreenControls final : public QWidget {
public:
    FullscreenControls(Stage *stage,QHBoxLayout *bar,QWidget *controls,PlaybackBar *playback,QPushButton *mute);
    void enter();
    void leave();
    void track(const QPoint &cursor,bool active);
    int platform() const;
private:
    Stage *stage;
    QHBoxLayout *bar,*row;
    QWidget *controls;
    PlaybackBar *playback;
    QPushButton *mute,*channelMute;
    PlayerCombo *channels;
    QElapsedTimer outside;
    int position;
    void syncChannel();
    void resizeEvent(QResizeEvent *event) override;
};
