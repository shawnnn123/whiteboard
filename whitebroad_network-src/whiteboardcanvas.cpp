#include "whiteboardcanvas.h"

#include <QPainter>
#include <QMouseEvent>
#include <QPen>
#include <QPainterPath>
#include <QLineF>
#include <QtMath>
#include <QBuffer>
#include <QDataStream>

WhiteboardCanvas::WhiteboardCanvas(QWidget *parent)
    : QWidget(parent)
{
    m_pages.resize(2);
    m_pageBg.resize(2);
    m_pageBg[0] = BgLight;
    m_pageBg[1] = BgCapture;
    m_bg = BgLight;
    setMouseTracking(false);
}

void WhiteboardCanvas::setBackground(Background b)
{
    m_bg = b;
    if (m_curPage >= 0 && m_curPage < m_pageBg.size())
        m_pageBg[m_curPage] = b;
    update();
    if (m_notify)
        emit userBackgroundChanged(m_curPage, int(b));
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
    m_drawing = false;
    m_current = Stroke();
    update();
    if (m_notify)
        emit userPageChanged(m_curPage);
}

int WhiteboardCanvas::resetCurtain(Background bg)
{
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
    if (m_notify)
        emit userCurtainReset(int(bg));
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
    if (m_notify)
        emit userPageCleared(m_curPage);
}

void WhiteboardCanvas::addSnapshot(const QImage &img)
{
    Stroke stroke;
    stroke.isImage = true;
    stroke.image = img;
    stroke.points << QPointF(0, 0);
    m_pages[m_curPage].append(stroke);
    update();
}

QImage WhiteboardCanvas::renderPage(int index, const QSize &size, bool withBg) const
{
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
            if (m_notify)
                emit userErased(m_curPage, pt);
            return;
        }
    }
}

void WhiteboardCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!m_interactive)
        return;
    emit canvasClicked();
    if (m_tool == NoTool)
        return;

    const QPointF p = toLogic(event->pos());
    if (m_tool == Eraser) {
        m_erasing = true;
        eraseAt(p);
        return;
    }

    m_drawing = true;
    m_current = Stroke();
    m_current.color = m_color;
    m_current.width = m_width;
    m_current.points << p;
    update();
    if (m_notify)
        emit userPenBegan(m_curPage, m_color, m_width, p);
}

void WhiteboardCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_interactive)
        return;
    if (m_erasing) {
        eraseAt(toLogic(event->pos()));
        return;
    }
    if (!m_drawing)
        return;
    const QPointF p = toLogic(event->pos());
    m_current.points << p;
    update();
    if (m_notify)
        emit userPenPoint(p);
}

void WhiteboardCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
    if (!m_interactive)
        return;
    if (m_erasing) {
        m_erasing = false;
        if (m_notify)
            emit userEraseEnded();
        return;
    }
    if (!m_drawing)
        return;
    if (m_current.points.size() > 1)
        m_pages[m_curPage].append(m_current);
    m_drawing = false;
    m_current = Stroke();
    update();
    if (m_notify)
        emit userPenEnded();
}

void WhiteboardCanvas::setInteractive(bool on)
{
    m_interactive = on;
    if (!on) {
        m_drawing = false;
        m_erasing = false;
        m_current = Stroke();
    }
}

void WhiteboardCanvas::setNotify(bool on)
{
    m_notify = on;
}

void WhiteboardCanvas::beginRemoteStroke(int page, const QColor &color, int width, const QPointF &pt)
{
    if (page >= 0 && page < m_pages.size())
        m_curPage = page;
    if (m_curPage >= 0 && m_curPage < m_pageBg.size())
        m_bg = m_pageBg.at(m_curPage);
    m_drawing = true;
    m_erasing = false;
    m_current = Stroke();
    m_current.color = color;
    m_current.width = width;
    m_current.points << pt;
    update();
}

void WhiteboardCanvas::addRemotePoint(const QPointF &pt)
{
    if (!m_drawing)
        return;
    m_current.points << pt;
    update();
}

void WhiteboardCanvas::endRemoteStroke()
{
    if (!m_drawing)
        return;
    if (m_current.points.size() > 1 && m_curPage >= 0 && m_curPage < m_pages.size())
        m_pages[m_curPage].append(m_current);
    m_drawing = false;
    m_current = Stroke();
    update();
}

