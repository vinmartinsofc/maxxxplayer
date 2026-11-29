#include "WaveformAnalysisService.h"

#include <QDataStream>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

namespace
{
bool writeSineWaveFile(const QString& path, quint32 durationSeconds, double amplitude)
{
    constexpr quint32 sampleRate = 44100;
    constexpr double pi = 3.14159265358979323846;
    const quint32 sampleCount = sampleRate * durationSeconds;
    const quint32 dataSize = sampleCount * sizeof(qint16);

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }

    QDataStream stream(&file);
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

    for (quint32 sample = 0; sample < sampleCount; ++sample) {
        const double phase = 2.0 * pi * 440.0 * sample / sampleRate;
        const auto value = static_cast<qint16>(std::sin(phase) * amplitude * 32767.0);
        stream << value;
    }
    return stream.status() == QDataStream::Ok;
}
}

class WaveformAnalysisServiceTests final : public QObject
{
    Q_OBJECT

private slots:
    void generatesPeaksAndInvalidatesChangedFiles();
    void reportsCorruptMedia();
};

void WaveformAnalysisServiceTests::generatesPeaksAndInvalidatesChangedFiles()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path = temporaryDirectory.filePath("sine.wav");
    QVERIFY(writeSineWaveFile(path, 2, 0.6));

    WaveformAnalysisService service;
    QSignalSpy readySpy(&service, &WaveformAnalysisService::waveformReady);
    QSignalSpy failedSpy(&service, &WaveformAnalysisService::analysisFailed);
    QVERIFY(readySpy.isValid());
    QVERIFY(failedSpy.isValid());

    service.analyze(path);
    QTRY_VERIFY_WITH_TIMEOUT(!readySpy.isEmpty() || !failedSpy.isEmpty(), 15000);
    if (!failedSpy.isEmpty()) {
        QFAIL(qPrintable(failedSpy.constFirst().at(1).toString()));
    }
    const QByteArray firstPeaks = readySpy.constFirst().at(1).toByteArray();
    QVERIFY(!firstPeaks.isEmpty());
    QCOMPARE(firstPeaks.size() % 4, 0);

    QVERIFY(writeSineWaveFile(path, 3, 0.2));
    service.analyze(path);
    QTRY_VERIFY_WITH_TIMEOUT(readySpy.size() >= 2 || !failedSpy.isEmpty(), 15000);
    if (!failedSpy.isEmpty()) {
        QFAIL(qPrintable(failedSpy.constLast().at(1).toString()));
    }
    const QByteArray changedPeaks = readySpy.constLast().at(1).toByteArray();
    QVERIFY(changedPeaks.size() > firstPeaks.size());
}

void WaveformAnalysisServiceTests::reportsCorruptMedia()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path = temporaryDirectory.filePath("corrupt.wav");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("not a wave file"), qint64(15));
    file.close();

    WaveformAnalysisService service;
    QSignalSpy readySpy(&service, &WaveformAnalysisService::waveformReady);
    QSignalSpy failedSpy(&service, &WaveformAnalysisService::analysisFailed);
    service.analyze(path);

    QTRY_VERIFY_WITH_TIMEOUT(!readySpy.isEmpty() || !failedSpy.isEmpty(), 15000);
    QVERIFY(readySpy.isEmpty());
    QVERIFY(!failedSpy.constFirst().at(1).toString().isEmpty());
}

QTEST_GUILESS_MAIN(WaveformAnalysisServiceTests)

#include "WaveformAnalysisServiceTests.moc"
