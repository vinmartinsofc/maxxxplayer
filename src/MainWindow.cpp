#include "MainWindow.h"

#include "AudioFileScanner.h"
#include "PlaylistFile.h"
#include "ThemeTokens.h"
#include "WaveformWidget.h"

#include <QDragEnterEvent>
#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QDesktopServices>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMediaMetaData>
#include <QMimeData>
#include <QMetaType>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSettings>
#include <QShortcut>
#include <QSplitter>
#include <QSplitterHandle>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QWindow>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cstring>
#include <cwchar>
#include <functional>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <ShlObj.h>
#include <shobjidl.h>
#endif

namespace
{
QLabel* makeLabel(const QString& text, const QString& objectName, QWidget* parent = nullptr)
{
    auto* label = new QLabel(text, parent);
    label->setObjectName(objectName);
    return label;
}

enum class TransportIcon
{
    Previous,
    Play,
    Pause,
    Next
};

QIcon makeTransportIcon(TransportIcon icon, const QColor& color)
{
    constexpr int size = 20;
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);

    QPainterPath triangle;
    if (icon == TransportIcon::Play) {
        triangle.moveTo(6, 3);
        triangle.lineTo(6, 17);
        triangle.lineTo(17, 10);
        triangle.closeSubpath();
        painter.drawPath(triangle);
        return QIcon(pixmap);
    }

    if (icon == TransportIcon::Pause) {
        painter.drawRoundedRect(QRectF(5, 4, 4, 12), 1, 1);
        painter.drawRoundedRect(QRectF(11, 4, 4, 12), 1, 1);
        return QIcon(pixmap);
    }

    const bool previous = icon == TransportIcon::Previous;
    painter.drawRoundedRect(QRectF(previous ? 3 : 15, 4, 2, 12), 1, 1);
    if (previous) {
        triangle.moveTo(15, 4);
        triangle.lineTo(15, 16);
        triangle.lineTo(6, 10);
    } else {
        triangle.moveTo(5, 4);
        triangle.lineTo(5, 16);
        triangle.lineTo(14, 10);
    }
    triangle.closeSubpath();
    painter.drawPath(triangle);
    return QIcon(pixmap);
}

