#include "MainWindow.h"

#include "AudioFileScanner.h"
#include "ThemeTokens.h"
#include "WaveformWidget.h"

#include <QDragEnterEvent>
#include <QDir>
#include <QDropEvent>
#include <QFrame>
#include <QFileInfo>
#include <QFont>
#include <QGraphicsBlurEffect>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QMimeData>
#include <QMetaType>
#include <QMediaMetaData>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QtConcurrent/QtConcurrentRun>

namespace
{
QLabel* makeLabel(const QString& text, const QString& objectName, QWidget* parent = nullptr)
{
    auto* label = new QLabel(text, parent);
    label->setObjectName(objectName);
    return label;
}

QFrame* makePanel(QWidget* parent = nullptr)
{
    auto* panel = new QFrame(parent);
    panel->setObjectName("panel");
    return panel;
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
    const qreal barX = previous ? 3 : 15;
    painter.drawRoundedRect(QRectF(barX, 4, 2, 12), 1, 1);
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
    return QString("%1:%2").arg(totalSeconds / 60).arg(seconds, 2, 10, QChar('0'));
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
        const QFileInfo fileInfo(path);
        const QString canonical = fileInfo.canonicalFilePath();
        return QDir::cleanPath(canonical.isEmpty() ? fileInfo.absoluteFilePath() : canonical)
            .toCaseFolded();
    };
    return normalize(first) == normalize(second);
}
}

