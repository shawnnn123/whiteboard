QT       += core gui svg network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# 源文件为 UTF-8（无 BOM）。不加此项时 MSVC 按系统代码页（中文 Windows 为 GBK）
# 解析源码，中文字节会吞掉字符串结尾的引号，报 C2001 / C1057。
msvc: QMAKE_CXXFLAGS += /utf-8

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    whiteboardcanvas.cpp \
    roomlink.cpp

HEADERS += \
    mainwindow.h \
    whiteboardcanvas.h \
    svgicons.h \
    roomlink.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
