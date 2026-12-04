#include "mainwindow.h"

#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QPixmap>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QPixmap capture;
    QScreen *screen = QGuiApplication::primaryScreen();
    if (screen)
        capture = screen->grabWindow(0);

    MainWindow w;
    w.setCapture(capture);
    w.showFullScreen();

    return a.exec();
}
