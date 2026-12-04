#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QString>
#include <QTimer>

#include "boardtypes.h"
#include "toolbar.h"

class WhiteboardCanvas;
class PenPanel;
class BoardPanel;
class HistoryPanel;
class AwayBar;
class QLabel;
class QResizeEvent;
class QKeyEvent;

/*
 * ============================================================
 * mainwindow.h —— 主窗口（只做“总调度”）
 * ============================================================
 *
 * 重构后这个类不再自己画按钮，而是把各个模块拼起来：
 *
 *       主窗口 MainWindow
 *        ├── WhiteboardCanvas   画布（数据、绘制、鼠标）
 *        ├── ToolBar            右侧工具条
 *        ├── PenPanel           画笔设置面板
 *        ├── BoardPanel         幕布列表面板
 *        ├── HistoryPanel       历史板书面板
 *        └── AwayBar            暂离小浮窗
 *
 * 各模块只发信号，主窗口收到后决定“接下来做什么”，
 * 再调用画布或面板的接口。这样每个文件都能单独读懂。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 程序启动时把截好的桌面图交给画布
    void setCapture(const QPixmap &pm);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onToolAction(ToolBar::Action action);
    void onCurtainDoubleClicked(bool capture);
    void onCurtainClickTimeout();

    void onHistory();
    void onClear();
    void onEraser();
    void onPen();
    void onQuit();
    void quitConfirmed();
    void quitCancelled();

    void onPageSelected(int page);
    void onBackgroundSelected(int index);
    void onColorSelected(const QColor &color);
    void onSizeSelected(int width);
    void onHistoryEntry(const HistoryEntry &entry);

    void onCaptureReady();
    void showToast(const QString &message);
    void hideToast();

private:
    enum BoardFilter { BoardWhite, BoardCapture };

    void buildUi();
    void buildConfirm();

    void closePanels();
    void setActiveTool(int tool);
    void showBoardPanel(BoardFilter filter);
    void rebuildBoardList();
    void addCurtain(BoardFilter filter);
    void saveHistory(bool allPages);
    void refreshPanels();

    void setAway(bool away);
    void returnFromAway(bool recapture);

    QWidget *m_root = nullptr;
    WhiteboardCanvas *m_canvas = nullptr;
    ToolBar *m_toolbar = nullptr;
    PenPanel *m_penPanel = nullptr;
    BoardPanel *m_boardPanel = nullptr;
    HistoryPanel *m_histPanel = nullptr;
    AwayBar *m_awayBar = nullptr;
    QWidget *m_confirm = nullptr;
    QLabel *m_toast = nullptr;
    QLabel *m_exitHint = nullptr;

    QTimer m_toastTimer;
    QTimer m_clickTimer;          // 用来区分“单击查看”和“双击新建”
    qint64 m_blockClicksUntil = 0;

    QVector<HistoryEntry> m_history;
    BoardFilter m_pendingFilter = BoardWhite;
    BoardFilter m_boardFilter = BoardWhite;

    bool m_penPanelOpen = false;
    bool m_boardPanelOpen = false;
    bool m_histPanelOpen = false;
    bool m_away = false;
    int m_activeTool = 0;         // 0 无 / 1 画笔 / 2 橡皮
};

#endif // MAINWINDOW_H
