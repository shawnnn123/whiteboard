#ifndef AWAYBAR_H
#define AWAYBAR_H

#include <QWidget>

/*
 * ============================================================
 * awaybar.h —— 暂离画板时的小浮窗
 * ============================================================
 *
 * 白板全屏隐藏后，老师需要操作电脑（例如打开新的教学内容）。
 * 这时桌面顶端留一个小条，提示当前处于“暂离”状态，并提供两个按钮：
 *   直接返回 / 更换截图并返回。
 *
 * 它是独立顶层窗口（父指针为 nullptr），所以主窗口 hide() 后它仍能显示。
 */
class AwayBar : public QWidget
{
    Q_OBJECT

public:
    explicit AwayBar(QWidget *parent = nullptr);

signals:
    // recapture 为 true 表示返回时要重新截取桌面
    void returnRequested(bool recapture);
};

#endif // AWAYBAR_H
