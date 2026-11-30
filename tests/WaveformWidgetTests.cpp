#include "WaveformWidget.h"

#include <QApplication>
#include <QSignalSpy>
#include <QWheelEvent>
#include <QtEndian>
#include <QtTest>

class WaveformWidgetTests final : public QObject
{
    Q_OBJECT

private slots:
    void seekingRequiresSeekableMedia();
    void wheelZoomKeepsThePointerAnchoredAndCanReset();
    void cachedWaveformReflectsPlaybackProgressAndZoom();
};

void WaveformWidgetTests::seekingRequiresSeekableMedia()
{
    WaveformWidget widget;
    widget.resize(200, 120);
    widget.setDuration(10000);
    widget.show();

    QSignalSpy seekSpy(&widget, &WaveformWidget::seekRequested);
    QVERIFY(seekSpy.isValid());

    QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, QPoint(199, 60));
    QCOMPARE(seekSpy.size(), 0);

    widget.setSeekEnabled(true);
    QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, QPoint(199, 60));
    QCOMPARE(seekSpy.size(), 1);
    QCOMPARE(seekSpy.constFirst().constFirst().toLongLong(), qint64(10000));
}

void WaveformWidgetTests::wheelZoomKeepsThePointerAnchoredAndCanReset()
{
    WaveformWidget widget;
    widget.resize(201, 120);
    widget.setDuration(10000);
    widget.setPeaks(QByteArray(400, '\0'));
    widget.setSeekEnabled(true);
    widget.show();

    QSignalSpy seekSpy(&widget, &WaveformWidget::seekRequested);
    QVERIFY(seekSpy.isValid());

    const auto sendWheel = [&widget](int x, int delta) {
        const QPoint localPosition(x, 60);
        QWheelEvent event(
            QPointF(localPosition), QPointF(widget.mapToGlobal(localPosition)), QPoint(),
            QPoint(0, delta), Qt::NoButton, Qt::NoModifier, Qt::ScrollUpdate, false);
        QApplication::sendEvent(&widget, &event);
    };

    sendWheel(100, 120);
    QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, QPoint(150, 60));
    QCOMPARE(seekSpy.constLast().constFirst().toLongLong(), qint64(7000));

    sendWheel(100, -120);
    QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, QPoint(150, 60));
    QCOMPARE(seekSpy.constLast().constFirst().toLongLong(), qint64(7500));
}

void WaveformWidgetTests::cachedWaveformReflectsPlaybackProgressAndZoom()
{
    WaveformWidget widget;
    widget.resize(101, 100);
    widget.setDuration(10000);
    widget.setSeekEnabled(true);
    widget.setPaletteColors(Qt::red, Qt::blue, Qt::green, Qt::black, Qt::white);

    QByteArray peaks;
    const qint16 minimum = qToLittleEndian<qint16>(-32767);
    const qint16 maximum = qToLittleEndian<qint16>(32767);
    for (int index = 0; index < 100; ++index) {
        peaks.append(reinterpret_cast<const char*>(&minimum), sizeof(minimum));
        peaks.append(reinterpret_cast<const char*>(&maximum), sizeof(maximum));
    }
    widget.setPeaks(peaks);
    widget.setPosition(5000);
    widget.show();

    const auto renderedImage = [&widget] {
        QImage image(widget.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        widget.render(&image);
        return image;
    };

    QImage image = renderedImage();
    QCOMPARE(image.pixelColor(25, 50), QColor(Qt::red));
    QCOMPARE(image.pixelColor(75, 50), QColor(Qt::blue));

    widget.setPosition(7500);
    image = renderedImage();
    QCOMPARE(image.pixelColor(75, 50), QColor(Qt::red));
    QCOMPARE(image.pixelColor(90, 50), QColor(Qt::blue));

    const QPoint localPosition(50, 50);
    QWheelEvent zoomEvent(
        QPointF(localPosition), QPointF(widget.mapToGlobal(localPosition)), QPoint(),
        QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::ScrollUpdate, false);
    QApplication::sendEvent(&widget, &zoomEvent);
    widget.setPosition(5000);
    image = renderedImage();
    QCOMPARE(image.pixelColor(25, 50), QColor(Qt::red));
    QCOMPARE(image.pixelColor(75, 50), QColor(Qt::blue));
}

QTEST_MAIN(WaveformWidgetTests)

#include "WaveformWidgetTests.moc"
