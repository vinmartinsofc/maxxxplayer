#include "PlaybackService.h"

#include <QAudioOutput>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QUrl>

PlaybackService::PlaybackService(QObject* parent)
    : QObject(parent)
    , m_player(new QMediaPlayer(this))
    , m_audioOutput(new QAudioOutput(this))
{
    m_audioOutput->setVolume(0.7f);
    m_player->setAudioOutput(m_audioOutput);

    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState state) {
        emit playbackStateChanged(state == QMediaPlayer::PlayingState);
    });
    connect(m_player, &QMediaPlayer::positionChanged, this, &PlaybackService::positionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &PlaybackService::durationChanged);
    connect(m_player, &QMediaPlayer::seekableChanged, this, &PlaybackService::seekableChanged);
    connect(m_player, &QMediaPlayer::metaDataChanged, this, &PlaybackService::metaDataChanged);
    connect(m_audioOutput, &QAudioOutput::mutedChanged, this, &PlaybackService::mutedChanged);
    connect(m_audioOutput, &QAudioOutput::volumeChanged, this, &PlaybackService::volumeChanged);
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia) {
            emit endOfMedia();
        }
        if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
            emit seekableChanged(m_player->isSeekable());
            emit mediaLoaded();
        }
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString& message) {
        emit errorOccurred(message);
    });
}

bool PlaybackService::isPlaying() const
{
    return m_player->playbackState() == QMediaPlayer::PlayingState;
}

bool PlaybackService::isSeekable() const
{
    return m_player->isSeekable();
}

bool PlaybackService::isMuted() const
{
    return m_audioOutput->isMuted();
}

float PlaybackService::volume() const
{
    return m_audioOutput->volume();
}

qint64 PlaybackService::position() const
{
    return m_player->position();
}

QUrl PlaybackService::source() const
{
    return m_player->source();
}

QMediaMetaData PlaybackService::metaData() const
{
    return m_player->metaData();
}

void PlaybackService::playFile(const QString& path)
{
    emit seekableChanged(false);
    m_player->setSource(QUrl::fromLocalFile(path));
    m_player->play();
}

void PlaybackService::play()
{
    m_player->play();
}

void PlaybackService::pause()
{
    m_player->pause();
}

void PlaybackService::stop()
{
    m_player->stop();
}

void PlaybackService::setPosition(qint64 position)
{
    m_player->setPosition(position);
}

void PlaybackService::setMuted(bool muted)
{
    m_audioOutput->setMuted(muted);
}

void PlaybackService::setVolume(float volume)
{
    const float boundedVolume = qBound(0.0f, volume, 1.0f);
    m_audioOutput->setVolume(boundedVolume);
    if (boundedVolume > 0.0f && m_audioOutput->isMuted()) {
        m_audioOutput->setMuted(false);
    }
}
