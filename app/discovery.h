#pragma once

#include <QObject>
#include <QTimer>
#include <QUdpSocket>
#include <QVariantList>
#include <QMap>
#include <QDateTime>

// Descoberta real de aparelhos na rede local (LAN), sem servidor:
// cada Colaí aberto anuncia "estou aqui" por UDP broadcast a cada
// 2 s e escuta os anúncios dos outros. Quem some por 7 s sai do mapa.
class Discovery : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList peers READ peers NOTIFY peersChanged)

public:
    explicit Discovery(QObject *parent = nullptr);

    QVariantList peers() const { return m_peers; }
    Q_INVOKABLE void setDisplayName(const QString &name);
    void start();

signals:
    void peersChanged();

private:
    struct Peer {
        QString name;
        QString kind;
        QString address;
        QDateTime lastSeen;
    };

    void announce();
    void onReadyRead();
    void prune();
    void rebuild();

    QUdpSocket m_socket;
    QTimer m_timer;
    QString m_displayName;
    QString m_selfId;
    QMap<QString, Peer> m_byId;
    QVariantList m_peers;
};