QString formatTime(qint64 milliseconds)
{
    const qint64 totalSeconds = qMax<qint64>(0, milliseconds) / 1000;
    const qint64 seconds = totalSeconds % 60;
    const qint64 minutes = (totalSeconds / 60) % 60;
    const qint64 hours = totalSeconds / 3600;

    if (hours > 0) {
        return QString("%1:%2:%3")
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }
    return QString("%1:%2")
        .arg(totalSeconds / 60, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

QString metadataText(const QVariant& value)
{
    if (!value.isValid()) {
        return {};
    }
    if (value.metaType() == QMetaType::fromType<QStringList>()) {
        return value.toStringList().join(", ").trimmed();
    }
    return value.toString().trimmed();
}

bool sameLocalPath(const QString& first, const QString& second)
{
    const auto normalize = [](const QString& path) {
        if (path.isEmpty()) {
            return QString();
        }
        const QFileInfo fileInfo(path);
        const QString canonical = fileInfo.canonicalFilePath();
        return QDir::cleanPath(canonical.isEmpty() ? fileInfo.absoluteFilePath() : canonical)
            .toCaseFolded();
    };
    return normalize(first) == normalize(second);
}

QString trackPathIdentity(const QString& path)
{
    if (path.isEmpty()) {
        return {};
    }
    const QFileInfo fileInfo(path);
    const QString canonical = fileInfo.canonicalFilePath();
    return QDir::cleanPath(canonical.isEmpty() ? fileInfo.absoluteFilePath() : canonical)
        .toCaseFolded();
}

#ifdef _WIN32
QColor taskbarIconColor()
{
    QSettings settings(
        "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        QSettings::NativeFormat);
    const bool lightTaskbar = settings.value("SystemUsesLightTheme", 1).toInt() != 0;
    return lightTaskbar ? QColor(0x2F, 0x33, 0x38) : QColor(Qt::white);
}

HICON makeNativeIcon(const QIcon& icon)
{
    const QImage image = icon.pixmap(32, 32).toImage().convertToFormat(QImage::Format_ARGB32);
    if (image.isNull()) {
        return nullptr;
    }

    BITMAPINFO bitmapInfo{};
    bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth = image.width();
    bitmapInfo.bmiHeader.biHeight = -image.height();
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;
    void* pixels = nullptr;
    HBITMAP colorBitmap = CreateDIBSection(nullptr, &bitmapInfo, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!colorBitmap || !pixels) {
        if (colorBitmap) {
            DeleteObject(colorBitmap);
        }
        return nullptr;
    }
    std::memcpy(pixels, image.constBits(), static_cast<size_t>(image.sizeInBytes()));

    HBITMAP maskBitmap = CreateBitmap(image.width(), image.height(), 1, 1, nullptr);
    if (!maskBitmap) {
        DeleteObject(colorBitmap);
        return nullptr;
    }

    ICONINFO iconInfo{};
    iconInfo.fIcon = TRUE;
    iconInfo.hbmMask = maskBitmap;
    iconInfo.hbmColor = colorBitmap;
    const HICON nativeIcon = CreateIconIndirect(&iconInfo);
    DeleteObject(maskBitmap);
    DeleteObject(colorBitmap);
    return nativeIcon;
}

void setThumbnailButton(THUMBBUTTON& button, UINT id, const wchar_t* tooltip,
                        const QIcon& icon, bool enabled)
{
    button.dwMask = THB_ICON | THB_TOOLTIP | THB_FLAGS;
    button.iId = id;
    button.hIcon = makeNativeIcon(icon);
    button.dwFlags = enabled ? THBF_ENABLED : THBF_DISABLED;
    constexpr size_t tooltipCapacity = sizeof(button.szTip) / sizeof(button.szTip[0]);
    std::wcsncpy(button.szTip, tooltip, tooltipCapacity - 1);
    button.szTip[tooltipCapacity - 1] = L'\0';
}
#endif
}

MainWindow::MainWindow(QWidget* parent)
    : MainWindow(QStringList{}, parent)
{
}

MainWindow::MainWindow(const QStringList& audioPaths, QWidget* parent)
    : QMainWindow(parent)
    , m_titleLabel(nullptr)
    , m_artistLabel(nullptr)
    , m_bpmLabel(nullptr)
    , m_keyLabel(nullptr)
    , m_artworkLabel(nullptr)
    , m_positionLabel(nullptr)
    , m_durationLabel(nullptr)
    , m_playlistCountLabel(nullptr)
    , m_playlistStatusLabel(nullptr)
    , m_playlistWidget(nullptr)
    , m_playlistArea(nullptr)
    , m_previousButton(nullptr)
    , m_playButton(nullptr)
    , m_nextButton(nullptr)
    , m_shuffleButton(nullptr)
    , m_repeatButton(nullptr)
    , m_miniPreviousButton(nullptr)
    , m_miniPlayButton(nullptr)
    , m_miniNextButton(nullptr)
    , m_muteButton(nullptr)
    , m_volumeSlider(nullptr)
    , m_waveform(nullptr)
    , m_stage(nullptr)
    , m_stageLayout(nullptr)
    , m_miniLayout(nullptr)
    , m_contentWidget(nullptr)
    , m_miniPlayer(nullptr)
    , m_miniArtworkLabel(nullptr)
    , m_miniTitleLabel(nullptr)
    , m_miniArtistLabel(nullptr)
    , m_titleBar(nullptr)
    , m_optionsMenu(nullptr)
    , m_darkThemeAction(nullptr)
    , m_lightThemeAction(nullptr)
    , m_openPlaylistAction(nullptr)
    , m_savePlaylistAction(nullptr)
    , m_playback(new PlaybackService(this))
    , m_waveformAnalysis(new WaveformAnalysisService(this))
    , m_artworkBlur(new ArtworkBlurService(this))
    , m_scanWatcher(new QFutureWatcher<QStringList>(this))
    , m_sessionSearchWatcher(new QFutureWatcher<QStringList>(this))
{
    const QSettings settings;
    m_lightTheme = settings.value("appearance/theme", "dark").toString() == "light";
    m_blurLevel = qBound(0, settings.value("appearance/artworkBlur", 2).toInt(), 3);
    m_shuffleEnabled = settings.value("playback/shuffle", false).toBool();
    const int repeatMode = settings.value("playback/repeatMode", 0).toInt();
    if (repeatMode >= static_cast<int>(RepeatMode::Off)
        && repeatMode <= static_cast<int>(RepeatMode::One)) {
        m_repeatMode = static_cast<RepeatMode>(repeatMode);
    }

    setWindowFlag(Qt::FramelessWindowHint);
    setWindowTitle("MaXXXPlayer");
    setMinimumSize(720, 560);
    resize(960, 620);
    setAcceptDrops(true);

    connect(m_scanWatcher, &QFutureWatcher<QStringList>::finished, this, [this] {
        m_scanInFlight = false;
        const bool discardResult = m_discardCurrentScanResult;
        m_discardCurrentScanResult = false;
        const int addedCount = discardResult ? 0 : appendTracks(m_scanWatcher->result());
        if (!m_pendingScans.isEmpty()) {
            startNextScan();
            return;
        }

        if (discardResult) {
            return;
        }
        QString playlistLoadSummary;
        if (m_loadingPlaylist) {
            playlistLoadSummary = QString("Loaded %1 track(s)").arg(m_playlistWidget->count());
            if (m_pendingPlaylistSkippedCount > 0) {
                playlistLoadSummary += QString("; skipped %1 missing or unsupported")
                    .arg(m_pendingPlaylistSkippedCount);
            }
            m_loadingPlaylist = false;
            m_pendingPlaylistSkippedCount = 0;
        } else if (m_restoringSession) {
            playlistLoadSummary = QString("Restored %1 track(s)").arg(m_playlistWidget->count());
            if (m_sessionSkippedCount > 0) {
                playlistLoadSummary += QString("; skipped %1 unavailable")
                    .arg(m_sessionSkippedCount);
            }
            m_restoringSession = false;
            m_sessionSkippedCount = 0;
        } else if (addedCount > 0) {
            m_playlistStatusLabel->setText(QString("Added %1 track(s)").arg(addedCount));
        } else if (m_playlistWidget->count() == 0) {
            m_playlistStatusLabel->setText("No supported audio files found");
        } else {
            m_playlistStatusLabel->setText("No new tracks to add");
        }

        bool startedTrack = false;
        if (!m_pendingAutoplayPath.isEmpty()) {
            const QString autoplayPath = m_pendingAutoplayPath;
            m_pendingAutoplayPath.clear();
            for (int row = 0; row < m_playlistWidget->count(); ++row) {
                const QString queuedPath = m_playlistWidget->item(row)->data(Qt::UserRole).toString();
                if (sameLocalPath(queuedPath, autoplayPath)) {
                    startTrack(row);
                    startedTrack = true;
                    break;
                }
            }
        }
        if (startedTrack && m_sessionRestorePending && !m_sessionRestoreWasPlaying) {
            m_playback->pause();
        }
        if (!startedTrack && m_autoplayFirstTrack && m_playlistWidget->count() > 0) {
            startTrack(0);
        }
        m_autoplayFirstTrack = false;
        if (!playlistLoadSummary.isEmpty()) {
            m_playlistStatusLabel->setText(playlistLoadSummary);
        }
    });
    connect(m_sessionSearchWatcher, &QFutureWatcher<QStringList>::finished, this, [this] {
        if (m_ignoreSessionSearchResult) {
            m_ignoreSessionSearchResult = false;
            return;
        }
        QHash<QString, QStringList> matchesByName;
        for (const QString& path : m_sessionSearchWatcher->result()) {
            matchesByName[QFileInfo(path).fileName().toCaseFolded()].append(path);
        }

        QStringList resolvedPaths = m_sessionTrackPaths;
        for (QString& path : resolvedPaths) {
            const QFileInfo originalFile(path);
            if (originalFile.exists() && originalFile.isFile()) {
                continue;
            }
            QStringList& matches = matchesByName[originalFile.fileName().toCaseFolded()];
            if (!matches.isEmpty()) {
                path = matches.takeFirst();
            }
        }
        restoreSessionTracks(resolvedPaths);
    });
    connect(m_playback, &PlaybackService::playbackStateChanged, this, &MainWindow::updatePlayButton);
    connect(m_playback, &PlaybackService::playbackStateChanged, this, [this](bool isPlaying) {
        if (isPlaying && m_playlistStatusLabel->text() == "Loading track...") {
            m_playlistStatusLabel->setText("Ready");
        }
    });
    connect(m_playback, &PlaybackService::mediaLoaded, this, [this] {
        if (m_sessionRestorePending
            && sameLocalPath(m_sessionRestorePath, m_playback->source().toLocalFile())) {
            m_playback->setPosition(m_sessionRestorePosition);
            if (m_sessionRestoreWasPlaying) {
                m_playback->play();
            } else {
                m_playback->pause();
            }
            m_sessionRestorePending = false;
        }
        if (m_playlistStatusLabel->text() == "Loading track...") {
            m_playlistStatusLabel->setText("Ready");
        }
    });
    connect(m_playback, &PlaybackService::volumeChanged, this, [this](float volume) {
        m_titleBar->setVolume(qRound(volume * 100.0f));
    });
    connect(m_playback, &PlaybackService::mutedChanged, this, [this](bool muted) {
        m_titleBar->setMuted(muted);
    });
    connect(m_playback, &PlaybackService::positionChanged, this, &MainWindow::updatePlaybackPosition);
    connect(m_playback, &PlaybackService::durationChanged, this, &MainWindow::updatePlaybackDuration);
    connect(m_playback, &PlaybackService::seekableChanged, this, &MainWindow::updateSeekable);
    connect(m_playback, &PlaybackService::metaDataChanged, this, &MainWindow::updateTrackMetadata);
    connect(m_playback, &PlaybackService::endOfMedia, this, &MainWindow::advanceAfterEnd);
    connect(m_playback, &PlaybackService::errorOccurred, this, [this](const QString& message) {
        m_playlistStatusLabel->setText(QString("Playback error: %1").arg(message));
    });
    connect(m_waveformAnalysis, &WaveformAnalysisService::waveformReady, this,
            [this](const QString& path, const QByteArray& peaks) {
        if (!isTrackQueued(path) || !sameLocalPath(path, m_playback->source().toLocalFile())) {
            return;
        }
        m_waveform->setPeaks(peaks);
        m_waveform->setAnalysisPending(false);
    });
    connect(m_waveformAnalysis, &WaveformAnalysisService::featuresReady, this,
            [this](const QString& path, int tagBpm, const QString& tagKey,
                   int estimatedBpm, const QString& estimatedKey) {
        if (!isTrackQueued(path) || !sameLocalPath(path, m_playback->source().toLocalFile())) {
            return;
        }
        m_bpmLabel->setText(tagBpm > 0 ? QString("BPM  %1").arg(tagBpm)
                                      : estimatedBpm > 0 ? QString("BPM  ~%1").arg(estimatedBpm)
                                                         : "BPM  --");
        m_keyLabel->setText(!tagKey.isEmpty() ? QString("KEY  %1").arg(tagKey)
                                             : !estimatedKey.isEmpty() ? QString("KEY  ~%1").arg(estimatedKey)
                                                                       : "KEY  --");
    });
    connect(m_waveformAnalysis, &WaveformAnalysisService::analysisFailed, this,
            [this](const QString& path, const QString& error) {
        if (!isTrackQueued(path) || !sameLocalPath(path, m_playback->source().toLocalFile())) {
            return;
        }
        m_waveform->setPeaks({});
        m_waveform->setAnalysisPending(false);
        m_playlistStatusLabel->setText(QString("Waveform unavailable: %1").arg(error));
    });
    connect(m_artworkBlur, &ArtworkBlurService::imageReady, this,
            [this](const QString& path, const QImage& cover, const QImage& backdrop,
                   qreal coverDevicePixelRatio, int blurLevel) {
        if (!isTrackQueued(path) || !sameLocalPath(path, m_playback->source().toLocalFile())
            || blurLevel != m_blurLevel) {
            return;
        }
        m_artworkLabel->setText({});
        QPixmap coverPixmap = QPixmap::fromImage(cover);
        coverPixmap.setDevicePixelRatio(coverDevicePixelRatio);
        m_artworkLabel->setPixmap(coverPixmap);
        updateMiniArtwork(cover);
        m_stage->setBackdropImage(backdrop);
    });

    auto* central = new QWidget(this);
    central->setObjectName("centralSurface");
    central->setAcceptDrops(true);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_titleBar = new TitleBarWidget(central);
    root->addWidget(m_titleBar);
    connect(m_titleBar, &TitleBarWidget::minimizeRequested, this, &QWidget::showMinimized);
    connect(m_titleBar, &TitleBarWidget::maximizeRequested, this, [this] {
        if (m_miniPlayerMode) {
            setMiniPlayerMode(false);
        } else {
            isMaximized() ? showNormal() : showMaximized();
            m_titleBar->setMaximized(isMaximized());
        }
    });
    connect(m_titleBar, &TitleBarWidget::closeRequested, this, &QWidget::close);
    connect(m_titleBar, &TitleBarWidget::openMusicRequested, this, &MainWindow::openMusicFiles);
    connect(m_titleBar, &TitleBarWidget::miniPlayerRequested, this, [this] {
        setMiniPlayerMode(true);
    });
    connect(m_titleBar, &TitleBarWidget::playlistToggleRequested,
            this, &MainWindow::togglePlaylistVisibility);
    connect(m_titleBar, &TitleBarWidget::optionsRequested, this, &MainWindow::showOptionsMenu);
    connect(m_titleBar, &TitleBarWidget::volumeChanged, this, [this](int volume) {
        m_playback->setVolume(static_cast<float>(volume) / 100.0f);
    });
    connect(m_titleBar, &TitleBarWidget::muteToggled, this, &MainWindow::toggleMute);

    m_contentWidget = new QWidget(central);
    m_contentWidget->setObjectName("mainContent");
    auto* contentLayout = new QVBoxLayout(m_contentWidget);
    contentLayout->setContentsMargins(26, 12, 26, 12);
    contentLayout->setSpacing(0);

    m_stage = new AmbientStageWidget(m_contentWidget);
    m_stage->setObjectName("ambientStage");
    m_stage->setMinimumHeight(320);
    m_stageLayout = new QVBoxLayout(m_stage);
    m_stageLayout->setContentsMargins(0, 0, 0, 16);
    m_stageLayout->setSpacing(0);

    auto* nowPlaying = new QHBoxLayout();
    nowPlaying->setSpacing(22);
    m_artworkLabel = makeLabel("MX", "coverSlot", m_stage);
    m_artworkLabel->setAlignment(Qt::AlignCenter);
    m_artworkLabel->setFixedSize(148, 148);
    nowPlaying->addWidget(m_artworkLabel);

    auto* trackInfo = new QVBoxLayout();
    trackInfo->setSpacing(6);
    trackInfo->addWidget(makeLabel("NOW PLAYING", "eyebrow"));
    m_titleLabel = makeLabel("No track selected", "trackTitle");
    m_artistLabel = makeLabel("Drop music files or a folder to get started", "artist");
    trackInfo->addWidget(m_titleLabel);
    trackInfo->addWidget(m_artistLabel);
    trackInfo->addStretch();
    nowPlaying->addLayout(trackInfo, 1);

    auto* metadata = new QHBoxLayout();
    metadata->setSpacing(8);
    m_bpmLabel = makeLabel("BPM  --", "metadataChip");
    m_keyLabel = makeLabel("KEY  --", "metadataChip");
    QFont telemetryFont(QString::fromLatin1(ThemeTokens::MonospaceFont));
    telemetryFont.setStyleHint(QFont::Monospace);
    m_bpmLabel->setFont(telemetryFont);
    m_keyLabel->setFont(telemetryFont);
    metadata->addWidget(m_bpmLabel);
    metadata->addWidget(m_keyLabel);
    nowPlaying->addLayout(metadata, 0);
    m_stageLayout->addLayout(nowPlaying);
    m_stageLayout->addSpacing(18);

    m_waveform = new WaveformWidget(m_stage);
    m_waveform->setObjectName("waveform");
    m_waveform->setMinimumHeight(40);
    m_waveform->setMaximumHeight(56);
    m_stageLayout->addWidget(m_waveform, 1);

    auto* timeline = new QHBoxLayout();
    timeline->addStretch();
    m_positionLabel = makeLabel("--:--", "time");
    m_durationLabel = makeLabel("--:--", "time");
    auto* separator = makeLabel("/", "timeSeparator");
    m_positionLabel->setFont(telemetryFont);
    m_durationLabel->setFont(telemetryFont);
    timeline->addWidget(m_positionLabel);
    timeline->addWidget(separator);
    timeline->addWidget(m_durationLabel);
    timeline->addStretch();
    m_stageLayout->addSpacing(8);
    m_stageLayout->addLayout(timeline);

    auto* transport = new QHBoxLayout();
    transport->addStretch();
    m_shuffleButton = new QPushButton("Shuffle", m_stage);
    m_shuffleButton->setObjectName("modeButton");
    m_shuffleButton->setCheckable(true);
    m_shuffleButton->setAccessibleName("Shuffle");
    m_shuffleButton->setToolTip("Play tracks in random order");
    m_previousButton = new QPushButton(m_stage);
    m_playButton = new QPushButton(m_stage);
    m_nextButton = new QPushButton(m_stage);
    m_repeatButton = new QPushButton(m_stage);
    m_repeatButton->setObjectName("modeButton");
    m_repeatButton->setCheckable(true);
    m_repeatButton->setAccessibleName("Repeat: Off");
    m_previousButton->setObjectName("previousButton");
    m_playButton->setObjectName("playButton");
    m_nextButton->setObjectName("nextButton");
    m_previousButton->setIcon(makeTransportIcon(TransportIcon::Previous, QColor(ThemeTokens::TextPrimary)));
    m_playButton->setIcon(makeTransportIcon(TransportIcon::Play, QColor(ThemeTokens::Canvas)));
    m_nextButton->setIcon(makeTransportIcon(TransportIcon::Next, QColor(ThemeTokens::TextPrimary)));
    m_previousButton->setIconSize(QSize(18, 18));
    m_playButton->setIconSize(QSize(20, 20));
    m_nextButton->setIconSize(QSize(18, 18));
    m_previousButton->setEnabled(false);
    m_playButton->setEnabled(false);
    m_nextButton->setEnabled(false);
    transport->addWidget(m_shuffleButton);
    transport->addSpacing(6);
    transport->addWidget(m_previousButton);
    transport->addSpacing(10);
    transport->addWidget(m_playButton);
    transport->addSpacing(10);
    transport->addWidget(m_nextButton);
    transport->addSpacing(6);
    transport->addWidget(m_repeatButton);
    transport->addStretch();
    m_stageLayout->addSpacing(14);
    m_stageLayout->addLayout(transport);
    m_stageLayout->addSpacing(16);

    m_playlistArea = new QWidget(m_contentWidget);
    m_playlistArea->setObjectName("playlistArea");
    m_playlistArea->setMinimumHeight(120);
    auto* playlistLayout = new QVBoxLayout(m_playlistArea);
    playlistLayout->setContentsMargins(0, 12, 0, 0);
    playlistLayout->setSpacing(6);
    auto* playlistHeader = new QHBoxLayout();
    playlistHeader->addWidget(makeLabel("PLAYLIST", "eyebrow"));
    playlistHeader->addStretch();
    m_playlistStatusLabel = makeLabel("Drop files or folders to add music", "playlistStatus");
    playlistHeader->addWidget(m_playlistStatusLabel);
    m_playlistCountLabel = makeLabel("0 tracks", "time");
    m_playlistCountLabel->setFont(telemetryFont);
    playlistHeader->addSpacing(14);
    playlistHeader->addWidget(m_playlistCountLabel);
    playlistLayout->addLayout(playlistHeader);

    m_playlistWidget = new QListWidget(m_playlistArea);
    m_playlistWidget->setObjectName("playlist");
    m_playlistWidget->setFrameShape(QFrame::NoFrame);
    m_playlistWidget->setAcceptDrops(true);
    m_playlistWidget->setDragEnabled(true);
    m_playlistWidget->setDropIndicatorShown(true);
    m_playlistWidget->setDefaultDropAction(Qt::MoveAction);
    m_playlistWidget->setDragDropMode(QAbstractItemView::InternalMove);
    m_playlistWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_playlistWidget->setMinimumHeight(80);
    playlistLayout->addWidget(m_playlistWidget, 1);

    auto* contentSplitter = new QSplitter(Qt::Vertical, m_contentWidget);
    contentSplitter->setObjectName("contentSplitter");
    contentSplitter->setChildrenCollapsible(false);
    contentSplitter->setHandleWidth(8);
    contentSplitter->addWidget(m_stage);
    contentSplitter->addWidget(m_playlistArea);
    contentSplitter->setStretchFactor(0, 3);
    contentSplitter->setStretchFactor(1, 2);
    contentSplitter->setSizes({350, 190});
    if (QSplitterHandle* handle = contentSplitter->handle(1)) {
        handle->setCursor(Qt::SplitVCursor);
        handle->setToolTip("Drag to resize the playlist");
    }
    contentLayout->addWidget(contentSplitter, 1);
    root->addWidget(m_contentWidget, 1);

    m_miniPlayer = new QWidget(central);
    m_miniPlayer->setObjectName("miniPlayer");
    m_miniLayout = new QVBoxLayout(m_miniPlayer);
    m_miniLayout->setContentsMargins(18, 12, 18, 18);
    m_miniLayout->setSpacing(10);
    m_miniArtworkLabel = makeLabel("MX", "miniCover", m_miniPlayer);
    m_miniArtworkLabel->setAlignment(Qt::AlignCenter);
    m_miniArtworkLabel->setFixedSize(190, 190);
    m_miniArtworkLabel->setScaledContents(true);
    m_miniLayout->addWidget(m_miniArtworkLabel, 0, Qt::AlignHCenter);
    m_miniTitleLabel = makeLabel("No track selected", "miniTrackTitle", m_miniPlayer);
    m_miniTitleLabel->setAlignment(Qt::AlignCenter);
    m_miniTitleLabel->setWordWrap(true);
    m_miniLayout->addWidget(m_miniTitleLabel);
    m_miniArtistLabel = makeLabel("No artist", "miniArtist", m_miniPlayer);
    m_miniArtistLabel->setAlignment(Qt::AlignCenter);
    m_miniArtistLabel->setWordWrap(true);
    m_miniLayout->addWidget(m_miniArtistLabel);
    m_miniLayout->addStretch();
    auto* miniTransport = new QHBoxLayout();
    miniTransport->addStretch();
    m_miniPreviousButton = new QPushButton(m_miniPlayer);
    m_miniPlayButton = new QPushButton(m_miniPlayer);
    m_miniNextButton = new QPushButton(m_miniPlayer);
    m_miniPreviousButton->setObjectName("transportButton");
    m_miniPlayButton->setObjectName("playButton");
    m_miniNextButton->setObjectName("transportButton");
    m_miniPreviousButton->setIcon(makeTransportIcon(
        TransportIcon::Previous, QColor(ThemeTokens::TextPrimary)));
    m_miniPlayButton->setIcon(makeTransportIcon(TransportIcon::Play, QColor(ThemeTokens::Canvas)));
    m_miniNextButton->setIcon(makeTransportIcon(TransportIcon::Next, QColor(ThemeTokens::TextPrimary)));
    m_miniPreviousButton->setAccessibleName("Previous track");
    m_miniPlayButton->setAccessibleName("Play");
    m_miniNextButton->setAccessibleName("Next track");
    m_miniPreviousButton->setEnabled(false);
    m_miniPlayButton->setEnabled(false);
    m_miniNextButton->setEnabled(false);
    miniTransport->addWidget(m_miniPreviousButton);
    miniTransport->addSpacing(14);
    miniTransport->addWidget(m_miniPlayButton);
    miniTransport->addSpacing(14);
    miniTransport->addWidget(m_miniNextButton);
    miniTransport->addStretch();
    m_miniLayout->addLayout(miniTransport);
    root->addWidget(m_miniPlayer, 1);
    m_miniPlayer->hide();

    setCentralWidget(central);

    connect(m_shuffleButton, &QPushButton::clicked, this, [this](bool enabled) {
        setShuffleEnabled(enabled);
    });
    connect(m_repeatButton, &QPushButton::clicked, this, &MainWindow::cycleRepeatMode);
    connect(m_previousButton, &QPushButton::clicked, this, &MainWindow::playPrevious);
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::toggleSelectedTrack);
    connect(m_nextButton, &QPushButton::clicked, this, &MainWindow::playNext);
    connect(m_miniPreviousButton, &QPushButton::clicked, this, &MainWindow::playPrevious);
    connect(m_miniPlayButton, &QPushButton::clicked, this, &MainWindow::toggleSelectedTrack);
    connect(m_miniNextButton, &QPushButton::clicked, this, &MainWindow::playNext);
    connect(m_playlistWidget, &QListWidget::itemActivated, this, [this](QListWidgetItem* item) {
        startTrack(m_playlistWidget->row(item));
    });
    connect(m_playlistWidget, &QListWidget::currentRowChanged, this, [this] {
        updateTransportControls();
    });
    m_playlistWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_playlistWidget, &QListWidget::customContextMenuRequested,
            this, &MainWindow::showPlaylistContextMenu);
    connect(m_waveform, &WaveformWidget::seekRequested, m_playback, &PlaybackService::setPosition);

    auto* openShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_O), this);
    openShortcut->setContext(Qt::WindowShortcut);
    connect(openShortcut, &QShortcut::activated, this, &MainWindow::openMusicFiles);
    auto* playbackShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    playbackShortcut->setContext(Qt::WindowShortcut);
    playbackShortcut->setAutoRepeat(false);
    connect(playbackShortcut, &QShortcut::activated, this, &MainWindow::toggleSelectedTrack);
    auto* muteShortcut = new QShortcut(QKeySequence(Qt::Key_M), this);
    muteShortcut->setContext(Qt::WindowShortcut);
    muteShortcut->setAutoRepeat(false);
    connect(muteShortcut, &QShortcut::activated, this, &MainWindow::toggleMute);
    auto* previousTrackShortcut = new QShortcut(QKeySequence(Qt::Key_F1), this);
    previousTrackShortcut->setContext(Qt::WindowShortcut);
    previousTrackShortcut->setAutoRepeat(false);
    connect(previousTrackShortcut, &QShortcut::activated, this, &MainWindow::playPrevious);
    auto* nextTrackShortcut = new QShortcut(QKeySequence(Qt::Key_F2), this);
    nextTrackShortcut->setContext(Qt::WindowShortcut);
    nextTrackShortcut->setAutoRepeat(false);
    connect(nextTrackShortcut, &QShortcut::activated, this, &MainWindow::playNext);
    auto* removeTracksShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), m_playlistWidget);
    removeTracksShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(removeTracksShortcut, &QShortcut::activated, this, &MainWindow::removeSelectedTracks);

    m_optionsMenu = new QMenu(this);
    QMenu* playlistMenu = m_optionsMenu->addMenu("Playlists");
    m_openPlaylistAction = playlistMenu->addAction("Open playlist...");
    m_openPlaylistAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O));
    connect(m_openPlaylistAction, &QAction::triggered, this, &MainWindow::openPlaylist);
    m_savePlaylistAction = playlistMenu->addAction("Save playlist as...");
    m_savePlaylistAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));
    m_savePlaylistAction->setEnabled(false);
    connect(m_savePlaylistAction, &QAction::triggered, this, &MainWindow::savePlaylist);

    QMenu* appearanceMenu = m_optionsMenu->addMenu("Appearance");
    auto* themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);
    m_darkThemeAction = appearanceMenu->addAction("Dark");
    m_darkThemeAction->setCheckable(true);
    m_lightThemeAction = appearanceMenu->addAction("Light");
    m_lightThemeAction->setCheckable(true);
    themeGroup->addAction(m_darkThemeAction);
    themeGroup->addAction(m_lightThemeAction);
    connect(m_darkThemeAction, &QAction::triggered, this, [this] {
        setLightTheme(false);
    });
    connect(m_lightThemeAction, &QAction::triggered, this, [this] {
        setLightTheme(true);
    });

    QMenu* blurMenu = m_optionsMenu->addMenu("Artwork background blur");
    const QStringList blurNames = {"Off", "Subtle", "Balanced", "Strong"};
    auto* blurGroup = new QActionGroup(this);
    blurGroup->setExclusive(true);
    for (int level = 0; level < blurNames.size(); ++level) {
        QAction* action = blurMenu->addAction(blurNames.at(level));
        action->setCheckable(true);
        action->setData(level);
        blurGroup->addAction(action);
        m_blurActions.append(action);
        connect(action, &QAction::triggered, this, [this, action] {
            setBlurLevel(action->data().toInt());
        });
    }

    m_titleBar->setPlaylistVisible(true);
    m_titleBar->setVolume(qRound(m_playback->volume() * 100.0f));
    m_titleBar->setMuted(m_playback->isMuted());
    m_styleSheetTemplate = QString::fromLatin1(R"(
        QMainWindow, QWidget#centralSurface {
            background: @CANVAS@;
            color: @TEXT_PRIMARY@;
            font-family: "@UI_FONT@";
            font-size: 13px;
        }
        QWidget#mainContent, AmbientStageWidget#ambientStage, QWidget#playlistArea,
        WaveformWidget#waveform, TitleBarWidget {
            background: transparent;
        }
        QLabel {
            background: transparent;
        }
        QLabel#titleBarBrand {
            color: @TEXT_PRIMARY@;
            font-size: 15px;
            font-weight: 700;
        }
        QLabel#titleBarDomain, QLabel#eyebrow {
            color: @TEXT_MUTED@;
            font-size: 9px;
            font-weight: 700;
            letter-spacing: 1.4px;
        }
        QLabel#trackTitle {
            color: @TEXT_PRIMARY@;
            font-size: 26px;
            font-weight: 700;
        }
        QLabel#artist, QLabel#playlistStatus {
            color: @TEXT_MUTED@;
            font-size: 12px;
        }
        QLabel#coverSlot {
            color: @TEXT_PRIMARY@;
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 @COVER_START@, stop:1 @COVER_END@);
            border: 1px solid @HAIRLINE@;
            border-radius: 3px;
            font-size: 34px;
            font-weight: 700;
        }
        QLabel#miniCover {
            color: @TEXT_PRIMARY@;
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 @COVER_START@, stop:1 @COVER_END@);
            border: 1px solid @HAIRLINE@;
            border-radius: 4px;
            font-size: 34px;
            font-weight: 700;
        }
        QLabel#miniTrackTitle {
            color: @TEXT_PRIMARY@;
            font-size: 17px;
            font-weight: 700;
        }
        QLabel#miniArtist {
            color: @TEXT_MUTED@;
            font-size: 12px;
        }
        QLabel#metadataChip {
            color: @TEXT_PRIMARY@;
            background: @CHIP_BG@;
            border: 1px solid @HAIRLINE@;
            border-radius: 6px;
            padding: 4px 8px;
            font-size: 11px;
            font-weight: 600;
        }
        QLabel#time, QLabel#timeSeparator {
            color: @TEXT_MUTED@;
            font-family: "@MONO_FONT@";
            font-size: 11px;
        }
        QSplitter::handle:vertical {
            background: @HAIRLINE@;
            height: 8px;
        }
        QSplitter::handle:vertical:hover {
            background: @ACCENT@;
        }
        QListWidget#playlist {
            color: @TEXT_PRIMARY@;
            background: transparent;
            border: none;
            outline: none;
            padding: 4px 0;
        }
        QListWidget#playlist::item {
            min-height: 28px;
            color: @TEXT_MUTED@;
            padding: 8px 12px;
            border-left: 2px solid transparent;
        }
        QListWidget#playlist::item:hover {
            background: @ROW_HOVER@;
        }
        QListWidget#playlist::item:selected {
            color: @TEXT_PRIMARY@;
            background: @ACTIVE_ROW@;
            border-left: 2px solid @ACCENT@;
        }
        QPushButton#openMusicButton, QPushButton#miniModeButton,
        QPushButton#playlistToggleButton, QPushButton#optionsButton {
            min-height: 32px;
            border: none;
            border-radius: 4px;
            background: transparent;
            color: @TEXT_PRIMARY@;
            padding: 0 8px;
        }
        QPushButton#muteButton {
            min-width: 28px;
            min-height: 28px;
            border: 1px solid @HAIRLINE@;
            border-radius: 14px;
            background: @CHIP_BG@;
            color: @TEXT_PRIMARY@;
            font-weight: 700;
        }
        QPushButton#muteButton[muted="true"] {
            background: @ACCENT@;
            color: @CANVAS@;
        }
        QSlider#volumeSlider {
            min-height: 24px;
        }
        QSlider#volumeSlider::groove:horizontal {
            height: 4px;
            border-radius: 2px;
            background: @HAIRLINE@;
        }
        QSlider#volumeSlider::sub-page:horizontal {
            border-radius: 2px;
            background: @ACCENT@;
        }
        QSlider#volumeSlider::handle:horizontal {
            width: 10px;
            margin: -4px 0;
            border-radius: 5px;
            background: @TEXT_PRIMARY@;
        }
        QPushButton#openMusicButton:hover, QPushButton#miniModeButton:hover,
        QPushButton#playlistToggleButton:hover, QPushButton#optionsButton:hover {
            background: @ROW_HOVER@;
            color: @TEXT_PRIMARY@;
        }
        QPushButton#windowControl, QPushButton#windowClose {
            min-width: 38px;
            min-height: 32px;
            border: none;
            border-radius: 4px;
            background: transparent;
            color: @TEXT_MUTED@;
            font-size: 16px;
        }
        QPushButton#windowControl:hover {
            background: @ROW_HOVER@;
            color: @TEXT_PRIMARY@;
        }
        QPushButton#windowClose:hover {
            background: #C42B1C;
            color: @TEXT_PRIMARY@;
        }
        QPushButton#transportButton, QPushButton#previousButton, QPushButton#nextButton,
        QPushButton#miniPreviousButton, QPushButton#miniNextButton, QPushButton#playButton {
            border: none;
            border-radius: 24px;
            background: transparent;
            min-width: 42px;
            min-height: 42px;
        }
        QPushButton#transportButton:hover, QPushButton#previousButton:hover,
        QPushButton#nextButton:hover, QPushButton#miniPreviousButton:hover,
        QPushButton#miniNextButton:hover {
            background: @ROW_HOVER@;
        }
        QPushButton#modeButton {
            min-height: 30px;
            border: 1px solid @HAIRLINE@;
            border-radius: 5px;
            background: transparent;
            color: @TEXT_MUTED@;
            padding: 0 8px;
            font-size: 11px;
            font-weight: 600;
        }
        QPushButton#modeButton:hover {
            background: @ROW_HOVER@;
            color: @TEXT_PRIMARY@;
        }
        QPushButton#modeButton:checked {
            background: @CHIP_BG@;
            border-color: @ACCENT@;
            color: @ACCENT@;
        }
        QPushButton#playButton {
            min-width: 48px;
            min-height: 48px;
            border-radius: 24px;
            background: @TEXT_PRIMARY@;
        }
        QPushButton#playButton:disabled {
            background: @DISABLED_PLAY@;
        }
        QMenu {
            background: @CANVAS@;
            color: @TEXT_PRIMARY@;
            border: 1px solid @HAIRLINE@;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 3px;
        }
        QMenu::item:selected {
            background: @ROW_HOVER@;
        }
    )");
    applyTheme();
    updatePlaybackModeControls();
    updateTransportControls();
    if (audioPaths.isEmpty()) {
        QTimer::singleShot(0, this, &MainWindow::beginSessionRestore);
    } else {
        QStringList supportedAudioPaths;
        for (const QString& path : audioPaths) {
            const QFileInfo fileInfo(path);
            if (fileInfo.isFile() && AudioFileScanner::supportsAudioExtension(path)) {
                supportedAudioPaths.append(fileInfo.absoluteFilePath());
            }
        }
        if (supportedAudioPaths.isEmpty()) {
            QTimer::singleShot(0, this, &MainWindow::beginSessionRestore);
        } else {
            m_pendingAutoplayPath = supportedAudioPaths.constFirst();
            m_autoplayFirstTrack = true;
            enqueuePaths(supportedAudioPaths);
        }
    }
}

