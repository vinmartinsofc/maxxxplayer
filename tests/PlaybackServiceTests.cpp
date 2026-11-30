#include "PlaybackService.h"

#include <QDataStream>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

namespace
{
bool writeSilentWaveFile(const QString& path)
{
    constexpr quint32 sampleRate = 44100;
    constexpr quint32 durationSeconds = 2;
    constexpr quint32 dataSize = sampleRate * durationSeconds * sizeof(qint16);

    QByteArray header;
    QDataStream stream(&header, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + dataSize);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16);
    stream << quint16(1);
    stream << quint16(1);
    stream << sampleRate;
    stream << quint32(sampleRate * sizeof(qint16));
    stream << quint16(sizeof(qint16));
    stream << quint16(16);
    stream.writeRawData("data", 4);
    stream << dataSize;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(header) != header.size()) {
        return false;
    }

    const QByteArray samples(static_cast<qsizetype>(dataSize), '\0');
    return file.write(samples) == samples.size();
}
}

class PlaybackServiceTests final : public QObject
{
    Q_OBJECT

private slots:
    void loadsLocalTrackAndReportsDuration();
    void emitsSeekabilityResetWhenSwitchingTracks();
    void controlsVolumeAndMuteState();
};

void PlaybackServiceTests::loadsLocalTrackAndReportsDuration()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path = temporaryDirectory.filePath("silent.wav");
    QVERIFY(writeSilentWaveFile(path));

    PlaybackService playback;
    QSignalSpy durationSpy(&playback, &PlaybackService::durationChanged);
    QSignalSpy errorSpy(&playback, &PlaybackService::errorOccurred);
    QVERIFY(durationSpy.isValid());
    QVERIFY(errorSpy.isValid());

    playback.playFile(path);
    QTRY_VERIFY_WITH_TIMEOUT(!durationSpy.isEmpty() || !errorSpy.isEmpty(), 10000);
    QCOMPARE(playback.source(), QUrl::fromLocalFile(path));
    QVERIFY2(errorSpy.isEmpty(), qPrintable(errorSpy.isEmpty() ? QString() : errorSpy.constFirst().constFirst().toString()));
    QVERIFY(durationSpy.constLast().constFirst().toLongLong() >= 1000);
}

void PlaybackServiceTests::emitsSeekabilityResetWhenSwitchingTracks()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString firstPath = temporaryDirectory.filePath("first.wav");
    const QString secondPath = temporaryDirectory.filePath("second.wav");
    QVERIFY(writeSilentWaveFile(firstPath));
    QVERIFY(writeSilentWaveFile(secondPath));

    PlaybackService playback;
    QSignalSpy seekableSpy(&playback, &PlaybackService::seekableChanged);
    QVERIFY(seekableSpy.isValid());

    playback.playFile(firstPath);
    QTRY_VERIFY_WITH_TIMEOUT(seekableSpy.contains({QVariant(true)}), 10000);

    seekableSpy.clear();
    playback.playFile(secondPath);
    QVERIFY(!seekableSpy.isEmpty());
    QCOMPARE(seekableSpy.constFirst().constFirst().toBool(), false);
    QTRY_VERIFY_WITH_TIMEOUT(seekableSpy.contains({QVariant(true)}), 10000);
}

void PlaybackServiceTests::controlsVolumeAndMuteState()
{
    PlaybackService playback;
    QSignalSpy volumeSpy(&playback, &PlaybackService::volumeChanged);
    QSignalSpy muteSpy(&playback, &PlaybackService::mutedChanged);
    QVERIFY(volumeSpy.isValid());
    QVERIFY(muteSpy.isValid());

    playback.setVolume(0.35f);
    QCOMPARE(qRound(playback.volume() * 100.0f), 35);
    QVERIFY(!volumeSpy.isEmpty());

    playback.setMuted(true);
    QVERIFY(playback.isMuted());
    QCOMPARE(muteSpy.constLast().constFirst().toBool(), true);

    playback.setVolume(0.5f);
    QCOMPARE(qRound(playback.volume() * 100.0f), 50);
    QVERIFY(!playback.isMuted());
    QCOMPARE(muteSpy.constLast().constFirst().toBool(), false);
}

QTEST_GUILESS_MAIN(PlaybackServiceTests)

#include "PlaybackServiceTests.moc"
