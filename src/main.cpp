#include <QApplication>
#include "ui/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("ePass3000 Manager");

    MainWindow w;
    w.show();

    return app.exec();
}