MainWindow::~MainWindow()
{
#ifdef _WIN32
    if (m_taskbarList) {
        static_cast<ITaskbarList3*>(m_taskbarList)->Release();
    }
    if (m_uninitializeCom) {
        CoUninitialize();
    }
#endif
}

void MainWindow::beginSessionRestore()
{
    const QSettings settings;
    m_sessionTrackPaths = settings.value("session/trackPaths").toStringList();
    if (m_sessionTrackPaths.isEmpty()) {
        return;
    }

    m_ignoreSessionSearchResult = false;
    m_restoringSession = true;
    m_sessionCurrentTrackIndex = settings.value("session/currentTrackIndex", -1).toInt();
    m_sessionRestorePosition = qMax<qint64>(0, settings.value("session/position", 0).toLongLong());
    m_sessionRestoreWasPlaying = settings.value("session/wasPlaying", false).toBool();

    const bool hasMissingTracks = std::any_of(
        m_sessionTrackPaths.cbegin(), m_sessionTrackPaths.cend(), [](const QString& path) {
            const QFileInfo fileInfo(path);
            return !fileInfo.exists() || !fileInfo.isFile();
        });
    if (hasMissingTracks) {
        const QMessageBox::StandardButton answer = QMessageBox::question(
            this,
            "Find missing tracks",
            "Some tracks from your previous session are missing. Search another folder?",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer == QMessageBox::Yes) {
            const QString directory = QFileDialog::getExistingDirectory(
                this,
                "Search for missing tracks",
                settings.value("library/lastDirectory", QDir::homePath()).toString());
            if (!directory.isEmpty()) {
                m_playlistStatusLabel->setText("Searching for missing tracks...");
                m_sessionSearchWatcher->setFuture(QtConcurrent::run([directory] {
                    return AudioFileScanner::scan({directory});
                }));
                return;
            }
        }
    }

    restoreSessionTracks(m_sessionTrackPaths);
}

