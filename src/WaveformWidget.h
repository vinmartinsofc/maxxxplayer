#pragma once

#include <QColor>
#include <QByteArray>
#include <QImage>
#include <QWidget>

class QMouseEvent;
class QWheelEvent;

class WaveformWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit WaveformWidget(QWidget* parent = nullptr);

    void setDuration(qint64 duration);
    void setPosition(qint64 position);
    void setPeaks(const QByteArray& peaks);
    void setAnalysisPending(bool pending);
    void setSeekEnabled(bool enabled);
    void setPaletteColors(const QColor& played, const QColor& unplayed, const QColor& playhead,
                          const QColor& baseline, const QColor& label);

signals:
    void seekRequested(qint64 position);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    void ensureWaveformCache(const QRect& bounds);
    void invalidateWaveformCache();
    void seekToX(int x);
    qreal fractionAtX(int x) const;

    qint64 m_duration = 0;
    qint64 m_position = 0;
    QByteArray m_peaks;
    QColor m_playedColor;
    QColor m_unplayedColor;
    QColor m_playheadColor;
    QColor m_baselineColor;
    QColor m_labelColor;
    QImage m_playedWaveformCache;
    QImage m_unplayedWaveformCache;
    QSize m_cachedWaveformSize;
    qreal m_zoomFactor = 1.0;
    qreal m_viewStart = 0.0;
    qreal m_cachedZoomFactor = 0.0;
    qreal m_cachedViewStart = -1.0;
    qreal m_cachedDevicePixelRatio = 0.0;
    bool m_analysisPending = false;
    bool m_seekEnabled = false;
    bool m_dragging = false;
    bool m_waveformCacheValid = false;
};
