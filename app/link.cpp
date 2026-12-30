#include "link.h"

namespace {
constexpr quint16 kLinkPort = 47820;
constexpr int kTimeoutMs = 30000;
}

Link::Link(QObject *parent) : QObject(parent)
{
    connect(&m_server, &QTcpServer::newConnection,
            this, &Link::onNewConnection);
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        if (m_outgoing) {
            m_outgoing->abort();
            m_outgoing->deleteLater();
            m_outgoing = nullptr;
            setWaiting(false);
            emit connectionFailed(m_targetName);
        }
        if (m_incoming) {
            m_incoming->write("DECLINE\n");
            m_incoming->disconnectFromHost();
            m_incoming = nullptr;
            m_pendingName.clear();
            m_pendingKind.clear();
            emit pendingChanged();
        }
    });
}

void Link::setIdentity(const QString &name, const QString &kind)
{
    if (!name.trimmed().isEmpty())
        m_myName = name.trimmed();
    if (!kind.isEmpty())
        m_myKind = kind;
}

void Link::start()
{
    m_server.listen(QHostAddress::AnyIPv4, kLinkPort);
}

void Link::setWaiting(bool waiting)
{
    if (m_waiting != waiting) {
        m_waiting = waiting;
        emit waitingChanged();
    }
}

void Link::requestConnection(const QString &address,
                             const QString &deviceName,
                             const QString &deviceKind)
{
    if (m_outgoing)
        return;
    m_targetName = deviceName;
    m_targetKind = deviceKind;
    m_outgoing = new QTcpSocket(this);
    connect(m_outgoing, &QTcpSocket::connected, this, [this] {
        const QString msg = QStringLiteral("COLAI_CONNECT_V1\t%1\t%2\n")
                                .arg(m_myName, m_myKind);
        m_outgoing->write(msg.toUtf8());
    });
    connect(m_outgoing, &QTcpSocket::readyRead, this, [this] {
        const QString reply = QString::fromUtf8(m_outgoing->readAll())
                                  .trimmed();
        const QString name = m_targetName;
        const QString kind = m_targetKind;
        m_outgoing->disconnectFromHost();
        m_outgoing->deleteLater();
        m_outgoing = nullptr;
        m_timeout.stop();
        setWaiting(false);
        if (reply == QStringLiteral("ACCEPT"))
            emit connectionAccepted(name, kind);
        else
            emit connectionDeclined(name);
    });
    connect(m_outgoing, &QTcpSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError) {
                if (!m_outgoing)
                    return;
                m_outgoing->deleteLater();
                m_outgoing = nullptr;
                m_timeout.stop();
                setWaiting(false);
                emit connectionFailed(m_targetName);
            });
    setWaiting(true);
    m_timeout.start(kTimeoutMs);
    m_outgoing->connectToHost(address, kLinkPort);
}

void Link::onNewConnection()
{
    QTcpSocket *socket = m_server.nextPendingConnection();
    if (!socket)
        return;
    if (m_incoming) { // já há uma solicitação na tela
        socket->write("DECLINE\n");
        socket->disconnectFromHost();
        socket->deleteLater();
        return;
    }
    connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
        const QString line = QString::fromUtf8(socket->readAll()).trimmed();
        const QStringList parts = line.split('\t');
        if (parts.size() < 3
            || parts[0] != QStringLiteral("COLAI_CONNECT_V1")) {
            socket->disconnectFromHost();
            socket->deleteLater();
            return;
        }
        m_incoming = socket;
        m_pendingName = parts[1];
        m_pendingKind = parts[2];
        emit pendingChanged();
        emit incomingRequest(m_pendingName, m_pendingKind);
        m_timeout.start(kTimeoutMs);
    });
    connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
        if (m_incoming == socket) {
            m_incoming = nullptr;
            m_pendingName.clear();
            m_pendingKind.clear();
            emit pendingChanged();
        }
        socket->deleteLater();
    });
}

void Link::answerRequest(bool accept)
{
    if (!m_incoming)
        return;
    const QString name = m_pendingName;
    const QString kind = m_pendingKind;
    m_incoming->write(accept ? "ACCEPT\n" : "DECLINE\n");
    m_incoming->flush();
    m_incoming->disconnectFromHost();
    m_incoming = nullptr;
    m_pendingName.clear();
    m_pendingKind.clear();
    m_timeout.stop();
    emit pendingChanged();
    if (accept)
        emit connectionAccepted(name, kind);
}
