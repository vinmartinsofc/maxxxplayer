#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class QAudioOutput;
class QMediaMetaData;
class QMediaPlayer;

class PlaybackService final : public QObject
{
    Q_OBJECT

public:
    explicit PlaybackService(QObject* parent = nullptr);

    bool isPlaying() const;
    bool isSeekable() const;
    QUrl source() const;
    QMediaMetaData metaData() const;

    void playFile(const QString& path);
    void play();
    void pause();
    void stop();
    void setPosition(qint64 position);

signals:
    void playbackStateChanged(bool isPlaying);
    void positionChanged(qint64 position);
    void durationChanged(qint64 duration);
    void seekableChanged(bool seekable);
    void metaDataChanged();
    void endOfMedia();
    void errorOccurred(const QString& message);

private:
    QMediaPlayer* m_player;
    QAudioOutput* m_audioOutput;
};
