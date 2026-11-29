#include "WaveformAnalysisService.h"

#include <QAudioBuffer>
#include <QAudioDecoder>
#include <QAudioFormat>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QFuture>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>
#include <QtEndian>

#include <cmath>

namespace
{
constexpr quint32 CacheMagic = 0x4D585750;
constexpr quint16 CacheVersion = 1;
constexpr qint64 MaximumCacheSize = 128 * 1024 * 1024;

QString cachePathFor(const QFileInfo& fileInfo)
{
    const QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (appDataPath.isEmpty()) {
        return {};
    }

    QString sourcePath = fileInfo.canonicalFilePath();
    if (sourcePath.isEmpty()) {
        sourcePath = fileInfo.absoluteFilePath();
    }

    const QByteArray key = QCryptographicHash::hash(
        QDir::cleanPath(sourcePath).toCaseFolded().toUtf8(), QCryptographicHash::Sha256).toHex();
    const QString cacheDirectory = QDir(appDataPath).filePath("waveforms");
    return QDir(cacheDirectory).filePath(QString::fromLatin1(key) + ".mwx");
}

QByteArray readCachedPeaks(const QString& cachePath, quint64 expectedSize, qint64 expectedModified)
{
    if (cachePath.isEmpty()) {
        return {};
    }
    QFile cache(cachePath);
    if (!cache.open(QIODevice::ReadOnly) || cache.size() > MaximumCacheSize) {
        return {};
    }

    QDataStream stream(&cache);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::LittleEndian);
    quint32 magic = 0;
    quint16 version = 0;
    quint64 fileSize = 0;
    qint64 modified = 0;
    QByteArray peaks;
    stream >> magic >> version >> fileSize >> modified >> peaks;
    if (stream.status() != QDataStream::Ok || magic != CacheMagic || version != CacheVersion
        || fileSize != expectedSize || modified != expectedModified || peaks.isEmpty()
        || peaks.size() % 4 != 0) {
        return {};
    }
    return peaks;
}

void writeCachedPeaks(const QString& cachePath, quint64 fileSize, qint64 modified, const QByteArray& peaks)
{
    if (cachePath.isEmpty()) {
        return;
    }
    const QFileInfo cacheInfo(cachePath);
    if (!QDir().mkpath(cacheInfo.absolutePath())) {
        qWarning("Could not create waveform cache directory: %s", qPrintable(cacheInfo.absolutePath()));
        return;
    }

    QSaveFile cache(cachePath);
    if (!cache.open(QIODevice::WriteOnly)) {
        qWarning("Could not open waveform cache for writing: %s", qPrintable(cachePath));
        return;
    }

    QDataStream stream(&cache);
    stream.setVersion(QDataStream::Qt_6_0);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << CacheMagic << CacheVersion << fileSize << modified << peaks;
    if (stream.status() != QDataStream::Ok || !cache.commit()) {
        qWarning("Could not commit waveform cache: %s", qPrintable(cachePath));
    }
}

void appendPeak(QByteArray& peaks, float minimum, float maximum)
{
    const auto toPcm16 = [](float sample) {
        const float bounded = qBound(-1.0f, sample, 1.0f);
        return static_cast<qint16>(qRound(bounded * 32767.0f));
    };

    const qint16 minValue = qToLittleEndian(toPcm16(minimum));
    const qint16 maxValue = qToLittleEndian(toPcm16(maximum));
    peaks.append(reinterpret_cast<const char*>(&minValue), sizeof(minValue));
    peaks.append(reinterpret_cast<const char*>(&maxValue), sizeof(maxValue));
}

