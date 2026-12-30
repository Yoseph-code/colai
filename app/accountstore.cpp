#include "accountstore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QPasswordDigestor>
#include <QRandomGenerator>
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
    return query.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS account ("
        "  id INTEGER PRIMARY KEY CHECK (id = 1),"
        "  name TEXT NOT NULL,"
        "  email TEXT NOT NULL,"
        "  password_hash BLOB NOT NULL,"
        "  salt BLOB NOT NULL,"
        "  created_at TEXT NOT NULL DEFAULT (datetime('now'))"
        ")"));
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

    if (m_hasAccount) {
        return m_email == cleanEmail
            ? QStringLiteral("Esta conta já existe neste aparelho. Use Entrar.")
            : QStringLiteral("Já existe uma conta neste aparelho (%1). "
                             "Entre com ela para continuar.").arg(m_email);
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

    QSqlQuery query(QSqlDatabase::database(kConnection));
    query.prepare(QStringLiteral(
        "SELECT name, email, password_hash, salt FROM account WHERE id = 1"));
    if (!query.exec() || !query.next())
        return QStringLiteral("Ainda não há conta neste aparelho. Crie a sua primeiro.");

    const QString storedEmail = query.value(1).toString();
    const QByteArray storedHash = query.value(2).toByteArray();
    const QByteArray salt = query.value(3).toByteArray();
    if (storedEmail != cleanEmail
        || !constantTimeEquals(hashPassword(password, salt), storedHash))
        return QStringLiteral("E-mail ou senha incorretos.");

    m_hasAccount = true;
    m_name = query.value(0).toString();
    m_email = storedEmail;
    emit accountChanged();
    return QString();
}
