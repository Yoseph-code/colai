#include "accountstore.h"
#include "crypto.h"

#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QTimer>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QUrl>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

namespace {
constexpr int kPbkdf2Iterations = 210000;
constexpr int kSaltBytes = 16;
constexpr int kHashBytes = 32;
const QString kConnection = QStringLiteral("colai-account");

QByteArray hashPassword(const QString &password, const QByteArray &salt)
{
    return QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256, password.toUtf8(), salt,
        kPbkdf2Iterations, kHashBytes);
}

QByteArray randomBytes(int n)
{
    QByteArray out(n, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(
        reinterpret_cast<quint32 *>(out.data()),
        out.size() / int(sizeof(quint32)));
    return out;
}

QByteArray hmacSha256(const QByteArray &key, const QByteArray &data)
{
    QMessageAuthenticationCode mac(QCryptographicHash::Sha256);
    mac.setKey(key);
    mac.addData(data);
    return mac.result();
}

// Chaves separadas de cifra/autenticação a partir da chave-mestra.
QByteArray subKey(const QByteArray &master, const char *label)
{
    return hmacSha256(master, QByteArray(label));
}

bool constantTimeEquals(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    quint8 diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= quint8(a[i]) ^ quint8(b[i]);
    return diff == 0;
}
} // namespace

AccountStore::AccountStore(QObject *parent)
    : QObject(parent)
{
    const QString dir =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    m_dbPath = dir + QStringLiteral("/colai.db");
    if (openDatabase())
        loadExistingAccount();
}

bool AccountStore::openDatabase()
{
    QSqlDatabase db = QSqlDatabase::contains(kConnection)
        ? QSqlDatabase::database(kConnection)
        : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnection);
    db.setDatabaseName(m_dbPath);
    if (!db.isOpen() && !db.open())
        return false;

    QSqlQuery query(db);
    const bool accountOk = query.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS account ("
        "  id INTEGER PRIMARY KEY CHECK (id = 1),"
        "  name TEXT NOT NULL,"
        "  email TEXT NOT NULL,"
        "  password_hash BLOB NOT NULL,"
        "  salt BLOB NOT NULL,"
        "  created_at TEXT NOT NULL DEFAULT (datetime('now'))"
        ")"));
    const bool connectionsOk = query.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS connections ("
        "  device_name TEXT PRIMARY KEY,"
        "  kind TEXT NOT NULL,"
        "  first_connected_at TEXT NOT NULL DEFAULT (datetime('now')),"
        "  last_connected_at TEXT NOT NULL DEFAULT (datetime('now'))"
        ")"));
    const bool messagesOk = query.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS messages ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  device_name TEXT NOT NULL,"
        "  from_me INTEGER NOT NULL,"
        "  body TEXT NOT NULL,"
        "  created_at TEXT NOT NULL DEFAULT (datetime('now'))"
        ")"));
    query.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS vault ("
        "  id INTEGER PRIMARY KEY CHECK (id = 1),"
        "  salt BLOB NOT NULL,"
        "  wrapped_key BLOB NOT NULL"
        ")"));
    // Colunas de anexo (migração para bancos criados antes delas).
    const QStringList columns = {
        QStringLiteral("type TEXT NOT NULL DEFAULT 'text'"),
        QStringLiteral("file_path TEXT"),
        QStringLiteral("file_name TEXT"),
        QStringLiteral("file_size INTEGER NOT NULL DEFAULT 0"),
    };
    for (const QString &column : columns)
        query.exec(QStringLiteral("ALTER TABLE messages ADD COLUMN ") + column);
    return accountOk && connectionsOk && messagesOk;
}

void AccountStore::loadExistingAccount()
{
    QSqlQuery query(QSqlDatabase::database(kConnection));
    if (query.exec(QStringLiteral("SELECT name, email FROM account WHERE id = 1"))
        && query.next()) {
        m_hasAccount = true;
        m_name = query.value(0).toString();
        m_email = query.value(1).toString();
    }
}


