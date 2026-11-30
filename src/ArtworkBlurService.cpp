#include "ArtworkBlurService.h"

#include <QFuture>
#include <QtConcurrent/QtConcurrentRun>

namespace
{
QImage blurThumbnail(QImage image, int blurLevel)
{
    if (image.isNull()) {
        return {};
    }

    const QImage scaled = image.scaled(96, 96, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    image = scaled.copy((scaled.width() - 96) / 2, (scaled.height() - 96) / 2, 96, 96)
                  .convertToFormat(QImage::Format_ARGB32);

    const int radius = blurLevel == 1 ? 3 : (blurLevel == 3 ? 10 : 6);
    const int passes = blurLevel == 1 ? 1 : (blurLevel == 3 ? 4 : 3);
    for (int pass = 0; blurLevel > 0 && pass < passes; ++pass) {
        QImage horizontal(image.size(), QImage::Format_ARGB32);
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                int red = 0;
                int green = 0;
                int blue = 0;
                int alpha = 0;
                int count = 0;
                for (int offset = -radius; offset <= radius; ++offset) {
                    const QRgb pixel = image.pixel(qBound(0, x + offset, image.width() - 1), y);
                    red += qRed(pixel);
                    green += qGreen(pixel);
                    blue += qBlue(pixel);
                    alpha += qAlpha(pixel);
                    ++count;
                }
                horizontal.setPixel(x, y, qRgba(red / count, green / count, blue / count, alpha / count));
            }
        }

        QImage vertical(image.size(), QImage::Format_ARGB32);
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                int red = 0;
                int green = 0;
                int blue = 0;
                int alpha = 0;
                int count = 0;
                for (int offset = -radius; offset <= radius; ++offset) {
                    const QRgb pixel = horizontal.pixel(x, qBound(0, y + offset, image.height() - 1));
                    red += qRed(pixel);
                    green += qGreen(pixel);
                    blue += qBlue(pixel);
                    alpha += qAlpha(pixel);
                    ++count;
                }
                vertical.setPixel(x, y, qRgba(red / count, green / count, blue / count, alpha / count));
            }
        }
        image = std::move(vertical);
    }
    return image;
}

QImage coverThumbnail(QImage image, int size)
{
    if (image.isNull()) {
        return {};
    }

    const QImage scaled = image.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    return scaled.copy((scaled.width() - size) / 2, (scaled.height() - size) / 2, size, size);
}
}

ArtworkBlurService::ArtworkBlurService(QObject* parent)
    : QObject(parent)
    , m_watcher(new QFutureWatcher<ArtworkBlurResult>(this))
{
    connect(m_watcher, &QFutureWatcher<ArtworkBlurResult>::finished, this, [this] {
        const ArtworkBlurResult result = m_watcher->result();
        emit imageReady(result.path, result.cover, result.backdrop,
                        result.coverDevicePixelRatio, result.blurLevel);

        if (m_hasPendingImage) {
            const QString path = m_pendingPath;
            const QImage image = m_pendingImage;
            const qreal devicePixelRatio = m_pendingDevicePixelRatio;
            const int blurLevel = m_pendingBlurLevel;
            m_pendingPath.clear();
            m_pendingImage = {};
            m_hasPendingImage = false;
            startProcessing(path, image, devicePixelRatio, blurLevel);
        }
    });
}

void ArtworkBlurService::process(const QString& path, const QImage& image,
                                 qreal devicePixelRatio, int blurLevel)
{
    if (m_watcher->isRunning()) {
        m_pendingPath = path;
        m_pendingImage = image;
        m_pendingDevicePixelRatio = devicePixelRatio;
        m_pendingBlurLevel = blurLevel;
        m_hasPendingImage = true;
        return;
    }
    startProcessing(path, image, devicePixelRatio, blurLevel);
}

void ArtworkBlurService::startProcessing(const QString& path, const QImage& image,
                                         qreal devicePixelRatio, int blurLevel)
{
    const qreal scale = qMax<qreal>(1.0, devicePixelRatio);
    const int strength = qBound(0, blurLevel, 3);
    const int coverSize = qRound(148 * scale);
    m_watcher->setFuture(QtConcurrent::run([path, image, scale, coverSize, strength] {
        return ArtworkBlurResult{
            path, coverThumbnail(image, coverSize), blurThumbnail(image, strength), scale, strength};
    }));
}