void MainWindow::restoreSessionTracks(const QStringList& paths)
{
    QStringList availablePaths;
    availablePaths.reserve(paths.size());
    m_sessionSkippedCount = 0;
    for (const QString& path : paths) {
        const QFileInfo fileInfo(path);
        if (!fileInfo.exists() || !fileInfo.isFile()
            || !AudioFileScanner::supportsAudioExtension(path)) {
            ++m_sessionSkippedCount;
            continue;
        }
        availablePaths.append(fileInfo.absoluteFilePath());
    }

    m_pendingAutoplayPath.clear();
    m_sessionRestorePending = false;
    if (m_sessionCurrentTrackIndex >= 0 && m_sessionCurrentTrackIndex < paths.size()) {
        const QString candidate = paths.at(m_sessionCurrentTrackIndex);
        const QFileInfo fileInfo(candidate);
        if (fileInfo.exists() && fileInfo.isFile()
            && AudioFileScanner::supportsAudioExtension(candidate)) {
            m_sessionRestorePath = fileInfo.absoluteFilePath();
            m_pendingAutoplayPath = m_sessionRestorePath;
            m_sessionRestorePending = true;
        }
    }

    m_restoringSession = true;
    if (availablePaths.isEmpty()) {
        m_playlistStatusLabel->setText(
            QString("Restored 0 tracks; skipped %1 unavailable").arg(m_sessionSkippedCount));
        m_restoringSession = false;
        m_sessionSkippedCount = 0;
        return;
    }
    enqueuePaths(availablePaths);
}