void WhiteboardCanvas::eraseRemote(int page, const QPointF &pt)
{
    if (page >= 0 && page < m_pages.size())
        m_curPage = page;
    const bool notify = m_notify;
    m_notify = false;
    eraseAt(pt);
    m_notify = notify;
}

QByteArray WhiteboardCanvas::exportState() const
{
    QByteArray raw;
    QDataStream out(&raw, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << qint32(m_curPage) << qint32(m_pages.size());
    for (int i = 0; i < m_pages.size(); ++i) {
        const int bg = i < m_pageBg.size() ? int(m_pageBg.at(i)) : int(BgLight);
        out << qint32(bg) << qint32(m_pages.at(i).size());
        const QVector<Stroke> &strokes = m_pages.at(i);
        for (int s = 0; s < strokes.size(); ++s) {
            const Stroke &stroke = strokes.at(s);
            out << quint8(stroke.isImage ? 1 : 0) << qint32(stroke.width) << quint32(stroke.color.rgba());
            if (stroke.isImage) {
                QByteArray png;
                QBuffer buffer(&png);
                buffer.open(QIODevice::WriteOnly);
                stroke.image.save(&buffer, "PNG");
                out << png;
            } else {
                out << qint32(stroke.points.size());
                for (int p = 0; p < stroke.points.size(); ++p)
                    out << double(stroke.points.at(p).x()) << double(stroke.points.at(p).y());
            }
        }
    }
    QByteArray jpg;
    if (!m_capture.isNull()) {
        QImage image = m_capture.toImage();
        if (image.width() > 1600)
            image = image.scaled(1600, 1600, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QBuffer buffer(&jpg);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "JPEG", 70);
    }
    out << jpg;
    return raw;
}

bool WhiteboardCanvas::importState(const QByteArray &data)
{
    QDataStream in(data);
    in.setVersion(QDataStream::Qt_5_12);
    qint32 cur = 0;
    qint32 pageCount = 0;
    in >> cur >> pageCount;
    if (in.status() != QDataStream::Ok || pageCount < 0 || pageCount > CURTAIN_CAP * 2)
        return false;

    QVector<QVector<Stroke> > pages;
    QVector<Background> bgs;
    pages.resize(pageCount);
    bgs.resize(pageCount);
    for (int i = 0; i < pageCount; ++i) {
        qint32 bg = int(BgLight);
        qint32 strokeCount = 0;
        in >> bg >> strokeCount;
        if (in.status() != QDataStream::Ok || strokeCount < 0 || strokeCount > 5000)
            return false;
        bgs[i] = static_cast<Background>(bg);
        for (int s = 0; s < strokeCount; ++s) {
            quint8 imageFlag = 0;
            qint32 width = 7;
            quint32 rgba = 0;
            in >> imageFlag >> width >> rgba;
            Stroke stroke;
            stroke.isImage = imageFlag != 0;
            stroke.width = width;
            stroke.color = QColor::fromRgba(rgba);
            if (stroke.isImage) {
                QByteArray png;
                in >> png;
                stroke.image.loadFromData(png, "PNG");
                stroke.points << QPointF(0, 0);
            } else {
                qint32 n = 0;
                in >> n;
                if (n < 0 || n > 20000)
                    return false;
                for (int p = 0; p < n; ++p) {
                    double x = 0;
                    double y = 0;
                    in >> x >> y;
                    stroke.points << QPointF(x, y);
                }
            }
            if (in.status() != QDataStream::Ok)
                return false;
            pages[i].append(stroke);
        }
    }
    QByteArray jpg;
    in >> jpg;
    if (in.status() != QDataStream::Ok)
        return false;

    m_pages = pages;
    m_pageBg = bgs;
    m_curPage = qBound(0, int(cur), qMax(0, pageCount - 1));
    m_bg = (m_curPage >= 0 && m_curPage < m_pageBg.size()) ? m_pageBg.at(m_curPage) : BgLight;
    m_drawing = false;
    m_erasing = false;
    m_current = Stroke();
    if (jpg.isEmpty()) {
        m_capture = QPixmap();
    } else {
        QImage image;
        image.loadFromData(jpg, "JPEG");
        m_capture = QPixmap::fromImage(image);
    }
    update();
    return true;
}
