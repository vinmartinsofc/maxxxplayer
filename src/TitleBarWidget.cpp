#include "TitleBarWidget.h"

#include "ThemeTokens.h"

#include <QHBoxLayout>
#include <QEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QPoint>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QVBoxLayout>
#include <QWindow>

TitleBarWidget::TitleBarWidget(QWidget* parent)
    : QWidget(parent)
    , m_brandLabel(nullptr)
    , m_domainLabel(nullptr)
    , m_openButton(nullptr)
    , m_miniPlayerButton(nullptr)
    , m_maximizeButton(nullptr)
    , m_optionsButton(nullptr)
    , m_minimizeButton(nullptr)
    , m_playlistButton(nullptr)
    , m_muteButton(nullptr)
    , m_volumeSlider(nullptr)
{
    setFixedHeight(46);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(24, 0, 12, 0);
    layout->setSpacing(12);

    auto* brandLayout = new QVBoxLayout();
    brandLayout->setSpacing(0);
    m_brandLabel = new QLabel("MaXXXPlayer", this);
    m_brandLabel->setObjectName("titleBarBrand");
    m_domainLabel = new QLabel("MUSIC PLAYER", this);
    m_domainLabel->setObjectName("titleBarDomain");
    brandLayout->addWidget(m_brandLabel);
    brandLayout->addWidget(m_domainLabel);
    layout->addLayout(brandLayout);
    layout->addStretch();

    m_openButton = new QPushButton("Open music", this);
    m_miniPlayerButton = new QPushButton("Mini", this);
    m_playlistButton = new QPushButton("Hide playlist", this);
    m_optionsButton = new QPushButton("Options", this);
    m_muteButton = new QPushButton("M", this);
    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_openButton->setObjectName("openMusicButton");
    m_miniPlayerButton->setObjectName("miniModeButton");
    m_playlistButton->setObjectName("playlistToggleButton");
    m_optionsButton->setObjectName("optionsButton");
    m_muteButton->setObjectName("muteButton");
    m_volumeSlider->setObjectName("volumeSlider");
    m_openButton->setToolTip("Open audio files (Ctrl+O)");
    m_miniPlayerButton->setToolTip("Switch to the compact vertical player");
    m_miniPlayerButton->setAccessibleName("Switch to mini player");
    m_playlistButton->setToolTip("Show or hide the playlist");
    m_optionsButton->setToolTip("Appearance and artwork settings");
    m_muteButton->setToolTip("Mute or unmute (M)");
    m_muteButton->setAccessibleName("Mute");
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(70);
    m_volumeSlider->setFixedWidth(88);
    m_volumeSlider->setToolTip("Volume; double-click to reset to 100%");
    m_volumeSlider->setAccessibleName("Volume");
    m_volumeSlider->installEventFilter(this);
    layout->addWidget(m_openButton);
    layout->addWidget(m_miniPlayerButton);
    layout->addWidget(m_playlistButton);
    layout->addWidget(m_optionsButton);
    layout->addSpacing(10);
    layout->addWidget(m_muteButton);
    layout->addWidget(m_volumeSlider);

    m_minimizeButton = new QPushButton(QString::fromUtf8("\u2212"), this);
    m_maximizeButton = new QPushButton(QString::fromUtf8("\u25a1"), this);
    auto* close = new QPushButton(QString::fromUtf8("\u00d7"), this);
    m_minimizeButton->setObjectName("windowControl");
    m_maximizeButton->setObjectName("windowControl");
    close->setObjectName("windowClose");
    m_minimizeButton->setAccessibleName("Minimize");
    m_maximizeButton->setAccessibleName("Maximize or restore");
    close->setAccessibleName("Close");
    layout->addWidget(m_minimizeButton);
    layout->addWidget(m_maximizeButton);
    layout->addWidget(close);

    connect(m_openButton, &QPushButton::clicked, this, &TitleBarWidget::openMusicRequested);
    connect(m_miniPlayerButton, &QPushButton::clicked, this, &TitleBarWidget::miniPlayerRequested);
    connect(m_playlistButton, &QPushButton::clicked, this, &TitleBarWidget::playlistToggleRequested);
    connect(m_optionsButton, &QPushButton::clicked, this, [this] {
        emit optionsRequested(m_optionsButton->mapToGlobal(QPoint(0, m_optionsButton->height())));
    });
    connect(m_muteButton, &QPushButton::clicked, this, &TitleBarWidget::muteToggled);
    connect(m_volumeSlider, &QSlider::valueChanged, this, &TitleBarWidget::volumeChanged);
    connect(m_minimizeButton, &QPushButton::clicked, this, &TitleBarWidget::minimizeRequested);
    connect(m_maximizeButton, &QPushButton::clicked, this, &TitleBarWidget::maximizeRequested);
    connect(close, &QPushButton::clicked, this, &TitleBarWidget::closeRequested);
}

void TitleBarWidget::setMaximized(bool maximized)
{
    m_maximizeButton->setText(maximized ? QString::fromUtf8("\u2750") : QString::fromUtf8("\u25a1"));
    m_maximizeButton->setAccessibleName(
        m_compactMode ? "Return to full player" : maximized ? "Restore" : "Maximize");
}

void TitleBarWidget::setPlaylistVisible(bool visible)
{
    m_playlistButton->setText(visible ? "Hide playlist" : "Show playlist");
    m_playlistButton->setAccessibleName(visible ? "Hide playlist" : "Show playlist");
}

void TitleBarWidget::setMuted(bool muted)
{
    m_muteButton->setText(muted ? "M" : "M");
    m_muteButton->setProperty("muted", muted);
    m_muteButton->setAccessibleName(muted ? "Unmute" : "Mute");
    m_muteButton->setToolTip(muted ? "Unmute (M)" : "Mute (M)");
    m_muteButton->style()->unpolish(m_muteButton);
    m_muteButton->style()->polish(m_muteButton);
}

void TitleBarWidget::setVolume(int volume)
{
    const QSignalBlocker blocker(m_volumeSlider);
    m_volumeSlider->setValue(qBound(0, volume, 100));
}

void TitleBarWidget::setCompactMode(bool compact)
{
    m_compactMode = compact;
    m_domainLabel->setVisible(!compact);
    m_openButton->setVisible(!compact);
    m_playlistButton->setVisible(!compact);
    m_optionsButton->setVisible(!compact);
    m_muteButton->setVisible(!compact);
    m_volumeSlider->setVisible(!compact);
    m_miniPlayerButton->setVisible(!compact);
    m_minimizeButton->setAccessibleName("Minimize");
    m_maximizeButton->setAccessibleName(
        compact ? "Return to full player" : "Maximize or restore");
}

bool TitleBarWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_volumeSlider && event->type() == QEvent::MouseButtonDblClick) {
        m_volumeSlider->setValue(100);
        event->accept();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void TitleBarWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (QWindow* handle = window()->windowHandle(); handle && handle->startSystemMove()) {
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void TitleBarWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        emit maximizeRequested();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}
