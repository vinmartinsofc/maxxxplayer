#include "AmbientStageWidget.h"

#include <QPainter>
#include <QPaintEvent>

AmbientStageWidget::AmbientStageWidget(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, false);
}

void AmbientStageWidget::setBackdropImage(const QImage& image)
{
    m_backdrop = image;
    update();
}

void AmbientStageWidget::setSurfaceColors(const QColor& canvas, const QColor& artworkOverlay)
{
    m_canvas = canvas;
    m_artworkOverlay = artworkOverlay;
    update();
}

void AmbientStageWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), m_canvas);
    if (!m_backdrop.isNull()) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(rect(), m_backdrop);
        painter.fillRect(rect(), m_artworkOverlay);
    }
}
