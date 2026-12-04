#ifndef WHITEBOARDCANVAS_H
#define WHITEBOARDCANVAS_H

#include <QWidget>
#include <QPixmap>
#include <QVector>
#include <QPointF>
#include <QColor>
#include <QImage>

struct Stroke
{
    QVector<QPointF> points;
    QColor color;
    int width = 7;
    bool isImage = false;
    QImage image;
};

class WhiteboardCanvas : public QWidget
{
    Q_OBJECT

public:
    enum Tool { NoTool, Pen, Eraser };
    enum Background { BgCapture, BgDark, BgLight, BgBlue, BgGreen };

    static const int CURTAIN_CAP = 100;
    static const int LOGICAL_W = 1600;
    static const int LOGICAL_H = 1000;

    explicit WhiteboardCanvas(QWidget *parent = nullptr);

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
    QImage renderPage(int index, const QSize &size, bool withBg = false) const;
    void clearCurrentPage();
    void addSnapshot(const QImage &img);
    void setInteractive(bool on);
    void setNotify(bool on);

    QByteArray exportState() const;
    bool importState(const QByteArray &data);
    void beginRemoteStroke(int page, const QColor &color, int width, const QPointF &pt);
    void addRemotePoint(const QPointF &pt);
    void endRemoteStroke();
    void eraseRemote(int page, const QPointF &pt);

signals:
    void canvasClicked();
    void userPenBegan(int page, const QColor &color, int width, const QPointF &pt);
    void userPenPoint(const QPointF &pt);
    void userPenEnded();
    void userErased(int page, const QPointF &pt);
    void userEraseEnded();
    void userPageCleared(int page);
    void userPageChanged(int page);
    void userBackgroundChanged(int page, int background);
    void userCurtainReset(int background);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void drawStroke(QPainter &painter, const Stroke &stroke) const;
    void renderScene(QPainter &painter, const QRect &rect, int page,
                     bool withBg, bool withCurrent) const;
    QPointF toLogic(const QPoint &pos) const;
    void eraseAt(const QPointF &pt);

    QPixmap m_capture;
    QVector<QVector<Stroke> > m_pages;
    QVector<Background> m_pageBg;
    int m_curPage = 0;
    Tool m_tool = NoTool;
    QColor m_color = QColor("#007AFF");
    int m_width = 7;
    Background m_bg = BgLight;
    Stroke m_current;
    bool m_drawing = false;
    bool m_erasing = false;
    bool m_interactive = true;
    bool m_notify = true;
};

#endif // WHITEBOARDCANVAS_H
