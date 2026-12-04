#ifndef HISTORYPANEL_H
#define HISTORYPANEL_H

#include "sidepanel.h"
#include "boardtypes.h"

#include <QVector>

class QVBoxLayout;

/*
 * ============================================================
 * historypanel.h —— “历史板书”面板
 * ============================================================
 *
 * 清空画布或退出时，主窗口会把当前板书渲染成图片存进历史。
 * 这个面板把历史图片竖排显示；点击一张，把它贴回当前页。
 */
class HistoryPanel : public SidePanel
{
    Q_OBJECT

public:
    explicit HistoryPanel(QWidget *parent = nullptr);

    void showEntries(const QVector<HistoryEntry> &entries);

signals:
    void entrySelected(const HistoryEntry &entry);

private:
    QVBoxLayout *m_list = nullptr;
};

#endif // HISTORYPANEL_H