bool AccountStore::createVault(const QString &password)
{
    m_masterKey = randomBytes(32);
    const QByteArray salt = randomBytes(kSaltBytes);
    const QByteArray kek = hashPassword(password, salt);
    const QByteArray wrapped = [&] {
        // encryptBlob usa m_masterKey; aqui trancamos com a KEK da senha.
        const QByteArray nonce = randomBytes(12);
        const std::string ct = colai::crypto::chacha20(
            subKey(kek, "colai-enc").toStdString(), nonce.toStdString(),
            m_masterKey.toStdString());
        const QByteArray body = nonce + QByteArray::fromStdString(ct);
        return body + hmacSha256(subKey(kek, "colai-mac"), body);
    }();
    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO vault (id, salt, wrapped_key) "
        "VALUES (1, :salt, :wrapped)"));
    query.bindValue(QStringLiteral(":salt"), salt);
    query.bindValue(QStringLiteral(":wrapped"), wrapped);
    return query.exec();
}

bool AccountStore::unlockVault(const QString &password)
{
    QSqlQuery query(QSqlDatabase::database(kConnection));
    if (!query.exec(QStringLiteral(
            "SELECT salt, wrapped_key FROM vault WHERE id = 1"))
        || !query.next())
        return createVault(password); // conta antiga, sem cofre ainda
    const QByteArray salt = query.value(0).toByteArray();
    const QByteArray wrapped = query.value(1).toByteArray();
    if (wrapped.size() < 12 + 32)
        return false;
    const QByteArray kek = hashPassword(password, salt);
    const QByteArray body = wrapped.left(wrapped.size() - 32);
    const QByteArray tag = wrapped.right(32);
    if (!constantTimeEquals(hmacSha256(subKey(kek, "colai-mac"), body), tag))
        return false;
    const std::string plain = colai::crypto::chacha20(
        subKey(kek, "colai-enc").toStdString(),
        body.left(12).toStdString(), body.mid(12).toStdString());
    m_masterKey = QByteArray::fromStdString(plain);
    return m_masterKey.size() == 32;
}

QByteArray AccountStore::encryptBlob(const QByteArray &plain) const
{
    const QByteArray nonce = randomBytes(12);
    const std::string ct = colai::crypto::chacha20(
        subKey(m_masterKey, "colai-enc").toStdString(),
        nonce.toStdString(), plain.toStdString());
    const QByteArray body = nonce + QByteArray::fromStdString(ct);
    return body + hmacSha256(subKey(m_masterKey, "colai-mac"), body);
}

QByteArray AccountStore::decryptBlob(const QByteArray &blob) const
{
    if (blob.size() < 12 + 32 || m_masterKey.isEmpty())
        return {};
    const QByteArray body = blob.left(blob.size() - 32);
    if (!constantTimeEquals(
            hmacSha256(subKey(m_masterKey, "colai-mac"), body),
            blob.right(32)))
        return {};
    return QByteArray::fromStdString(colai::crypto::chacha20(
        subKey(m_masterKey, "colai-enc").toStdString(),
        body.left(12).toStdString(), body.mid(12).toStdString()));
}

QString AccountStore::encryptText(const QString &plain) const
{
    if (m_masterKey.isEmpty())
        return plain;
    return QStringLiteral("enc1:")
        + QString::fromLatin1(encryptBlob(plain.toUtf8()).toBase64());
}

QString AccountStore::decryptText(const QString &stored) const
{
    if (!stored.startsWith(QStringLiteral("enc1:")))
        return stored; // mensagem antiga, ainda em texto puro
    const QByteArray plain = decryptBlob(
        QByteArray::fromBase64(stored.mid(5).toLatin1()));
    return plain.isEmpty() ? QStringLiteral("🔒 (sem a chave)")
                           : QString::fromUtf8(plain);
}

