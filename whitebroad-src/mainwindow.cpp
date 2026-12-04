#include "mainwindow.h"

#include "whiteboardcanvas.h"
#include "penpanel.h"
#include "boardpanel.h"
#include "historypanel.h"
#include "awaybar.h"

#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QResizeEvent>
#include <QKeyEvent>
#include <QDateTime>
#include <QPropertyAnimation>
#include <QFont>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("电子白板"));
    buildUi();
}

MainWindow::~MainWindow()
{
    // m_awayBar 没有父对象，需要手动释放
    delete m_awayBar;
    m_awayBar = nullptr;
}

void MainWindow::setCapture(const QPixmap &pm)
{
    if (m_canvas)
        m_canvas->setCapture(pm);
}

void MainWindow::buildUi()
{
    m_root = new QWidget(this);
    setCentralWidget(m_root);
    m_root->setStyleSheet(QStringLiteral(
        "QWidget { font-family:'Microsoft YaHei','PingFang SC','Segoe UI',sans-serif; font-size:20px; }"));
    qApp->setStyleSheet(qApp->styleSheet() + QStringLiteral(
        "QToolTip { font-family:'Microsoft YaHei','PingFang SC',sans-serif; font-size:20px;"
        "  padding:6px 10px; border-radius:8px; background:rgba(28,28,30,0.92); color:#fff; }"));

    // ---------- 组装各个模块 ----------
    m_canvas = new WhiteboardCanvas(m_root);
    m_toolbar = new ToolBar(m_root);
    m_penPanel = new PenPanel(m_root);
    m_boardPanel = new BoardPanel(m_root);
    m_histPanel = new HistoryPanel(m_root);
    m_awayBar = new AwayBar();   // 顶层浮窗，父对象为空
    buildConfirm();

    // ---------- 顶部提示条与右下角退出提示 ----------
    m_toast = new QLabel(m_root);
    m_toast->setObjectName(QStringLiteral("toast"));
    m_toast->setAlignment(Qt::AlignCenter);
    m_toast->setStyleSheet(QStringLiteral(
        "QLabel#toast { background:rgba(28,28,30,0.88); color:#fff; border-radius:28px;"
        "  padding:10px 24px; font-size:22px; font-weight:500; }"));
    m_toast->hide();

    m_exitHint = new QLabel(QStringLiteral("按 F 键退出"), m_root);
    m_exitHint->setObjectName(QStringLiteral("exitHint"));
    m_exitHint->setAlignment(Qt::AlignCenter);
    m_exitHint->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_toast->setAttribute(Qt::WA_TransparentForMouseEvents);
    QFont hintFont = m_exitHint->font();
    hintFont.setPixelSize(21);
    hintFont.setWeight(QFont::DemiBold);
    m_exitHint->setFont(hintFont);
    m_exitHint->setStyleSheet(QStringLiteral(
        "QLabel#exitHint { background:rgba(0,0,0,0.55); color:#ffffff; border-radius:22px; }"));
    m_exitHint->setFixedSize(m_exitHint->fontMetrics().horizontalAdvance(m_exitHint->text()) + 52, 48);
    m_exitHint->show();
    m_exitHint->raise();

    // ---------- 信号与槽：模块之间不互相认识，全靠这里连线 ----------
    m_toastTimer.setInterval(1800);
    m_toastTimer.setSingleShot(true);
    connect(&m_toastTimer, &QTimer::timeout, this, &MainWindow::hideToast);

    m_clickTimer.setSingleShot(true);
    m_clickTimer.setInterval(QApplication::doubleClickInterval());
    connect(&m_clickTimer, &QTimer::timeout, this, &MainWindow::onCurtainClickTimeout);

    connect(m_canvas, &WhiteboardCanvas::canvasClicked, this, &MainWindow::closePanels);
    connect(m_toolbar, &ToolBar::actionTriggered, this, &MainWindow::onToolAction);
    connect(m_toolbar, &ToolBar::curtainDoubleClicked, this, &MainWindow::onCurtainDoubleClicked);

    connect(m_penPanel, &PenPanel::backgroundSelected, this, &MainWindow::onBackgroundSelected);
    connect(m_penPanel, &PenPanel::colorSelected, this, &MainWindow::onColorSelected);
    connect(m_penPanel, &PenPanel::sizeSelected, this, &MainWindow::onSizeSelected);
    connect(m_penPanel, &PenPanel::clearPageRequested, this, &MainWindow::onClear);

    connect(m_boardPanel, &BoardPanel::pageSelected, this, &MainWindow::onPageSelected);
    connect(m_histPanel, &HistoryPanel::entrySelected, this, &MainWindow::onHistoryEntry);
    connect(m_awayBar, &AwayBar::returnRequested, this, &MainWindow::returnFromAway);

    m_penPanel->hide();
    m_boardPanel->hide();
    m_histPanel->hide();
    m_confirm->hide();
}