MainWindow::MainWindow(QWidget* parent)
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
    , m_previousButton(nullptr)
    , m_playButton(nullptr)
    , m_nextButton(nullptr)
    , m_waveform(nullptr)
    , m_playback(new PlaybackService(this))
    , m_waveformAnalysis(new WaveformAnalysisService(this))
    , m_scanWatcher(new QFutureWatcher<QStringList>(this))
{
    setWindowTitle("MaXXXPlayer");
    setMinimumSize(760, 700);
    resize(940, 780);
    setAcceptDrops(true);

    connect(m_scanWatcher, &QFutureWatcher<QStringList>::finished, this, [this] {
        const int addedCount = appendTracks(m_scanWatcher->result());
        if (!m_pendingScans.isEmpty()) {
            startNextScan();
            return;
        }

        if (addedCount > 0) {
            m_playlistStatusLabel->setText(QString("Added %1 track(s)").arg(addedCount));
        } else if (m_playlistWidget->count() == 0) {
            m_playlistStatusLabel->setText("No supported audio files found");
        } else {
            m_playlistStatusLabel->setText("No new tracks to add");
        }
    });
    connect(m_playback, &PlaybackService::playbackStateChanged, this, &MainWindow::updatePlayButton);
    connect(m_playback, &PlaybackService::positionChanged, this, &MainWindow::updatePlaybackPosition);
    connect(m_playback, &PlaybackService::durationChanged, this, &MainWindow::updatePlaybackDuration);
    connect(m_playback, &PlaybackService::seekableChanged, this, &MainWindow::updateSeekable);
    connect(m_playback, &PlaybackService::metaDataChanged, this, &MainWindow::updateTrackMetadata);
    connect(m_playback, &PlaybackService::endOfMedia, this, &MainWindow::playNext);
    connect(m_playback, &PlaybackService::errorOccurred, this, [this](const QString& message) {
        m_playlistStatusLabel->setText(QString("Playback error: %1").arg(message));
    });
    connect(m_waveformAnalysis, &WaveformAnalysisService::waveformReady, this,
            [this](const QString& path, const QByteArray& peaks) {
        if (!sameLocalPath(path, m_playback->source().toLocalFile())) {
            return;
        }
        m_waveform->setPeaks(peaks);
        m_waveform->setAnalysisPending(false);
    });
    connect(m_waveformAnalysis, &WaveformAnalysisService::analysisFailed, this,
            [this](const QString& path, const QString& error) {
        if (!sameLocalPath(path, m_playback->source().toLocalFile())) {
            return;
        }
        m_waveform->setPeaks({});
        m_waveform->setAnalysisPending(false);
        m_playlistStatusLabel->setText(QString("Waveform unavailable: %1").arg(error));
    });

    auto* central = new QWidget(this);
    central->setAcceptDrops(true);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(18);

    auto* header = new QHBoxLayout();
    auto* brand = makeLabel("MaXXXPlayer", "brand");
    auto* libraryHint = makeLabel("MUSIC PLAYER", "eyebrow");
    header->addWidget(brand);
    header->addStretch();
    header->addWidget(libraryHint);
    root->addLayout(header);

    auto* nowPlaying = makePanel(central);
    auto* nowPlayingLayout = new QHBoxLayout(nowPlaying);
    nowPlayingLayout->setContentsMargins(18, 18, 18, 18);
    nowPlayingLayout->setSpacing(20);

    auto* artwork = makePanel(nowPlaying);
    artwork->setObjectName("artwork");
    artwork->setMinimumSize(184, 184);
    artwork->setMaximumSize(184, 184);
    auto* artworkLayout = new QVBoxLayout(artwork);
    artworkLayout->setContentsMargins(0, 0, 0, 0);
    m_artworkLabel = makeLabel("COVER", "eyebrow", artwork);
    m_artworkLabel->setAlignment(Qt::AlignCenter);
    artworkLayout->addWidget(m_artworkLabel);
    nowPlayingLayout->addWidget(artwork);

    auto* trackInfo = new QVBoxLayout();
    trackInfo->setSpacing(7);
    trackInfo->addWidget(makeLabel("NOW PLAYING", "eyebrow"));
    m_titleLabel = makeLabel("No track selected", "trackTitle");
    m_artistLabel = makeLabel("Drop music files or a folder to get started", "artist");
    trackInfo->addSpacing(7);
    trackInfo->addWidget(m_titleLabel);
    trackInfo->addWidget(m_artistLabel);
    trackInfo->addStretch();

    auto* metadata = new QHBoxLayout();
    metadata->setSpacing(10);
    m_bpmLabel = makeLabel("BPM  --", "metadataChip");
    m_keyLabel = makeLabel("KEY  --", "metadataChip");
    QFont telemetryFont(QString::fromLatin1(ThemeTokens::MonospaceFont));
    telemetryFont.setStyleHint(QFont::Monospace);
    m_bpmLabel->setFont(telemetryFont);
    m_keyLabel->setFont(telemetryFont);
    metadata->addWidget(m_bpmLabel);
    metadata->addWidget(m_keyLabel);
    metadata->addStretch();
    trackInfo->addLayout(metadata);
    nowPlayingLayout->addLayout(trackInfo, 1);
    root->addWidget(nowPlaying);

    auto* waveformPanel = makePanel(central);
    auto* waveformLayout = new QVBoxLayout(waveformPanel);
    waveformLayout->setContentsMargins(18, 16, 18, 16);
    waveformLayout->setSpacing(12);

    auto* waveformHeader = new QHBoxLayout();
    waveformHeader->addWidget(makeLabel("WAVEFORM", "eyebrow"));
    waveformHeader->addStretch();
    waveformLayout->addLayout(waveformHeader);
    m_waveform = new WaveformWidget(waveformPanel);
    waveformLayout->addWidget(m_waveform, 1);

    auto* timeline = new QHBoxLayout();
    m_positionLabel = makeLabel("0:00", "time");
    m_positionLabel->setFont(telemetryFont);
    timeline->addWidget(m_positionLabel);
    timeline->addStretch();
    m_durationLabel = makeLabel("0:00", "time");
    m_durationLabel->setFont(telemetryFont);
    timeline->addWidget(m_durationLabel);
    waveformLayout->addLayout(timeline);
    root->addWidget(waveformPanel, 1);

    auto* playlistPanel = makePanel(central);
    auto* playlistLayout = new QVBoxLayout(playlistPanel);
    playlistLayout->setContentsMargins(18, 14, 18, 14);
    playlistLayout->setSpacing(8);
    auto* playlistHeader = new QHBoxLayout();
    playlistHeader->addWidget(makeLabel("PLAYLIST", "eyebrow"));
    playlistHeader->addStretch();
    m_playlistCountLabel = makeLabel("0 tracks", "time");
    playlistHeader->addWidget(m_playlistCountLabel);
    playlistLayout->addLayout(playlistHeader);
    m_playlistStatusLabel = makeLabel("Drop audio files or folders anywhere in the window", "time");
    playlistLayout->addWidget(m_playlistStatusLabel);
    m_playlistWidget = new QListWidget(playlistPanel);
    m_playlistWidget->setObjectName("playlist");
    m_playlistWidget->setAcceptDrops(false);
    m_playlistWidget->setMinimumHeight(96);
    playlistLayout->addWidget(m_playlistWidget);
    root->addWidget(playlistPanel);

    auto* controlsPanel = makePanel(central);
    auto* controls = new QHBoxLayout(controlsPanel);
    controls->setContentsMargins(18, 12, 18, 12);
    controls->setSpacing(12);
    controls->addStretch();
    m_previousButton = new QPushButton(controlsPanel);
    m_playButton = new QPushButton(controlsPanel);
    m_nextButton = new QPushButton(controlsPanel);
    m_previousButton->setObjectName("transportButton");
    m_playButton->setObjectName("playButton");
    m_nextButton->setObjectName("transportButton");
    m_previousButton->setIcon(makeTransportIcon(TransportIcon::Previous, QColor("#e7e8eb")));
    m_playButton->setIcon(makeTransportIcon(TransportIcon::Play, QColor("#151812")));
    m_nextButton->setIcon(makeTransportIcon(TransportIcon::Next, QColor("#e7e8eb")));
    m_previousButton->setIconSize(QSize(18, 18));
    m_playButton->setIconSize(QSize(22, 22));
    m_nextButton->setIconSize(QSize(18, 18));
    m_previousButton->setEnabled(false);
    m_playButton->setEnabled(false);
    m_nextButton->setEnabled(false);
    controls->addWidget(m_previousButton);
    controls->addWidget(m_playButton);
    controls->addWidget(m_nextButton);
    controls->addStretch();
    root->addWidget(controlsPanel);

    setCentralWidget(central);
    connect(m_previousButton, &QPushButton::clicked, this, &MainWindow::playPrevious);
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::toggleSelectedTrack);
    connect(m_nextButton, &QPushButton::clicked, this, &MainWindow::playNext);
    connect(m_playlistWidget, &QListWidget::itemActivated, this, [this](QListWidgetItem* item) {
        startTrack(m_playlistWidget->row(item));
    });
    connect(m_playlistWidget, &QListWidget::currentRowChanged, this, [this] {
        updateTransportControls();
    });
    connect(m_waveform, &WaveformWidget::seekRequested, m_playback, &PlaybackService::setPosition);
    QString styleSheet = QString::fromLatin1(R"(
        QMainWindow, QWidget {
            background: @CANVAS@;
            color: @TEXT_PRIMARY@;
            font-family: "@UI_FONT@";
            font-size: 13px;
        }
        QLabel {
            background: transparent;
        }
        QFrame#panel {
            background: #191b20;
            border: 1px solid #252830;
            border-radius: 16px;
        }
        QFrame#artwork {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #34374a, stop:1 #20232c);
            border: none;
            border-radius: 12px;
        }
        QLabel#brand {
            font-size: 20px;
            font-weight: 700;
            letter-spacing: 0.5px;
        }
        QLabel#eyebrow {
            color: @TEXT_MUTED@;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 1.4px;
        }
        QLabel#trackTitle {
            font-size: 24px;
            font-weight: 650;
        }
        QLabel#artist {
            color: @TEXT_MUTED@;
            font-size: 14px;
        }
        QLabel#metadataChip {
            color: @TEXT_PRIMARY@;
            background: #242730;
            border-radius: 9px;
            padding: 7px 10px;
            font-size: 11px;
            font-weight: 600;
            font-family: "@MONO_FONT@";
        }
        QLabel#time {
            color: @TEXT_MUTED@;
            font-size: 11px;
            font-family: "@MONO_FONT@";
        }
        QListWidget#playlist {
            background: #14161a;
            border: none;
            border-radius: 9px;
            outline: none;
            padding: 4px;
        }
        QListWidget#playlist::item {
            color: #c9cbd2;
            padding: 7px 9px;
            border-radius: 6px;
        }
        QListWidget#playlist::item:selected {
            background: #2b3038;
            color: #ffffff;
        }
        QPushButton {
            border: none;
            border-radius: 18px;
            min-width: 38px;
            min-height: 38px;
            background: #252831;
            color: #e7e8eb;
            font-size: 16px;
        }
        QPushButton#playButton {
            min-width: 48px;
            min-height: 48px;
            border-radius: 24px;
            background: @ACCENT@;
            color: @CANVAS@;
            font-size: 18px;
        }
        QPushButton:disabled {
            color: #676b76;
        }
        QPushButton#playButton:disabled {
            background: #33434D;
            color: #8EA5B0;
        }
    )");
    styleSheet.replace("@CANVAS@", QString::fromLatin1(ThemeTokens::Canvas));
    styleSheet.replace("@TEXT_PRIMARY@", QString::fromLatin1(ThemeTokens::TextPrimary));
    styleSheet.replace("@TEXT_MUTED@", QString::fromLatin1(ThemeTokens::TextMuted));
    styleSheet.replace("@ACCENT@", QString::fromLatin1(ThemeTokens::AccentPlayhead));
    styleSheet.replace("@UI_FONT@", QString::fromLatin1(ThemeTokens::UiFont));
    styleSheet.replace("@MONO_FONT@", QString::fromLatin1(ThemeTokens::MonospaceFont));
    setStyleSheet(styleSheet);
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

