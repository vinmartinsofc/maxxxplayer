#pragma once

#include <QWidget>

class QLabel;
class QMouseEvent;
class QEvent;
class QObject;
class QPushButton;
class QPoint;
class QSlider;

class TitleBarWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBarWidget(QWidget* parent = nullptr);

    void setMaximized(bool maximized);
    void setPlaylistVisible(bool visible);
    void setMuted(bool muted);
    void setVolume(int volume);
    void setCompactMode(bool compact);

signals:
    void openMusicRequested();
    void playlistToggleRequested();
    void miniPlayerRequested();
    void optionsRequested(const QPoint& globalPosition);
    void volumeChanged(int volume);
    void muteToggled();
    void minimizeRequested();
    void maximizeRequested();
    void closeRequested();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    QLabel* m_brandLabel;
    QLabel* m_domainLabel;
    QPushButton* m_openButton;
    QPushButton* m_miniPlayerButton;
    QPushButton* m_maximizeButton;
    QPushButton* m_optionsButton;
    QPushButton* m_minimizeButton;
    QPushButton* m_playlistButton;
    QPushButton* m_muteButton;
    QSlider* m_volumeSlider;
    bool m_compactMode = false;
};