QString AccountStore::decryptedTempPath(const QString &encPath,
                                        const QString &fileName) const
{
    if (!encPath.endsWith(QStringLiteral(".enc")))
        return encPath;
    QFile in(encPath);
    if (!in.open(QIODevice::ReadOnly))
        return encPath;
    const QByteArray plain = decryptBlob(in.readAll());
    if (plain.isEmpty())
        return encPath;
    const QString dir = QStandardPaths::writableLocation(
                            QStandardPaths::TempLocation)
        + QStringLiteral("/colai-view");
    QDir().mkpath(dir);
    const QString out = dir + QStringLiteral("/") + fileName;
    QFile file(out);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(plain);
        file.close();
        return out;
    }
    return encPath;
}


QString AccountStore::serverAuth(const QString &path, const QString &name,
                                 const QString &email,
                                 const QString &password, QString &outName)
{
    const QString base = qEnvironmentVariable(
        "COLAI_AUTH_URL", QStringLiteral("http://127.0.0.1:8080"));
    QNetworkAccessManager manager;
    QNetworkRequest request(QUrl(base + path));
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/json"));
    QJsonObject body{{QStringLiteral("email"), email},
                     {QStringLiteral("password"), password}};
    if (!name.isEmpty())
        body.insert(QStringLiteral("name"), name);
    QNetworkReply *reply = manager.post(
        request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    timeout.start(10000);
    loop.exec();
    if (!reply->isFinished()) {
        reply->abort();
        reply->deleteLater();
        return QStringLiteral(
            "Servidor de contas não respondeu. Confira sua internet.");
    }
    const QByteArray data = reply->readAll();
    const int status = reply->attribute(
        QNetworkRequest::HttpStatusCodeAttribute).toInt();
    reply->deleteLater();
    const QJsonObject json = QJsonDocument::fromJson(data).object();
    if (status < 200 || status >= 300) {
        const QString error = json.value(QStringLiteral("error")).toString();
        return error.isEmpty()
            ? QStringLiteral("Servidor de contas indisponível (%1).")
                  .arg(status)
            : error;
    }
    outName = json.value(QStringLiteral("name")).toString();
    QSettings settings;
    settings.setValue(QStringLiteral("auth/token"),
                      json.value(QStringLiteral("token")).toString());
    settings.setValue(QStringLiteral("auth/email"), email);
    return QString();
}

QString AccountStore::registerAccount(const QString &name,
                                      const QString &email,
                                      const QString &password)
{
    const QString cleanName = name.trimmed();
    const QString cleanEmail = email.trimmed().toLower();
    if (cleanName.size() < 2)
        return QStringLiteral("Digite seu nome.");
    if (password.size() < 8)
        return QStringLiteral("A senha precisa ter pelo menos 8 caracteres.");
    if (!openDatabase())
        return QStringLiteral("Não consegui abrir o banco de dados local.");

    QString serverName;
    const QString serverError = serverAuth(
        QStringLiteral("/auth/register"), cleanName, cleanEmail,
        password, serverName);
    if (!serverError.isEmpty())
        return serverError;
    if (m_hasAccount && m_email == cleanEmail) {
        if (!unlockVault(password))
            return QStringLiteral("Não consegui destrancar o cofre local.");
        m_name = serverName.isEmpty() ? cleanName : serverName;
        emit accountChanged();
        return QString();
    }

    QByteArray salt(kSaltBytes, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(
        reinterpret_cast<quint32 *>(salt.data()),
        salt.size() / int(sizeof(quint32)));
    const QByteArray hash = hashPassword(password, salt);

    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "INSERT INTO account (id, name, email, password_hash, salt) "
        "VALUES (1, :name, :email, :hash, :salt)"));
    query.bindValue(QStringLiteral(":name"), cleanName);
    query.bindValue(QStringLiteral(":email"), cleanEmail);
    query.bindValue(QStringLiteral(":hash"), hash);
    query.bindValue(QStringLiteral(":salt"), salt);
    if (!query.exec())
        return QStringLiteral("Não consegui salvar a conta neste aparelho.");

    if (!createVault(password))
        return QStringLiteral("Não consegui criar o cofre de criptografia.");
    m_hasAccount = true;
    m_name = cleanName;
    m_email = cleanEmail;
    emit accountChanged();
    return QString();
}

