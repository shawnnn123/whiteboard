#include "sidepanel.h"

#include <QVBoxLayout>
#include <QScrollArea>
#include <QFrame>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QPaintEvent>
#include <QPen>

SidePanel::SidePanel(const QString &objectName, QWidget *parent, Chrome chrome)
    : QWidget(parent)
    , m_chrome(chrome)
{
    setObjectName(objectName);

    // QSS（Qt Style Sheets）写法接近 CSS。这里统一定义三个面板的外观，
    // 以及面板内部按钮的字号，保证“老师看得清”。
    // 画笔面板不用半透明底，否则幕布会从缝里透出来，看起来和画布是一块的。
    const QString shared = QStringLiteral(
        "QLabel#title { font-size:26px; font-weight:700; background:transparent; }"
        "QLabel#sub { color:#6e6e73; font-size:19px; font-weight:500; background:transparent; }"
        "QToolButton#pageBtn { border:2px solid transparent; border-radius:10px; background:#fff;"
        "  color:#1c1c1e; font-size:19px; }"
        "QToolButton#pageBtn[active=\"true\"] { border-color:#007AFF; }"
        "QToolButton#histItem { border:0; border-radius:10px; background:#fff;"
        "  color:#1c1c1e; font-size:19px; }"
        "QToolButton#histItem:hover { background:rgba(120,120,128,0.10); }"
        "QScrollBar:vertical { width:0px; background:transparent; }"
    );
    if (m_chrome == ChromeMetal) {
        setStyleSheet(shared + QStringLiteral(
            "QWidget#penPanel, QWidget#boardPanel, QWidget#histPanel { color:#1c1c1e; font-size:20px; }"
            "QScrollArea, QWidget#qt_scrollarea_viewport, QWidget#panelBody { background:transparent; }"
            "QPushButton#bgBtn, QPushButton#colorBtn, QPushButton#sizeBtn {"
            "  color:#1c1c1e; border:1px solid #9aa6b4; border-top:1px solid #ffffff;"
            "  border-radius:14px;"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #ffffff, stop:0.42 #f4f7fb, stop:1 #c9d2dc); }"
            "QPushButton#bgBtn:hover, QPushButton#colorBtn:hover, QPushButton#sizeBtn:hover {"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #ffffff, stop:0.5 #ffffff, stop:1 #d5dee8); }"
            "QPushButton#bgBtn:pressed, QPushButton#colorBtn:pressed, QPushButton#sizeBtn:pressed {"
            "  border-top:1px solid #8e99a6;"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #b7c2ce, stop:1 #eef2f6); }"
            "QPushButton#bgBtn[active=\"true\"], QPushButton#colorBtn[active=\"true\"] {"
            "  border:2px solid #007AFF;"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #ffffff, stop:1 #d6e6f8); }"
            "QPushButton#sizeBtn[active=\"true\"] {"
            "  border:1px solid #005ec4; color:#ffffff;"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #5aaeff, stop:1 #007AFF); }"
            "QToolButton#clearPage {"
            "  border:1px solid #f3b4b0; border-top:1px solid #ffffff; border-radius:12px;"
            "  color:#FF3B30; font-size:21px; font-weight:600; padding:10px 14px;"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #ffffff, stop:1 #f8d9d6); }"
            "QToolButton#clearPage:hover {"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #ffffff, stop:1 #f6c4c0); }"
            "QToolButton#clearPage:pressed {"
            "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
            "    stop:0 #e7b0ac, stop:1 #fdeceb); }"
        ));
    } else {
        setStyleSheet(shared + QStringLiteral(
            "QWidget { background: rgba(255,255,255,0.94); color:#1c1c1e; font-size:20px; }"
            "QWidget#histPanel, QWidget#boardPanel { border-radius:18px; }"
            "QToolButton#clearPage { border:0; border-radius:11px; background:rgba(255,59,48,0.10);"
            "  color:#FF3B30; font-size:21px; font-weight:600; padding:10px 14px; }"
            "QToolButton#clearPage:hover { background:rgba(255,59,48,0.18); }"
        ));
    }

    // 外壳 = 一个无边框滚动区；滚动区里再放一个内容 widget。
    // 面板内容太多时（例如很多张历史快照）就能上下滚动。
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    QScrollArea *area = new QScrollArea(this);
    area->setFrameShape(QFrame::NoFrame);
    area->setWidgetResizable(true);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    QWidget *content = new QWidget(area);
    content->setObjectName(QStringLiteral("panelBody"));
    m_content = new QVBoxLayout(content);
    m_content->setContentsMargins(20, 20, 20, 20);
    m_content->setSpacing(14);
    area->setWidget(content);
    if (m_chrome == ChromeMetal) {
        area->viewport()->setAutoFillBackground(false);
        content->setAutoFillBackground(false);
    }
    outer->addWidget(area);
}

void SidePanel::paintEvent(QPaintEvent *event)
{
    if (m_chrome != ChromeMetal) {
        QWidget::paintEvent(event);
        return;
    }

    // 拉丝金属：上沿高光、中段略暗、底部再提亮，和纯白幕布不是同一个平面。
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF plate = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    QLinearGradient metal(plate.topLeft(), plate.bottomRight());
    metal.setColorAt(0.00, QColor("#ffffff"));
    metal.setColorAt(0.16, QColor("#f5f7fa"));
    metal.setColorAt(0.46, QColor("#d5dee8"));
    metal.setColorAt(0.78, QColor("#fbfcfd"));
    metal.setColorAt(1.00, QColor("#e3e9f0"));

    QPainterPath shape;
    shape.addRoundedRect(plate, 18, 18);
    painter.fillRect(rect(), QColor("#e7edf3"));
    painter.fillPath(shape, metal);

    QLinearGradient sheen(plate.topLeft(), QPointF(plate.right(), plate.top() + 46));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 230));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(sheen);
    painter.drawRoundedRect(plate.adjusted(1, 1, -1, -plate.height() + 42), 16, 16);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor("#ffffff"), 1.4));
    painter.drawRoundedRect(plate.adjusted(1.2, 1.2, -1.2, -1.2), 16, 16);
    painter.setPen(QPen(QColor("#8d99a8"), 1.3));
    painter.drawRoundedRect(plate, 18, 18);
}
