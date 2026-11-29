#include "WaveformWidget.h"

#include <QSignalSpy>
#include <QtTest>

class WaveformWidgetTests final : public QObject
{
    Q_OBJECT

private slots:
    void seekingRequiresSeekableMedia();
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

QTEST_MAIN(WaveformWidgetTests)

#include "WaveformWidgetTests.moc"
