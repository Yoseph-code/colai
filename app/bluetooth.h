#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

#ifdef COLAI_BLUETOOTH
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothDeviceInfo>
#include <QLowEnergyController>
#include <QLowEnergyService>
#include <QTimer>
#endif

// Descoberta e pareamento por Bluetooth Low Energy (BLE), estilo
// fone Bluetooth: o aparelho anuncia "Colai-<nome>", escuta quem
// está por perto (~10 m, sem Wi-Fi nem internet) e a conexão só
// acontece se a pessoa do outro aparelho autorizar na tela dela.
// A distância no minimapa é estimada pela força do sinal (RSSI).
class Bluetooth : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList peers READ peers NOTIFY peersChanged)
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(QString pendingName READ pendingName NOTIFY pendingChanged)
    Q_PROPERTY(QString pendingKind READ pendingKind NOTIFY pendingChanged)
    Q_PROPERTY(bool waitingReply READ waitingReply NOTIFY waitingChanged)

public:
    explicit Bluetooth(QObject *parent = nullptr);

    QVariantList peers() const;
    bool available() const;
    QString pendingName() const { return m_pendingName; }
    QString pendingKind() const { return m_pendingKind; }
    bool waitingReply() const { return m_waiting; }

    void setIdentity(const QString &name, const QString &kind);
    void start();

    Q_INVOKABLE void requestPairing(const QString &address,
                                    const QString &deviceName,
                                    const QString &deviceKind);
    Q_INVOKABLE void answerRequest(bool accept);

signals:
    void peersChanged();
    void pendingChanged();
    void waitingChanged();
    void pairingAccepted(const QString &deviceName,
                         const QString &deviceKind);
    void pairingDeclined(const QString &deviceName);
    void pairingFailed(const QString &deviceName);

private:
    QString m_myName;
    QString m_myKind = QStringLiteral("PC");
    QString m_pendingName;
    QString m_pendingKind;
    bool m_waiting = false;

#ifdef COLAI_BLUETOOTH
    struct Peer {
        QString name;
        QString kind;
        QString address;
        double distanceM = 5.0;
        qint64 lastSeen = 0;
        QBluetoothDeviceInfo info;
    };
    void startAdvertising();
    void startScan();
    void setWaiting(bool waiting);

    QBluetoothDeviceDiscoveryAgent *m_agent = nullptr;
    QLowEnergyController *m_peripheral = nullptr;
    QLowEnergyService *m_service = nullptr;
    QLowEnergyController *m_central = nullptr;
    QLowEnergyService *m_remoteService = nullptr;
    QTimer m_scanTimer;
    QTimer m_timeout;
    QList<Peer> m_peers;
    QString m_targetName;
    QString m_targetKind;
#endif
};
