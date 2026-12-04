#ifndef SIDEPANEL_H
#define SIDEPANEL_H

#include <QWidget>

class QVBoxLayout;

/*
 * ============================================================
 * sidepanel.h —— 所有“右侧弹出面板”的共同外壳
 * ============================================================
 *
 * 画笔设置、幕布列表、历史板书三个面板外观一样：
 *   不透明金属白底 + 内部可滚动 + 四周留白。
 * 把这段重复代码放到基类里，子类只需要往 contentLayout() 里塞自己的控件。
 *
 * 初学者提示：这是“继承”的典型用法。子类 is-a SidePanel，
 * 自动拥有外壳，只需关心自己的内容。
 */
class SidePanel : public QWidget
{
    Q_OBJECT

public:
    // Metal：不透明金属白，三个功能弹出框共用，和幕布分开。
    // Frosted：半透明白卡片，目前没有面板使用。
    enum Chrome { ChromeFrosted, ChromeMetal };

    // objectName 会用于 QSS 选择器，例如 "penPanel" / "histPanel"
    explicit SidePanel(const QString &objectName, QWidget *parent = nullptr,
                       Chrome chrome = ChromeFrosted);

protected:
    // 子类通过它添加自己的标题、按钮、列表等
    QVBoxLayout *contentLayout() const { return m_content; }
    void paintEvent(QPaintEvent *event) override;

private:
    QVBoxLayout *m_content = nullptr;
    Chrome m_chrome = ChromeFrosted;
};

#endif // SIDEPANEL_H
