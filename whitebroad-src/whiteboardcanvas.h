#ifndef WHITEBOARDCANVAS_H
#define WHITEBOARDCANVAS_H

#include <QWidget>
#include <QPixmap>
#include <QVector>
#include <QPointF>
#include <QColor>
#include <QImage>

/*
 * ============================================================
 * whiteboardcanvas.h —— 核心画布（数据 + 绘制 + 鼠标输入）
 * ============================================================
 *
 * 这是整个项目的“心脏”。它做三件事：
 *   1. 用 m_pages 保存每一页的笔画（数据）；
 *   2. 在 paintEvent() 里把背景和笔画画出来（渲染）；
 *   3. 在 mousePress/Move/Release 里把鼠标轨迹变成笔画（输入）。
 *
 * 关于坐标：屏幕可能有各种分辨率，我们固定用 1600×1000 的“逻辑坐标”
 * 记录笔画。显示时再按等比缩放铺满窗口，这样不同电脑看到的内容一致。
 */
struct Stroke
{
    QVector<QPointF> points;  // 笔迹经过的点（逻辑坐标）
    QColor color;             // 笔迹颜色
    int width = 7;            // 笔迹宽度（逻辑单位）
    bool isImage = false;     // true 表示这不是笔画，而是一整张贴进来的图片
    QImage image;             // isImage 为 true 时使用
};

class WhiteboardCanvas : public QWidget
{
    Q_OBJECT

public:
    // 当前工具：不动 / 画笔 / 橡皮
    enum Tool { NoTool, Pen, Eraser };

    // 背景类型，顺序与画笔面板的 5 个按钮一一对应
    enum Background { BgCapture, BgDark, BgLight, BgBlue, BgGreen };

    static const int CURTAIN_CAP = 100;   // 每类幕布最多 100 张
    static const int LOGICAL_W = 1600;    // 逻辑画布宽
    static const int LOGICAL_H = 1000;    // 逻辑画布高

    explicit WhiteboardCanvas(QWidget *parent = nullptr);

    // 进入软件时截的屏幕图，作为“截屏背景”
    void setCapture(const QPixmap &pm);

    void setTool(Tool t);
    Tool tool() const { return m_tool; }
    void setPenColor(const QColor &c) { m_color = c; }
    void setPenWidth(int w) { m_width = w; }

    void setBackground(Background b);
    Background background() const { return m_bg; }
    Background pageBackground(int index) const;

    int currentPage() const { return m_curPage; }
    int pageCount() const { return m_pages.size(); }
    void setCurrentPage(int index);

    int resetCurtain(Background bg);
    int addCurtainPage(Background bg);
    bool pageHasContent(int index) const;

    // 把某一页渲染成图片，用于缩略图 / 历史快照
    QImage renderPage(int index, const QSize &size, bool withBg = false) const;

    void clearCurrentPage();
    void addSnapshot(const QImage &img);

signals:
    // 点击画布时通知主窗口收起弹出的面板
    void canvasClicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void drawStroke(QPainter &painter, const Stroke &stroke) const;
    void renderScene(QPainter &painter, const QRect &rect, int page,
                     bool withBg, bool withCurrent) const;

    // 屏幕坐标 → 逻辑坐标
    QPointF toLogic(const QPoint &pos) const;

    // 橡皮：删除笔尖附近那一整笔
    void eraseAt(const QPointF &pt);

    QPixmap m_capture;                    // 桌面截图
    QVector<QVector<Stroke> > m_pages;    // 每一页的笔画列表
    QVector<Background> m_pageBg;         // 每一页自己的背景类型
    int m_curPage = 0;

    Tool m_tool = NoTool;
    QColor m_color = QColor("#007AFF");
    int m_width = 7;

    Background m_bg = BgCapture;          // 当前页背景（与 m_pageBg[m_curPage] 同步）
    Stroke m_current;                     // 正在画、还没落笔完成的那一笔
    bool m_drawing = false;
    bool m_erasing = false;
};

#endif // WHITEBOARDCANVAS_H
