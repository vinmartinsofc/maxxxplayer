#pragma once

#include <QWidget>
#include <QByteArray>

class QMouseEvent;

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

signals:
    void seekRequested(qint64 position);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void seekToX(int x);

    qint64 m_duration = 0;
    qint64 m_position = 0;
    QByteArray m_peaks;
    bool m_analysisPending = false;
    bool m_seekEnabled = false;
    bool m_dragging = false;
};
