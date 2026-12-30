#include "updater.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>
#include <QVersionNumber>

namespace {
const char *kLatestReleaseUrl =
    "https://api.github.com/repos/Yoseph-code/colai/releases/latest";
}

Updater::Updater(QObject *parent) : QObject(parent) {}

QString Updater::currentVersion() const
{
    return QCoreApplication::applicationVersion();
}

void Updater::check()
{
    QNetworkRequest req{QUrl(QLatin1String(kLatestReleaseUrl))};
    req.setHeader(QNetworkRequest::UserAgentHeader, "Colai-Updater");
    QNetworkReply *reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError)
            return; // sem internet/sem release: silêncio, tenta na próxima abertura
        const QJsonObject obj =
            QJsonDocument::fromJson(reply->readAll()).object();
        QString tag = obj.value("tag_name").toString();
        if (tag.startsWith('v'))
            tag.remove(0, 1);
        const auto latest = QVersionNumber::fromString(tag);
        const auto current = QVersionNumber::fromString(currentVersion());
        if (latest.isNull() || latest <= current)
            return;
        for (const QJsonValue &asset : obj.value("assets").toArray()) {
            const QJsonObject a = asset.toObject();
            if (a.value("name").toString().endsWith("-setup.exe")) {
                m_downloadUrl = a.value("browser_download_url").toString();
                break;
            }
        }
        if (m_downloadUrl.isEmpty())
            return;
        m_latestVersion = tag;
        m_updateAvailable = true;
        emit changed();
    });
}

void Updater::downloadAndInstall()
{
    if (m_downloadUrl.isEmpty() || m_busy)
        return;
    m_busy = true;
    emit changed();
    QNetworkRequest req{QUrl(m_downloadUrl)};
    req.setHeader(QNetworkRequest::UserAgentHeader, "Colai-Updater");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_busy = false;
        emit changed();
        if (reply->error() != QNetworkReply::NoError) {
            QDesktopServices::openUrl(QUrl(m_downloadUrl));
            return;
        }
        const QString path = QDir(QStandardPaths::writableLocation(
                                      QStandardPaths::TempLocation))
                                 .filePath("colai-setup.exe");
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            QDesktopServices::openUrl(QUrl(m_downloadUrl));
            return;
        }
        file.write(reply->readAll());
        file.close();
        // Abre o instalador e fecha o app para ele atualizar por cima.
        QProcess::startDetached(path, {});
        QCoreApplication::quit();
    });
}
