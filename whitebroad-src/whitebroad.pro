QT       += core gui svg

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# 源文件为 UTF-8（无 BOM）。不加此项时 MSVC 按系统代码页（中文 Windows 为 GBK）
# 解析源码，中文字节会吞掉字符串结尾的引号，报 C2001 / C1057。
msvc: QMAKE_CXXFLAGS += /utf-8

# ------------------------------------------------------------------
# 源文件按“模块”分组，方便对照目录结构学习：
#   main.cpp            程序入口
#   mainwindow.*        总调度：把各模块拼起来，处理按钮业务逻辑
#   whiteboardcanvas.*  画布：数据、绘制、鼠标输入
#   toolbar.*           右侧竖排工具栏
#   penpanel.*          画笔设置面板
#   boardpanel.*        幕布缩略图面板
#   historypanel.*      历史板书面板
#   awaybar.*           暂离画板时的小浮窗
#   sidepanel.*         三个弹出面板的共同基类
# ------------------------------------------------------------------
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    whiteboardcanvas.cpp \
    toolbar.cpp \
    penpanel.cpp \
    boardpanel.cpp \
    historypanel.cpp \
    awaybar.cpp \
    sidepanel.cpp

HEADERS += \
    mainwindow.h \
    whiteboardcanvas.h \
    toolbar.h \
    penpanel.h \
    boardpanel.h \
    historypanel.h \
    awaybar.h \
    sidepanel.h \
    svgicons.h \
    iconset.h \
    boardtypes.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
