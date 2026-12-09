#pragma once

#include "AmbientStageWidget.h"
#include "ArtworkBlurService.h"
#include "PlaybackService.h"
#include "TitleBarWidget.h"
#include "WaveformAnalysisService.h"

#include <QColor>
#include <QFutureWatcher>
#include <QList>
#include <QMainWindow>
#include <QQueue>
#include <QRect>
#include <QSet>
#include <QStringList>

class QDragEnterEvent;
class QDropEvent;
class QEvent;
class QCloseEvent;
class QAction;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QMenu;
class QPoint;
class QPushButton;
class QSlider;
class QVBoxLayout;
class QWidget;
class WaveformWidget;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    explicit MainWindow(const QStringList& audioPaths, QWidget* parent = nullptr);
    ~MainWindow() override;
    void openExternalPaths(const QStringList& paths);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    Q_INVOKABLE void removeSelectedTracks();
    Q_INVOKABLE void clearPlaylist();
    Q_INVOKABLE bool isTrackQueued(const QString& path) const;
    void resetNowPlaying();
    void beginSessionRestore();
    void restoreSessionTracks(const QStringList& paths);
    void saveSession();
    void openPlaylist();
    void savePlaylist();
    void enqueuePaths(const QStringList& paths);
    void startNextScan();
    int appendTracks(const QStringList& paths);
    void openMusicFiles();
    void startTrack(int row);
    void toggleSelectedTrack();
    void togglePlaylistVisibility();
    void showOptionsMenu(const QPoint& globalPosition);
    void showPlaylistContextMenu(const QPoint& position);
    void revealTrackInExplorer(QListWidgetItem* item);
    void setMiniPlayerMode(bool enabled);
    void setLightTheme(bool enabled);
    void setBlurLevel(int level);
    void applyTheme();
    void playPrevious();
    void playNext();
    void advanceAfterEnd();
    void chooseRandomNext(bool automaticEnd);
    void setShuffleEnabled(bool enabled);
    void cycleRepeatMode();
    void updatePlaybackModeControls();
    void recordShuffleSelection(const QString& path);
    void updateTransportControls();
    void updateVolumeControls();
    void toggleMute();
    void updateTrackMetadata();
    void updatePlaybackPosition(qint64 position);
    void updatePlaybackDuration(qint64 duration);
    void updatePlayButton(bool isPlaying);
    void updateSeekable(bool seekable);
    void updateMiniArtwork(const QImage& image);
#ifdef _WIN32
    void initializeTaskbarButtons();
    void updateTaskbarButtons();
#endif

    enum class RepeatMode
    {
        Off,
        All,
        One
    };

    QLabel* m_titleLabel;
    QLabel* m_artistLabel;
    QLabel* m_bpmLabel;
    QLabel* m_keyLabel;
    QLabel* m_artworkLabel;
    QLabel* m_positionLabel;
    QLabel* m_durationLabel;
    QLabel* m_playlistCountLabel;
    QLabel* m_playlistStatusLabel;
    QListWidget* m_playlistWidget;
    QWidget* m_playlistArea;
    QPushButton* m_previousButton;
    QPushButton* m_playButton;
    QPushButton* m_nextButton;
    QPushButton* m_shuffleButton;
    QPushButton* m_repeatButton;
    QPushButton* m_miniPreviousButton;
    QPushButton* m_miniPlayButton;
    QPushButton* m_miniNextButton;
    QPushButton* m_muteButton;
    QSlider* m_volumeSlider;
    WaveformWidget* m_waveform;
    AmbientStageWidget* m_stage;
    QVBoxLayout* m_stageLayout;
    QVBoxLayout* m_miniLayout;
    QWidget* m_contentWidget;
    QWidget* m_miniPlayer;
    QLabel* m_miniArtworkLabel;
    QLabel* m_miniTitleLabel;
    QLabel* m_miniArtistLabel;
    TitleBarWidget* m_titleBar;
    QMenu* m_optionsMenu;
    QAction* m_darkThemeAction;
    QAction* m_lightThemeAction;
    QAction* m_openPlaylistAction;
    QAction* m_savePlaylistAction;
    QList<QAction*> m_blurActions;
    PlaybackService* m_playback;
    WaveformAnalysisService* m_waveformAnalysis;
    ArtworkBlurService* m_artworkBlur;
    QFutureWatcher<QStringList>* m_scanWatcher;
    QFutureWatcher<QStringList>* m_sessionSearchWatcher;
    QQueue<QStringList> m_pendingScans;
    QSet<QString> m_seenTrackPaths;
    QString m_artworkSourcePath;
    QString m_styleSheetTemplate;
    QString m_pendingAutoplayPath;
    QString m_sessionRestorePath;
    QStringList m_sessionTrackPaths;
    QStringList m_shuffleHistory;
    QRect m_fullPlayerGeometry;
    int m_pendingPlaylistSkippedCount = 0;
    int m_sessionCurrentTrackIndex = -1;
    int m_sessionSkippedCount = 0;
    int m_shuffleHistoryIndex = -1;
    qint64 m_sessionRestorePosition = 0;
    QImage m_currentArtwork;
    QColor m_canvasColor;
    QColor m_primaryTextColor;
    bool m_lightTheme = false;
    bool m_scanInFlight = false;
    bool m_discardCurrentScanResult = false;
    bool m_loadingPlaylist = false;
    bool m_autoplayFirstTrack = false;
    bool m_shuffleEnabled = false;
    bool m_restoreShuffleHistory = false;
    bool m_miniPlayerMode = false;
    bool m_restoreMaximized = false;
    bool m_restoringSession = false;
    bool m_ignoreSessionSearchResult = false;
    bool m_sessionRestorePending = false;
    bool m_sessionRestoreWasPlaying = false;
    RepeatMode m_repeatMode = RepeatMode::Off;
    int m_blurLevel = 2;
#ifdef _WIN32
    void* m_taskbarList = nullptr;
    bool m_taskbarButtonsAdded = false;
    bool m_uninitializeCom = false;
#endif
};