void MainWindow::enqueuePaths(const QStringList& paths)
{
    m_pendingScans.enqueue(paths);
    m_playlistStatusLabel->setText("Scanning dropped files and folders...");
    if (!m_scanWatcher->isRunning()) {
        startNextScan();
    }
}

void MainWindow::startNextScan()
{
    if (m_pendingScans.isEmpty()) {
        return;
    }

    const QStringList paths = m_pendingScans.dequeue();
    m_scanWatcher->setFuture(QtConcurrent::run(&AudioFileScanner::scan, paths));
}

int MainWindow::appendTracks(const QStringList& paths)
{
    int addedCount = 0;
    for (const QString& path : paths) {
        const QFileInfo fileInfo(path);
        const QString canonicalPath = fileInfo.canonicalFilePath();
        const QString identity = (canonicalPath.isEmpty() ? fileInfo.absoluteFilePath() : canonicalPath)
                                     .toCaseFolded();
        if (identity.isEmpty() || m_seenTrackPaths.contains(identity)) {
            continue;
        }

        m_seenTrackPaths.insert(identity);
        auto* item = new QListWidgetItem(fileInfo.fileName(), m_playlistWidget);
        item->setToolTip(fileInfo.absoluteFilePath());
        item->setData(Qt::UserRole, fileInfo.absoluteFilePath());
        ++addedCount;
    }

    if (m_playlistWidget->currentRow() < 0 && m_playlistWidget->count() > 0) {
        m_playlistWidget->setCurrentRow(0);
    }
    m_playlistCountLabel->setText(QString("%1 track(s)").arg(m_playlistWidget->count()));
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
    m_titleLabel->setText(QFileInfo(path).completeBaseName());
    m_artistLabel->setText("Unknown artist");
    m_bpmLabel->setText("BPM  --");
    m_keyLabel->setText("KEY  --");
    m_playlistStatusLabel->setText("Loading track...");
    m_positionLabel->setText("0:00");
    m_durationLabel->setText("0:00");
    m_waveform->setDuration(0);
    m_waveform->setPosition(0);
    m_waveform->setPeaks({});
    m_waveform->setAnalysisPending(true);
    m_waveform->setSeekEnabled(false);
    m_artworkLabel->setGraphicsEffect(nullptr);
    m_artworkLabel->setPixmap(QPixmap());
    m_artworkLabel->setText("COVER");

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
    if (m_playback->source().toLocalFile() != QFileInfo(path).absoluteFilePath()) {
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
    startTrack(qMax(0, row - 1));
}

void MainWindow::playNext()
{
    const int row = m_playlistWidget->currentRow();
    if (row >= 0 && row + 1 < m_playlistWidget->count()) {
        startTrack(row + 1);
    }
}

void MainWindow::updateTransportControls()
{
    const bool hasTracks = m_playlistWidget->count() > 0;
    m_previousButton->setEnabled(hasTracks);
    m_playButton->setEnabled(hasTracks);
    m_nextButton->setEnabled(hasTracks);
}

void MainWindow::updateTrackMetadata()
{
    const QMediaMetaData metadata = m_playback->metaData();
    QString title = metadata.stringValue(QMediaMetaData::Title).trimmed();
    if (title.isEmpty()) {
        title = QFileInfo(m_playback->source().toLocalFile()).completeBaseName();
    }
    m_titleLabel->setText(title.isEmpty() ? "Unknown title" : title);

    QString artist = metadataText(metadata.value(QMediaMetaData::ContributingArtist));
    if (artist.isEmpty()) {
        artist = metadataText(metadata.value(QMediaMetaData::AlbumArtist));
    }
    if (artist.isEmpty()) {
        artist = metadataText(metadata.value(QMediaMetaData::Author));
    }
    m_artistLabel->setText(artist.isEmpty() ? "Unknown artist" : artist);

    const QImage cover = metadata.value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (!cover.isNull()) {
        const QPixmap pixmap = QPixmap::fromImage(cover).scaled(
            m_artworkLabel->size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        m_artworkLabel->setText({});
        m_artworkLabel->setPixmap(pixmap);
        auto* blur = new QGraphicsBlurEffect;
        blur->setBlurRadius(4.0);
        m_artworkLabel->setGraphicsEffect(blur);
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
}

void MainWindow::updateSeekable(bool seekable)
{
    m_waveform->setSeekEnabled(seekable);
}

void MainWindow::updatePlayButton(bool isPlaying)
{
    const auto icon = isPlaying ? TransportIcon::Pause : TransportIcon::Play;
    m_playButton->setIcon(makeTransportIcon(icon, QColor("#151812")));
}
