#include "AudioFeatureAnalyzer.h"
#include "AudioTagReader.h"
#include "WaveformAnalysisService.h"

#include <QDataStream>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

namespace
{
void appendLittleEndian32(QByteArray& data, quint32 value)
{
    data.append(static_cast<char>(value & 0xff));
    data.append(static_cast<char>((value >> 8) & 0xff));
    data.append(static_cast<char>((value >> 16) & 0xff));
    data.append(static_cast<char>((value >> 24) & 0xff));
}

QByteArray makeVorbisComments(const QList<QByteArray>& comments)
{
    QByteArray data;
    appendLittleEndian32(data, 6);
    data.append("MaXXX");
    data.append('\0');
    appendLittleEndian32(data, static_cast<quint32>(comments.size()));
    for (const QByteArray& comment : comments) {
        appendLittleEndian32(data, static_cast<quint32>(comment.size()));
        data.append(comment);
    }
    return data;
}

bool writeId3File(const QString& path)
{
    QByteArray frames;
    const auto appendTextFrame = [&frames](const char* id, const QByteArray& value) {
        QByteArray payload(1, char(3));
        payload.append(value);
        frames.append(id, 4);
        const quint32 length = static_cast<quint32>(payload.size());
        frames.append(static_cast<char>((length >> 24) & 0xff));
        frames.append(static_cast<char>((length >> 16) & 0xff));
        frames.append(static_cast<char>((length >> 8) & 0xff));
        frames.append(static_cast<char>(length & 0xff));
        frames.append("\0\0", 2);
        frames.append(payload);
    };
    appendTextFrame("TBPM", "128.4");
    appendTextFrame("TKEY", "Bb minor");

    QByteArray fileData("ID3\x03\x00\x00", 6);
    const quint32 size = static_cast<quint32>(frames.size());
    fileData.append(static_cast<char>((size >> 21) & 0x7f));
    fileData.append(static_cast<char>((size >> 14) & 0x7f));
    fileData.append(static_cast<char>((size >> 7) & 0x7f));
    fileData.append(static_cast<char>(size & 0x7f));
    fileData.append(frames);
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(fileData) == fileData.size();
}

bool writeFlacFile(const QString& path, const QList<QByteArray>& comments)
{
    const QByteArray vorbisComments = makeVorbisComments(comments);
    QByteArray fileData("fLaC", 4);
    fileData.append(char(0x84));
    fileData.append(static_cast<char>((vorbisComments.size() >> 16) & 0xff));
    fileData.append(static_cast<char>((vorbisComments.size() >> 8) & 0xff));
    fileData.append(static_cast<char>(vorbisComments.size() & 0xff));
    fileData.append(vorbisComments);
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(fileData) == fileData.size();
}

bool writeOggFile(const QString& path, bool opus, const QList<QByteArray>& comments)
{
    QByteArray firstPacket = opus ? QByteArray("OpusHead", 8) : QByteArray("\x01vorbis", 7);
    QByteArray commentPacket = opus ? QByteArray("OpusTags", 8) : QByteArray("\x03vorbis", 7);
    commentPacket.append(makeVorbisComments(comments));
    if (firstPacket.size() >= 255 || commentPacket.size() >= 255) {
        return false;
    }

    QByteArray page("OggS", 4);
    page.append(char(0));
    page.append(char(2));
    page.append(QByteArray(20, '\0'));
    page.append(char(2));
    page.append(static_cast<char>(firstPacket.size()));
    page.append(static_cast<char>(commentPacket.size()));
    page.append(firstPacket);
    page.append(commentPacket);

    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(page) == page.size();
}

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
    void estimatesPulseTempoAndMusicalKey();
    void readsEmbeddedMusicalTags();
    void rejectsInvalidEmbeddedMusicalTags();
    void reportsNoFeaturesForSilence();
    void cancelsSupersededTrackAnalysis();
};

void WaveformAnalysisServiceTests::generatesPeaksAndInvalidatesChangedFiles()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path = temporaryDirectory.filePath("sine.wav");
    QVERIFY(writeSineWaveFile(path, 2, 0.6));

    WaveformAnalysisService service;
    QSignalSpy readySpy(&service, &WaveformAnalysisService::waveformReady);
    QSignalSpy featuresSpy(&service, &WaveformAnalysisService::featuresReady);
    QSignalSpy failedSpy(&service, &WaveformAnalysisService::analysisFailed);
    QVERIFY(readySpy.isValid());
    QVERIFY(featuresSpy.isValid());
    QVERIFY(failedSpy.isValid());

    service.analyze(path);
    QTRY_VERIFY_WITH_TIMEOUT(!readySpy.isEmpty() || !failedSpy.isEmpty(), 15000);
    if (!failedSpy.isEmpty()) {
        QFAIL(qPrintable(failedSpy.constFirst().at(1).toString()));
    }
    const QByteArray firstPeaks = readySpy.constFirst().at(1).toByteArray();
    QVERIFY(!firstPeaks.isEmpty());
    QCOMPARE(firstPeaks.size() % 4, 0);

    service.analyze(path);
    QTRY_VERIFY_WITH_TIMEOUT(readySpy.size() >= 2 && featuresSpy.size() >= 2, 15000);
    QCOMPARE(featuresSpy.constFirst().at(3).toInt(), featuresSpy.constLast().at(3).toInt());
    QCOMPARE(featuresSpy.constFirst().at(4).toString(), featuresSpy.constLast().at(4).toString());

    QVERIFY(writeSineWaveFile(path, 3, 0.2));
    service.analyze(path);
    QTRY_VERIFY_WITH_TIMEOUT(readySpy.size() >= 3 || !failedSpy.isEmpty(), 15000);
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