void MainWindow::saveSession()
{
    if (m_restoringSession && !m_sessionTrackPaths.isEmpty()) {
        return;
    }

    QStringList paths;
    int currentTrackIndex = -1;
    const int selectedRow = m_playlistWidget->currentRow();
    const QString activePath = m_playback->source().toLocalFile();
    const bool restoringActiveTrack = m_sessionRestorePending
        && sameLocalPath(activePath, m_sessionRestorePath);
    for (int row = 0; row < m_playlistWidget->count(); ++row) {
        const QString path = m_playlistWidget->item(row)->data(Qt::UserRole).toString();
        if (path.isEmpty()) {
            continue;
        }
        if (row == selectedRow) {
            currentTrackIndex = paths.size();
        }
        if (!activePath.isEmpty() && sameLocalPath(activePath, path)) {
            currentTrackIndex = paths.size();
        }
        paths.append(QFileInfo(path).absoluteFilePath());
    }

    QSettings settings;
    if (paths.isEmpty()) {
        settings.remove("session");
    } else {
        settings.setValue("session/trackPaths", paths);
        settings.setValue("session/currentTrackIndex", currentTrackIndex);
        settings.setValue(
            "session/position",
            restoringActiveTrack ? m_sessionRestorePosition
                                 : activePath.isEmpty() ? 0 : m_playback->position());
        settings.setValue(
            "session/wasPlaying",
            restoringActiveTrack ? m_sessionRestoreWasPlaying
                                 : !activePath.isEmpty() && m_playback->isPlaying());
    }
    settings.sync();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    saveSession();
    QMainWindow::closeEvent(event);
}

void MainWindow::openMusicFiles()
{
    const QSettings settings;
    const QString initialDirectory = settings.value("library/lastDirectory", QDir::homePath()).toString();
    const QStringList selectedPaths = QFileDialog::getOpenFileNames(
        this,
        "Open music files",
        initialDirectory,
        "Audio files (*.aac *.aiff *.flac *.m4a *.mp3 *.ogg *.opus *.wav *.wma)");
    if (selectedPaths.isEmpty()) {
        return;
    }

    const QStringList paths = AudioFileScanner::sortSelectedFiles(selectedPaths);

    QSettings writableSettings;
    writableSettings.setValue("library/lastDirectory", QFileInfo(paths.constFirst()).absolutePath());
    m_pendingAutoplayPath = paths.constFirst();
    enqueuePaths(paths);
}

void MainWindow::openPlaylist()
{
    const QSettings settings;
    const QString initialDirectory = settings.value(
        "playlist/lastDirectory",
        settings.value("library/lastDirectory", QDir::homePath())).toString();
    const QString path = QFileDialog::getOpenFileName(
        this, "Open playlist", initialDirectory, "M3U playlists (*.m3u8 *.m3u)");
    if (path.isEmpty()) {
        return;
    }

    const PlaylistLoadResult result = PlaylistFile::load(path);
    if (!result.error.isEmpty()) {
        m_playlistStatusLabel->setText(QString("Could not open playlist: %1").arg(result.error));
        return;
    }

    QSettings writableSettings;
    writableSettings.setValue("playlist/lastDirectory", QFileInfo(path).absolutePath());
    clearPlaylist();
    if (result.paths.isEmpty()) {
        QString status = "Playlist contains no supported tracks";
        const int skippedCount = result.missingCount + result.unsupportedCount;
        if (skippedCount > 0) {
            status += QString("; skipped %1 missing or unsupported").arg(skippedCount);
        }
        m_playlistStatusLabel->setText(status);
        return;
    }

    m_pendingPlaylistSkippedCount = result.missingCount + result.unsupportedCount;
    m_loadingPlaylist = true;
    m_autoplayFirstTrack = true;
    m_pendingAutoplayPath = result.paths.constFirst();
    enqueuePaths(result.paths);
}

void MainWindow::savePlaylist()
{
    if (m_playlistWidget->count() == 0) {
        return;
    }

    const QSettings settings;
    const QString initialDirectory = settings.value(
        "playlist/lastDirectory",
        settings.value("library/lastDirectory", QDir::homePath())).toString();
    QString path = QFileDialog::getSaveFileName(
        this, "Save playlist", initialDirectory, "M3U8 playlists (*.m3u8)");
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo(path).suffix().compare("m3u8", Qt::CaseInsensitive) != 0) {
        path += ".m3u8";
    }

    QStringList trackPaths;
    trackPaths.reserve(m_playlistWidget->count());
    for (int row = 0; row < m_playlistWidget->count(); ++row) {
        trackPaths.append(m_playlistWidget->item(row)->data(Qt::UserRole).toString());
    }

    QString error;
    if (!PlaylistFile::save(path, trackPaths, &error)) {
        m_playlistStatusLabel->setText(QString("Could not save playlist: %1").arg(error));
        return;
    }

    QSettings writableSettings;
    writableSettings.setValue("playlist/lastDirectory", QFileInfo(path).absolutePath());
    m_playlistStatusLabel->setText("Playlist saved");
}

void MainWindow::togglePlaylistVisibility()
{
    const bool visible = m_playlistArea->isHidden();
    m_playlistArea->setVisible(visible);
    m_titleBar->setPlaylistVisible(visible);
}

void MainWindow::setMiniPlayerMode(bool enabled)
{
    if (m_miniPlayerMode == enabled) {
        return;
    }

    if (enabled) {
        m_restoreMaximized = isMaximized();
        m_fullPlayerGeometry = m_restoreMaximized ? normalGeometry() : geometry();
        if (m_fullPlayerGeometry.isEmpty()) {
            m_fullPlayerGeometry = QRect(pos(), QSize(960, 620));
        }
        if (m_restoreMaximized) {
            showNormal();
        }
        m_stageLayout->removeWidget(m_waveform);
        m_miniLayout->insertWidget(3, m_waveform, 1);
        m_miniPlayerMode = true;
        m_titleBar->setCompactMode(true);
        m_contentWidget->hide();
        m_miniPlayer->show();
        setMinimumSize(320, 500);
        resize(380, 590);
    } else {
        m_miniPlayerMode = false;
        m_miniLayout->removeWidget(m_waveform);
        m_stageLayout->insertWidget(2, m_waveform, 1);
        m_miniPlayer->hide();
        m_contentWidget->show();
        m_titleBar->setCompactMode(false);
        setMinimumSize(720, 560);
        setGeometry(m_fullPlayerGeometry);
        if (m_restoreMaximized) {
            showMaximized();
        } else {
            showNormal();
        }
        m_titleBar->setMaximized(isMaximized());
    }
}

void MainWindow::showOptionsMenu(const QPoint& globalPosition)
{
    m_optionsMenu->popup(globalPosition);
}

void MainWindow::showPlaylistContextMenu(const QPoint& position)
{
    QListWidgetItem* item = m_playlistWidget->itemAt(position);
    if (item && !item->isSelected()) {
        m_playlistWidget->setCurrentItem(item);
    }

    QMenu menu(this);
    menu.addAction(m_openPlaylistAction);
    menu.addAction(m_savePlaylistAction);
    menu.addSeparator();
    QAction* revealAction = nullptr;
    QAction* removeAction = nullptr;
    if (item) {
        revealAction = menu.addAction("Show in File Explorer");
        menu.addSeparator();
        removeAction = menu.addAction("Remove selected track(s)");
    }
    QAction* clearAction = menu.addAction("Clear playlist");
    clearAction->setEnabled(m_playlistWidget->count() > 0 || m_scanInFlight || !m_pendingScans.isEmpty());

    QAction* selectedAction = menu.exec(m_playlistWidget->viewport()->mapToGlobal(position));
    if (selectedAction == revealAction) {
        revealTrackInExplorer(item);
    } else if (selectedAction == removeAction) {
        removeSelectedTracks();
    } else if (selectedAction == clearAction) {
        clearPlaylist();
    }
}

