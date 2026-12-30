#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

// Update automático: consulta a última release do Colaí no GitHub
// e, havendo versão nova, baixa o instalador e o abre (ele atualiza
// por cima, mantendo conta e chats do SQLite local).
class Updater : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY changed)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY changed)
    Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    explicit Updater(QObject *parent = nullptr);

    bool updateAvailable() const { return m_updateAvailable; }
    QString latestVersion() const { return m_latestVersion; }
    QString currentVersion() const;
    bool busy() const { return m_busy; }

    Q_INVOKABLE void check();
    Q_INVOKABLE void downloadAndInstall();

signals:
    void changed();

private:
    QNetworkAccessManager m_net;
    bool m_updateAvailable = false;
    bool m_busy = false;
    QString m_latestVersion;
    QString m_downloadUrl;
};
