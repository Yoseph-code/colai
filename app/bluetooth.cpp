#include "bluetooth.h"

#ifndef COLAI_BLUETOOTH
// Build sem o módulo Qt Bluetooth: recurso indisponível.
Bluetooth::Bluetooth(QObject *parent) : QObject(parent) {}
QVariantList Bluetooth::peers() const { return {}; }
bool Bluetooth::available() const { return false; }
void Bluetooth::setIdentity(const QString &, const QString &) {}
void Bluetooth::start() {}
void Bluetooth::requestPairing(const QString &, const QString &deviceName,
                               const QString &)
{
    emit pairingFailed(deviceName);
}
void Bluetooth::answerRequest(bool) {}
#else

#include <QBluetoothUuid>
#include <QDateTime>
#include <QLowEnergyAdvertisingData>
#include <QLowEnergyAdvertisingParameters>
#include <QLowEnergyCharacteristicData>
#include <QLowEnergyServiceData>
#include <QtMath>

namespace {
// Serviço e característica próprios do Colaí.
const QBluetoothUuid kServiceUuid(
    QStringLiteral("{8f3a2c10-7b1e-4c5a-9d2f-1a6b3c4d5e6f}"));
const QBluetoothUuid kPairUuid(
    QStringLiteral("{8f3a2c11-7b1e-4c5a-9d2f-1a6b3c4d5e6f}"));
constexpr int kTimeoutMs = 30000;

double distanceFromRssi(qint16 rssi)
{
    if (rssi == 0)
        return 5.0;
    // -59 dBm ≈ 1 m; expoente de perda 2 (ambiente interno).
    return qBound(0.4, qPow(10.0, (-59.0 - rssi) / 20.0), 12.0);
}
} // namespace

Bluetooth::Bluetooth(QObject *parent) : QObject(parent)
{
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        if (m_central) {
            m_central->disconnectFromDevice();
            setWaiting(false);
            emit pairingFailed(m_targetName);
        }
        if (!m_pendingName.isEmpty())
            answerRequest(false);
    });
    connect(&m_scanTimer, &QTimer::timeout, this, [this] {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const int before = m_peers.size();
        m_peers.removeIf([now](const Peer &p) {
            return now - p.lastSeen > 15000;
        });
        if (m_peers.size() != before)
            emit peersChanged();
        startScan();
    });
}

bool Bluetooth::available() const { return true; }

void Bluetooth::setIdentity(const QString &name, const QString &kind)
{
    if (!name.trimmed().isEmpty())
        m_myName = name.trimmed();
    if (!kind.isEmpty())
        m_myKind = kind;
}

void Bluetooth::setWaiting(bool waiting)
{
    if (m_waiting != waiting) {
        m_waiting = waiting;
        emit waitingChanged();
    }
}

void Bluetooth::start()
{
    startAdvertising();
    startScan();
    m_scanTimer.start(12000);
}

void Bluetooth::startAdvertising()
{
    if (m_peripheral)
        return;
    QLowEnergyCharacteristicData pairData;
    pairData.setUuid(kPairUuid);
    pairData.setProperties(QLowEnergyCharacteristic::Write
                           | QLowEnergyCharacteristic::Notify);
    pairData.setValue(QByteArrayLiteral("IDLE"));

    QLowEnergyServiceData serviceData;
    serviceData.setType(QLowEnergyServiceData::ServiceTypePrimary);
    serviceData.setUuid(kServiceUuid);
    serviceData.addCharacteristic(pairData);

    m_peripheral = QLowEnergyController::createPeripheral(this);
    m_service = m_peripheral->addService(serviceData, this);
    connect(m_service, &QLowEnergyService::characteristicWritten, this,
            [this](const QLowEnergyCharacteristic &,
                   const QByteArray &value) {
                const QStringList parts =
                    QString::fromUtf8(value).trimmed().split('\t');
                if (parts.size() >= 3
                    && parts[0] == QStringLiteral("REQ")
                    && m_pendingName.isEmpty()) {
                    m_pendingName = parts[1];
                    m_pendingKind = parts[2];
                    emit pendingChanged();
                    m_timeout.start(kTimeoutMs);
                }
            });

    QLowEnergyAdvertisingData advertising;
    advertising.setDiscoverability(
        QLowEnergyAdvertisingData::DiscoverabilityGeneral);
    advertising.setIncludePowerLevel(true);
    advertising.setLocalName(QStringLiteral("Colai-") + m_myName);
    advertising.setServices({kServiceUuid});
    QLowEnergyAdvertisingParameters parameters;
    m_peripheral->startAdvertising(parameters, advertising, advertising);
}