void MainWindow::removeSelectedTracks()
{
    const QList<QListWidgetItem*> selectedItems = m_playlistWidget->selectedItems();
    if (selectedItems.isEmpty()) {
        return;
    }

    QList<int> rows;
    rows.reserve(selectedItems.size());
    for (QListWidgetItem* item : selectedItems) {
        rows.append(m_playlistWidget->row(item));
    }
    std::sort(rows.begin(), rows.end(), std::greater<int>());

    const QString activePath = m_playback->source().toLocalFile();
    const int oldCurrentRow = m_playlistWidget->currentRow();
    const QString oldCurrentPath = oldCurrentRow >= 0
        ? m_playlistWidget->item(oldCurrentRow)->data(Qt::UserRole).toString() : QString();
    bool removedActiveTrack = false;
    for (const int row : rows) {
        QListWidgetItem* item = m_playlistWidget->item(row);
        const QString path = item->data(Qt::UserRole).toString();
        removedActiveTrack = removedActiveTrack || sameLocalPath(path, activePath);
        QString identity = item->data(Qt::UserRole + 1).toString();
        if (identity.isEmpty()) {
            identity = trackPathIdentity(path);
        }
        m_seenTrackPaths.remove(identity);
        delete m_playlistWidget->takeItem(row);
    }

    if (removedActiveTrack) {
        m_playback->stop();
        m_playlistWidget->setCurrentRow(-1);
        resetNowPlaying();
    } else {
        int restoredRow = -1;
        for (int row = 0; row < m_playlistWidget->count(); ++row) {
            if (sameLocalPath(m_playlistWidget->item(row)->data(Qt::UserRole).toString(),
                              oldCurrentPath)) {
                restoredRow = row;
                break;
            }
        }
        if (restoredRow < 0 && !activePath.isEmpty()) {
            for (int row = 0; row < m_playlistWidget->count(); ++row) {
                if (sameLocalPath(m_playlistWidget->item(row)->data(Qt::UserRole).toString(),
                                  activePath)) {
                    restoredRow = row;
                    break;
                }
            }
        }
        m_playlistWidget->setCurrentRow(restoredRow);
    }

    if (m_shuffleHistoryIndex >= m_shuffleHistory.size()) {
        m_shuffleHistoryIndex = m_shuffleHistory.size() - 1;
    }
    m_playlistCountLabel->setText(QString("%1 tracks").arg(m_playlistWidget->count()));
    m_playlistStatusLabel->setText("Removed selected track(s)");
    updateTransportControls();
}

void MainWindow::clearPlaylist()
{
    if (m_sessionSearchWatcher->isRunning()) {
        m_ignoreSessionSearchResult = true;
        m_sessionSearchWatcher->cancel();
    }
    m_pendingScans.clear();
    m_pendingAutoplayPath.clear();
    m_pendingPlaylistSkippedCount = 0;
    m_sessionTrackPaths.clear();
    m_sessionSkippedCount = 0;
    m_restoringSession = false;
    m_sessionRestorePending = false;
    m_loadingPlaylist = false;
    m_autoplayFirstTrack = false;
    m_shuffleHistory.clear();
    m_shuffleHistoryIndex = -1;
    if (m_scanInFlight) {
        m_discardCurrentScanResult = true;
    }
    if (!m_playback->source().isEmpty()) {
        m_playback->stop();
    }
    m_playlistWidget->clear();
    m_seenTrackPaths.clear();
    m_playlistWidget->setCurrentRow(-1);
    m_playlistCountLabel->setText("0 tracks");
    m_playlistStatusLabel->setText("Playlist cleared");
    resetNowPlaying();
    updateTransportControls();
}

void MainWindow::resetNowPlaying()
{
    m_titleLabel->setText("No track selected");
    m_artistLabel->setText("Unknown artist");
    m_miniTitleLabel->setText("No track selected");
    m_miniArtistLabel->setText("No artist");
    m_bpmLabel->setText("BPM  --");
    m_keyLabel->setText("KEY  --");
    m_positionLabel->setText("00:00");
    m_durationLabel->setText("--:--");
    m_waveform->setDuration(0);
    m_waveform->setPosition(0);
    m_waveform->setPeaks({});
    m_waveform->setAnalysisPending(false);
    m_waveform->setSeekEnabled(false);
    m_artworkSourcePath.clear();
    m_currentArtwork = {};
    m_artworkLabel->setPixmap(QPixmap());
    m_artworkLabel->setText("MX");
    updateMiniArtwork({});
    m_stage->setBackdropImage({});
}

bool MainWindow::isTrackQueued(const QString& path) const
{
    for (int row = 0; row < m_playlistWidget->count(); ++row) {
        if (sameLocalPath(m_playlistWidget->item(row)->data(Qt::UserRole).toString(), path)) {
            return true;
        }
    }
    return false;
}

void MainWindow::revealTrackInExplorer(QListWidgetItem* item)
{
    if (!item) {
        return;
    }

    const QFileInfo trackInfo(item->data(Qt::UserRole).toString());
    const QString path = trackInfo.canonicalFilePath();
    if (path.isEmpty()) {
        m_playlistStatusLabel->setText("Track is no longer available");
        return;
    }
#ifdef Q_OS_WIN
    PIDLIST_ABSOLUTE itemIdList = nullptr;
    const HRESULT parseResult = SHParseDisplayName(
        reinterpret_cast<PCWSTR>(QDir::toNativeSeparators(path).utf16()),
        nullptr, &itemIdList, 0, nullptr);
    if (FAILED(parseResult) || !itemIdList) {
        m_playlistStatusLabel->setText("Could not locate track in File Explorer");
        return;
    }

    PIDLIST_ABSOLUTE folderIdList = ILClone(itemIdList);
    if (!folderIdList) {
        ILFree(itemIdList);
        m_playlistStatusLabel->setText("Could not locate track in File Explorer");
        return;
    }
    ILRemoveLastID(folderIdList);
    PCUITEMID_CHILD childIdList = ILFindLastID(itemIdList);
    const HRESULT openResult = SHOpenFolderAndSelectItems(
        folderIdList, 1, &childIdList, 0);
    ILFree(folderIdList);
    ILFree(itemIdList);
    const bool opened = SUCCEEDED(openResult);
#else
    const bool opened = QDesktopServices::openUrl(
        QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
#endif
    if (!opened) {
        m_playlistStatusLabel->setText("Could not show track in File Explorer");
    }
}

void MainWindow::setLightTheme(bool enabled)
{
    if (m_lightTheme == enabled) {
        return;
    }

    m_lightTheme = enabled;
    QSettings settings;
    settings.setValue("appearance/theme", m_lightTheme ? "light" : "dark");
    applyTheme();
}

void MainWindow::setBlurLevel(int level)
{
    m_blurLevel = qBound(0, level, 3);
    QSettings settings;
    settings.setValue("appearance/artworkBlur", m_blurLevel);
    for (QAction* action : m_blurActions) {
        action->setChecked(action->data().toInt() == m_blurLevel);
    }

    if (!m_currentArtwork.isNull() && !m_artworkSourcePath.isEmpty()) {
        m_artworkBlur->process(m_artworkSourcePath, m_currentArtwork,
                               m_artworkLabel->devicePixelRatioF(), m_blurLevel);
    }
}

void MainWindow::applyTheme()
{
    const bool light = m_lightTheme;
    const QString canvas = light ? "#F3F5F7" : QString::fromLatin1(ThemeTokens::Canvas);
    const QString primary = light ? "#171A1F" : QString::fromLatin1(ThemeTokens::TextPrimary);
    const QString muted = light ? "#606873" : QString::fromLatin1(ThemeTokens::TextMuted);
    const QString accent = light ? "#087EA4" : QString::fromLatin1(ThemeTokens::AccentPlayhead);
    const QString hairline = light ? "rgba(0, 0, 0, 0.12)" : QString::fromLatin1(ThemeTokens::Hairline);
    const QString rowHover = light ? "rgba(0, 0, 0, 0.05)" : QString::fromLatin1(ThemeTokens::RowHover);
    const QString chipBackground = light ? "rgba(0, 0, 0, 0.04)" : "rgba(255, 255, 255, 0.04)";
    const QString activeRow = light ? "rgba(8, 126, 164, 0.10)" : "rgba(125, 211, 252, 0.08)";
    const QString coverStart = light ? "#E4E8EC" : "#202832";
    const QString coverEnd = light ? "#CCD3D9" : "#11161C";
    const QString disabledPlay = light ? "#C8CDD2" : "#3A3D42";
    const QColor overlay = light ? QColor(243, 245, 247, 209) : QColor(10, 11, 13, 209);
    const QColor accentColor(accent);
    const QColor mutedColor(muted);

    m_canvasColor = QColor(canvas);
    m_primaryTextColor = QColor(primary);
    m_stage->setSurfaceColors(m_canvasColor, overlay);
    m_waveform->setPaletteColors(accentColor, mutedColor, accentColor,
                                 light ? QColor(0, 0, 0, 30) : QColor(255, 255, 255, 18),
                                 mutedColor);

    QString styleSheet = m_styleSheetTemplate;
    styleSheet.replace("@CANVAS@", canvas);
    styleSheet.replace("@TEXT_PRIMARY@", primary);
    styleSheet.replace("@TEXT_MUTED@", muted);
    styleSheet.replace("@ACCENT@", accent);
    styleSheet.replace("@UI_FONT@", QString::fromLatin1(ThemeTokens::UiFont));
    styleSheet.replace("@MONO_FONT@", QString::fromLatin1(ThemeTokens::MonospaceFont));
    styleSheet.replace("@HAIRLINE@", hairline);
    styleSheet.replace("@ROW_HOVER@", rowHover);
    styleSheet.replace("@CHIP_BG@", chipBackground);
    styleSheet.replace("@ACTIVE_ROW@", activeRow);
    styleSheet.replace("@COVER_START@", coverStart);
    styleSheet.replace("@COVER_END@", coverEnd);
    styleSheet.replace("@DISABLED_PLAY@", disabledPlay);
    setStyleSheet(styleSheet);
    m_bpmLabel->setFixedHeight(34);
    m_keyLabel->setFixedHeight(34);

    m_darkThemeAction->setChecked(!light);
    m_lightThemeAction->setChecked(light);
    for (QAction* action : m_blurActions) {
        action->setChecked(action->data().toInt() == m_blurLevel);
    }
    m_previousButton->setIcon(makeTransportIcon(TransportIcon::Previous, m_primaryTextColor));
    m_nextButton->setIcon(makeTransportIcon(TransportIcon::Next, m_primaryTextColor));
    m_miniPreviousButton->setIcon(makeTransportIcon(TransportIcon::Previous, m_primaryTextColor));
    m_miniNextButton->setIcon(makeTransportIcon(TransportIcon::Next, m_primaryTextColor));
    updatePlayButton(m_playback->isPlaying());
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
        return;
    }
    event->ignore();
}

