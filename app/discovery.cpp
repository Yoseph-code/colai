#include "discovery.h"

#include <QHostAddress>
#include <QHostInfo>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QUuid>

namespace {
constexpr quint16 kDiscoveryPort = 47821;
constexpr int kAnnounceMs = 2000;
constexpr int kExpireMs = 7000;

QString deviceKind()
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    return QStringLiteral("Celular");
#else
    return QStringLiteral("PC");
#endif
}

// Ângulo estável por aparelho (sem direção física ainda): o blip
// fica sempre no mesmo lugar do minimapa entre aberturas.
int stableAngle(const QString &id)
{
    uint hash = 0;
    for (const QChar c : id)
        hash = hash * 31 + c.unicode();
    return int(hash % 360);
}
} // namespace

Discovery::Discovery(QObject *parent)
    : QObject(parent)
    , m_displayName(QHostInfo::localHostName())
    , m_selfId(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    connect(&m_socket, &QUdpSocket::readyRead, this, &Discovery::onReadyRead);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        announce();
        prune();
    });
}

void Discovery::setDisplayName(const QString &name)
{
    if (!name.trimmed().isEmpty())
        m_displayName = name.trimmed();
}

void Discovery::start()
{
    m_socket.bind(QHostAddress::AnyIPv4, kDiscoveryPort,
                  QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    m_timer.start(kAnnounceMs);
    announce();
}

void Discovery::announce()
{
    const QByteArray msg = ("COLAI_PEER_V2\t" + m_selfId + "\t" + m_displayName
                            + "\t" + deviceKind() + "\t47820")
                               .toUtf8();
    m_socket.writeDatagram(msg, QHostAddress::Broadcast, kDiscoveryPort);
    // Também nas sub-redes de cada interface (broadcast global nem
    // sempre atravessa o roteador).
    for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
        if (!(iface.flags() & QNetworkInterface::IsUp)
            || (iface.flags() & QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol
                && !entry.broadcast().isNull())
                m_socket.writeDatagram(msg, entry.broadcast(), kDiscoveryPort);
        }
    }
}

void Discovery::onReadyRead()
{
    bool changed = false;
    while (m_socket.hasPendingDatagrams()) {
        const QNetworkDatagram dg = m_socket.receiveDatagram();
        const QStringList parts = QString::fromUtf8(dg.data()).split('\t');
        if (parts.size() < 5 || parts[0] != QLatin1String("COLAI_PEER_V2"))
            continue;
        const QString id = parts[1];
        if (id == m_selfId)
            continue; // nosso próprio anúncio
        Peer peer{parts[2], parts[3], dg.senderAddress().toString(),
                  QDateTime::currentDateTime()};
        if (!m_byId.contains(id) || m_byId[id].name != peer.name
            || m_byId[id].address != peer.address)
            changed = true;
        m_byId[id] = peer;
    }
    if (changed)
        rebuild();
}

void Discovery::prune()
{
    const QDateTime now = QDateTime::currentDateTime();
    bool changed = false;
    for (auto it = m_byId.begin(); it != m_byId.end();) {
        if (it->lastSeen.msecsTo(now) > kExpireMs) {
            it = m_byId.erase(it);
            changed = true;
        } else {
            ++it;
        }
    }
    if (changed)
        rebuild();
}

void Discovery::rebuild()
{
    m_peers.clear();
    for (auto it = m_byId.constBegin(); it != m_byId.constEnd(); ++it) {
        QVariantMap map;
        map[QStringLiteral("name")] = it->name;
        map[QStringLiteral("kind")] = it->kind;
        map[QStringLiteral("address")] = it->address;
        map[QStringLiteral("angleDeg")] = stableAngle(it.key());
        // Sem sinal de posição ainda: anel intermediário do mapa.
        // Distância real entra com UWB/Wi-Fi RTT/sinal (ver HomePage).
        map[QStringLiteral("distanceM")] = 5.0;
        m_peers.append(map);
    }
    emit peersChanged();
}