void MainWindow::buildConfirm()
{
    m_confirm = new QWidget(m_root);
    m_confirm->setObjectName(QStringLiteral("confirm"));
    m_confirm->setStyleSheet(QStringLiteral(
        "QWidget#confirm { background:rgba(0,0,0,0.30); }"
        "QFrame#cbox { border:1px solid #8d99a8; border-radius:18px;"
        "  background:qlineargradient(x1:0,y1:0,x2:1,y2:1,"
        "    stop:0 #ffffff, stop:0.16 #f5f7fa, stop:0.46 #d5dee8, stop:0.78 #fbfcfd, stop:1 #e3e9f0); }"
        "QLabel#ctitle { font-size:26px; font-weight:700; color:#1c1c1e; background:transparent; }"
        "QLabel#cdesc { font-size:21px; color:#6e6e73; background:transparent; }"
        "QPushButton#cancelBtn { border:1px solid #9aa6b4; border-top:1px solid #ffffff;"
        "  border-radius:11px; color:#1c1c1e; font-size:21px; font-weight:600; padding:12px;"
        "  background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #ffffff, stop:0.42 #f4f7fb, stop:1 #c9d2dc); }"
        "QPushButton#okBtn { border:0; border-radius:11px; background:#FF3B30; color:#fff;"
        "  font-size:21px; font-weight:600; padding:12px; }"
    ));

    QVBoxLayout *outer = new QVBoxLayout(m_confirm);
    outer->setAlignment(Qt::AlignCenter);

    QFrame *box = new QFrame(m_confirm);
    box->setObjectName(QStringLiteral("cbox"));
    box->setFixedWidth(460);
    QVBoxLayout *inner = new QVBoxLayout(box);
    inner->setContentsMargins(30, 28, 30, 28);
    inner->setSpacing(12);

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
    const int w = width();
    const int h = height();

    // 画布铺满整个屏幕：工具栏浮在上面，不挤占画布空间，
    // 这样启动时截的屏幕图能 1:1 显示，不会被缩放得失真。
    const int barWidth = 76;
    const int barHeight = qMax(350, h / 3);
    m_canvas->setGeometry(0, 0, w, h);
    m_toolbar->setGeometry(w - barWidth - 12, 12, barWidth, barHeight);
    m_toolbar->raise();

    // 暂离小条放到屏幕顶端中间
    QScreen *screen = QGuiApplication::primaryScreen();
    const QRect area = screen ? screen->availableGeometry() : QRect(0, 0, w, h);
    m_awayBar->move(area.center().x() - m_awayBar->width() / 2, area.top() + 24);

    // 三个弹出面板共用同一块位置：贴着工具栏左边。
    // 高度限制在 820px 以内，字体变大后内容可在面板内部滚动，
    // 同时下半屏板书仍然可见，不会被面板整片盖住。
    const int panelWidth = 380;
    const int panelHeight = qBound(100, h - 24, 820);
    const QRect panelRect(w - barWidth - 24 - panelWidth, 12, panelWidth, panelHeight);
    m_penPanel->setGeometry(panelRect);
    m_boardPanel->setGeometry(panelRect);
    m_histPanel->setGeometry(panelRect);

    m_confirm->setGeometry(0, 0, w, h);

    // 提示条放在面板左侧，避免盖住画笔设置里的按钮。
    const int toastRight = qMax(240, panelRect.left() - 16);
    m_toast->setGeometry(16, 16, qMin(560, toastRight - 16), 56);

    // 退出提示放在左下角。它以前贴在右侧，会压住“清空本页内容”。
    m_exitHint->move(16, h - m_exitHint->height() - 16);

    if (m_penPanelOpen)
        m_penPanel->raise();
    else if (m_boardPanelOpen)
        m_boardPanel->raise();
    else if (m_histPanelOpen)
        m_histPanel->raise();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Escape || event->key() == Qt::Key_F)
        && !event->isAutoRepeat()) {
        if (m_confirm->isVisible())
            quitCancelled();
        else
            onQuit();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::onToolAction(ToolBar::Action action)
{
    switch (action) {
    case ToolBar::History:
        onHistory();
        break;
    case ToolBar::Clear:
        onClear();
        break;
    case ToolBar::WhiteCurtain:
        m_pendingFilter = BoardWhite;
        m_clickTimer.start();
        break;
    case ToolBar::CaptureCurtain:
        m_pendingFilter = BoardCapture;
        m_clickTimer.start();
        break;
    case ToolBar::Away:
        setAway(true);
        break;
    case ToolBar::Eraser:
        onEraser();
        break;
    case ToolBar::Pen:
        onPen();
        break;
    case ToolBar::Quit:
        onQuit();
        break;
    }
}

void MainWindow::onCurtainDoubleClicked(bool capture)
{
    // 双击已经明确表达“新建”，取消单击的延时查看
    m_clickTimer.stop();
    m_blockClicksUntil = QDateTime::currentMSecsSinceEpoch()
        + QApplication::doubleClickInterval();
    addCurtain(capture ? BoardCapture : BoardWhite);
}

void MainWindow::onCurtainClickTimeout()
{
    if (QDateTime::currentMSecsSinceEpoch() < m_blockClicksUntil)
        return;
    showBoardPanel(m_pendingFilter);
}

void MainWindow::closePanels()
{
    m_clickTimer.stop();
    m_penPanel->hide();
    m_boardPanel->hide();
    m_histPanel->hide();
    m_penPanelOpen = false;
    m_boardPanelOpen = false;
    m_histPanelOpen = false;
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
    m_toolbar->highlightTool(tool);
}

void MainWindow::onHistory()
{
    const bool open = !m_histPanel->isVisible();
    closePanels();
    if (open) {
        m_histPanel->show();
        m_histPanel->raise();
        m_histPanelOpen = true;
        m_histPanel->showEntries(m_history);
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
    // 画笔按钮有三态：未按下 → 按下可标注 → 再按弹设置面板 → 再按收起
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
        m_penPanel->setSelectedBackground(static_cast<int>(m_canvas->background()));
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

    // 渐隐动画：让用户看到“退出”是平滑的，而不是突然消失
    QPropertyAnimation *animation = new QPropertyAnimation(this, "windowOpacity", this);
    animation->setDuration(350);
    animation->setStartValue(1.0);
    animation->setEndValue(0.0);
    connect(animation, &QPropertyAnimation::finished, qApp, &QApplication::quit);
    animation->start();
}

void MainWindow::showBoardPanel(BoardFilter filter)
{
    if (m_boardPanelOpen && m_boardFilter == filter) {
        closePanels();   // 再点一次同一个按钮 = 收起
        return;
    }
    m_boardFilter = filter;
    closePanels();
    m_boardPanel->show();
    m_boardPanel->raise();
    m_boardPanelOpen = true;
    rebuildBoardList();
}

void MainWindow::rebuildBoardList()
{
    const bool capture = m_boardFilter == BoardCapture;

    QVector<BoardThumb> items;
    for (int i = 0; i < m_canvas->pageCount(); ++i) {
        const bool isCapture = m_canvas->pageBackground(i) == WhiteboardCanvas::BgCapture;
        if (capture != isCapture)
            continue;   // 只列出这一类幕布

        BoardThumb thumb;
        thumb.page = i;
        thumb.image = m_canvas->renderPage(i, QSize(304, 148), true);
        thumb.active = (i == m_canvas->currentPage());
        items.append(thumb);
    }

    const QString title = capture ? QStringLiteral("截屏幕布")
                                  : QStringLiteral("纯白幕布");
    m_boardPanel->showItems(title, items, WhiteboardCanvas::CURTAIN_CAP, capture);
}

void MainWindow::addCurtain(BoardFilter filter)
{
    const bool capture = filter == BoardCapture;
    const WhiteboardCanvas::Background bg = capture
        ? WhiteboardCanvas::BgCapture
        : WhiteboardCanvas::BgLight;

    int count = 0;
    for (int i = 0; i < m_canvas->pageCount(); ++i) {
        if ((m_canvas->pageBackground(i) == WhiteboardCanvas::BgCapture) == capture)
            ++count;
    }
    if (count >= WhiteboardCanvas::CURTAIN_CAP) {
        showToast(capture ? QStringLiteral("截屏幕布已达 100 张上限")
                          : QStringLiteral("纯白幕布已达 100 张上限"));
        return;
    }

    closePanels();
    m_canvas->addCurtainPage(bg);
    m_penPanel->setSelectedBackground(static_cast<int>(bg));
    showToast(capture ? QStringLiteral("已新建截屏幕布")
                      : QStringLiteral("已新建纯白幕布"));
}

void MainWindow::onPageSelected(int page)
{
    m_canvas->setCurrentPage(page);
    refreshPanels();
    m_penPanel->setSelectedBackground(static_cast<int>(m_canvas->background()));
    showToast(QStringLiteral("第 %1 页").arg(page + 1));
}

void MainWindow::onBackgroundSelected(int index)
{
    const auto next = static_cast<WhiteboardCanvas::Background>(index);
    const bool nextCapture = next == WhiteboardCanvas::BgCapture;
    const bool currentCapture = m_canvas->background() == WhiteboardCanvas::BgCapture;

    if (nextCapture != currentCapture) {
        int count = 0;
        for (int i = 0; i < m_canvas->pageCount(); ++i) {
            if ((m_canvas->pageBackground(i) == WhiteboardCanvas::BgCapture) == nextCapture)
                ++count;
        }
        if (count >= WhiteboardCanvas::CURTAIN_CAP) {
            showToast(nextCapture ? QStringLiteral("截屏幕布已达 100 张上限")
                                  : QStringLiteral("纯白幕布已达 100 张上限"));
            return;
        }
    }

    m_canvas->setBackground(next);
    m_penPanel->setSelectedBackground(index);
    if (nextCapture)
        showToast(QStringLiteral("已切换为电脑截屏幕布"));
    else if (index == 1 || index == 3 || index == 4)
        showToast(QStringLiteral("深色背景 · 可在下方把笔迹颜色换成白色"));
}

void MainWindow::onColorSelected(const QColor &color)
{
    m_canvas->setPenColor(color);
}

void MainWindow::onSizeSelected(int width)
{
    m_canvas->setPenWidth(width);
}

void MainWindow::onHistoryEntry(const HistoryEntry &entry)
{
    m_canvas->addSnapshot(entry.image);
    closePanels();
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
        m_history.removeLast();   // 最多保留 12 条
}

void MainWindow::refreshPanels()
{
    if (m_boardPanelOpen)
        rebuildBoardList();
    if (m_histPanelOpen)
        m_histPanel->showEntries(m_history);
}

void MainWindow::setAway(bool away)
{
    if (m_away == away)
        return;
    m_away = away;
    if (away) {
        // 隐藏全屏白板，让老师能操作电脑；小浮窗留在屏幕上
        closePanels();
        m_awayBar->show();
        m_awayBar->raise();
        hide();
    } else {
        m_awayBar->hide();
        QTimer::singleShot(260, this, &MainWindow::onCaptureReady);
    }
}

void MainWindow::returnFromAway(bool recapture)
{
    m_awayBar->hide();
    if (!recapture) {
        m_away = false;
        showFullScreen();
        return;
    }
    // 延迟一点再截屏，确保白板和小浮窗都已经从屏幕上消失
    QTimer::singleShot(260, this, &MainWindow::onCaptureReady);
}

void MainWindow::onCaptureReady()
{
    QScreen *screen = QGuiApplication::primaryScreen();
    const QPixmap pm = screen ? screen->grabWindow(0) : QPixmap();
    m_away = false;
    showFullScreen();

    if (!pm.isNull()) {
        int index = -1;
        for (int i = 0; i < m_canvas->pageCount(); ++i) {
            if (m_canvas->pageBackground(i) == WhiteboardCanvas::BgCapture) {
                index = i;
                break;
            }
        }
        if (index < 0)
            index = 0;

        m_canvas->setCapture(pm);
        m_canvas->setCurrentPage(index);
        m_canvas->setBackground(WhiteboardCanvas::BgCapture);
        m_penPanel->setSelectedBackground(static_cast<int>(WhiteboardCanvas::BgCapture));
        refreshPanels();
        showToast(QStringLiteral("已更换截屏背景"));
    }
}

void MainWindow::showToast(const QString &message)
{
    m_toast->setText(message);
    m_toast->show();
    m_toast->raise();
    if (m_penPanelOpen)
        m_penPanel->raise();
    else if (m_boardPanelOpen)
        m_boardPanel->raise();
    else if (m_histPanelOpen)
        m_histPanel->raise();
    m_toastTimer.start();
}

void MainWindow::hideToast()
{
    m_toast->hide();
}
