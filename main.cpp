#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("HelloQtCMake Player");
    a.setApplicationVersion("1.0");

    MainWindow w;
    w.setWindowTitle("HelloQtCMake Player");
    w.show();
    return a.exec();
}
