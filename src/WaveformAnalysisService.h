#pragma once

#include <QByteArray>
#include <QFutureWatcher>
#include <QObject>
#include <QString>

#include <atomic>
#include <memory>

struct WaveformAnalysisResult
{
    QString path;
    QByteArray peaks;
    int tagBpm = 0;
    QString tagKey;
    int bpm = 0;
    QString key;
    QString error;
    bool cancelled = false;
};

class WaveformAnalysisService final : public QObject
{
    Q_OBJECT

public:
    explicit WaveformAnalysisService(QObject* parent = nullptr);
    ~WaveformAnalysisService() override;

    void analyze(const QString& path);

signals:
    void waveformReady(const QString& path, const QByteArray& peaks);
    void featuresReady(const QString& path, int tagBpm, const QString& tagKey,
                       int estimatedBpm, const QString& estimatedKey);
    void analysisFailed(const QString& path, const QString& error);

private:
    void startAnalysis(const QString& path);

    QFutureWatcher<WaveformAnalysisResult>* m_watcher;
    QString m_runningPath;
    QString m_pendingPath;
    std::shared_ptr<std::atomic_bool> m_cancelToken;
    bool m_hasPendingPath = false;
};
