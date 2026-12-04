#ifndef BOARDPANEL_H
#define BOARDPANEL_H

#include "sidepanel.h"
#include "boardtypes.h"

#include <QVector>

class QLabel;
class QGridLayout;

/*
 * ============================================================
 * boardpanel.h —— “幕布列表”面板
 * ============================================================
 *
 * 有两种幕布：纯白幕布、截屏幕布。面板以两列网格展示缩略图，
 * 点击某张就切到那一页。面板本身不保存画布数据，只显示主窗口给它的列表。
 */
class BoardPanel : public SidePanel
{
    Q_OBJECT

public:
    explicit BoardPanel(QWidget *parent = nullptr);

    // items 由主窗口从画布渲染而来；cap 是该类幕布的数量上限（100）
    void showItems(const QString &title, const QVector<BoardThumb> &items,
                   int cap, bool capture);

signals:
    void pageSelected(int page);

private:
    QLabel *m_title = nullptr;
    QLabel *m_empty = nullptr;
    QGridLayout *m_grid = nullptr;
};

#endif // BOARDPANEL_H
