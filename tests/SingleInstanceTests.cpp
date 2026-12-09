#include "SingleInstance.h"

#include <QSignalSpy>
#include <QUuid>
#include <QtTest>

#include <thread>

class SingleInstanceTests final : public QObject
{
    Q_OBJECT

private slots:
    void forwardsOpenRequestsToPrimaryInstance();
};

void SingleInstanceTests::forwardsOpenRequestsToPrimaryInstance()
{
    const QString serverName =
        QString("MaXXXPlayerTests-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    const QStringList paths = {"track one.wav", "cover.jpg"};
    QString errorMessage;

    SingleInstance primary(serverName);
    QCOMPARE(primary.start({}, &errorMessage), SingleInstance::StartResult::Primary);
    QSignalSpy openRequests(&primary, &SingleInstance::openRequested);
    QVERIFY(openRequests.isValid());

    SingleInstance secondary(serverName);
    auto result = SingleInstance::StartResult::Error;
    std::thread forwarder([&] {
        result = secondary.start(paths, &errorMessage);
    });
    const bool receivedRequest = openRequests.wait(2000);
    forwarder.join();

    QVERIFY2(result == SingleInstance::StartResult::Forwarded, qPrintable(errorMessage));
    QVERIFY(receivedRequest);
    QCOMPARE(openRequests.count(), 1);
    QCOMPARE(openRequests.constFirst().constFirst().toStringList(), paths);
}

QTEST_GUILESS_MAIN(SingleInstanceTests)

#include "SingleInstanceTests.moc"
