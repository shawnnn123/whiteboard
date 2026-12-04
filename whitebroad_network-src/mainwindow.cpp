#include "mainwindow.h"
#include "whiteboardcanvas.h"
#include "svgicons.h"
#include "roomlink.h"

#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QPushButton>
#include <QToolButton>
#include <QLabel>
#include <QFrame>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPixmap>
#include <QIcon>
#include <QResizeEvent>
#include <QKeyEvent>
#include <QDateTime>
#include <QEvent>
#include <QStyle>
#include <QPropertyAnimation>
#include <QLayoutItem>
#include <QFont>
#include <QLineEdit>
#include <QListWidget>
#include <QUdpSocket>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QNetworkAddressEntry>
#include <QHostInfo>
#include <QDataStream>
#include <QBuffer>

namespace P {
const QString HISTORY = "M3 12a9 9 0 1 0 2.6-6.3 M3 4v5h5 M12 7v5l3.5 2";
const QString CLEAR   = "M3 6h18 M8 6V4a1 1 0 0 1 1-1h6a1 1 0 0 1 1 1v2 "
                        "M19 6l-1 14a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2L5 6 "
                        "M10 11v6 M14 11v6";
const QString ERASER  = "M20 20H8.5l-5-5a2 2 0 0 1 0-2.8L13.2 2.5a2 2 0 0 1 2.8 0 "
                        "l5 5a2 2 0 0 1 0 2.8L12.5 19 M6 10l7.5 7.5";
const QString PEN     = "M12 20h9 M16.5 3.5a2.1 2.1 0 0 1 3 3L7 19l-4 1 1-4Z";
const QString QUIT    = "M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4 "
                        "M16 17l5-5-5-5 M21 12H9";
const QString COMPUTER = "M3 4h18v10H3z M12 14v4 M8 19h8";
const QString WAVE    = "M4 12c4-4 12 4 16 0";
const QString PLUS    = "M12 5v14 M5 12h14";
} // namespace P

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("电子白板"));
    buildUi();
}

MainWindow::~MainWindow()
{
    if (m_awayBar) {
        m_awayBar->hide();
        delete m_awayBar;
        m_awayBar = nullptr;
    }
}

void MainWindow::setCapture(const QPixmap &pm)
{
    if (m_canvas)
        m_canvas->setCapture(pm);
}

QString MainWindow::panelStyle() const
{
    return QStringLiteral(
        "QWidget { background: rgba(255,255,255,0.92); color:#1c1c1e; }"
        "QWidget#penPanel, QWidget#histPanel, QWidget#boardPanel, QWidget#clientPanel { border-radius:18px; }"
        "QLabel#title { font-size:14px; font-weight:700; }"
        "QLabel#sub { color:#8e8e93; font-size:11px; font-weight:500; }"
        "QPushButton#bgBtn, QPushButton#colorBtn, QPushButton#sizeBtn {"
        "  border:0; border-radius:11px; background:rgba(120,120,128,0.10); }"
        "QPushButton#bgBtn:hover, QPushButton#colorBtn:hover, QPushButton#sizeBtn:hover {"
        "  background:rgba(120,120,128,0.18); }"
        "QPushButton#sizeBtn[active=\"true\"] { background:#007AFF; }"
        "QToolButton#pageBtn { border:2px solid transparent; border-radius:10px; background:#fff; color:#1c1c1e; font-size:10px; }"
        "QToolButton#pageBtn[active=\"true\"] { border-color:#007AFF; }"
        "QToolButton#histItem { border:0; border-radius:10px; background:#fff; color:#1c1c1e; font-size:10px; }"
        "QToolButton#histItem:hover { background:rgba(120,120,128,0.10); }"
        "QToolButton#clearPage { border:0; border-radius:11px; background:rgba(255,59,48,0.10);"
        "  color:#FF3B30; font-size:12px; font-weight:600; padding:8px 14px; }"
        "QToolButton#clearPage:hover { background:rgba(255,59,48,0.18); }"
        "QScrollBar:vertical { width:0px; background:transparent; }"
    );
}

void MainWindow::buildUi()
{
    m_root = new QWidget(this);
    setCentralWidget(m_root);
    m_root->setStyleSheet(QStringLiteral(
        "QWidget { font-family:'Microsoft YaHei','PingFang SC','Segoe UI',sans-serif; }"));

    m_canvas = new WhiteboardCanvas(m_root);

    m_toolbar = new QWidget(m_root);
    m_toolbar->setObjectName(QStringLiteral("toolbar"));
    m_toolbar->setStyleSheet(QStringLiteral(
        "QWidget#toolbar { background:rgba(255,255,255,0.82); border-left:1px solid rgba(60,60,67,0.12); }"
        "QPushButton[toolBtn=\"true\"] { border:0; border-radius:14px; background:transparent; }"
        "QPushButton[toolBtn=\"true\"]:hover { background:rgba(120,120,128,0.12); }"
        "QPushButton[toolBtn=\"true\"]:pressed { background:rgba(120,120,128,0.20); }"
        "QPushButton[toolBtn=\"true\"][active=\"true\"] { background:#007AFF; }"
        "QPushButton[toolBtn=\"true\"][quitBtn=\"true\"]:hover { background:rgba(255,59,48,0.12); }"
    ));
    buildToolbar();

    buildPenPanel();
    buildBoardPanel();
    buildHistoryPanel();
    buildConfirm();

    m_toast = new QLabel(m_root);
    m_toast->setObjectName(QStringLiteral("toast"));
    m_toast->setAlignment(Qt::AlignCenter);
    m_toast->setStyleSheet(QStringLiteral(
        "QLabel#toast { background:rgba(28,28,30,0.88); color:#fff; border-radius:19px;"
        "  padding:8px 18px; font-size:13px; font-weight:500; }"));
    m_toast->hide();

    m_exitHint = new QLabel(QStringLiteral("按F键退出"), m_root);
    m_exitHint->setObjectName(QStringLiteral("exitHint"));
    m_exitHint->setAlignment(Qt::AlignCenter);
    m_exitHint->setAttribute(Qt::WA_TransparentForMouseEvents);
    QFont hintFont = m_exitHint->font();
    hintFont.setPixelSize(14);
    hintFont.setWeight(QFont::DemiBold);
    m_exitHint->setFont(hintFont);
    m_exitHint->setStyleSheet(QStringLiteral(
        "QLabel#exitHint { background:rgba(0,0,0,0.55); color:#ffffff; border-radius:17px; }"));
    const int hintW = m_exitHint->fontMetrics().horizontalAdvance(m_exitHint->text()) + 36;
    m_exitHint->setFixedSize(qMax(hintW, 120), 34);
    m_exitHint->show();
    m_exitHint->raise();

    m_toastTimer.setInterval(1800);
    m_toastTimer.setSingleShot(true);
    connect(&m_toastTimer, &QTimer::timeout, this, &MainWindow::hideToast);

    connect(m_canvas, &WhiteboardCanvas::canvasClicked, this, &MainWindow::closePanels);

    m_penPanel->hide();
    m_boardPanel->hide();
    m_histPanel->hide();
    m_confirm->hide();

    buildLinkBar();
    buildClientPanel();
    buildAwayBar();
    buildLobby();
    wireCanvasNet();
    showLobby();
}

