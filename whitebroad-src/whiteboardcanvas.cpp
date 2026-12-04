#include "whiteboardcanvas.h"

#include <QPainter>
#include <QMouseEvent>
#include <QPen>
#include <QPainterPath>
#include <QLineF>
#include <QtMath>

WhiteboardCanvas::WhiteboardCanvas(QWidget *parent)
    : QWidget(parent)
{
    // 启动时预置两页：第 1 页显示桌面截图，第 2 页是空白白板。
    m_pages.resize(2);
    m_pageBg.resize(2);
    m_pageBg[0] = BgCapture;
    m_pageBg[1] = BgLight;
    m_bg = BgCapture;
    m_curPage = 0;
    setMouseTracking(false);  // 只有按住鼠标时才接收 move 事件
}

void WhiteboardCanvas::setBackground(Background b)
{
    m_bg = b;
    // 背景是“每页独立”的，切换页面时会跟着换回来
    if (m_curPage >= 0 && m_curPage < m_pageBg.size())
        m_pageBg[m_curPage] = b;
    update();
}

WhiteboardCanvas::Background WhiteboardCanvas::pageBackground(int index) const
{
    if (index < 0 || index >= m_pageBg.size())
        return m_bg;
    return m_pageBg.at(index);
}

void WhiteboardCanvas::setCapture(const QPixmap &pm)
{
    m_capture = pm;
    update();
}

void WhiteboardCanvas::setTool(Tool t)
{
    m_tool = t;
    update();
}

void WhiteboardCanvas::setCurrentPage(int index)
{
    if (index < 0 || index >= m_pages.size() || index == m_curPage)
        return;
    m_curPage = index;
    if (index < m_pageBg.size())
        m_bg = m_pageBg.at(index);

    // 换页时放弃正在画的那一笔，避免出现“半截线”留在页面上
    m_drawing = false;
    m_current = Stroke();
    update();
}

int WhiteboardCanvas::resetCurtain(Background bg)
{
    // 找到第一张该类型的幕布并清空，没有就退回默认页
    int index = -1;
    for (int i = 0; i < m_pageBg.size(); ++i) {
        if (m_pageBg.at(i) == bg) {
            index = i;
            break;
        }
    }
    if (index < 0)
        index = (bg == BgCapture && m_pages.size() > 1) ? 1 : 0;
    if (index < 0 || index >= m_pages.size())
        return -1;

    m_pages[index].clear();
    m_pageBg[index] = bg;
    m_curPage = index;
    m_bg = bg;
    m_drawing = false;
    m_current = Stroke();
    update();
    return index;
}

int WhiteboardCanvas::addCurtainPage(Background bg)
{
    m_pages.append(QVector<Stroke>());
    m_pageBg.append(bg);
    m_curPage = m_pages.size() - 1;
    m_bg = bg;
    m_drawing = false;
    m_current = Stroke();
    update();
    return m_curPage;
}

bool WhiteboardCanvas::pageHasContent(int index) const
{
    if (index < 0 || index >= m_pages.size())
        return false;
    return !m_pages[index].isEmpty();
}

void WhiteboardCanvas::clearCurrentPage()
{
    if (m_curPage < 0 || m_curPage >= m_pages.size())
        return;
    m_pages[m_curPage].clear();
    m_drawing = false;
    m_current = Stroke();
    update();
}

void WhiteboardCanvas::addSnapshot(const QImage &img)
{
    // 历史快照也是一条“笔画”，只不过内容是整张图片
    Stroke stroke;
    stroke.isImage = true;
    stroke.image = img;
    stroke.points << QPointF(0, 0);
    m_pages[m_curPage].append(stroke);
    update();
}

