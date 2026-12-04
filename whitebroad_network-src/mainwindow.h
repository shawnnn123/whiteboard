#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QImage>
#include <QIcon>
#include <QString>
#include <QTimer>
#include <QByteArray>

class WhiteboardCanvas;
class QPushButton;
class QToolButton;
class QLabel;
class QVBoxLayout;
class QGridLayout;
class QResizeEvent;
class QKeyEvent;
class QEvent;
class QLineEdit;
class QListWidget;
class QUdpSocket;
class RoomHost;
class RoomClient;

struct IconPair
{
    QIcon normal;
    QIcon active;
};

struct HistoryEntry
{
    QImage image;
    QString time;
    int page = 1;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void setCapture(const QPixmap &pm);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onHistory();
    void onClear();
    void onEraser();
    void onPen();
    void onQuit();
    void quitConfirmed();
    void quitCancelled();
    void onPageClicked(int index);
    void onCurtainClickTimeout();
    void onBgClicked(int index);
    void onColorClicked(int index);
    void onSizeClicked(int index);
    void onHistoryClicked(const HistoryEntry &entry);
    void showToast(const QString &message);
    void hideToast();
    void onHostClientJoined(int id, const QString &name);
    void onHostClientLeft(int id);
    void onHostPacket(int id, quint16 type, const QByteArray &payload);
    void onClientPacket(quint16 type, const QByteArray &payload);
    void onClientConnected();
    void onClientDisconnected();
    void onClientFailed(const QString &reason);
    void onBeacon();
    void onGrabFinished();

private:
    enum BoardFilter { BoardWhite, BoardCapture };
    enum Role { RoleNone, RoleHost, RoleClient };

    void buildUi();
    void buildToolbar();
    void buildPenPanel();
    void buildBoardPanel();
    void buildHistoryPanel();
    void buildConfirm();
    void buildLobby();
    void buildLinkBar();
    void buildClientPanel();
    void buildAwayBar();
    QWidget *createPanel(const QString &name, QVBoxLayout **contentLayout);
    QPushButton *createToolButton(const QString &body, const QString &tip, const QString &name);

    void closePanels();
    void saveHistory(bool allPages);
    void refreshPanels();
    void renderHistory();
    void openBoardPanel(BoardFilter filter);
    void rebuildBoardList();
    void viewCurtain(BoardFilter filter);
    void addCurtain(BoardFilter filter);
    void onCurtainClicked(BoardFilter filter);
    void setActiveTool(int tool);
    void setButtonActive(QPushButton *button, bool on);
    void setCellActive(QPushButton *button, bool on, const IconPair &icons);
    void syncBackgroundButtons();
    QString panelStyle() const;
    void layoutSession();
    void showLobby();
    void enterHost();
    void enterClient(const QString &host);
    void leaveRoom();
    void wireCanvasNet();
    void sendSnapshot(int clientId = -1);
    void sendHost(quint16 type, const QByteArray &payload);
    void rebuildClientList();
    void requestClientShot(int id);
    void useRemoteCapture(const QByteArray &jpeg, const QString &fromName);
    void setAway(bool away);
    QString lanAddresses() const;

    QWidget *m_root = nullptr;
    WhiteboardCanvas *m_canvas = nullptr;
    QWidget *m_toolbar = nullptr;
    QWidget *m_penPanel = nullptr;
    QWidget *m_boardPanel = nullptr;
    QWidget *m_histPanel = nullptr;
    QWidget *m_confirm = nullptr;
    QWidget *m_lobby = nullptr;
    QWidget *m_linkBar = nullptr;
    QWidget *m_awayBar = nullptr;
    QWidget *m_clientPanel = nullptr;
    QLabel *m_toast = nullptr;
    QLabel *m_exitHint = nullptr;
    QLabel *m_linkStatus = nullptr;
    QLabel *m_hostAddress = nullptr;
    QLineEdit *m_ipEdit = nullptr;
    QListWidget *m_roomList = nullptr;
    QPushButton *m_clientBtn = nullptr;
    QPushButton *m_awayBtn = nullptr;
    QPushButton *m_discBtn = nullptr;
    QTimer m_toastTimer;

    RoomHost *m_host = nullptr;
    RoomClient *m_client = nullptr;
    QUdpSocket *m_discovery = nullptr;
    Role m_role = RoleNone;
    bool m_applyingNet = false;
    bool m_away = false;
    bool m_grabbing = false;

    QPushButton *m_histBtn = nullptr;
    QPushButton *m_clearBtn = nullptr;
    QPushButton *m_eraserBtn = nullptr;
    QPushButton *m_penBtn = nullptr;
    QPushButton *m_quitBtn = nullptr;
    QPushButton *m_addBtn = nullptr;
    QPushButton *m_screenBtn = nullptr;

    QLabel *m_boardTitle = nullptr;
    QLabel *m_boardEmpty = nullptr;
    QGridLayout *m_boardGrid = nullptr;
    BoardFilter m_boardFilter = BoardWhite;
    BoardFilter m_pendingFilter = BoardWhite;
    bool m_boardPanelOpen = false;
    qint64 m_blockClicksUntil = 0;
    QTimer m_clickTimer;
    QVector<QPushButton *> m_bgButtons;
    QVector<QPushButton *> m_colorButtons;
    QVector<QPushButton *> m_sizeButtons;
    QVector<IconPair> m_bgIcons;
    QVector<IconPair> m_colorIcons;
    QVector<IconPair> m_sizeIcons;
    QVector<QColor> m_colors;
    QVector<int> m_sizes;
    QVBoxLayout *m_histLayout = nullptr;
    QVBoxLayout *m_clientLayout = nullptr;

    QVector<HistoryEntry> m_history;
    bool m_penPanelOpen = false;
    bool m_histPanelOpen = false;
    int m_activeTool = 0;
};

#endif // MAINWINDOW_H