QPushButton *MainWindow::createToolButton(const QString &body, const QString &tip,
                                          const QString &name)
{
    QPushButton *button = new QPushButton(m_toolbar);
    button->setObjectName(name);
    button->setProperty("toolBtn", true);
    if (name == QLatin1String("quitBtn"))
        button->setProperty("quitBtn", true);
    button->setFixedSize(52, 52);
    button->setCursor(Qt::PointingHandCursor);
    button->setToolTip(tip);

    const QIcon normal = Icons::strokeIcon(body, QColor("#1c1c1e"), QSize(32, 32), 2.35);
    const QIcon active = Icons::strokeIcon(body, QColor("#ffffff"), QSize(32, 32), 2.35);
    button->setIcon(normal);
    button->setIconSize(QSize(32, 32));
    button->setProperty("icoNormal", QVariant::fromValue(normal));
    button->setProperty("icoActive", QVariant::fromValue(active));
    return button;
}

void MainWindow::buildToolbar()
{
    QVBoxLayout *layout = new QVBoxLayout(m_toolbar);
    layout->setContentsMargins(10, 18, 10, 18);
    layout->setSpacing(6);

    m_histBtn  = createToolButton(P::HISTORY, QStringLiteral("历史板书"), QStringLiteral("histBtn"));
    m_clearBtn = createToolButton(P::CLEAR,   QStringLiteral("清空画布"), QStringLiteral("clearBtn"));
    m_addBtn = createToolButton(P::PLUS, QStringLiteral("单击查看纯白幕布，双击新建"), QStringLiteral("addBtn"));
    m_screenBtn = createToolButton(P::COMPUTER, QStringLiteral("单击查看截屏幕布，双击新建"), QStringLiteral("screenBtn"));
    layout->addWidget(m_histBtn);
    layout->addWidget(m_clearBtn);
    layout->addWidget(m_addBtn);
    layout->addWidget(m_screenBtn);

    layout->addStretch(1);

    m_eraserBtn = createToolButton(P::ERASER, QStringLiteral("橡皮"), QStringLiteral("eraserBtn"));
    m_penBtn    = createToolButton(P::PEN,    QStringLiteral("画笔（再点一次调整笔迹）"), QStringLiteral("penBtn"));
    layout->addWidget(m_eraserBtn);
    layout->addWidget(m_penBtn);

    layout->addStretch(1);

    m_quitBtn = createToolButton(P::QUIT, QStringLiteral("退出"), QStringLiteral("quitBtn"));
    layout->addWidget(m_quitBtn);

    connect(m_histBtn,  &QPushButton::clicked, this, &MainWindow::onHistory);
    connect(m_clearBtn, &QPushButton::clicked, this, &MainWindow::onClear);
    connect(m_addBtn,   &QPushButton::clicked, this, [this]() { onCurtainClicked(BoardWhite); });
    connect(m_screenBtn,&QPushButton::clicked, this, [this]() { onCurtainClicked(BoardCapture); });
    connect(m_eraserBtn,&QPushButton::clicked, this, &MainWindow::onEraser);
    connect(m_penBtn,   &QPushButton::clicked, this, &MainWindow::onPen);
    connect(m_quitBtn,  &QPushButton::clicked, this, &MainWindow::onQuit);

    m_addBtn->installEventFilter(this);
    m_screenBtn->installEventFilter(this);
    m_clickTimer.setSingleShot(true);
    m_clickTimer.setInterval(QApplication::doubleClickInterval());
    connect(&m_clickTimer, &QTimer::timeout, this, &MainWindow::onCurtainClickTimeout);
}

QWidget *MainWindow::createPanel(const QString &name, QVBoxLayout **contentLayout)
{
    QWidget *panel = new QWidget(m_root);
    panel->setObjectName(name);
    panel->setStyleSheet(panelStyle());

    QVBoxLayout *outer = new QVBoxLayout(panel);
    outer->setContentsMargins(0, 0, 0, 0);

    QScrollArea *area = new QScrollArea(panel);
    area->setFrameShape(QFrame::NoFrame);
    area->setWidgetResizable(true);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    area->setStyleSheet(QStringLiteral("QWidget { background:transparent; }"));

    QWidget *content = new QWidget(area);
    QVBoxLayout *inner = new QVBoxLayout(content);
    inner->setContentsMargins(18, 18, 18, 18);
    inner->setSpacing(12);
    area->setWidget(content);

    outer->addWidget(area);
    *contentLayout = inner;
    return panel;
}

void MainWindow::buildPenPanel()
{
    QVBoxLayout *layout = nullptr;
    m_penPanel = createPanel(QStringLiteral("penPanel"), &layout);

    QLabel *title = new QLabel(QStringLiteral("画笔设置"), m_penPanel);
    title->setObjectName(QStringLiteral("title"));
    layout->addWidget(title);

    QLabel *bgLabel = new QLabel(QStringLiteral("画布背景"), m_penPanel);
    bgLabel->setObjectName(QStringLiteral("sub"));
    layout->addWidget(bgLabel);

    QHBoxLayout *bgRow = new QHBoxLayout();
    bgRow->setSpacing(8);
    struct BgDef { const char *tip; QColor color; bool image; };
    const BgDef bgDefs[5] = {
        { "截屏背景", QColor("#007AFF"), true },
        { "黑色",     QColor("#1c1c1e"), false },
        { "白色",     QColor("#ffffff"), false },
        { "蓝色",     QColor("#0A84FF"), false },
        { "绿色",     QColor("#34C759"), false }
    };
    for (int i = 0; i < 5; ++i) {
        QPushButton *button = new QPushButton(m_penPanel);
        button->setObjectName(QStringLiteral("bgBtn"));
        button->setFixedSize(50, 50);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(QString::fromUtf8(bgDefs[i].tip));
        QIcon normal = bgDefs[i].image
            ? Icons::strokeIcon(P::COMPUTER, QColor("#1c1c1e"), QSize(32, 32), 2.1)
            : Icons::solidSquare(bgDefs[i].color, QColor(), QSize(34, 34));
        QIcon active = bgDefs[i].image
            ? Icons::strokeIcon(P::COMPUTER, QColor("#007AFF"), QSize(32, 32), 2.2)
            : Icons::solidSquare(bgDefs[i].color, QColor("#007AFF"), QSize(34, 34));
        button->setIcon(normal);
        button->setIconSize(QSize(34, 34));
        m_bgIcons.append(IconPair{ normal, active });
        m_bgButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, i]() { onBgClicked(i); });
        bgRow->addWidget(button);
    }
    syncBackgroundButtons();
    bgRow->addStretch(1);
    layout->addLayout(bgRow);

    QLabel *colorLabel = new QLabel(QStringLiteral("笔迹颜色"), m_penPanel);
    colorLabel->setObjectName(QStringLiteral("sub"));
    layout->addWidget(colorLabel);

    QHBoxLayout *colorRow = new QHBoxLayout();
    colorRow->setSpacing(8);
    m_colors << QColor("#FF3B30") << QColor("#007AFF") << QColor("#FFCC00")
             << QColor("#34C759") << QColor("#FFFFFF");
    const char *colorTips[5] = { "红", "蓝", "黄", "绿", "白" };
    for (int i = 0; i < m_colors.size(); ++i) {
        QPushButton *button = new QPushButton(m_penPanel);
        button->setObjectName(QStringLiteral("colorBtn"));
        button->setFixedSize(50, 50);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(QString::fromUtf8(colorTips[i]));
        QIcon normal = Icons::filledCircle(m_colors.at(i), QColor(), QSize(36, 36));
        QIcon active = Icons::filledCircle(m_colors.at(i), QColor("#007AFF"), QSize(36, 36));
        button->setIcon(normal);
        button->setIconSize(QSize(36, 36));
        m_colorIcons.append(IconPair{ normal, active });
        m_colorButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, i]() { onColorClicked(i); });
        colorRow->addWidget(button);
    }
    colorRow->addStretch(1);
    layout->addLayout(colorRow);

    QLabel *sizeLabel = new QLabel(QStringLiteral("笔画粗细"), m_penPanel);
    sizeLabel->setObjectName(QStringLiteral("sub"));
    layout->addWidget(sizeLabel);

    QHBoxLayout *sizeRow = new QHBoxLayout();
    sizeRow->setSpacing(8);
    m_sizes << 2 << 4 << 7 << 12 << 18;
    const double strokeWidths[5] = { 1.0, 2.5, 4.5, 7.0, 10.0 };
    const char *sizeTips[5] = { "极细", "细", "中", "粗", "极粗" };
    for (int i = 0; i < m_sizes.size(); ++i) {
        QPushButton *button = new QPushButton(m_penPanel);
        button->setObjectName(QStringLiteral("sizeBtn"));
        button->setFixedSize(50, 50);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(QString::fromUtf8(sizeTips[i]));
        QIcon normal = Icons::strokeIcon(P::WAVE, QColor("#1c1c1e"), QSize(34, 34), strokeWidths[i]);
        QIcon active = Icons::strokeIcon(P::WAVE, QColor("#ffffff"), QSize(34, 34), strokeWidths[i]);
        button->setIcon(normal);
        button->setIconSize(QSize(34, 34));
        m_sizeIcons.append(IconPair{ normal, active });
        m_sizeButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, i]() { onSizeClicked(i); });
        sizeRow->addWidget(button);
    }
    sizeRow->addStretch(1);
    layout->addLayout(sizeRow);

    QToolButton *clearPage = new QToolButton(m_penPanel);
    clearPage->setObjectName(QStringLiteral("clearPage"));
    clearPage->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    clearPage->setIcon(Icons::strokeIcon(P::CLEAR, QColor("#FF3B30"), QSize(22, 22), 2.15));
    clearPage->setIconSize(QSize(22, 22));
    clearPage->setText(QStringLiteral("清空本页内容"));
    clearPage->setCursor(Qt::PointingHandCursor);
    connect(clearPage, &QToolButton::clicked, this, &MainWindow::onClear);
    layout->addWidget(clearPage);
    layout->addStretch(1);
}

