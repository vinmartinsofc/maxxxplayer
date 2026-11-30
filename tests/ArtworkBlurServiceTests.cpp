#include "ArtworkBlurService.h"

#include <QSignalSpy>
#include <QtTest>

class ArtworkBlurServiceTests final : public QObject
{
    Q_OBJECT

private slots:
    void createsArtworkAndBoundedBackdropThumbnails();
    void blurStrengthChangesOnlyTheBackdrop();
};

void ArtworkBlurServiceTests::createsArtworkAndBoundedBackdropThumbnails()
{
    QImage source(320, 180, QImage::Format_ARGB32);
    source.fill(QColor("#7DD3FC"));

    ArtworkBlurService service;
    QSignalSpy readySpy(&service, &ArtworkBlurService::imageReady);
    QVERIFY(readySpy.isValid());

    service.process("track", source);
    QTRY_COMPARE_WITH_TIMEOUT(readySpy.size(), 1, 5000);

    const QImage cover = readySpy.constFirst().at(1).value<QImage>();
    const QImage backdrop = readySpy.constFirst().at(2).value<QImage>();
    QCOMPARE(cover.size(), QSize(148, 148));
    QCOMPARE(backdrop.size(), QSize(96, 96));
    QCOMPARE(cover.pixelColor(74, 74), QColor("#7DD3FC"));
    QCOMPARE(backdrop.pixelColor(48, 48), QColor("#7DD3FC"));

    service.process("track-hidpi", source, 1.5);
    QTRY_COMPARE_WITH_TIMEOUT(readySpy.size(), 2, 5000);
    const QImage highDpiCover = readySpy.constLast().at(1).value<QImage>();
    QCOMPARE(highDpiCover.size(), QSize(222, 222));
    QCOMPARE(readySpy.constLast().at(3).toDouble(), 1.5);
}

void ArtworkBlurServiceTests::blurStrengthChangesOnlyTheBackdrop()
{
    QImage source(180, 180, QImage::Format_ARGB32);
    source.fill(Qt::black);
    for (int x = 0; x < source.width(); ++x) {
        if ((x / 10) % 2 == 0) {
            for (int y = 0; y < source.height(); ++y) {
                source.setPixelColor(x, y, Qt::white);
            }
        }
    }

    ArtworkBlurService service;
    QSignalSpy readySpy(&service, &ArtworkBlurService::imageReady);
    QVERIFY(readySpy.isValid());

    service.process("track", source, 1.0, 0);
    QTRY_COMPARE_WITH_TIMEOUT(readySpy.size(), 1, 5000);
    const QImage sharpBackdrop = readySpy.constFirst().at(2).value<QImage>();

    service.process("track", source, 1.0, 3);
    QTRY_COMPARE_WITH_TIMEOUT(readySpy.size(), 2, 5000);
    const QImage blurredBackdrop = readySpy.constLast().at(2).value<QImage>();
    QVERIFY(sharpBackdrop != blurredBackdrop);
    QCOMPARE(readySpy.constLast().at(4).toInt(), 3);
}

QTEST_GUILESS_MAIN(ArtworkBlurServiceTests)

#include "ArtworkBlurServiceTests.moc"
