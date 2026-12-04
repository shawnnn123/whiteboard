#include "mainwindow.h"

#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QPixmap>

/*
 * ============================================================
 * main.cpp —— 程序入口
 * ============================================================
 *
 * Qt 程序的固定套路：
 *   1. 创建 QApplication（管理整个程序的事件循环、字体、样式）；
 *   2. 创建并显示主窗口；
 *   3. 调用 a.exec() 进入事件循环，程序开始响应用户操作。
 *
 * 本项目的特殊点：必须在显示白板之前先截取桌面。
 * 否则截到的图片里会包含白板自己，出现“画面里套着画面”。
 */
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QPixmap capture;
    QScreen *screen = QGuiApplication::primaryScreen();
    if (screen)
        capture = screen->grabWindow(0);   // 0 表示整个桌面

    MainWindow w;
    w.setCapture(capture);                 // 交给画布当作第一页的背景
    w.showFullScreen();                    // 全屏，教师机上不显示标题栏

    return a.exec();
}
