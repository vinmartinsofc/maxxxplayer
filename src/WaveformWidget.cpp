#include "WaveformWidget.h"

#include "ThemeTokens.h"

#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QWheelEvent>
#include <QtEndian>

#include <cmath>
#include <limits>

namespace
{
constexpr qreal MinimumZoom = 1.0;
constexpr qreal MaximumZoom = 32.0;
}

WaveformWidget::WaveformWidget(QWidget* parent)
    : QWidget(parent)
    , m_playedColor(ThemeTokens::AccentPlayheadColor)
    , m_unplayedColor(ThemeTokens::TextMutedColor)
    , m_playheadColor(ThemeTokens::AccentPlayheadColor)
    , m_baselineColor(255, 255, 255, 18)
    , m_labelColor(ThemeTokens::TextMutedColor)
{
    setMinimumHeight(110);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::ArrowCursor);
}

void WaveformWidget::setDuration(qint64 duration)
{
    m_duration = qMax<qint64>(0, duration);
    m_position = qMin(m_position, m_duration);
    setCursor(m_seekEnabled && m_duration > 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void WaveformWidget::setPosition(qint64 position)
{
    m_position = qBound<qint64>(0, position, m_duration);
    update();
}

void WaveformWidget::setPeaks(const QByteArray& peaks)
{
    m_peaks = peaks;
    m_zoomFactor = MinimumZoom;
    m_viewStart = 0.0;
    invalidateWaveformCache();
    update();
}

void WaveformWidget::setAnalysisPending(bool pending)
{
    m_analysisPending = pending;
    update();
}

void WaveformWidget::setSeekEnabled(bool enabled)
{
    m_seekEnabled = enabled;
    setCursor(m_seekEnabled && m_duration > 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void WaveformWidget::setPaletteColors(const QColor& played, const QColor& unplayed,
                                     const QColor& playhead, const QColor& baseline,
                                     const QColor& label)
{
    m_playedColor = played;
    m_unplayedColor = unplayed;
    m_playheadColor = playhead;
    m_baselineColor = baseline;
    m_labelColor = label;
    invalidateWaveformCache();
    update();
}

void WaveformWidget::ensureWaveformCache(const QRect& bounds)
{
    const qreal devicePixelRatio = devicePixelRatioF();
    if (m_waveformCacheValid && m_cachedWaveformSize == bounds.size()
        && qFuzzyCompare(m_cachedZoomFactor, m_zoomFactor)
        && qFuzzyCompare(m_cachedViewStart + 1.0, m_viewStart + 1.0)
        && qFuzzyCompare(m_cachedDevicePixelRatio, devicePixelRatio)) {
        return;
    }

    const QSize pixelSize(qMax(1, qRound(bounds.width() * devicePixelRatio)),
                          qMax(1, qRound(bounds.height() * devicePixelRatio)));
    m_playedWaveformCache = QImage(pixelSize, QImage::Format_ARGB32_Premultiplied);
    m_unplayedWaveformCache = QImage(pixelSize, QImage::Format_ARGB32_Premultiplied);
    m_playedWaveformCache.setDevicePixelRatio(devicePixelRatio);
    m_unplayedWaveformCache.setDevicePixelRatio(devicePixelRatio);
    m_playedWaveformCache.fill(Qt::transparent);
    m_unplayedWaveformCache.fill(Qt::transparent);

    const int peakCount = m_peaks.size() / 4;
    if (peakCount > 0 && bounds.width() > 0 && bounds.height() > 0) {
        QPainter playedPainter(&m_playedWaveformCache);
        QPainter unplayedPainter(&m_unplayedWaveformCache);
        playedPainter.setPen(QPen(m_playedColor, 1));
        unplayedPainter.setPen(QPen(m_unplayedColor, 1));

        const qreal centerY = bounds.center().y();
        const qreal amplitude = bounds.height() * 0.42;
        const qreal firstVisiblePeak = m_viewStart * peakCount;
        const qreal visiblePeakCount = peakCount / m_zoomFactor;
        for (int x = 0; x < bounds.width(); ++x) {
            const qreal first = firstVisiblePeak + static_cast<qreal>(x) * visiblePeakCount / bounds.width();
            const qreal last = firstVisiblePeak + static_cast<qreal>(x + 1) * visiblePeakCount / bounds.width();
            const int start = qBound(0, static_cast<int>(std::floor(first)), peakCount - 1);
            const int end = qBound(start + 1, static_cast<int>(std::ceil(last)), peakCount);
            qint16 minimum = std::numeric_limits<qint16>::max();
            qint16 maximum = std::numeric_limits<qint16>::min();
            for (int peak = start; peak < end; ++peak) {
                const char* values = m_peaks.constData() + peak * 4;
                minimum = qMin(minimum, qFromLittleEndian<qint16>(values));
                maximum = qMax(maximum, qFromLittleEndian<qint16>(values + 2));
            }

            const qreal top = centerY - static_cast<qreal>(maximum) / 32767.0 * amplitude;
            const qreal bottom = centerY - static_cast<qreal>(minimum) / 32767.0 * amplitude;
            const QLineF line(x, top, x, bottom);
            playedPainter.drawLine(line);
            unplayedPainter.drawLine(line);
        }
    }

    m_cachedWaveformSize = bounds.size();
    m_cachedZoomFactor = m_zoomFactor;
    m_cachedViewStart = m_viewStart;
    m_cachedDevicePixelRatio = devicePixelRatio;
    m_waveformCacheValid = true;
}

void WaveformWidget::invalidateWaveformCache()
{
    m_waveformCacheValid = false;
}

void WaveformWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    const QRect bounds = rect();

    const int peakCount = m_peaks.size() / 4;
    if (peakCount > 0) {
        ensureWaveformCache(bounds);
        const qreal playbackProgress = m_duration > 0
            ? static_cast<qreal>(m_position) / m_duration
            : 0.0;
        const qreal viewportProgress = (playbackProgress - m_viewStart) * m_zoomFactor;
        const qreal progressX = bounds.left() + viewportProgress * qMax(0, bounds.width() - 1);
        painter.drawImage(bounds, m_unplayedWaveformCache);
        const int playedWidth = qBound(
            0, static_cast<int>(std::floor(progressX - bounds.left())) + 1, bounds.width());
        if (playedWidth > 0) {
            painter.save();
            painter.setClipRect(QRect(bounds.left(), bounds.top(), playedWidth, bounds.height()));
            painter.drawImage(bounds, m_playedWaveformCache);
            painter.restore();
        }
    } else {
        painter.setPen(QPen(m_baselineColor, 1, Qt::DotLine));
        painter.drawLine(bounds.left() + 8, bounds.center().y(), bounds.right() - 8, bounds.center().y());
        painter.setPen(m_labelColor);
        const QString message = m_analysisPending
            ? "Analysing waveform..."
            : (m_duration > 0 ? "Waveform unavailable" : "Load a track to begin");
        painter.drawText(bounds, Qt::AlignCenter, message);
    }

    const qreal playheadPosition = m_duration > 0
        ? static_cast<qreal>(m_position) / m_duration
        : 0.0;
    if (m_duration > 0 && playheadPosition >= m_viewStart
        && playheadPosition <= m_viewStart + 1.0 / m_zoomFactor) {
        const qreal progress = static_cast<qreal>(m_position) / static_cast<qreal>(m_duration);
        const qreal x = bounds.left() + (progress - m_viewStart) * m_zoomFactor
            * qMax(0, bounds.width() - 1);
        painter.setPen(QPen(m_playheadColor, 1));
        painter.drawLine(QPointF(x, bounds.top() + 2), QPointF(x, bounds.bottom() - 2));
    }
}

void WaveformWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_seekEnabled && m_duration > 0) {
        m_dragging = true;
        seekToX(qRound(event->position().x()));
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void WaveformWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging) {
        seekToX(qRound(event->position().x()));
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}

void WaveformWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_dragging && event->button() == Qt::LeftButton) {
        seekToX(qRound(event->position().x()));
        m_dragging = false;
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void WaveformWidget::wheelEvent(QWheelEvent* event)
{
    if (m_peaks.isEmpty() || m_duration <= 0 || event->angleDelta().y() == 0) {
        QWidget::wheelEvent(event);
        return;
    }

    const qreal anchorFraction = qBound(
        0.0, event->position().x() / qMax(1, width() - 1), 1.0);
    const qreal anchorPosition = m_viewStart + anchorFraction / m_zoomFactor;
    const qreal steps = static_cast<qreal>(event->angleDelta().y()) / 120.0;
    const qreal nextZoom = qBound(MinimumZoom, m_zoomFactor * std::pow(1.25, steps), MaximumZoom);
    if (qFuzzyCompare(nextZoom, m_zoomFactor)) {
        event->accept();
        return;
    }

    m_zoomFactor = nextZoom;
    const qreal visibleRange = 1.0 / m_zoomFactor;
    m_viewStart = qBound(0.0, anchorPosition - anchorFraction * visibleRange, 1.0 - visibleRange);
    invalidateWaveformCache();
    update();
    event->accept();
}

qreal WaveformWidget::fractionAtX(int x) const
{
    const qreal viewportFraction = qBound(
        0.0, static_cast<qreal>(x) / qMax(1, width() - 1), 1.0);
    return qBound(0.0, m_viewStart + viewportFraction / m_zoomFactor, 1.0);
}

void WaveformWidget::seekToX(int x)
{
    const qreal fraction = fractionAtX(x);
    const qint64 position = static_cast<qint64>(fraction * m_duration);
    if (position == m_position) {
        return;
    }
    m_position = position;
    emit seekRequested(position);
    update();
}