void MainWindow::dropEvent(QDropEvent* event)
{
    QStringList paths;
    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile()) {
            continue;
        }

        const QString path = url.toLocalFile();
        const QFileInfo fileInfo(path);
        if (fileInfo.isFile() || fileInfo.isDir()) {
            paths.append(path);
        }
    }

    if (paths.isEmpty()) {
        event->ignore();
        return;
    }

    enqueuePaths(paths);
    event->acceptProposedAction();
}

bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
#ifdef _WIN32
    if (eventType == "windows_generic_MSG") {
        const auto* msg = static_cast<MSG*>(message);
        static const UINT taskbarButtonCreated =
            RegisterWindowMessageW(L"TaskbarButtonCreated");
        if (msg->message == taskbarButtonCreated) {
            initializeTaskbarButtons();
        }
        if (msg->message == WM_SETTINGCHANGE || msg->message == WM_THEMECHANGED) {
            updateTaskbarButtons();
        }
        if (msg->message == WM_COMMAND && HIWORD(msg->wParam) == THBN_CLICKED) {
            switch (LOWORD(msg->wParam)) {
            case 1:
                playPrevious();
                break;
            case 2:
                toggleSelectedTrack();
                break;
            case 3:
                playNext();
                break;
            default:
                return QMainWindow::nativeEvent(eventType, message, result);
            }
            *result = 0;
            return true;
        }
        if (msg->message == WM_NCHITTEST && !isMaximized()) {
            RECT bounds{};
            if (GetWindowRect(reinterpret_cast<HWND>(winId()), &bounds)) {
                const int border = qRound(8.0 * devicePixelRatioF());
                const int x = GET_X_LPARAM(msg->lParam);
                const int y = GET_Y_LPARAM(msg->lParam);
                const bool left = x < bounds.left + border;
                const bool right = x >= bounds.right - border;
                const bool top = y < bounds.top + border;
                const bool bottom = y >= bounds.bottom - border;

                if (top && left) {
                    *result = HTTOPLEFT;
                    return true;
                }
                if (top && right) {
                    *result = HTTOPRIGHT;
                    return true;
                }
                if (bottom && left) {
                    *result = HTBOTTOMLEFT;
                    return true;
                }
                if (bottom && right) {
                    *result = HTBOTTOMRIGHT;
                    return true;
                }
                if (left) {
                    *result = HTLEFT;
                    return true;
                }
                if (right) {
                    *result = HTRIGHT;
                    return true;
                }
                if (top) {
                    *result = HTTOP;
                    return true;
                }
                if (bottom) {
                    *result = HTBOTTOM;
                    return true;
                }
            }
        }
    }
#endif
    return QMainWindow::nativeEvent(eventType, message, result);
}

#ifdef _WIN32
void MainWindow::initializeTaskbarButtons()
{
    if (m_taskbarButtonsAdded) {
        return;
    }

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(comResult)) {
        m_uninitializeCom = true;
    } else if (comResult != RPC_E_CHANGED_MODE) {
        qWarning() << "Could not initialize COM for taskbar controls:" << Qt::hex << comResult;
        return;
    }

    ITaskbarList3* taskbar = nullptr;
    const HRESULT createResult = CoCreateInstance(
        CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_ITaskbarList3,
        reinterpret_cast<void**>(&taskbar));
    if (FAILED(createResult) || !taskbar) {
        qWarning() << "Could not create Windows taskbar controls:" << Qt::hex << createResult;
        return;
    }
    const HRESULT initResult = taskbar->HrInit();
    if (FAILED(initResult)) {
        qWarning() << "Could not initialize Windows taskbar controls:" << Qt::hex << initResult;
        taskbar->Release();
        return;
    }

    THUMBBUTTON buttons[3]{};
    setThumbnailButton(buttons[0], 1, L"Previous", makeTransportIcon(
        TransportIcon::Previous, taskbarIconColor()), true);
    setThumbnailButton(buttons[1], 2, L"Play or pause", makeTransportIcon(
        m_playback->isPlaying() ? TransportIcon::Pause : TransportIcon::Play, taskbarIconColor()),
        m_playlistWidget->count() > 0);
    setThumbnailButton(buttons[2], 3, L"Next", makeTransportIcon(
        TransportIcon::Next, taskbarIconColor()), true);
    const HRESULT addResult = taskbar->ThumbBarAddButtons(
        reinterpret_cast<HWND>(winId()), 3, buttons);
    for (THUMBBUTTON& button : buttons) {
        if (button.hIcon) {
            DestroyIcon(button.hIcon);
        }
    }
    if (FAILED(addResult)) {
        qWarning() << "Could not add Windows taskbar controls:" << Qt::hex << addResult;
        taskbar->Release();
        return;
    }

    m_taskbarList = taskbar;
    m_taskbarButtonsAdded = true;
    updateTaskbarButtons();
}

void MainWindow::updateTaskbarButtons()
{
    if (!m_taskbarButtonsAdded || !m_taskbarList) {
        return;
    }

    THUMBBUTTON buttons[3]{};
    const bool hasTracks = m_playlistWidget->count() > 0;
    setThumbnailButton(buttons[0], 1, L"Previous", makeTransportIcon(
        TransportIcon::Previous, taskbarIconColor()), hasTracks);
    setThumbnailButton(buttons[1], 2, m_playback->isPlaying() ? L"Pause" : L"Play",
        makeTransportIcon(m_playback->isPlaying() ? TransportIcon::Pause : TransportIcon::Play,
                          taskbarIconColor()),
        hasTracks);
    setThumbnailButton(buttons[2], 3, L"Next", makeTransportIcon(
        TransportIcon::Next, taskbarIconColor()), hasTracks);
    const HRESULT result = static_cast<ITaskbarList3*>(m_taskbarList)->ThumbBarUpdateButtons(
        reinterpret_cast<HWND>(winId()), 3, buttons);
    for (THUMBBUTTON& button : buttons) {
        if (button.hIcon) {
            DestroyIcon(button.hIcon);
        }
    }
    if (FAILED(result)) {
        qWarning() << "Could not update Windows taskbar controls:" << Qt::hex << result;
    }
}
#endif

void MainWindow::openExternalPaths(const QStringList& paths)
{
    QStringList supportedAudioPaths;
    for (const QString& path : paths) {
        const QFileInfo fileInfo(path);
        if (fileInfo.isFile() && AudioFileScanner::supportsAudioExtension(path)) {
            supportedAudioPaths.append(fileInfo.absoluteFilePath());
        }
    }

    if (!supportedAudioPaths.isEmpty()) {
        if (m_playlistWidget->count() == 0 && m_pendingScans.isEmpty() && !m_scanInFlight) {
            m_pendingAutoplayPath = supportedAudioPaths.constFirst();
            m_autoplayFirstTrack = true;
        }
        enqueuePaths(supportedAudioPaths);
    }

    if (isMinimized()) {
        showNormal();
    }
    raise();
    activateWindow();
}

void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && m_titleBar) {
        if (!m_miniPlayerMode) {
            m_titleBar->setMaximized(isMaximized());
        }
    }
}

void MainWindow::enqueuePaths(const QStringList& paths)
{
    m_pendingScans.enqueue(paths);
    m_playlistStatusLabel->setText("Adding music to playlist...");
    if (!m_scanInFlight) {
        startNextScan();
    }
}

void MainWindow::startNextScan()
{
    if (m_pendingScans.isEmpty()) {
        return;
    }

    const QStringList paths = m_pendingScans.dequeue();
    m_scanInFlight = true;
    m_scanWatcher->setFuture(QtConcurrent::run(&AudioFileScanner::scan, paths));
}

int MainWindow::appendTracks(const QStringList& paths)
{
    int addedCount = 0;
    for (const QString& path : paths) {
        const QFileInfo fileInfo(path);
        const QString identity = trackPathIdentity(fileInfo.absoluteFilePath());
        if (identity.isEmpty() || m_seenTrackPaths.contains(identity)) {
            continue;
        }

        m_seenTrackPaths.insert(identity);
        auto* item = new QListWidgetItem(fileInfo.fileName(), m_playlistWidget);
        item->setToolTip(fileInfo.absoluteFilePath());
        item->setData(Qt::UserRole, fileInfo.absoluteFilePath());
        item->setData(Qt::UserRole + 1, identity);
        ++addedCount;
    }

    if (m_playlistWidget->currentRow() < 0 && m_playlistWidget->count() > 0) {
        m_playlistWidget->setCurrentRow(0);
    }
    m_playlistCountLabel->setText(QString("%1 tracks").arg(m_playlistWidget->count()));
    updateTransportControls();
    return addedCount;
}

void MainWindow::startTrack(int row)
{
    if (row < 0 || row >= m_playlistWidget->count()) {
        return;
    }

    m_playlistWidget->setCurrentRow(row);
    const QString path = m_playlistWidget->item(row)->data(Qt::UserRole).toString();
    if (m_shuffleEnabled && !m_restoreShuffleHistory) {
        recordShuffleSelection(path);
    }
    m_titleLabel->setText(QFileInfo(path).completeBaseName());
    m_artistLabel->setText("Unknown artist");
    m_miniTitleLabel->setText(m_titleLabel->text());
    m_miniArtistLabel->setText(m_artistLabel->text());
    m_bpmLabel->setText("BPM  …");
    m_keyLabel->setText("KEY  …");
    m_playlistStatusLabel->setText("Loading track...");
    m_positionLabel->setText("00:00");
    m_durationLabel->setText("--:--");
    m_waveform->setDuration(0);
    m_waveform->setPosition(0);
    m_waveform->setPeaks({});
    m_waveform->setAnalysisPending(true);
    m_waveform->setSeekEnabled(false);
    m_artworkSourcePath.clear();
    m_currentArtwork = {};
    m_artworkLabel->setPixmap(QPixmap());
    m_artworkLabel->setText("MX");
    updateMiniArtwork({});
    m_stage->setBackdropImage({});

    m_playback->playFile(path);
    m_waveformAnalysis->analyze(path);
}