QString AccountStore::login(const QString &email, const QString &password)
{
    const QString cleanEmail = email.trimmed().toLower();
    if (!openDatabase())
        return QStringLiteral("Não consegui abrir o banco de dados local.");

    QString serverName;
    const QString serverError = serverAuth(
        QStringLiteral("/auth/login"), QString(), cleanEmail,
        password, serverName);
    if (!serverError.isEmpty())
        return serverError;

    // Conta validada no servidor. Localmente fica só o cofre
    // criptografado deste aparelho, trancado pela mesma senha.
    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "SELECT email FROM account WHERE id = 1"));
    const bool localExists = query.exec() && query.next()
        && query.value(0).toString() == cleanEmail;
    if (!localExists) {
        QByteArray salt = randomBytes(kSaltBytes);
        QSqlQuery insert(QSqlDatabase::database(kConnection));
        insert.prepare(QStringLiteral(
            "INSERT OR REPLACE INTO account "
            "(id, name, email, password_hash, salt) "
            "VALUES (1, :name, :email, :hash, :salt)"));
        insert.bindValue(QStringLiteral(":name"), serverName);
        insert.bindValue(QStringLiteral(":email"), cleanEmail);
        insert.bindValue(QStringLiteral(":hash"),
                         hashPassword(password, salt));
        insert.bindValue(QStringLiteral(":salt"), salt);
        if (!insert.exec() || !createVault(password))
            return QStringLiteral("Não consegui preparar este aparelho.");
    } else if (!unlockVault(password)) {
        return QStringLiteral("Não consegui destrancar o cofre local.");
    }
    m_hasAccount = true;
    m_name = serverName;
    m_email = cleanEmail;
    emit accountChanged();
    return QString();
}

bool AccountStore::connectDevice(const QString &deviceName, const QString &kind)
{
    if (!openDatabase())
        return false;
    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "INSERT INTO connections (device_name, kind) VALUES (:name, :kind) "
        "ON CONFLICT(device_name) DO UPDATE SET "
        "  kind = excluded.kind, last_connected_at = datetime('now')"));
    query.bindValue(QStringLiteral(":name"), deviceName);
    query.bindValue(QStringLiteral(":kind"), kind);
    return query.exec();
}

bool AccountStore::isConnected(const QString &deviceName)
{
    if (!openDatabase())
        return false;
    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "SELECT 1 FROM connections WHERE device_name = :name"));
    query.bindValue(QStringLiteral(":name"), deviceName);
    return query.exec() && query.next();
}

bool AccountStore::sendMessage(const QString &deviceName, const QString &body)
{
    if (body.trimmed().isEmpty() || !openDatabase())
        return false;
    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "INSERT INTO messages (device_name, from_me, body) "
        "VALUES (:name, 1, :body)"));
    query.bindValue(QStringLiteral(":name"), deviceName);
    query.bindValue(QStringLiteral(":body"), encryptText(body.trimmed()));
    return query.exec();
}

QVariantList AccountStore::messagesFor(const QString &deviceName)
{
    QVariantList result;
    if (!openDatabase())
        return result;
    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "SELECT from_me, body, created_at, type, file_path, file_name, "
        "file_size FROM messages "
        "WHERE device_name = :name ORDER BY id"));
    query.bindValue(QStringLiteral(":name"), deviceName);
    if (!query.exec())
        return result;
    while (query.next()) {
        result.append(QVariantMap{
            {QStringLiteral("fromMe"), query.value(0).toBool()},
            {QStringLiteral("body"), decryptText(query.value(1).toString())},
            {QStringLiteral("createdAt"), query.value(2).toString()},
            {QStringLiteral("type"), query.value(3).toString()},
            {QStringLiteral("filePath"),
             decryptedTempPath(query.value(4).toString(),
                               query.value(5).toString())},
            {QStringLiteral("fileName"), query.value(5).toString()},
            {QStringLiteral("fileSize"), query.value(6).toLongLong()},
        });
    }
    return result;
}

