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

QTEST_GUILESS_MAIN(PlaybackServiceTests)

#include "PlaybackServiceTests.moc"
