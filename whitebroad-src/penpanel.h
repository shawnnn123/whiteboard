#ifndef PENPANEL_H
#define PENPANEL_H

#include "sidepanel.h"
#include "boardtypes.h"

#include <QColor>
#include <QVector>

class QPushButton;

/*
 * ============================================================
 * penpanel.h —— “画笔设置”弹出面板
 * ============================================================
 *
 * 面板里有四组按钮：背景 5 种、颜色 5 种、粗细 5 种、清空本页。
 * 它只负责收集用户的选择并发出信号；真正改画布的是 MainWindow。
 */
class PenPanel : public SidePanel
{
    Q_OBJECT

public:
    explicit PenPanel(QWidget *parent = nullptr);

    // 切换页面时，主窗口会告诉面板“现在背景是第几种”
    void setSelectedBackground(int index);

signals:
    void backgroundSelected(int index);
    void colorSelected(const QColor &color);
    void sizeSelected(int width);
    void clearPageRequested();

private:
    // 把某一组按钮中第 index 个点亮，其余熄灭
    void selectOne(QVector<QPushButton *> &buttons,
                   const QVector<IconPair> &icons, int index);

    QVector<QPushButton *> m_bgButtons;
    QVector<QPushButton *> m_colorButtons;
    QVector<QPushButton *> m_sizeButtons;
    QVector<IconPair> m_bgIcons;
    QVector<IconPair> m_colorIcons;
    QVector<IconPair> m_sizeIcons;
};

#endif // PENPANEL_H
