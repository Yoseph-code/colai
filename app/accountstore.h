#pragma once

#include <QObject>
#include <QString>

// Conta local do Colaí, salva em SQLite no próprio aparelho
// (pasta de dados do app). Nenhum dado sai do dispositivo e
// não existe servidor central de contas.
//
// A senha nunca é salva em texto puro: guardamos só o hash
// PBKDF2-HMAC-SHA256 com salt aleatório por conta.
class AccountStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasAccount READ hasAccount NOTIFY accountChanged)
    Q_PROPERTY(QString accountName READ accountName NOTIFY accountChanged)
    Q_PROPERTY(QString accountEmail READ accountEmail NOTIFY accountChanged)
    Q_PROPERTY(QString databasePath READ databasePath CONSTANT)

public:
    explicit AccountStore(QObject *parent = nullptr);

    bool hasAccount() const { return m_hasAccount; }
    QString accountName() const { return m_name; }
    QString accountEmail() const { return m_email; }
    QString databasePath() const { return m_dbPath; }

    // Retorna "" em caso de sucesso, ou a mensagem de erro.
    Q_INVOKABLE QString registerAccount(const QString &name,
                                        const QString &email,
                                        const QString &password);
    Q_INVOKABLE QString login(const QString &email,
                              const QString &password);

signals:
    void accountChanged();

private:
    bool openDatabase();
    void loadExistingAccount();

    QString m_dbPath;
    bool m_hasAccount = false;
    QString m_name;
    QString m_email;
};