void MainWindow::toggleSelectedTrack()
{
    const int row = m_playlistWidget->currentRow();
    if (row < 0) {
        return;
    }

    const QString path = m_playlistWidget->item(row)->data(Qt::UserRole).toString();
    if (!sameLocalPath(m_playback->source().toLocalFile(), path)) {
        startTrack(row);
    } else if (m_playback->isPlaying()) {
        m_playback->pause();
    } else {
        m_playback->play();
    }
}

void MainWindow::playPrevious()
{
    const int row = m_playlistWidget->currentRow();
    if (row < 0) {
        return;
    }

    if (m_shuffleEnabled) {
        for (int historyIndex = m_shuffleHistoryIndex - 1; historyIndex >= 0; --historyIndex) {
            const QString identity = m_shuffleHistory.at(historyIndex);
            for (int queueRow = 0; queueRow < m_playlistWidget->count(); ++queueRow) {
                if (m_playlistWidget->item(queueRow)->data(Qt::UserRole + 1).toString() == identity) {
                    m_shuffleHistoryIndex = historyIndex;
                    m_restoreShuffleHistory = true;
                    startTrack(queueRow);
                    m_restoreShuffleHistory = false;
                    return;
                }
            }
        }
        return;
    }

    if (row > 0) {
        startTrack(row - 1);
    } else if (m_repeatMode == RepeatMode::All && m_playlistWidget->count() > 0) {
        startTrack(m_playlistWidget->count() - 1);
    }
}

void MainWindow::playNext()
{
    const int row = m_playlistWidget->currentRow();
    if (row < 0) {
        return;
    }
    if (m_shuffleEnabled) {
        chooseRandomNext(false);
    } else if (row + 1 < m_playlistWidget->count()) {
        startTrack(row + 1);
    } else if (m_repeatMode == RepeatMode::All && m_playlistWidget->count() > 0) {
        startTrack(0);
    }
}

void MainWindow::advanceAfterEnd()
{
    const int row = m_playlistWidget->currentRow();
    if (row < 0) {
        return;
    }
    if (m_repeatMode == RepeatMode::One) {
        m_playback->setPosition(0);
        m_playback->play();
    } else if (m_shuffleEnabled) {
        chooseRandomNext(true);
    } else if (row + 1 < m_playlistWidget->count()) {
        startTrack(row + 1);
    } else if (m_repeatMode == RepeatMode::All && m_playlistWidget->count() > 0) {
        startTrack(0);
    }
}

void MainWindow::chooseRandomNext(bool automaticEnd)
{
    const int currentRow = m_playlistWidget->currentRow();
    if (currentRow < 0 || m_playlistWidget->count() == 0) {
        return;
    }
    if (m_shuffleHistory.isEmpty()) {
        recordShuffleSelection(
            m_playlistWidget->item(currentRow)->data(Qt::UserRole).toString());
    }

    if (m_shuffleHistoryIndex + 1 < m_shuffleHistory.size()) {
        const QString nextIdentity = m_shuffleHistory.at(m_shuffleHistoryIndex + 1);
        for (int row = 0; row < m_playlistWidget->count(); ++row) {
            if (m_playlistWidget->item(row)->data(Qt::UserRole + 1).toString() == nextIdentity) {
                ++m_shuffleHistoryIndex;
                m_restoreShuffleHistory = true;
                startTrack(row);
                m_restoreShuffleHistory = false;
                return;
            }
        }
    }

    const QString currentIdentity =
        m_playlistWidget->item(currentRow)->data(Qt::UserRole + 1).toString();
    QList<int> candidates;
    for (int row = 0; row < m_playlistWidget->count(); ++row) {
        const QString identity = m_playlistWidget->item(row)->data(Qt::UserRole + 1).toString();
        if (identity != currentIdentity && !m_shuffleHistory.contains(identity)) {
            candidates.append(row);
        }
    }

    if (candidates.isEmpty()) {
        if (automaticEnd && m_repeatMode == RepeatMode::Off) {
            return;
        }
        if (m_playlistWidget->count() == 1) {
            if (m_repeatMode != RepeatMode::Off) {
                m_playback->setPosition(0);
                m_playback->play();
            }
            return;
        }
        m_shuffleHistory = {currentIdentity};
        m_shuffleHistoryIndex = 0;
        for (int row = 0; row < m_playlistWidget->count(); ++row) {
            if (row != currentRow) {
                candidates.append(row);
            }
        }
    }

    if (!candidates.isEmpty()) {
        const int chosen = candidates.at(QRandomGenerator::global()->bounded(candidates.size()));
        startTrack(chosen);
    }
}

void MainWindow::setShuffleEnabled(bool enabled)
{
    if (m_shuffleEnabled == enabled) {
        updatePlaybackModeControls();
        return;
    }
    m_shuffleEnabled = enabled;
    m_shuffleHistory.clear();
    m_shuffleHistoryIndex = -1;
    if (enabled && m_playlistWidget->currentRow() >= 0) {
        recordShuffleSelection(
            m_playlistWidget->item(m_playlistWidget->currentRow())->data(Qt::UserRole).toString());
    }
    QSettings settings;
    settings.setValue("playback/shuffle", enabled);
    updatePlaybackModeControls();
}

void MainWindow::cycleRepeatMode()
{
    switch (m_repeatMode) {
    case RepeatMode::Off:
        m_repeatMode = RepeatMode::All;
        break;
    case RepeatMode::All:
        m_repeatMode = RepeatMode::One;
        break;
    case RepeatMode::One:
        m_repeatMode = RepeatMode::Off;
        break;
    }
    QSettings settings;
    settings.setValue("playback/repeatMode", static_cast<int>(m_repeatMode));
    updatePlaybackModeControls();
}

void MainWindow::updatePlaybackModeControls()
{
    if (!m_shuffleButton || !m_repeatButton) {
        return;
    }
    m_shuffleButton->setChecked(m_shuffleEnabled);
    const QString mode = m_repeatMode == RepeatMode::All
        ? "All" : m_repeatMode == RepeatMode::One ? "One" : "Off";
    m_repeatButton->setText(QString("Repeat: %1").arg(mode));
    m_repeatButton->setToolTip(QString("Cycle repeat mode (currently %1)").arg(mode));
    m_repeatButton->setAccessibleName(QString("Repeat: %1").arg(mode));
    m_repeatButton->setChecked(m_repeatMode != RepeatMode::Off);
}

void MainWindow::recordShuffleSelection(const QString& path)
{
    const QString identity = trackPathIdentity(path);
    if (identity.isEmpty()) {
        return;
    }
    if (m_shuffleHistoryIndex + 1 < m_shuffleHistory.size()) {
        m_shuffleHistory.resize(m_shuffleHistoryIndex + 1);
    }
    if (m_shuffleHistory.isEmpty() || m_shuffleHistory.constLast() != identity) {
        m_shuffleHistory.append(identity);
    }
    m_shuffleHistoryIndex = m_shuffleHistory.size() - 1;
}

void MainWindow::updateTransportControls()
{
    const bool hasTracks = m_playlistWidget->count() > 0 && m_playlistWidget->currentRow() >= 0;
    m_previousButton->setEnabled(hasTracks);
    m_playButton->setEnabled(hasTracks);
    m_nextButton->setEnabled(hasTracks);
    m_miniPreviousButton->setEnabled(hasTracks);
    m_miniPlayButton->setEnabled(hasTracks);
    m_miniNextButton->setEnabled(hasTracks);
    if (m_savePlaylistAction) {
        m_savePlaylistAction->setEnabled(m_playlistWidget->count() > 0);
    }
#ifdef _WIN32
    updateTaskbarButtons();
#endif
}

void MainWindow::toggleMute()
{
    m_playback->setMuted(!m_playback->isMuted());
}

void MainWindow::updateTrackMetadata()
{
    if (!isTrackQueued(m_playback->source().toLocalFile())) {
        return;
    }
    const QMediaMetaData metadata = m_playback->metaData();
    QString title = metadata.stringValue(QMediaMetaData::Title).trimmed();
    if (title.isEmpty()) {
        title = QFileInfo(m_playback->source().toLocalFile()).completeBaseName();
    }
    m_titleLabel->setText(title.isEmpty() ? "Unknown title" : title);
    m_miniTitleLabel->setText(m_titleLabel->text());

    QString artist = metadataText(metadata.value(QMediaMetaData::ContributingArtist));
    if (artist.isEmpty()) {
        artist = metadataText(metadata.value(QMediaMetaData::AlbumArtist));
    }
    if (artist.isEmpty()) {
        artist = metadataText(metadata.value(QMediaMetaData::Author));
    }
    m_artistLabel->setText(artist.isEmpty() ? "Unknown artist" : artist);
    m_miniArtistLabel->setText(m_artistLabel->text());

    const QString path = m_playback->source().toLocalFile();
    const QImage cover = metadata.value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (!cover.isNull() && !sameLocalPath(path, m_artworkSourcePath)) {
        m_artworkSourcePath = path;
        m_currentArtwork = cover;
        m_artworkBlur->process(path, cover, m_artworkLabel->devicePixelRatioF(), m_blurLevel);
    }
}

void MainWindow::updatePlaybackPosition(qint64 position)
{
    m_positionLabel->setText(formatTime(position));
    m_waveform->setPosition(position);
}

void MainWindow::updatePlaybackDuration(qint64 duration)
{
    m_durationLabel->setText(formatTime(duration));
    m_waveform->setDuration(duration);
    m_waveform->setSeekEnabled(m_playback->isSeekable());
    if (duration > 0 && m_playlistStatusLabel->text() == "Loading track...") {
        m_playlistStatusLabel->setText("Ready");
    }
}

void MainWindow::updateSeekable(bool seekable)
{
    m_waveform->setSeekEnabled(seekable);
}

void MainWindow::updatePlayButton(bool isPlaying)
{
    const auto icon = isPlaying ? TransportIcon::Pause : TransportIcon::Play;
    m_playButton->setIcon(makeTransportIcon(icon, m_canvasColor));
    m_miniPlayButton->setIcon(makeTransportIcon(icon, m_canvasColor));
    m_miniPlayButton->setAccessibleName(isPlaying ? "Pause" : "Play");
#ifdef _WIN32
    updateTaskbarButtons();
#endif
}

void MainWindow::updateMiniArtwork(const QImage& image)
{
    if (!m_miniArtworkLabel) {
        return;
    }
    if (image.isNull()) {
        m_miniArtworkLabel->setPixmap(QPixmap());
        m_miniArtworkLabel->setText("MX");
        return;
    }
    m_miniArtworkLabel->setText({});
    m_miniArtworkLabel->setPixmap(QPixmap::fromImage(image));
}