void MainWindow::buildBoardPanel()
{
    QVBoxLayout *layout = nullptr;
    m_boardPanel = createPanel(QStringLiteral("boardPanel"), &layout);

    m_boardTitle = new QLabel(QStringLiteral("纯白幕布"), m_boardPanel);
    m_boardTitle->setObjectName(QStringLiteral("title"));
    layout->addWidget(m_boardTitle);

    m_boardEmpty = new QLabel(m_boardPanel);
    m_boardEmpty->setObjectName(QStringLiteral("sub"));
    m_boardEmpty->setWordWrap(true);
    m_boardEmpty->hide();
    layout->addWidget(m_boardEmpty);

    m_boardGrid = new QGridLayout();
    m_boardGrid->setSpacing(8);
    layout->addLayout(m_boardGrid);
    layout->addStretch(1);
}

void MainWindow::buildHistoryPanel()
{
    QVBoxLayout *layout = nullptr;
    m_histPanel = createPanel(QStringLiteral("histPanel"), &layout);

    QLabel *title = new QLabel(QStringLiteral("历史板书"), m_histPanel);
    title->setObjectName(QStringLiteral("title"));
    layout->addWidget(title);

    QVBoxLayout *list = new QVBoxLayout();
    list->setSpacing(10);
    m_histLayout = list;
    layout->addLayout(list);
    layout->addStretch(1);
}

