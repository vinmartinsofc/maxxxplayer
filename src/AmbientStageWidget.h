#pragma once

#include <QColor>
#include <QImage>
#include <QWidget>

class AmbientStageWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit AmbientStageWidget(QWidget* parent = nullptr);

    void setBackdropImage(const QImage& image);
    void setSurfaceColors(const QColor& canvas, const QColor& artworkOverlay);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QImage m_backdrop;
    QColor m_canvas = QColor(10, 11, 13);
    QColor m_artworkOverlay = QColor(10, 11, 13, 209);
};
