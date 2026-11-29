#pragma once

#include "PlaybackService.h"
#include "WaveformAnalysisService.h"

#include <QFutureWatcher>
#include <QMainWindow>
#include <QQueue>
#include <QSet>
#include <QStringList>

class QDragEnterEvent;
class QDropEvent;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class WaveformWidget;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void enqueuePaths(const QStringList& paths);
    void startNextScan();
    int appendTracks(const QStringList& paths);
    void startTrack(int row);
    void toggleSelectedTrack();
    void playPrevious();
    void playNext();
    void updateTransportControls();
    void updateTrackMetadata();
    void updatePlaybackPosition(qint64 position);
    void updatePlaybackDuration(qint64 duration);
    void updatePlayButton(bool isPlaying);
    void updateSeekable(bool seekable);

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
    QPushButton* m_previousButton;
    QPushButton* m_playButton;
    QPushButton* m_nextButton;
    WaveformWidget* m_waveform;
    PlaybackService* m_playback;
    WaveformAnalysisService* m_waveformAnalysis;
    QFutureWatcher<QStringList>* m_scanWatcher;
    QQueue<QStringList> m_pendingScans;
    QSet<QString> m_seenTrackPaths;
};
