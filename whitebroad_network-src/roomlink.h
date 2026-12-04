#ifndef ROOMLINK_H
#define ROOMLINK_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QHash>
#include <QList>

class QTcpServer;
class QTcpSocket;
class QUdpSocket;
class QTimer;

static const quint16 kRoomPort = 47631;
static const quint16 kBeaconPort = 47632;

enum RoomMsg : quint16 {
    MsgHello = 1,
    MsgSnapshot = 2,
    MsgPenBegin = 3,
    MsgPenPoint = 4,
    MsgPenEnd = 5,
    MsgErase = 6,
    MsgClearPage = 7,
    MsgSetPage = 8,
    MsgSetBg = 9,
    MsgResetCurtain = 10,
    MsgReqShot = 11,
    MsgShot = 12
};

QByteArray roomPack(quint16 type, const QByteArray &payload);
bool roomTake(QByteArray &buffer, quint16 &type, QByteArray &payload);

class RoomHost : public QObject
{
    Q_OBJECT
public:
    explicit RoomHost(QObject *parent = nullptr);
    bool start(quint16 port = kRoomPort);
    void stop();
    bool isListening() const;
    void broadcast(quint16 type, const QByteArray &payload, int exceptId = -1);
    void sendTo(int id, quint16 type, const QByteArray &payload);
    QString clientName(int id) const;
    QList<int> clientIds() const;

signals:
    void clientJoined(int id, const QString &name);
    void clientLeft(int id);
    void packet(int id, quint16 type, const QByteArray &payload);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();
    void sendBeacon();

private:
    QTcpServer *m_server = nullptr;
    QUdpSocket *m_beacon = nullptr;
    QTimer *m_beaconTimer = nullptr;
    int m_nextId = 1;
    QHash<int, QTcpSocket *> m_sockets;
    QHash<int, QByteArray> m_buffers;
    QHash<int, QString> m_names;
    QHash<QTcpSocket *, int> m_ids;
    QString m_roomName;
};

class RoomClient : public QObject
{
    Q_OBJECT
public:
    explicit RoomClient(QObject *parent = nullptr);
    void connectToHost(const QString &host, quint16 port, const QString &name);
    void disconnectFromHost();
    void send(quint16 type, const QByteArray &payload);
    bool isConnected() const;

signals:
    void connected();
    void disconnected();
    void failed(const QString &reason);
    void packet(quint16 type, const QByteArray &payload);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onError();

private:
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_name;
    bool m_failed = false;
};

#endif // ROOMLINK_H
