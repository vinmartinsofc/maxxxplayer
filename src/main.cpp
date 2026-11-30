#include "MainWindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("MaXXXPlayer");
    app.setOrganizationName("MaXXXPlayer");
    app.setApplicationVersion("0.1.0");
    app.setWindowIcon(QIcon(":/brand/maxxxplayer.ico"));

    MainWindow window;
    window.show();

    return app.exec();
}
