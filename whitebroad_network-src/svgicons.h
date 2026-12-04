#ifndef SVGICONS_H
#define SVGICONS_H

#include <QIcon>
#include <QPixmap>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QColor>
#include <QSize>

namespace Icons {

inline QPixmap render(const QString &svg, const QSize &size)
{
    // 按 2 倍像素栅格化，细线在普通屏上也不会被抗锯齿吃掉。
    const int scale = 2;
    QSvgRenderer renderer(svg.toUtf8());
    QImage image(size * scale, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&painter);
    painter.end();
    QPixmap pixmap = QPixmap::fromImage(image);
    pixmap.setDevicePixelRatio(scale);
    return pixmap;
}

inline QString strokeSvg(const QString &body, const QColor &color, double width = 2.25)
{
    // 描边写在 path 上。Qt SVG 不会像浏览器那样从根节点继承 stroke，
    // 路径数据如果直接塞进 <svg> 文本节点也不会被画出来。
    return QString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">"
                   "<path d=\"%1\" fill=\"none\" stroke=\"%2\" stroke-width=\"%3\" "
                   "stroke-linecap=\"round\" stroke-linejoin=\"round\"/></svg>")
        .arg(body, color.name(), QString::number(width, 'f', 2));
}

inline QIcon strokeIcon(const QString &body, const QColor &color,
                        const QSize &size = QSize(32, 32), double width = 2.25)
{
    return QIcon(render(strokeSvg(body, color, width), size));
}

inline QIcon filledCircle(const QColor &color, const QColor &ring,
                          const QSize &size = QSize(26, 26))
{
    QString ringPart;
    if (ring.isValid())
        ringPart = QString("<circle cx=\"12\" cy=\"12\" r=\"10.5\" fill=\"none\" "
                           "stroke=\"%1\" stroke-width=\"2.2\"/>").arg(ring.name());
    QString edge = color.lightness() > 200 ? QString("#8e8e93") : color.name();
    QString svg = QString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">"
                          "%1<circle cx=\"12\" cy=\"12\" r=\"8.4\" fill=\"%2\" "
                          "stroke=\"%3\" stroke-width=\"1.4\"/></svg>")
        .arg(ringPart).arg(color.name()).arg(edge);
    return QIcon(render(svg, size));
}

inline QIcon solidSquare(const QColor &color, const QColor &ring,
                         const QSize &size = QSize(26, 26))
{
    QString ringPart;
    if (ring.isValid())
        ringPart = QString("<rect x=\"1.2\" y=\"1.2\" width=\"21.6\" height=\"21.6\" rx=\"5\" "
                           "fill=\"none\" stroke=\"%1\" stroke-width=\"2.4\"/>").arg(ring.name());
    QString svg = QString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">"
                          "%1<rect x=\"3\" y=\"3\" width=\"18\" height=\"18\" rx=\"4\" "
                          "fill=\"%2\"/></svg>")
        .arg(ringPart).arg(color.name());
    return QIcon(render(svg, size));
}

} // namespace Icons

#endif // SVGICONS_H
