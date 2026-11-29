#include "WaveformWidget.h"

#include "ThemeTokens.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QtEndian>

#include <limits>

namespace
{
const QPen PlayedWaveformPen(ThemeTokens::AccentPlayheadColor, 1);
const QPen UnplayedWaveformPen(ThemeTokens::TextMutedColor, 1);
const QPen PlayheadPen(ThemeTokens::AccentPlayheadColor, 1);
const QPen EmptyBaselinePen(QColor(255, 255, 255, 18), 1, Qt::DotLine);
}

WaveformWidget::WaveformWidget(QWidget* parent)
    : QWidget(parent)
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

void WaveformWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const auto bounds = rect().adjusted(1, 1, -1, -1);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#14161a"));
    painter.drawRoundedRect(bounds, 10, 10);

    const int peakCount = m_peaks.size() / 4;
    if (peakCount > 0) {
        const qreal centerY = bounds.center().y();
        const qreal amplitude = bounds.height() * 0.42;
        const int progressX = m_duration > 0
            ? bounds.left() + qRound(static_cast<qreal>(m_position) / m_duration * bounds.width())
            : bounds.left();

        for (int x = 0; x < bounds.width(); ++x) {
            const int start = static_cast<int>(static_cast<qint64>(x) * peakCount / bounds.width());
            const int end = qMin(peakCount, qMax(start + 1,
                static_cast<int>(static_cast<qint64>(x + 1) * peakCount / bounds.width())));
            qint16 minimum = std::numeric_limits<qint16>::max();
            qint16 maximum = std::numeric_limits<qint16>::min();
            for (int peak = start; peak < end; ++peak) {
                const char* values = m_peaks.constData() + peak * 4;
                minimum = qMin(minimum, qFromLittleEndian<qint16>(values));
                maximum = qMax(maximum, qFromLittleEndian<qint16>(values + 2));
            }

            const qreal top = centerY - static_cast<qreal>(maximum) / 32767.0 * amplitude;
            const qreal bottom = centerY - static_cast<qreal>(minimum) / 32767.0 * amplitude;
            painter.setPen(x <= progressX ? PlayedWaveformPen : UnplayedWaveformPen);
            painter.drawLine(QPointF(bounds.left() + x, top), QPointF(bounds.left() + x, bottom));
        }
    } else {
        painter.setPen(EmptyBaselinePen);
        painter.drawLine(bounds.left() + 8, bounds.center().y(), bounds.right() - 8, bounds.center().y());
        painter.setPen(ThemeTokens::TextMutedColor);
        const QString message = m_analysisPending
            ? "Analysing waveform..."
            : (m_duration > 0 ? "Waveform unavailable" : "Load a track to begin");
        painter.drawText(bounds, Qt::AlignCenter, message);
    }

    if (m_duration > 0) {
        const qreal progress = static_cast<qreal>(m_position) / static_cast<qreal>(m_duration);
        const qreal x = bounds.left() + progress * bounds.width();
        painter.setPen(PlayheadPen);
        painter.drawLine(QPointF(x, bounds.top() + 5), QPointF(x, bounds.bottom() - 5));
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

void WaveformWidget::seekToX(int x)
{
    const int left = 1;
    const int width = qMax(1, this->width() - 2);
    const qreal fraction = qBound<qreal>(0.0, static_cast<qreal>(x - left) / width, 1.0);
    const qint64 position = static_cast<qint64>(fraction * m_duration);
    if (position == m_position) {
        return;
    }
    m_position = position;
    emit seekRequested(position);
    update();
}
