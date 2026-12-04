#ifndef SVGICONS_H
#define SVGICONS_H

#include <QIcon>
#include <QPixmap>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QColor>
#include <QSize>
#include <QString>

/*
 * ============================================================
 * svgicons.h —— 把 SVG 字符串变成 QIcon 的小工具箱
 * ============================================================
 *
 * 项目里所有按钮图标都不用图片文件，而是用 SVG 路径字符串（见 iconset.h）。
 * 这样做的好处：改颜色、改线宽只需几行代码，不用准备一堆 PNG。
 *
 * 注意 QtSvg 不解析 CSS 里的 stroke 继承，所以颜色必须写在 <path> 上。
 */
namespace Icons {

// 把一段完整的 SVG 渲染成指定大小的像素图。
// 用 2 倍分辨率再设置 devicePixelRatio，细线在高分屏和普通屏上都清晰。
inline QPixmap render(const QString &svg, const QSize &size)
{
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

// 把“路径数据 + 颜色 + 线宽”拼成一个完整的 SVG 文本
inline QString strokeSvg(const QString &body, const QColor &color, double width = 2.25)
{
    return QString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">"
                   "<path d=\"%1\" fill=\"none\" stroke=\"%2\" stroke-width=\"%3\" "
                   "stroke-linecap=\"round\" stroke-linejoin=\"round\"/></svg>")
        .arg(body, color.name(), QString::number(width, 'f', 2));
}

// 线性图标：工具条上的历史、橡皮、画笔等
inline QIcon strokeIcon(const QString &body, const QColor &color,
                        const QSize &size = QSize(32, 32), double width = 2.25)
{
    return QIcon(render(strokeSvg(body, color, width), size));
}

// 实心圆：颜色选择按钮。ring 非空时在周围画一圈“选中环”
inline QIcon filledCircle(const QColor &color, const QColor &ring,
                          const QSize &size = QSize(26, 26))
{
    QString ringPart;
    if (ring.isValid())
        ringPart = QString("<circle cx=\"12\" cy=\"12\" r=\"10.5\" fill=\"none\" "
                           "stroke=\"%1\" stroke-width=\"2.2\"/>").arg(ring.name());
    // 浅色圆点加灰色描边，白颜色按钮才看得清轮廓
    QString edge = color.lightness() > 200 ? QString("#8e8e93") : color.name();
    QString svg = QString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">"
                          "%1<circle cx=\"12\" cy=\"12\" r=\"8.4\" fill=\"%2\" "
                          "stroke=\"%3\" stroke-width=\"1.4\"/></svg>")
        .arg(ringPart).arg(color.name()).arg(edge);
    return QIcon(render(svg, size));
}

// 圆角色块：背景选择按钮。ring 非空表示选中
inline QIcon solidSquare(const QColor &color, const QColor &ring,
                         const QSize &size = QSize(26, 26))
{
    QString ringPart;
    if (ring.isValid())
        ringPart = QString("<rect x=\"1.2\" y=\"1.2\" width=\"21.6\" height=\"21.6\" rx=\"5\" "
                           "fill=\"none\" stroke=\"%1\" stroke-width=\"2.4\"/>").arg(ring.name());
    const QString edge = color.lightness() > 200 ? QString("#8e8e93") : color.name();
    QString svg = QString("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">"
                          "%1<rect x=\"3\" y=\"3\" width=\"18\" height=\"18\" rx=\"4\" "
                          "fill=\"%2\" stroke=\"%3\" stroke-width=\"1.2\"/></svg>")
        .arg(ringPart, color.name(), edge);
    return QIcon(render(svg, size));
}

} // namespace Icons

#endif // SVGICONS_H
