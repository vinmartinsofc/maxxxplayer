#include "MainWindow.h"
#include "SingleInstance.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("MaXXXPlayer");
    app.setOrganizationName("MaXXXPlayer");
    app.setApplicationVersion("0.1.1");
    app.setWindowIcon(QIcon(":/brand/maxxxplayer.ico"));

    const QStringList audioPaths = app.arguments().mid(1);
    const QByteArray instanceKey = QCryptographicHash::hash(
        QDir::homePath().toUtf8(),
        QCryptographicHash::Sha256).toHex().left(16);
    const QString serverName = QString("MaXXXPlayer-%1").arg(QString::fromLatin1(instanceKey));
    SingleInstance instance(serverName);
    QString instanceError;
    const SingleInstance::StartResult instanceResult = instance.start(audioPaths, &instanceError);
    if (instanceResult == SingleInstance::StartResult::Forwarded) {
        return 0;
    }
    if (instanceResult == SingleInstance::StartResult::Error) {
        qCritical("Unable to establish the single-instance endpoint: %s", qPrintable(instanceError));
        return 1;
    }

    MainWindow window(audioPaths);
    QObject::connect(&instance, &SingleInstance::openRequested, &window, [&window](const QStringList& paths) {
        window.openExternalPaths(paths);
    });
    window.show();

    return app.exec();
}