QImage WhiteboardCanvas::renderPage(int index, const QSize &size, bool withBg) const
{
    // 缩略图统一用白底：否则深色背景上的白笔在缩略图里会看不见
    QImage image(size, QImage::Format_ARGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    renderScene(painter, QRect(QPoint(0, 0), size), index, withBg, false);
    painter.end();
    return image;
}

void WhiteboardCanvas::drawStroke(QPainter &painter, const Stroke &stroke) const
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (stroke.isImage) {
        painter.drawImage(QRectF(0, 0, LOGICAL_W, LOGICAL_H), stroke.image);
        painter.restore();
        return;
    }
    if (stroke.points.isEmpty()) {
        painter.restore();
        return;
    }

    // RoundCap / RoundJoin 让线条两端和拐角变圆，手写感更好
    QPen pen(stroke.color, stroke.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    if (stroke.points.size() == 1) {
        painter.drawPoint(stroke.points.first());
    } else {
        QPainterPath path;
        path.moveTo(stroke.points.first());
        for (int i = 1; i < stroke.points.size(); ++i)
            path.lineTo(stroke.points.at(i));
        painter.drawPath(path);
    }
    painter.restore();
}

void WhiteboardCanvas::renderScene(QPainter &painter, const QRect &rect, int page,
                                   bool withBg, bool withCurrent) const
{
    // 第一步：画背景
    if (withBg) {
        Background bg = m_bg;
        if (page >= 0 && page < m_pageBg.size())
            bg = m_pageBg.at(page);
        switch (bg) {
        case BgCapture:
            if (!m_capture.isNull())
                painter.drawPixmap(rect, m_capture);
            else
                painter.fillRect(rect, QColor("#f2f2f7"));
            break;
        case BgDark:
            painter.fillRect(rect, QColor("#1c1c1e"));
            break;
        case BgLight:
            painter.fillRect(rect, Qt::white);
            break;
        case BgBlue:
            painter.fillRect(rect, QColor("#0A84FF"));
            break;
        case BgGreen:
            painter.fillRect(rect, QColor("#34C759"));
            break;
        }
    }

    // 第二步：把 1600×1000 的逻辑坐标等比放大到当前绘制区域，再画笔画。
    // 用 qMax(sx, sy) 是“铺满优先”：画布不会留黑边，边缘会被裁掉一点。
    const qreal sx = static_cast<qreal>(rect.width()) / LOGICAL_W;
    const qreal sy = static_cast<qreal>(rect.height()) / LOGICAL_H;
    const qreal s = qMax(sx, sy);

    painter.save();
    painter.translate(rect.x() + (rect.width() - LOGICAL_W * s) / 2.0,
                      rect.y() + (rect.height() - LOGICAL_H * s) / 2.0);
    painter.scale(s, s);

    if (page >= 0 && page < m_pages.size()) {
        const QVector<Stroke> &strokes = m_pages.at(page);
        for (int i = 0; i < strokes.size(); ++i)
            drawStroke(painter, strokes.at(i));
    }
    // 正在画的那一笔单独画，松手后才正式放进 m_pages
    if (withCurrent && m_drawing && !m_current.points.isEmpty())
        drawStroke(painter, m_current);

    painter.restore();
}

void WhiteboardCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    renderScene(painter, rect(), m_curPage, true, true);
}

QPointF WhiteboardCanvas::toLogic(const QPoint &pos) const
{
    // renderScene 的逆运算：屏幕像素 → 逻辑坐标
    const qreal s = qMax(static_cast<qreal>(width()) / LOGICAL_W,
                         static_cast<qreal>(height()) / LOGICAL_H);
    const qreal ox = (width() - LOGICAL_W * s) / 2.0;
    const qreal oy = (height() - LOGICAL_H * s) / 2.0;
    return QPointF((pos.x() - ox) / s, (pos.y() - oy) / s);
}

void WhiteboardCanvas::eraseAt(const QPointF &pt)
{
    if (m_curPage < 0 || m_curPage >= m_pages.size())
        return;
    QVector<Stroke> &strokes = m_pages[m_curPage];

    // 从后往前找：后画的在上面，橡皮应该先擦掉最新的那一笔
    for (int i = strokes.size() - 1; i >= 0; --i) {
        const Stroke &stroke = strokes.at(i);
        bool hit = false;
        if (stroke.isImage) {
            hit = true;
        } else {
            const qreal threshold = 20 + stroke.width;
            for (int j = 0; j < stroke.points.size(); ++j) {
                if (QLineF(stroke.points.at(j), pt).length() < threshold) {
                    hit = true;
                    break;
                }
            }
        }
        if (hit) {
            strokes.removeAt(i);
            update();
            return;
        }
    }
}

void WhiteboardCanvas::mousePressEvent(QMouseEvent *event)
{
    emit canvasClicked();  // 先通知主窗口收起面板
    if (m_tool == NoTool)
        return;

    const QPointF p = toLogic(event->pos());
    if (m_tool == Eraser) {
        m_erasing = true;
        eraseAt(p);
        return;
    }

    // 画笔：开始一条新的笔画
    m_drawing = true;
    m_current = Stroke();
    m_current.color = m_color;
    m_current.width = m_width;
    m_current.points << p;
    update();
}

void WhiteboardCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_erasing) {
        eraseAt(toLogic(event->pos()));
        return;
    }
    if (!m_drawing)
        return;
    m_current.points << toLogic(event->pos());
    update();
}

void WhiteboardCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
    if (m_erasing) {
        m_erasing = false;
        return;
    }
    if (!m_drawing)
        return;

    // 只有一个点的“笔画”没有意义，丢弃
    if (m_current.points.size() > 1)
        m_pages[m_curPage].append(m_current);
    m_drawing = false;
    m_current = Stroke();
    update();
}
