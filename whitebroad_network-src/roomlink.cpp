#include "roomlink.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QTimer>
#include <QDataStream>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QNetworkAddressEntry>
#include <QHostInfo>

namespace {
const int kMaxPacket = 24 * 1024 * 1024;
}

QByteArray roomPack(quint16 type, const QByteArray &payload)
{
    QByteArray out;
    QDataStream stream(&out, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << quint32(payload.size() + 2) << type;
    out.append(payload);
    return out;
}

bool roomTake(QByteArray &buffer, quint16 &type, QByteArray &payload)
{
    if (buffer.size() < 6)
        return false;
    const uchar *raw = reinterpret_cast<const uchar *>(buffer.constData());
    const quint32 size = (quint32(raw[0]) << 24) | (quint32(raw[1]) << 16)
                       | (quint32(raw[2]) << 8) | quint32(raw[3]);
    if (size < 2 || size > quint32(kMaxPacket)) {
        buffer.clear();
        return false;
    }
    if (buffer.size() < 4 + int(size))
        return false;
    type = (quint16(raw[4]) << 8) | quint16(raw[5]);
    payload = buffer.mid(6, int(size) - 2);
    buffer.remove(0, 4 + int(size));
    return true;
}

RoomHost::RoomHost(QObject *parent)
    : QObject(parent)
    , m_roomName(QHostInfo::localHostName())
{
}

bool RoomHost::start(quint16 port)
{
    stop();
    m_server = new QTcpServer(this);
    if (!m_server->listen(QHostAddress::AnyIPv4, port)) {
        delete m_server;
        m_server = nullptr;
        return false;
    }
    connect(m_server, &QTcpServer::newConnection, this, &RoomHost::onNewConnection);

    m_beacon = new QUdpSocket(this);
    m_beacon->bind(QHostAddress::AnyIPv4, 0, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    m_beaconTimer = new QTimer(this);
    m_beaconTimer->setInterval(1000);
    connect(m_beaconTimer, &QTimer::timeout, this, &RoomHost::sendBeacon);
    m_beaconTimer->start();
    sendBeacon();
    return true;
}

void RoomHost::stop()
{
    if (m_beaconTimer) {
        m_beaconTimer->stop();
        delete m_beaconTimer;
        m_beaconTimer = nullptr;
    }
    if (m_beacon) {
        delete m_beacon;
        m_beacon = nullptr;
    }
    const QList<QTcpSocket *> sockets = m_sockets.values();
    m_sockets.clear();
    m_buffers.clear();
    m_names.clear();
    m_ids.clear();
    for (int i = 0; i < sockets.size(); ++i) {
        sockets.at(i)->disconnect(this);
        sockets.at(i)->abort();
        delete sockets.at(i);
    }
    if (m_server) {
        m_server->close();
        delete m_server;
        m_server = nullptr;
    }
}

bool RoomHost::isListening() const
{
    return m_server && m_server->isListening();
}

void RoomHost::broadcast(quint16 type, const QByteArray &payload, int exceptId)
{
    const QList<int> ids = m_sockets.keys();
    for (int i = 0; i < ids.size(); ++i) {
        if (ids.at(i) == exceptId)
            continue;
        sendTo(ids.at(i), type, payload);
    }
}

void RoomHost::sendTo(int id, quint16 type, const QByteArray &payload)
{
    QTcpSocket *socket = m_sockets.value(id, nullptr);
    if (!socket || socket->state() != QAbstractSocket::ConnectedState)
        return;
    socket->write(roomPack(type, payload));
}

QString RoomHost::clientName(int id) const
{
    return m_names.value(id);
}

QList<int> RoomHost::clientIds() const
{
    return m_sockets.keys();
}

void RoomHost::onNewConnection()
{
    while (m_server && m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        const int id = m_nextId++;
        socket->setParent(this);
        m_sockets.insert(id, socket);
        m_buffers.insert(id, QByteArray());
        m_names.insert(id, QStringLiteral("接收端"));
        m_ids.insert(socket, id);
        connect(socket, &QTcpSocket::readyRead, this, &RoomHost::onReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &RoomHost::onDisconnected);
    }
}

void RoomHost::onReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket || !m_ids.contains(socket))
        return;
    const int id = m_ids.value(socket);
    QByteArray buffer = m_buffers.value(id);
    buffer.append(socket->readAll());
    quint16 type = 0;
    QByteArray payload;
    while (roomTake(buffer, type, payload)) {
        if (type == MsgHello) {
            const QString name = QString::fromUtf8(payload);
            m_names.insert(id, name.isEmpty() ? QStringLiteral("接收端") : name);
            emit clientJoined(id, m_names.value(id));
        } else {
            emit packet(id, type, payload);
        }
    }
    m_buffers.insert(id, buffer);
}

void RoomHost::onDisconnected()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket || !m_ids.contains(socket))
        return;
    const int id = m_ids.take(socket);
    m_sockets.remove(id);
    m_buffers.remove(id);
    m_names.remove(id);
    socket->deleteLater();
    emit clientLeft(id);
}

void RoomHost::sendBeacon()
{
    if (!m_beacon)
        return;
    const QByteArray payload = QByteArray("WB1\t") + m_roomName.toUtf8()
                             + QByteArray("\t") + QByteArray::number(kRoomPort);
    const QList<QNetworkInterface> ifaces = QNetworkInterface::allInterfaces();
    for (int i = 0; i < ifaces.size(); ++i) {
        const QList<QNetworkAddressEntry> entries = ifaces.at(i).addressEntries();
        for (int j = 0; j < entries.size(); ++j) {
            const QHostAddress broadcast = entries.at(j).broadcast();
            if (!broadcast.isNull())
                m_beacon->writeDatagram(payload, broadcast, kBeaconPort);
        }
    }
}

RoomClient::RoomClient(QObject *parent)
    : QObject(parent)
{
}

void RoomClient::connectToHost(const QString &host, quint16 port, const QString &name)
{
    disconnectFromHost();
    m_failed = false;
    m_name = name;
    m_buffer.clear();
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &RoomClient::onConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &RoomClient::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &RoomClient::onDisconnected);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &RoomClient::onError);
    m_socket->connectToHost(host, port);
    QTimer::singleShot(5000, this, [this]() {
        if (m_socket && m_socket->state() != QAbstractSocket::ConnectedState && !m_failed) {
            m_failed = true;
            m_socket->abort();
            emit failed(QStringLiteral("连接超时"));
        }
    });
}

void RoomClient::disconnectFromHost()
{
    if (!m_socket)
        return;
    m_socket->disconnect(this);
    m_socket->abort();
    m_socket->deleteLater();
    m_socket = nullptr;
    m_buffer.clear();
}

void RoomClient::send(quint16 type, const QByteArray &payload)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->write(roomPack(type, payload));
}

bool RoomClient::isConnected() const
{
    return m_socket && m_socket->state() == QAbstractSocket::ConnectedState;
}

void RoomClient::onConnected()
{
    send(MsgHello, m_name.toUtf8());
    emit connected();
}

void RoomClient::onReadyRead()
{
    if (!m_socket)
        return;
    m_buffer.append(m_socket->readAll());
    quint16 type = 0;
    QByteArray payload;
    while (roomTake(m_buffer, type, payload))
        emit packet(type, payload);
}

void RoomClient::onDisconnected()
{
    if (m_failed)
        return;
    emit disconnected();
}

void RoomClient::onError()
{
    if (!m_socket || m_failed)
        return;
    if (m_socket->state() == QAbstractSocket::ConnectedState)
        return;
    m_failed = true;
    emit failed(m_socket->errorString());
}
