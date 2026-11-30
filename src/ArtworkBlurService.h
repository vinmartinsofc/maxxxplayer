#pragma once

#include <QFutureWatcher>
#include <QImage>
#include <QObject>
#include <QString>

struct ArtworkBlurResult
{
    QString path;
    QImage cover;
    QImage backdrop;
    qreal coverDevicePixelRatio = 1.0;
    int blurLevel = 2;
};

class ArtworkBlurService final : public QObject
{
    Q_OBJECT

public:
    explicit ArtworkBlurService(QObject* parent = nullptr);

    void process(const QString& path, const QImage& image, qreal devicePixelRatio = 1.0,
                 int blurLevel = 2);

signals:
    void imageReady(const QString& path, const QImage& cover, const QImage& backdrop,
                    qreal coverDevicePixelRatio, int blurLevel);

private:
    void startProcessing(const QString& path, const QImage& image, qreal devicePixelRatio,
                         int blurLevel);

    QFutureWatcher<ArtworkBlurResult>* m_watcher;
    QString m_pendingPath;
    QImage m_pendingImage;
    qreal m_pendingDevicePixelRatio = 1.0;
    int m_pendingBlurLevel = 2;
    bool m_hasPendingImage = false;
};