WaveformAnalysisResult decodeWaveform(const QString& path, const std::shared_ptr<std::atomic_bool>& cancelled)
{
    WaveformAnalysisResult result;
    result.path = path;
    if (cancelled->load()) {
        result.cancelled = true;
        return result;
    }

    const QFileInfo fileInfo(path);
    const qint64 modified = fileInfo.lastModified().toMSecsSinceEpoch();
    const QString cachePath = cachePathFor(fileInfo);
    result.peaks = readCachedPeaks(cachePath, static_cast<quint64>(fileInfo.size()), modified);
    if (!result.peaks.isEmpty()) {
        return result;
    }

    QAudioDecoder decoder;
    QEventLoop eventLoop;
    QTimer cancellationTimer;
    cancellationTimer.setInterval(50);
    int bucketFrames = 0;
    int framesInBucket = 0;
    float bucketMinimum = 1.0f;
    float bucketMaximum = -1.0f;
    bool decodingFinished = false;

    const auto flushBucket = [&] {
        if (framesInBucket > 0) {
            appendPeak(result.peaks, bucketMinimum, bucketMaximum);
            framesInBucket = 0;
            bucketMinimum = 1.0f;
            bucketMaximum = -1.0f;
        }
    };

    QObject::connect(&decoder, &QAudioDecoder::bufferReady, &eventLoop, [&] {
        while (decoder.bufferAvailable()) {
            const QAudioBuffer buffer = decoder.read();
            const QAudioFormat format = buffer.format();
            if (!buffer.isValid() || !format.isValid() || format.bytesPerFrame() <= 0) {
                continue;
            }

            if (bucketFrames == 0) {
                bucketFrames = qMax(1, format.sampleRate() / 100);
            }

            const auto* data = static_cast<const char*>(buffer.constData<void>());
            const qsizetype frameCount = buffer.frameCount();
            const int bytesPerSample = format.bytesPerSample();
            const int channelCount = format.channelCount();
            for (qsizetype frame = 0; frame < frameCount; ++frame) {
                if (cancelled->load()) {
                    result.cancelled = true;
                    eventLoop.quit();
                    return;
                }
                float monoSample = 0.0f;
                for (int channel = 0; channel < channelCount; ++channel) {
                    const char* sample = data + frame * format.bytesPerFrame() + channel * bytesPerSample;
                    monoSample += format.normalizedSampleValue(sample);
                }
                monoSample /= static_cast<float>(channelCount);
                if (!std::isfinite(monoSample)) {
                    continue;
                }

                bucketMinimum = qMin(bucketMinimum, monoSample);
                bucketMaximum = qMax(bucketMaximum, monoSample);
                if (++framesInBucket >= bucketFrames) {
                    flushBucket();
                }
            }
        }
    });
    QObject::connect(&decoder, &QAudioDecoder::finished, &eventLoop, [&] {
        decodingFinished = true;
        eventLoop.quit();
    });
    QObject::connect(&decoder, qOverload<QAudioDecoder::Error>(&QAudioDecoder::error),
                     &eventLoop, [&](QAudioDecoder::Error) {
        result.error = decoder.errorString();
        eventLoop.quit();
    });
    QObject::connect(&cancellationTimer, &QTimer::timeout, &eventLoop, [&] {
        if (cancelled->load()) {
            result.cancelled = true;
            decoder.stop();
            eventLoop.quit();
        }
    });

    decoder.setSource(QUrl::fromLocalFile(path));
    decoder.start();
    if (decoder.isDecoding() && !decodingFinished) {
        cancellationTimer.start();
        eventLoop.exec();
        cancellationTimer.stop();
    }

    if (cancelled->load()) {
        result.cancelled = true;
    }
    if (result.cancelled) {
        result.peaks.clear();
        return result;
    }
    if (result.error.isEmpty() && decoder.error() != QAudioDecoder::NoError) {
        result.error = decoder.errorString();
    }
    flushBucket();

    if (result.error.isEmpty() && result.peaks.isEmpty()) {
        result.error = "The decoder returned no audio samples";
    }
    if (result.error.isEmpty()) {
        writeCachedPeaks(cachePath, static_cast<quint64>(fileInfo.size()), modified, result.peaks);
    }
    return result;
}
}

WaveformAnalysisService::WaveformAnalysisService(QObject* parent)
    : QObject(parent)
    , m_watcher(new QFutureWatcher<WaveformAnalysisResult>(this))
{
    connect(m_watcher, &QFutureWatcher<WaveformAnalysisResult>::finished, this, [this] {
        const WaveformAnalysisResult result = m_watcher->result();
        m_runningPath.clear();
        m_cancelToken.reset();
        if (!result.cancelled) {
            if (result.error.isEmpty()) {
                emit waveformReady(result.path, result.peaks);
            } else {
                emit analysisFailed(result.path, result.error);
            }
        }

        if (m_hasPendingPath) {
            const QString path = m_pendingPath;
            m_pendingPath.clear();
            m_hasPendingPath = false;
            startAnalysis(path);
        }
    });
}

WaveformAnalysisService::~WaveformAnalysisService()
{
    if (m_cancelToken) {
        m_cancelToken->store(true);
        m_watcher->waitForFinished();
    }
}

void WaveformAnalysisService::analyze(const QString& path)
{
    if (!m_runningPath.isEmpty()) {
        if (path == m_runningPath && !m_cancelToken->load()) {
            m_pendingPath.clear();
            m_hasPendingPath = false;
        } else {
            m_pendingPath = path;
            m_hasPendingPath = true;
            m_cancelToken->store(true);
        }
        return;
    }
    startAnalysis(path);
}

void WaveformAnalysisService::startAnalysis(const QString& path)
{
    m_runningPath = path;
    m_cancelToken = std::make_shared<std::atomic_bool>(false);
    const auto cancelled = m_cancelToken;
    m_watcher->setFuture(QtConcurrent::run([path, cancelled] {
        return decodeWaveform(path, cancelled);
    }));
}
