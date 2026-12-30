#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QVariantList>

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

    // Registros de conexões: ao conectar num aparelho, ele fica
    // salvo no SQLite local e o chat com ele é aberto.
    Q_INVOKABLE bool connectDevice(const QString &deviceName,
                                   const QString &kind);
    Q_INVOKABLE bool isConnected(const QString &deviceName);
    // Só os aparelhos já conectados: [{deviceName, kind,
    // lastConnectedAt, lastMessage}]
    Q_INVOKABLE QVariantList connections();
    Q_INVOKABLE bool sendMessage(const QString &deviceName,
                                 const QString &body);
    // Mensagens salvas com o aparelho: [{fromMe, body, createdAt}]
    Q_INVOKABLE QVariantList messagesFor(const QString &deviceName);

    // Anexos (arquivo, imagem, áudio): o conteúdo é copiado para a
    // pasta local do app (files/<aparelho>/) e registrado no SQLite,
    // para poder ser reconsultado depois neste aparelho. O outro
    // aparelho faz o mesmo ao receber.
    Q_INVOKABLE bool sendAttachment(const QString &deviceName,
                                    const QString &sourcePath,
                                    const QString &type);
    Q_INVOKABLE QString filesDir() const;
    // Caminho temporário para gravar um áudio antes de enviar.
    Q_INVOKABLE QString newRecordingPath() const;

signals:
    void accountChanged();

private:
    // Auth no servidor (cadastro/login/sessão). Retorna "" ou erro.
    // O servidor só cuida da conta; mensagens/arquivos vão direto
    // entre aparelhos. URL via COLAI_AUTH_URL.
    QString serverAuth(const QString &path, const QString &name,
                       const QString &email, const QString &password,
                       QString &outName);
    bool openDatabase();
    void loadExistingAccount();
    // Cofre: chave-mestra aleatória trancada pela senha (PBKDF2).
    // Mensagens e anexos só são gravados cifrados (ChaCha20+HMAC).
    bool createVault(const QString &password);
    bool unlockVault(const QString &password);
    QByteArray encryptBlob(const QByteArray &plain) const;
    QByteArray decryptBlob(const QByteArray &blob) const;
    QString encryptText(const QString &plain) const;
    QString decryptText(const QString &stored) const;
    QString decryptedTempPath(const QString &encPath,
                              const QString &fileName) const;
    QByteArray m_masterKey; // só em memória, após login

    QString m_dbPath;
    bool m_hasAccount = false;
    QString m_name;
    QString m_email;
};
