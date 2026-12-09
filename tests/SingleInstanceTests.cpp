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
    void forwardsSeparateFileLaunches();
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

void SingleInstanceTests::forwardsSeparateFileLaunches()
{
    const QString serverName =
        QString("MaXXXPlayerTests-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    QStringList paths;
    for (int index = 0; index < 15; ++index) {
        paths.append(QString("track%1.mp3").arg(index));
    }

    QString errorMessage;
    SingleInstance primary(serverName);
    QCOMPARE(primary.start({}, &errorMessage), SingleInstance::StartResult::Primary);
    QSignalSpy openRequests(&primary, &SingleInstance::openRequested);
    QVERIFY(openRequests.isValid());

    auto result = SingleInstance::StartResult::Forwarded;
    std::thread forwarder([&] {
        for (const QString& path : paths) {
            SingleInstance secondary(serverName);
            if (secondary.start({path}, &errorMessage) != SingleInstance::StartResult::Forwarded) {
                result = SingleInstance::StartResult::Error;
                return;
            }
        }
    });

    while (openRequests.count() < paths.size() && openRequests.wait(3000)) {
    }
    forwarder.join();

    QVERIFY2(result == SingleInstance::StartResult::Forwarded, qPrintable(errorMessage));
    QCOMPARE(openRequests.count(), paths.size());
    for (int index = 0; index < paths.size(); ++index) {
        QCOMPARE(openRequests.at(index).constFirst().toStringList(), QStringList{paths.at(index)});
    }
}

QTEST_GUILESS_MAIN(SingleInstanceTests)

#include "SingleInstanceTests.moc"