QString AccountStore::filesDir() const
{
    const QString dir = QStandardPaths::writableLocation(
                            QStandardPaths::AppDataLocation)
        + QStringLiteral("/files");
    QDir().mkpath(dir);
    return dir;
}

QString AccountStore::newRecordingPath() const
{
    return filesDir() + QStringLiteral("/gravacao-")
        + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-hhmmss"))
        + QStringLiteral(".m4a");
}

bool AccountStore::sendAttachment(const QString &deviceName,
                                  const QString &sourcePath,
                                  const QString &type)
{
    if (!openDatabase())
        return false;
    const QString localSource = QUrl(sourcePath).isLocalFile()
        ? QUrl(sourcePath).toLocalFile()
        : sourcePath;
    const QFileInfo info(localSource);
    if (!info.exists() || !info.isFile())
        return false;

    // Pasta por aparelho: tudo que foi trocado com ele fica junto
    // e pode ser reconsultado depois.
    QString safeDevice = deviceName;
    safeDevice.replace(QRegularExpression(QStringLiteral("[^\\w\\- ]")),
                       QStringLiteral("_"));
    const QString deviceDir = filesDir() + QStringLiteral("/") + safeDevice;
    QDir().mkpath(deviceDir);

    QString destName = info.fileName();
    QString destPath = deviceDir + QStringLiteral("/") + destName
        + QStringLiteral(".enc");
    for (int n = 1; QFile::exists(destPath); ++n) {
        destName = info.completeBaseName() + QStringLiteral(" (")
            + QString::number(n) + QStringLiteral(").") + info.suffix();
        destPath = deviceDir + QStringLiteral("/") + destName
            + QStringLiteral(".enc");
    }
    if (m_masterKey.isEmpty())
        return false;
    QFile in(localSource);
    if (!in.open(QIODevice::ReadOnly))
        return false;
    const QByteArray plain = in.readAll();
    in.close();
    QFile out(destPath);
    if (!out.open(QIODevice::WriteOnly)
        || out.write(encryptBlob(plain)) < 0)
        return false;
    out.close();
    // Áudio gravado: apaga o temporário em texto puro.
    if (type == QStringLiteral("audio"))
        QFile::remove(localSource);

    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "INSERT INTO messages (device_name, from_me, body, type, "
        "file_path, file_name, file_size) "
        "VALUES (:name, 1, '', :type, :path, :file, :size)"));
    query.bindValue(QStringLiteral(":name"), deviceName);
    query.bindValue(QStringLiteral(":type"), type);
    query.bindValue(QStringLiteral(":path"), destPath);
    query.bindValue(QStringLiteral(":file"), destName);
    query.bindValue(QStringLiteral(":size"), info.size());
    return query.exec();
}

QVariantList AccountStore::connections()
{
    QVariantList result;
    if (!openDatabase())
        return result;
    QSqlQuery query(QSqlDatabase::database(kConnection));
    if (!query.exec(QStringLiteral(
            "SELECT c.device_name, c.kind, c.last_connected_at, "
            "  (SELECT CASE WHEN m.type = 'text' THEN m.body "
            "               ELSE m.file_name END "
            "   FROM messages m WHERE m.device_name = c.device_name "
            "   ORDER BY m.id DESC LIMIT 1) "
            "FROM connections c ORDER BY c.last_connected_at DESC")))
        return result;
    while (query.next()) {
        result.append(QVariantMap{
            {QStringLiteral("deviceName"), query.value(0).toString()},
            {QStringLiteral("kind"), query.value(1).toString()},
            {QStringLiteral("lastConnectedAt"), query.value(2).toString()},
            {QStringLiteral("lastMessage"),
             decryptText(query.value(3).toString())},
        });
    }
    return result;
}