void MainWindow::buildConfirm()
{
    m_confirm = new QWidget(m_root);
    m_confirm->setObjectName(QStringLiteral("confirm"));
    m_confirm->setStyleSheet(QStringLiteral(
        "QWidget#confirm { background:rgba(0,0,0,0.30); }"
        "QFrame#cbox { background:rgba(255,255,255,0.96); border-radius:18px; }"
        "QLabel#ctitle { font-size:16px; font-weight:700; color:#1c1c1e; }"
        "QLabel#cdesc { font-size:13px; color:#8e8e93; }"
        "QPushButton#cancelBtn { border:0; border-radius:11px; background:rgba(120,120,128,0.12);"
        "  color:#1c1c1e; font-size:13px; font-weight:600; padding:10px; }"
        "QPushButton#okBtn { border:0; border-radius:11px; background:#FF3B30; color:#fff;"
        "  font-size:13px; font-weight:600; padding:10px; }"
    ));

    QVBoxLayout *outer = new QVBoxLayout(m_confirm);
    outer->setAlignment(Qt::AlignCenter);

    QFrame *box = new QFrame(m_confirm);
    box->setObjectName(QStringLiteral("cbox"));
    box->setFixedWidth(300);
    QVBoxLayout *inner = new QVBoxLayout(box);
    inner->setContentsMargins(26, 24, 26, 24);
    inner->setSpacing(10);

    QLabel *title = new QLabel(QStringLiteral("退出画板？"), box);
    title->setObjectName(QStringLiteral("ctitle"));
    title->setAlignment(Qt::AlignCenter);
    QLabel *desc = new QLabel(QStringLiteral("当前板书将自动存入历史记录"), box);
    desc->setObjectName(QStringLiteral("cdesc"));
    desc->setAlignment(Qt::AlignCenter);
    desc->setWordWrap(true);

    QHBoxLayout *row = new QHBoxLayout();
    row->setSpacing(10);
    QPushButton *cancel = new QPushButton(QStringLiteral("取消"), box);
    cancel->setObjectName(QStringLiteral("cancelBtn"));
    QPushButton *ok = new QPushButton(QStringLiteral("退出"), box);
    ok->setObjectName(QStringLiteral("okBtn"));
    row->addWidget(cancel);
    row->addWidget(ok);

    inner->addWidget(title);
    inner->addWidget(desc);
    inner->addLayout(row);
    outer->addWidget(box);

    connect(cancel, &QPushButton::clicked, this, &MainWindow::quitCancelled);
    connect(ok, &QPushButton::clicked, this, &MainWindow::quitConfirmed);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    layoutSession();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (m_role != RoleHost) {
        QMainWindow::keyPressEvent(event);
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        if (m_confirm->isVisible())
            quitCancelled();
        else
            onQuit();
        return;
    }
    if (event->key() == Qt::Key_F && !event->isAutoRepeat()) {
        if (!m_confirm->isVisible())
            onQuit();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::setButtonActive(QPushButton *button, bool on)
{
    button->setProperty("active", on);
    const QIcon icon = on ? button->property("icoActive").value<QIcon>()
                          : button->property("icoNormal").value<QIcon>();
    button->setIcon(icon);
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->update();
}

void MainWindow::setCellActive(QPushButton *button, bool on, const IconPair &icons)
{
    button->setProperty("active", on);
    button->setIcon(on ? icons.active : icons.normal);
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->update();
}

void MainWindow::setActiveTool(int tool)
{
    m_activeTool = tool;
    WhiteboardCanvas::Tool canvasTool = WhiteboardCanvas::NoTool;
    if (tool == 1)
        canvasTool = WhiteboardCanvas::Pen;
    else if (tool == 2)
        canvasTool = WhiteboardCanvas::Eraser;
    m_canvas->setTool(canvasTool);
    m_canvas->setCursor(tool == 2 ? Qt::PointingHandCursor : Qt::CrossCursor);

    setButtonActive(m_penBtn, tool == 1);
    setButtonActive(m_eraserBtn, tool == 2);
}

void MainWindow::closePanels()
{
    m_clickTimer.stop();
    m_penPanel->hide();
    m_boardPanel->hide();
    m_histPanel->hide();
    if (m_clientPanel)
        m_clientPanel->hide();
    m_penPanelOpen = false;
    m_boardPanelOpen = false;
    m_histPanelOpen = false;
}

void MainWindow::onHistory()
{
    const bool open = !m_histPanel->isVisible();
    closePanels();
    if (open) {
        m_histPanel->show();
        m_histPanel->raise();
        m_histPanelOpen = true;
        renderHistory();
    }
}

void MainWindow::onClear()
{
    closePanels();
    if (m_canvas->pageHasContent(m_canvas->currentPage())) {
        saveHistory(false);
        showToast(QStringLiteral("已清空 · 原板书存入历史"));
    } else {
        showToast(QStringLiteral("画布已是空白"));
    }
    m_canvas->clearCurrentPage();
    refreshPanels();
}

void MainWindow::onEraser()
{
    closePanels();
    setActiveTool(m_activeTool == 2 ? 1 : 2);
    showToast(m_activeTool == 2 ? QStringLiteral("橡皮擦 · 点击笔画即可擦除")
                                : QStringLiteral("画笔"));
}

void MainWindow::onPen()
{
    if (m_penPanelOpen) {
        closePanels();
        return;
    }
    if (m_activeTool != 1) {
        closePanels();
        setActiveTool(1);
        showToast(QStringLiteral("画笔已按下 · 再点一次调整笔迹"));
    } else {
        closePanels();
        m_penPanel->show();
        m_penPanel->raise();
        m_penPanelOpen = true;
        refreshPanels();
    }
}

void MainWindow::onQuit()
{
    closePanels();
    m_confirm->show();
    m_confirm->raise();
}

void MainWindow::quitCancelled()
{
    m_confirm->hide();
}

void MainWindow::quitConfirmed()
{
    saveHistory(true);
    m_confirm->hide();

    QPropertyAnimation *animation = new QPropertyAnimation(this, "windowOpacity", this);
    animation->setDuration(350);
    animation->setStartValue(1.0);
    animation->setEndValue(0.0);
    connect(animation, &QPropertyAnimation::finished, qApp, &QApplication::quit);
    animation->start();
}

void MainWindow::openBoardPanel(BoardFilter filter)
{
    m_boardFilter = filter;
    closePanels();
    m_boardPanel->show();
    m_boardPanel->raise();
    m_boardPanelOpen = true;
    rebuildBoardList();
}

void MainWindow::rebuildBoardList()
{
    if (!m_boardGrid)
        return;
    while (QLayoutItem *item = m_boardGrid->takeAt(0)) {
        if (item->widget())
            delete item->widget();
        delete item;
    }

    const bool capture = m_boardFilter == BoardCapture;
    int shown = 0;
    for (int i = 0; i < m_canvas->pageCount(); ++i) {
        const WhiteboardCanvas::Background bg = m_canvas->pageBackground(i);
        const bool isCapture = bg == WhiteboardCanvas::BgCapture;
        if (capture != isCapture)
            continue;

        QToolButton *button = new QToolButton(m_boardPanel);
        button->setObjectName(QStringLiteral("pageBtn"));
        button->setFixedSize(138, 92);
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIconSize(QSize(130, 64));
        button->setCursor(Qt::PointingHandCursor);
        button->setText(QString::number(i + 1));
        button->setIcon(QIcon(QPixmap::fromImage(m_canvas->renderPage(i, QSize(260, 128), true))));
        button->setProperty("active", i == m_canvas->currentPage());
        connect(button, &QToolButton::clicked, this, [this, i]() { onPageClicked(i); });
        m_boardGrid->addWidget(button, shown / 2, shown % 2);
        button->style()->unpolish(button);
        button->style()->polish(button);
        ++shown;
    }

    m_boardTitle->setText(capture
        ? QStringLiteral("截屏幕布（%1/%2）").arg(shown).arg(WhiteboardCanvas::CURTAIN_CAP)
        : QStringLiteral("纯白幕布（%1/%2）").arg(shown).arg(WhiteboardCanvas::CURTAIN_CAP));
    m_boardEmpty->setText(capture ? QStringLiteral("暂无截屏幕布")
                                  : QStringLiteral("暂无纯白幕布"));
    m_boardEmpty->setVisible(shown == 0);
}

void MainWindow::syncBackgroundButtons()
{
    const int index = static_cast<int>(m_canvas->background());
    for (int i = 0; i < m_bgButtons.size(); ++i)
        setCellActive(m_bgButtons[i], i == index, m_bgIcons.at(i));
}

void MainWindow::onCurtainClicked(BoardFilter filter)
{
    if (QDateTime::currentMSecsSinceEpoch() < m_blockClicksUntil)
        return;
    m_pendingFilter = filter;
    m_clickTimer.start();
}

void MainWindow::onCurtainClickTimeout()
{
    viewCurtain(m_pendingFilter);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonDblClick
        && (watched == m_addBtn || watched == m_screenBtn)) {
        m_clickTimer.stop();
        m_blockClicksUntil = QDateTime::currentMSecsSinceEpoch()
            + QApplication::doubleClickInterval();
        addCurtain(watched == m_screenBtn ? BoardCapture : BoardWhite);
        return true;
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::viewCurtain(BoardFilter filter)
{
    if (m_boardPanelOpen && m_boardFilter == filter) {
        closePanels();
        return;
    }
    openBoardPanel(filter);
}

void MainWindow::addCurtain(BoardFilter filter)
{
    const bool capture = filter == BoardCapture;
    const WhiteboardCanvas::Background bg = capture
        ? WhiteboardCanvas::BgCapture
        : WhiteboardCanvas::BgLight;
    int count = 0;
    for (int i = 0; i < m_canvas->pageCount(); ++i) {
        const bool isCapture = m_canvas->pageBackground(i) == WhiteboardCanvas::BgCapture;
        if (capture == isCapture)
            ++count;
    }
    if (count >= WhiteboardCanvas::CURTAIN_CAP) {
        showToast(capture ? QStringLiteral("截屏幕布已达 100 张上限")
                          : QStringLiteral("纯白幕布已达 100 张上限"));
        return;
    }
    closePanels();
    m_canvas->addCurtainPage(bg);
    syncBackgroundButtons();
    sendSnapshot();
    showToast(capture ? QStringLiteral("已新建截屏幕布")
                      : QStringLiteral("已新建纯白幕布"));
}

void MainWindow::onPageClicked(int index)
{
    m_canvas->setCurrentPage(index);
    refreshPanels();
    syncBackgroundButtons();
    showToast(QStringLiteral("第 %1 页").arg(index + 1));
}

void MainWindow::onBgClicked(int index)
{
    const auto next = static_cast<WhiteboardCanvas::Background>(index);
    const bool nextCapture = next == WhiteboardCanvas::BgCapture;
    const bool currentCapture = m_canvas->background() == WhiteboardCanvas::BgCapture;
    if (nextCapture != currentCapture) {
        int count = 0;
        for (int i = 0; i < m_canvas->pageCount(); ++i) {
            const bool isCapture = m_canvas->pageBackground(i) == WhiteboardCanvas::BgCapture;
            if (nextCapture == isCapture)
                ++count;
        }
        if (count >= WhiteboardCanvas::CURTAIN_CAP) {
            showToast(nextCapture ? QStringLiteral("截屏幕布已达 100 张上限")
                                  : QStringLiteral("纯白幕布已达 100 张上限"));
            return;
        }
    }
    m_canvas->setBackground(next);
    for (int i = 0; i < m_bgButtons.size(); ++i)
        setCellActive(m_bgButtons[i], i == index, m_bgIcons.at(i));
    if (index == static_cast<int>(WhiteboardCanvas::BgCapture))
        showToast(QStringLiteral("已切换为电脑截屏幕布"));
    else if (index == 1 || index == 3 || index == 4)
        showToast(QStringLiteral("深色背景 · 可在下方把笔迹颜色换成白色"));
}

void MainWindow::onColorClicked(int index)
{
    if (index < 0 || index >= m_colors.size())
        return;
    m_canvas->setPenColor(m_colors.at(index));
    for (int i = 0; i < m_colorButtons.size(); ++i)
        setCellActive(m_colorButtons[i], i == index, m_colorIcons.at(i));
}

void MainWindow::onSizeClicked(int index)
{
    if (index < 0 || index >= m_sizes.size())
        return;
    m_canvas->setPenWidth(m_sizes.at(index));
    for (int i = 0; i < m_sizeButtons.size(); ++i)
        setCellActive(m_sizeButtons[i], i == index, m_sizeIcons.at(i));
}

void MainWindow::onHistoryClicked(const HistoryEntry &entry)
{
    m_canvas->addSnapshot(entry.image);
    closePanels();
    sendSnapshot();
    showToast(QStringLiteral("历史板书已载入当前页"));
}

void MainWindow::saveHistory(bool allPages)
{
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm"));

    if (allPages) {
        for (int i = 0; i < m_canvas->pageCount(); ++i) {
            if (m_canvas->pageHasContent(i)) {
                HistoryEntry entry;
                entry.image = m_canvas->renderPage(i, QSize(800, 500));
                entry.time = time;
                entry.page = i + 1;
                m_history.prepend(entry);
            }
        }
    } else {
        const int page = m_canvas->currentPage();
        HistoryEntry entry;
        entry.image = m_canvas->renderPage(page, QSize(800, 500));
        entry.time = time;
        entry.page = page + 1;
        m_history.prepend(entry);
    }

    while (m_history.size() > 12)
        m_history.removeLast();
}

void MainWindow::refreshPanels()
{
    if (m_boardPanelOpen)
        rebuildBoardList();
    if (m_histPanelOpen)
        renderHistory();
}

void MainWindow::renderHistory()
{
    if (!m_histLayout)
        return;
    while (QLayoutItem *item = m_histLayout->takeAt(0)) {
        if (item->widget())
            delete item->widget();
        delete item;
    }

    if (m_history.isEmpty()) {
        QLabel *empty = new QLabel(QStringLiteral("暂无历史板书<br>清空画布或退出时会自动保存快照"), m_histPanel);
        empty->setObjectName(QStringLiteral("sub"));
        empty->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
        empty->setWordWrap(true);
        m_histLayout->addWidget(empty);
        return;
    }

    for (int i = 0; i < m_history.size(); ++i) {
        const HistoryEntry &entry = m_history.at(i);
        QToolButton *button = new QToolButton(m_histPanel);
        button->setObjectName(QStringLiteral("histItem"));
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIconSize(QSize(260, 162));
        button->setIcon(QIcon(QPixmap::fromImage(
            entry.image.scaled(260, 162, Qt::KeepAspectRatio, Qt::SmoothTransformation))));
        button->setText(QStringLiteral("第%1页 · %2").arg(entry.page).arg(entry.time));
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QToolButton::clicked, this,
                [this, entry]() { onHistoryClicked(entry); });
        m_histLayout->addWidget(button);
    }
}

void MainWindow::showToast(const QString &message)
{
    m_toast->setText(message);
    m_toast->show();
    m_toast->raise();
    m_toastTimer.start();
}

void MainWindow::hideToast()
{
    m_toast->hide();
}

namespace {

QByteArray packInts(qint32 a, qint32 b = 0, bool two = false)
{
    QByteArray raw;
    QDataStream out(&raw, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << a;
    if (two)
        out << b;
    return raw;
}

QByteArray packPenBegin(int page, const QColor &color, int width, const QPointF &pt)
{
    QByteArray raw;
    QDataStream out(&raw, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << qint32(page) << quint32(color.rgba()) << qint32(width) << double(pt.x()) << double(pt.y());
    return raw;
}

QByteArray packPoint(const QPointF &pt)
{
    QByteArray raw;
    QDataStream out(&raw, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_12);
    out << double(pt.x()) << double(pt.y());
    return raw;
}

QByteArray jpegBytes(const QPixmap &pm)
{
    if (pm.isNull())
        return QByteArray();
    QImage image = pm.toImage();
    if (image.width() > 1600)
        image = image.scaled(1600, 1600, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPEG", 70);
    return bytes;
}

} // namespace

void MainWindow::buildLinkBar()
{
    m_linkBar = new QWidget(m_root);
    m_linkBar->setObjectName(QStringLiteral("linkBar"));
    m_linkBar->setStyleSheet(QStringLiteral(
        "QWidget#linkBar { background: rgba(255,255,255,0.94); border-bottom: 1px solid rgba(60,60,67,0.12); }"
        "QLabel#linkStatus { color:#1c1c1e; font-size:13px; font-weight:600; }"
        "QPushButton { border:0; border-radius:10px; background: rgba(120,120,128,0.12);"
        "  color:#1c1c1e; font-size:13px; font-weight:600; padding:6px 14px; }"
        "QPushButton:hover { background: rgba(120,120,128,0.2); }"
        "QPushButton#roomDanger { background: rgba(255,59,48,0.12); color:#FF3B30; }"
        "QPushButton#roomDanger:hover { background: rgba(255,59,48,0.2); }"));
    QHBoxLayout *row = new QHBoxLayout(m_linkBar);
    row->setContentsMargins(16, 6, 16, 6);
    m_linkStatus = new QLabel(m_linkBar);
    m_linkStatus->setObjectName(QStringLiteral("linkStatus"));
    m_clientBtn = new QPushButton(QStringLiteral("客户端"), m_linkBar);
    m_awayBtn = new QPushButton(QStringLiteral("暂离白板"), m_linkBar);
    m_discBtn = new QPushButton(QStringLiteral("断开连接"), m_linkBar);
    m_discBtn->setObjectName(QStringLiteral("roomDanger"));
    row->addWidget(m_linkStatus);
    row->addStretch(1);
    row->addWidget(m_clientBtn);
    row->addWidget(m_awayBtn);
    row->addWidget(m_discBtn);
    connect(m_clientBtn, &QPushButton::clicked, this, [this]() {
        if (!m_host || m_host->clientIds().isEmpty()) {
            showToast(QStringLiteral("还没有接收端"));
            return;
        }
        const bool open = !m_clientPanel->isVisible();
        closePanels();
        if (open) {
            rebuildClientList();
            m_clientPanel->show();
            m_clientPanel->raise();
        }
    });
    connect(m_awayBtn, &QPushButton::clicked, this, [this]() { setAway(true); });
    connect(m_discBtn, &QPushButton::clicked, this, &MainWindow::leaveRoom);
    m_linkBar->hide();
}

void MainWindow::buildClientPanel()
{
    QVBoxLayout *layout = nullptr;
    m_clientPanel = createPanel(QStringLiteral("clientPanel"), &layout);
    QLabel *title = new QLabel(QStringLiteral("接收端"), m_clientPanel);
    title->setObjectName(QStringLiteral("title"));
    layout->addWidget(title);
    QLabel *hint = new QLabel(QStringLiteral("获取的是对方此刻的桌面，不会把白板自己截进去"), m_clientPanel);
    hint->setObjectName(QStringLiteral("sub"));
    hint->setWordWrap(true);
    layout->addWidget(hint);
    m_clientLayout = new QVBoxLayout();
    m_clientLayout->setSpacing(8);
    layout->addLayout(m_clientLayout);
    layout->addStretch(1);
    m_clientPanel->hide();
}

void MainWindow::buildAwayBar()
{
    m_awayBar = new QWidget(nullptr);
    m_awayBar->setObjectName(QStringLiteral("awayBar"));
    m_awayBar->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    m_awayBar->setAttribute(Qt::WA_QuitOnClose, false);
    m_awayBar->setFixedSize(300, 72);
    m_awayBar->setStyleSheet(QStringLiteral(
        "QWidget#awayBar { background: rgba(28,28,30,0.92); border-radius:16px; }"
        "QLabel { color:#fff; font-size:13px; font-weight:600; }"
        "QPushButton { border:0; border-radius:10px; background: rgba(255,255,255,0.16);"
        "  color:#fff; font-weight:600; padding:6px 12px; }"
        "QPushButton#roomDanger { background: rgba(255,59,48,0.85); }"));
    QVBoxLayout *lay = new QVBoxLayout(m_awayBar);
    lay->setContentsMargins(14, 10, 14, 10);
    QLabel *label = new QLabel(QStringLiteral("暂离中，可以操作电脑"), m_awayBar);
    QHBoxLayout *row = new QHBoxLayout();
    QPushButton *back = new QPushButton(QStringLiteral("返回白板"), m_awayBar);
    QPushButton *disc = new QPushButton(QStringLiteral("断开连接"), m_awayBar);
    disc->setObjectName(QStringLiteral("roomDanger"));
    row->addWidget(back);
    row->addWidget(disc);
    lay->addWidget(label);
    lay->addLayout(row);
    connect(back, &QPushButton::clicked, this, [this]() { setAway(false); });
    connect(disc, &QPushButton::clicked, this, &MainWindow::leaveRoom);
    m_awayBar->hide();
}

void MainWindow::buildLobby()
{
    m_lobby = new QWidget(m_root);
    m_lobby->setObjectName(QStringLiteral("lobby"));
    m_lobby->setStyleSheet(QStringLiteral(
        "QWidget#lobby { background:#f2f2f7; }"
        "QFrame#lobbyCard { background:#fff; border-radius:18px; }"
        "QLabel#lobbyTitle { font-size:22px; font-weight:700; color:#1c1c1e; }"
        "QLabel#lobbySub { color:#8e8e93; font-size:12px; }"
        "QLineEdit { border:0; border-radius:10px; background: rgba(120,120,128,0.12); padding:8px 12px; font-size:14px; }"
        "QPushButton#lobbyPrimary { border:0; border-radius:12px; background:#007AFF; color:#fff; font-size:14px; font-weight:700; padding:10px; }"
        "QPushButton#lobbySecondary { border:0; border-radius:12px; background: rgba(120,120,128,0.12); color:#1c1c1e; font-size:14px; font-weight:600; padding:10px; }"
        "QListWidget { border:0; background: rgba(120,120,128,0.08); border-radius:10px; }"));

    QVBoxLayout *outer = new QVBoxLayout(m_lobby);
    outer->addStretch(1);
    QFrame *card = new QFrame(m_lobby);
    card->setObjectName(QStringLiteral("lobbyCard"));
    card->setFixedWidth(440);
    QVBoxLayout *lay = new QVBoxLayout(card);
    lay->setContentsMargins(28, 26, 28, 26);
    lay->setSpacing(12);
    QLabel *title = new QLabel(QStringLiteral("电子白板"), card);
    title->setObjectName(QStringLiteral("lobbyTitle"));
    QLabel *sub = new QLabel(QStringLiteral("同一局域网里，一个发出端向多个接收端广播"), card);
    sub->setObjectName(QStringLiteral("lobbySub"));
    sub->setWordWrap(true);
    QPushButton *hostBtn = new QPushButton(QStringLiteral("作为发出端，创建房间"), card);
    hostBtn->setObjectName(QStringLiteral("lobbyPrimary"));
    m_hostAddress = new QLabel(card);
    m_hostAddress->setObjectName(QStringLiteral("lobbySub"));
    m_hostAddress->setWordWrap(true);
    m_hostAddress->setText(QStringLiteral("本机地址：%1").arg(lanAddresses()));
    m_ipEdit = new QLineEdit(card);
    m_ipEdit->setPlaceholderText(QStringLiteral("发出端 IP，例如 192.168.1.20"));
    m_roomList = new QListWidget(card);
    m_roomList->setFixedHeight(96);
    QPushButton *joinBtn = new QPushButton(QStringLiteral("作为接收端，加入房间"), card);
    joinBtn->setObjectName(QStringLiteral("lobbySecondary"));
    lay->addWidget(title);
    lay->addWidget(sub);
    lay->addWidget(hostBtn);
    lay->addWidget(m_hostAddress);
    lay->addWidget(m_ipEdit);
    lay->addWidget(m_roomList);
    lay->addWidget(joinBtn);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch(1);

    connect(hostBtn, &QPushButton::clicked, this, &MainWindow::enterHost);
    connect(joinBtn, &QPushButton::clicked, this, [this]() { enterClient(m_ipEdit->text().trimmed()); });
    connect(m_roomList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (item)
            m_ipEdit->setText(item->data(Qt::UserRole).toString());
    });

    m_discovery = new QUdpSocket(this);
    m_discovery->bind(kBeaconPort, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    connect(m_discovery, &QUdpSocket::readyRead, this, &MainWindow::onBeacon);

    m_host = new RoomHost(this);
    connect(m_host, &RoomHost::clientJoined, this, &MainWindow::onHostClientJoined);
    connect(m_host, &RoomHost::clientLeft, this, &MainWindow::onHostClientLeft);
    connect(m_host, &RoomHost::packet, this, &MainWindow::onHostPacket);
    m_client = new RoomClient(this);
    connect(m_client, &RoomClient::connected, this, &MainWindow::onClientConnected);
    connect(m_client, &RoomClient::disconnected, this, &MainWindow::onClientDisconnected);
    connect(m_client, &RoomClient::failed, this, &MainWindow::onClientFailed);
    connect(m_client, &RoomClient::packet, this, &MainWindow::onClientPacket);
}

void MainWindow::wireCanvasNet()
{
    connect(m_canvas, &WhiteboardCanvas::userPenBegan, this,
            [this](int page, const QColor &color, int width, const QPointF &pt) {
        sendHost(MsgPenBegin, packPenBegin(page, color, width, pt));
    });
    connect(m_canvas, &WhiteboardCanvas::userPenPoint, this, [this](const QPointF &pt) {
        sendHost(MsgPenPoint, packPoint(pt));
    });
    connect(m_canvas, &WhiteboardCanvas::userPenEnded, this, [this]() {
        sendHost(MsgPenEnd, QByteArray());
        sendSnapshot();
    });
    connect(m_canvas, &WhiteboardCanvas::userErased, this, [this](int page, const QPointF &pt) {
        QByteArray raw;
        QDataStream out(&raw, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_5_12);
        out << qint32(page) << double(pt.x()) << double(pt.y());
        sendHost(MsgErase, raw);
    });
    connect(m_canvas, &WhiteboardCanvas::userEraseEnded, this, [this]() { sendSnapshot(); });
    connect(m_canvas, &WhiteboardCanvas::userPageCleared, this, [this](int page) {
        sendHost(MsgClearPage, packInts(page));
    });
    connect(m_canvas, &WhiteboardCanvas::userPageChanged, this, [this](int page) {
        sendHost(MsgSetPage, packInts(page));
    });
    connect(m_canvas, &WhiteboardCanvas::userBackgroundChanged, this, [this](int page, int background) {
        sendHost(MsgSetBg, packInts(page, background, true));
    });
    connect(m_canvas, &WhiteboardCanvas::userCurtainReset, this, [this](int background) {
        sendHost(MsgResetCurtain, packInts(background));
        sendSnapshot();
    });
}

void MainWindow::layoutSession()
{
    const int w = width();
    const int h = height();
    const bool inRoom = m_role != RoleNone;
    const int linkH = (inRoom && m_linkBar && !m_away) ? 46 : 0;
    const int barWidth = (m_role == RoleHost) ? 72 : 0;

    if (m_linkBar) {
        m_linkBar->setVisible(inRoom && !m_away);
        m_linkBar->setGeometry(0, 0, w, 46);
        if (m_linkBar->isVisible())
            m_linkBar->raise();
    }
    if (m_canvas)
        m_canvas->setGeometry(0, linkH, qMax(1, w - barWidth), qMax(1, h - linkH));
    if (m_toolbar) {
        m_toolbar->setVisible(m_role == RoleHost && inRoom && !m_away);
        m_toolbar->setGeometry(w - 72, linkH, 72, qMax(1, h - linkH));
    }

    const int panelTop = linkH + 16;
    const int panelLeft = w - qMax(barWidth, 72) - 12 - 320;
    const QRect panelRect(panelLeft, panelTop, 320, qMax(100, h - panelTop - 16));
    if (m_penPanel)
        m_penPanel->setGeometry(panelRect);
    if (m_boardPanel)
        m_boardPanel->setGeometry(panelRect);
    if (m_histPanel)
        m_histPanel->setGeometry(panelRect);
    if (m_clientPanel)
        m_clientPanel->setGeometry(panelRect);
    if (m_confirm)
        m_confirm->setGeometry(0, 0, w, h);
    if (m_lobby) {
        m_lobby->setGeometry(0, 0, w, h);
        if (m_lobby->isVisible())
            m_lobby->raise();
    }
    if (m_exitHint) {
        m_exitHint->setVisible(m_role == RoleHost && inRoom && !m_away);
        m_exitHint->move((w - m_exitHint->width()) / 2, linkH + 12);
        m_exitHint->raise();
    }
    if (m_toast) {
        const int toastTop = linkH + 12 + ((m_exitHint && m_exitHint->isVisible()) ? m_exitHint->height() + 8 : 0);
        m_toast->setGeometry((w - 400) / 2, toastTop, 400, 38);
        if (m_toast->isVisible())
            m_toast->raise();
    }
}

void MainWindow::showLobby()
{
    m_role = RoleNone;
    m_away = false;
    if (m_awayBar)
        m_awayBar->hide();
    if (m_canvas) {
        m_canvas->setInteractive(false);
        m_canvas->setTool(WhiteboardCanvas::NoTool);
    }
    closePanels();
    if (m_linkBar)
        m_linkBar->hide();
    if (m_toolbar)
        m_toolbar->hide();
    if (m_exitHint)
        m_exitHint->hide();
    if (m_hostAddress)
        m_hostAddress->setText(QStringLiteral("本机地址：%1").arg(lanAddresses()));
    if (m_lobby) {
        m_lobby->show();
        m_lobby->raise();
    }
    if (!isVisible())
        showFullScreen();
    layoutSession();
}

void MainWindow::enterHost()
{
    if (!m_host->start(kRoomPort)) {
        showToast(QStringLiteral("创建房间失败，端口可能被占用"));
        return;
    }
    if (m_client)
        m_client->disconnectFromHost();
    m_role = RoleHost;
    m_away = false;
    m_canvas->setInteractive(true);
    m_lobby->hide();
    m_clientBtn->show();
    m_clientBtn->setText(QStringLiteral("客户端 0"));
    m_awayBtn->setText(QStringLiteral("暂离白板"));
    m_linkStatus->setText(QStringLiteral("发出端 · %1").arg(lanAddresses()));
    m_linkBar->show();
    m_toolbar->show();
    layoutSession();
    showToast(QStringLiteral("房间已开启，接收端输入上方地址即可加入"));
}

void MainWindow::enterClient(const QString &host)
{
    QHostAddress address;
    if (!address.setAddress(host)) {
        showToast(QStringLiteral("请填写发出端的 IP 地址"));
        return;
    }
    if (m_host)
        m_host->stop();
    m_client->connectToHost(host, kRoomPort, QHostInfo::localHostName());
    showToast(QStringLiteral("正在连接 %1").arg(host));
}

void MainWindow::leaveRoom()
{
    setAway(false);
    if (m_host)
        m_host->stop();
    if (m_client)
        m_client->disconnectFromHost();
    showLobby();
    showToast(QStringLiteral("已断开连接"));
}

void MainWindow::sendHost(quint16 type, const QByteArray &payload)
{
    if (m_role == RoleHost && m_host && !m_applyingNet)
        m_host->broadcast(type, payload);
}

void MainWindow::sendSnapshot(int clientId)
{
    if (m_role != RoleHost || !m_host || !m_canvas)
        return;
    const QByteArray state = m_canvas->exportState();
    if (clientId < 0)
        m_host->broadcast(MsgSnapshot, state);
    else
        m_host->sendTo(clientId, MsgSnapshot, state);
}

void MainWindow::onHostClientJoined(int id, const QString &name)
{
    rebuildClientList();
    sendSnapshot(id);
    showToast(QStringLiteral("%1 已加入").arg(name));
}

void MainWindow::onHostClientLeft(int id)
{
    Q_UNUSED(id);
    rebuildClientList();
    showToast(QStringLiteral("有接收端离开了"));
}

void MainWindow::onHostPacket(int id, quint16 type, const QByteArray &payload)
{
    if (type == MsgShot)
        useRemoteCapture(payload, m_host ? m_host->clientName(id) : QStringLiteral("接收端"));
}

void MainWindow::onClientConnected()
{
    m_role = RoleClient;
    m_away = false;
    m_canvas->setInteractive(false);
    m_canvas->setTool(WhiteboardCanvas::NoTool);
    m_lobby->hide();
    closePanels();
    m_toolbar->hide();
    m_clientBtn->hide();
    m_awayBtn->setText(QStringLiteral("暂离"));
    m_linkStatus->setText(QStringLiteral("接收端 · 正在观看发出端"));
    m_linkBar->show();
    layoutSession();
}

void MainWindow::onClientDisconnected()
{
    if (m_role != RoleClient)
        return;
    showLobby();
    showToast(QStringLiteral("与发出端断开了"));
}

void MainWindow::onClientFailed(const QString &reason)
{
    if (m_role == RoleClient)
        showLobby();
    showToast(reason.isEmpty() ? QStringLiteral("连接失败") : reason);
}

void MainWindow::onClientPacket(quint16 type, const QByteArray &payload)
{
    if (type == MsgReqShot) {
        if (m_grabbing)
            return;
        m_grabbing = true;
        setWindowOpacity(0);
        if (m_awayBar)
            m_awayBar->hide();
        hide();
        QTimer::singleShot(220, this, &MainWindow::onGrabFinished);
        return;
    }

    m_canvas->setNotify(false);
    QDataStream in(payload);
    in.setVersion(QDataStream::Qt_5_12);
    switch (type) {
    case MsgSnapshot:
        m_canvas->importState(payload);
        refreshPanels();
        syncBackgroundButtons();
        break;
    case MsgPenBegin: {
        qint32 page = 0;
        quint32 rgba = 0;
        qint32 width = 7;
        double x = 0;
        double y = 0;
        in >> page >> rgba >> width >> x >> y;
        m_canvas->beginRemoteStroke(page, QColor::fromRgba(rgba), width, QPointF(x, y));
        break;
    }
    case MsgPenPoint: {
        double x = 0;
        double y = 0;
        in >> x >> y;
        m_canvas->addRemotePoint(QPointF(x, y));
        break;
    }
    case MsgPenEnd:
        m_canvas->endRemoteStroke();
        break;
    case MsgErase: {
        qint32 page = 0;
        double x = 0;
        double y = 0;
        in >> page >> x >> y;
        m_canvas->eraseRemote(page, QPointF(x, y));
        break;
    }
    case MsgClearPage: {
        qint32 page = 0;
        in >> page;
        m_canvas->setCurrentPage(page);
        m_canvas->clearCurrentPage();
        break;
    }
    case MsgSetPage: {
        qint32 page = 0;
        in >> page;
        m_canvas->setCurrentPage(page);
        syncBackgroundButtons();
        break;
    }
    case MsgSetBg: {
        qint32 page = 0;
        qint32 background = 0;
        in >> page >> background;
        m_canvas->setCurrentPage(page);
        m_canvas->setBackground(static_cast<WhiteboardCanvas::Background>(background));
        syncBackgroundButtons();
        break;
    }
    case MsgResetCurtain: {
        qint32 background = 0;
        in >> background;
        m_canvas->resetCurtain(static_cast<WhiteboardCanvas::Background>(background));
        syncBackgroundButtons();
        refreshPanels();
        break;
    }
    default:
        break;
    }
    m_canvas->setNotify(true);
}

void MainWindow::onBeacon()
{
    if (!m_discovery || !m_roomList)
        return;
    while (m_discovery->hasPendingDatagrams()) {
        QByteArray data;
        data.resize(int(m_discovery->pendingDatagramSize()));
        QHostAddress from;
        m_discovery->readDatagram(data.data(), data.size(), &from);
        const QStringList parts = QString::fromUtf8(data).split(QLatin1Char('\t'));
        if (parts.size() < 3 || parts.at(0) != QLatin1String("WB1"))
            continue;
        QString ip = from.toString();
        if (ip.startsWith(QLatin1String("::ffff:")))
            ip = ip.mid(7);
        bool found = false;
        for (int i = 0; i < m_roomList->count(); ++i) {
            if (m_roomList->item(i)->data(Qt::UserRole).toString() == ip) {
                m_roomList->item(i)->setText(QStringLiteral("%1    %2").arg(parts.at(1), ip));
                found = true;
                break;
            }
        }
        if (!found) {
            QListWidgetItem *item = new QListWidgetItem(QStringLiteral("%1    %2").arg(parts.at(1), ip), m_roomList);
            item->setData(Qt::UserRole, ip);
        }
    }
}

void MainWindow::onGrabFinished()
{
    QScreen *screen = QGuiApplication::primaryScreen();
    const QPixmap pm = screen ? screen->grabWindow(0) : QPixmap();
    if (m_client && m_client->isConnected())
        m_client->send(MsgShot, jpegBytes(pm));
    m_grabbing = false;
    setWindowOpacity(1);
    if (m_away) {
        if (m_awayBar)
            m_awayBar->show();
    } else {
        showFullScreen();
        layoutSession();
    }
}

void MainWindow::rebuildClientList()
{
    if (!m_clientLayout || !m_host)
        return;
    while (QLayoutItem *item = m_clientLayout->takeAt(0)) {
        if (item->widget())
            delete item->widget();
        delete item;
    }
    const QList<int> ids = m_host->clientIds();
    if (m_clientBtn)
        m_clientBtn->setText(QStringLiteral("客户端 %1").arg(ids.size()));
    if (ids.isEmpty()) {
        QLabel *empty = new QLabel(QStringLiteral("还没有接收端"), m_clientPanel);
        empty->setObjectName(QStringLiteral("sub"));
        m_clientLayout->addWidget(empty);
        return;
    }
    for (int i = 0; i < ids.size(); ++i) {
        const int id = ids.at(i);
        QWidget *row = new QWidget(m_clientPanel);
        QHBoxLayout *lay = new QHBoxLayout(row);
        lay->setContentsMargins(0, 0, 0, 0);
        QLabel *name = new QLabel(m_host->clientName(id), row);
        QPushButton *shot = new QPushButton(QStringLiteral("获取截屏"), row);
        shot->setCursor(Qt::PointingHandCursor);
        lay->addWidget(name, 1);
        lay->addWidget(shot);
        connect(shot, &QPushButton::clicked, this, [this, id]() { requestClientShot(id); });
        m_clientLayout->addWidget(row);
    }
}

void MainWindow::requestClientShot(int id)
{
    if (!m_host)
        return;
    m_host->sendTo(id, MsgReqShot, QByteArray());
    showToast(QStringLiteral("正在获取 %1 的桌面").arg(m_host->clientName(id)));
}

void MainWindow::useRemoteCapture(const QByteArray &jpeg, const QString &fromName)
{
    QImage image;
    if (!image.loadFromData(jpeg, "JPEG") || image.isNull()) {
        showToast(QStringLiteral("截屏失败"));
        return;
    }
    int index = -1;
    for (int i = 0; i < m_canvas->pageCount(); ++i) {
        if (m_canvas->pageBackground(i) == WhiteboardCanvas::BgCapture) {
            index = i;
            break;
        }
    }
    if (index < 0)
        index = m_canvas->pageCount() > 1 ? 1 : 0;
    m_canvas->setNotify(false);
    m_canvas->setCapture(QPixmap::fromImage(image));
    m_canvas->setCurrentPage(index);
    m_canvas->setBackground(WhiteboardCanvas::BgCapture);
    m_canvas->setNotify(true);
    syncBackgroundButtons();
    refreshPanels();
    sendSnapshot();
    showToast(QStringLiteral("已用 %1 的桌面作为截屏幕布").arg(fromName));
}

void MainWindow::setAway(bool away)
{
    if (m_role == RoleNone)
        return;
    if (m_away == away)
        return;
    m_away = away;
    if (away) {
        closePanels();
        QScreen *screen = QGuiApplication::primaryScreen();
        const QRect area = screen ? screen->availableGeometry() : QRect(0, 0, 800, 600);
        if (m_awayBar) {
            m_awayBar->move(area.center().x() - m_awayBar->width() / 2, area.top() + 20);
            m_awayBar->show();
            m_awayBar->raise();
        }
        hide();
    } else {
        if (m_awayBar)
            m_awayBar->hide();
        showFullScreen();
        layoutSession();
    }
}

QString MainWindow::lanAddresses() const
{
    QStringList ips;
    const QList<QNetworkInterface> ifaces = QNetworkInterface::allInterfaces();
    for (int i = 0; i < ifaces.size(); ++i) {
        const QList<QNetworkAddressEntry> entries = ifaces.at(i).addressEntries();
        for (int j = 0; j < entries.size(); ++j) {
            const QHostAddress address = entries.at(j).ip();
            if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback())
                ips << address.toString();
        }
    }
    if (ips.isEmpty())
        ips << QStringLiteral("127.0.0.1");
    return ips.join(QStringLiteral("  "));
}