void Bluetooth::startScan()
{
    if (!m_agent) {
        m_agent = new QBluetoothDeviceDiscoveryAgent(this);
        m_agent->setLowEnergyDiscoveryTimeout(10000);
        connect(m_agent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered,
                this, [this](const QBluetoothDeviceInfo &info) {
                    if (!info.serviceUuids().contains(kServiceUuid))
                        return;
                    QString name = info.name();
                    if (name.startsWith(QStringLiteral("Colai-")))
                        name = name.mid(6);
                    if (name.isEmpty() || name == m_myName)
                        return;
                    const QString address =
                        info.address().isNull()
                            ? info.deviceUuid().toString()
                            : info.address().toString();
                    Peer *found = nullptr;
                    for (Peer &peer : m_peers)
                        if (peer.address == address)
                            found = &peer;
                    if (!found) {
                        m_peers.append(Peer{});
                        found = &m_peers.last();
                    }
                    found->name = name;
                    found->kind = QStringLiteral("Celular");
                    found->address = address;
                    found->distanceM = distanceFromRssi(info.rssi());
                    found->lastSeen = QDateTime::currentMSecsSinceEpoch();
                    found->info = info;
                    emit peersChanged();
                });
    }
    if (!m_agent->isActive())
        m_agent->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
}

QVariantList Bluetooth::peers() const
{
    QVariantList result;
    for (const Peer &peer : m_peers) {
        const int angle = int(qHash(peer.address) % 360);
        result.append(QVariantMap{
            {QStringLiteral("name"), peer.name},
            {QStringLiteral("kind"), peer.kind},
            {QStringLiteral("address"), peer.address},
            {QStringLiteral("angleDeg"), angle},
            {QStringLiteral("distanceM"), peer.distanceM},
            {QStringLiteral("via"), QStringLiteral("bluetooth")},
        });
    }
    return result;
}

void Bluetooth::requestPairing(const QString &address,
                               const QString &deviceName,
                               const QString &deviceKind)
{
    if (m_central)
        return;
    const Peer *target = nullptr;
    for (const Peer &peer : m_peers)
        if (peer.address == address)
            target = &peer;
    if (!target) {
        emit pairingFailed(deviceName);
        return;
    }
    m_targetName = deviceName;
    m_targetKind = deviceKind;
    m_central = QLowEnergyController::createCentral(target->info, this);
    connect(m_central, &QLowEnergyController::connected, this, [this] {
        m_central->discoverServices();
    });
    connect(m_central, &QLowEnergyController::serviceDiscovered, this,
            [this](const QBluetoothUuid &uuid) {
                if (uuid != kServiceUuid)
                    return;
                m_remoteService = m_central->createServiceObject(
                    kServiceUuid, this);
                if (!m_remoteService)
                    return;
                connect(m_remoteService,
                        &QLowEnergyService::stateChanged, this,
                        [this](QLowEnergyService::ServiceState state) {
                            if (state
                                != QLowEnergyService::RemoteServiceDiscovered)
                                return;
                            const QLowEnergyCharacteristic pair =
                                m_remoteService->characteristic(kPairUuid);
                            const QLowEnergyDescriptor notify =
                                pair.descriptor(QBluetoothUuid::
                                                    DescriptorType::
                                                        ClientCharacteristicConfiguration);
                            if (notify.isValid())
                                m_remoteService->writeDescriptor(
                                    notify, QByteArray::fromHex("0100"));
                            const QString msg =
                                QStringLiteral("REQ\t%1\t%2")
                                    .arg(m_myName, m_myKind);
                            m_remoteService->writeCharacteristic(
                                pair, msg.toUtf8());
                        });
                connect(m_remoteService,
                        &QLowEnergyService::characteristicChanged, this,
                        [this](const QLowEnergyCharacteristic &,
                               const QByteArray &value) {
                            const QString reply =
                                QString::fromUtf8(value).trimmed();
                            const QString name = m_targetName;
                            const QString kind = m_targetKind;
                            m_timeout.stop();
                            setWaiting(false);
                            m_central->disconnectFromDevice();
                            if (reply == QStringLiteral("ACCEPT"))
                                emit pairingAccepted(name, kind);
                            else
                                emit pairingDeclined(name);
                        });
                m_remoteService->discoverDetails();
            });
    connect(m_central, &QLowEnergyController::disconnected, this, [this] {
        m_central->deleteLater();
        m_central = nullptr;
        m_remoteService = nullptr;
    });
    connect(m_central, &QLowEnergyController::errorOccurred, this,
            [this](QLowEnergyController::Error) {
                m_timeout.stop();
                setWaiting(false);
                emit pairingFailed(m_targetName);
            });
    setWaiting(true);
    m_timeout.start(kTimeoutMs);
    m_central->connectToDevice();
}

void Bluetooth::answerRequest(bool accept)
{
    if (!m_service || m_pendingName.isEmpty())
        return;
    const QString name = m_pendingName;
    const QString kind = m_pendingKind;
    const QLowEnergyCharacteristic pair =
        m_service->characteristic(kPairUuid);
    m_service->writeCharacteristic(
        pair, accept ? QByteArrayLiteral("ACCEPT")
                     : QByteArrayLiteral("DECLINE"));
    m_pendingName.clear();
    m_pendingKind.clear();
    m_timeout.stop();
    emit pendingChanged();
    if (accept)
        emit pairingAccepted(name, kind);
}
#endif