void WaveformAnalysisServiceTests::estimatesPulseTempoAndMusicalKey()
{
    QVector<float> envelope(1200, 0.01f);
    for (int beat = 0; beat < envelope.size(); beat += 50) {
        for (int frame = beat; frame < qMin(beat + 5, envelope.size()); ++frame) {
            envelope[frame] = 0.8f;
        }
    }

    constexpr int sampleRate = 11025;
    constexpr double pi = 3.14159265358979323846;
    QVector<float> chord(sampleRate * 4);
    for (int sample = 0; sample < chord.size(); ++sample) {
        const double time = static_cast<double>(sample) / sampleRate;
        chord[sample] = static_cast<float>(
            (std::sin(2.0 * pi * 261.63 * time)
             + std::sin(2.0 * pi * 329.63 * time)
             + std::sin(2.0 * pi * 392.00 * time)) / 3.0);
    }

    const AudioFeatureEstimate estimate =
        AudioFeatureAnalyzer::estimate(envelope, chord, sampleRate);
    QVERIFY2(qAbs(estimate.bpm - 120) <= 2, qPrintable(QString("Estimated %1 BPM").arg(estimate.bpm)));
    QCOMPARE(estimate.key, QString("C"));
}

void WaveformAnalysisServiceTests::readsEmbeddedMusicalTags()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString mp3Path = temporaryDirectory.filePath("tagged.mp3");
    QVERIFY(writeId3File(mp3Path));
    const AudioTagValues id3 = AudioTagReader::readMusicalTags(mp3Path);
    QCOMPARE(id3.bpm, 128);
    QCOMPARE(id3.key, QString("A#m"));

    const QString flacPath = temporaryDirectory.filePath("tagged.flac");
    QVERIFY(writeFlacFile(flacPath, {"BPM=128.5", "KEY=Db major"}));
    const AudioTagValues flac = AudioTagReader::readMusicalTags(flacPath);
    QCOMPARE(flac.bpm, 129);
    QCOMPARE(flac.key, QString("C#"));

    const QString oggPath = temporaryDirectory.filePath("tagged.ogg");
    QVERIFY(writeOggFile(oggPath, false, {"TBPM=95", "INITIALKEY=F minor"}));
    const AudioTagValues vorbis = AudioTagReader::readMusicalTags(oggPath);
    QCOMPARE(vorbis.bpm, 95);
    QCOMPARE(vorbis.key, QString("Fm"));

    const QString opusPath = temporaryDirectory.filePath("tagged.opus");
    QVERIFY(writeOggFile(opusPath, true, {"TEMPO=110", "MUSICAL_KEY=G#m"}));
    const AudioTagValues opus = AudioTagReader::readMusicalTags(opusPath);
    QCOMPARE(opus.bpm, 110);
    QCOMPARE(opus.key, QString("G#m"));
}

void WaveformAnalysisServiceTests::rejectsInvalidEmbeddedMusicalTags()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path = temporaryDirectory.filePath("invalid.flac");
    QVERIFY(writeFlacFile(path, {"BPM=301", "KEY=H major"}));
    const AudioTagValues tags = AudioTagReader::readMusicalTags(path);
    QCOMPARE(tags.bpm, 0);
    QVERIFY(tags.key.isEmpty());
}

void WaveformAnalysisServiceTests::reportsNoFeaturesForSilence()
{
    const QVector<float> silence(20000, 0.0f);
    const AudioFeatureEstimate estimate =
        AudioFeatureAnalyzer::estimate(QVector<float>(1000, 0.0f), silence, 11025);
    QCOMPARE(estimate.bpm, 0);
    QVERIFY(estimate.key.isEmpty());
}

void WaveformAnalysisServiceTests::cancelsSupersededTrackAnalysis()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString firstPath = temporaryDirectory.filePath("long.wav");
    const QString nextPath = temporaryDirectory.filePath("next.wav");
    QVERIFY(writeSineWaveFile(firstPath, 20, 0.6));
    QVERIFY(writeSineWaveFile(nextPath, 2, 0.6));

    WaveformAnalysisService service;
    QSignalSpy readySpy(&service, &WaveformAnalysisService::waveformReady);
    QSignalSpy featuresSpy(&service, &WaveformAnalysisService::featuresReady);
    QVERIFY(readySpy.isValid());
    QVERIFY(featuresSpy.isValid());

    service.analyze(firstPath);
    service.analyze(nextPath);
    QTRY_COMPARE_WITH_TIMEOUT(readySpy.size(), 1, 15000);
    QTRY_COMPARE_WITH_TIMEOUT(featuresSpy.size(), 1, 15000);
    QCOMPARE(readySpy.constFirst().at(0).toString(), nextPath);
    QCOMPARE(featuresSpy.constFirst().at(0).toString(), nextPath);
}

QTEST_GUILESS_MAIN(WaveformAnalysisServiceTests)

#include "WaveformAnalysisServiceTests.moc"
