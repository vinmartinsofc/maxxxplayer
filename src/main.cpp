#include "MainWindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("MaXXXPlayer");
    app.setOrganizationName("MaXXXPlayer");
    app.setApplicationVersion("0.1.1");
    app.setWindowIcon(QIcon(":/brand/maxxxplayer.ico"));

    const QStringList audioPaths = app.arguments().mid(1);
    MainWindow window(audioPaths);
    window.show();

    return app.exec();
}
