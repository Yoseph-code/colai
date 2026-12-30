#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

// Conexão direta entre aparelhos com autorização obrigatória:
// quem quer conectar envia uma solicitação; o outro aparelho
// mostra "X quer se conectar" e só conecta se a pessoa aceitar.
// Sem aceite, nada é salvo e nenhum chat é aberto.
class Link : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool waitingReply READ waitingReply NOTIFY waitingChanged)
    Q_PROPERTY(QString pendingName READ pendingName NOTIFY pendingChanged)
    Q_PROPERTY(QString pendingKind READ pendingKind NOTIFY pendingChanged)

public:
    explicit Link(QObject *parent = nullptr);

    bool waitingReply() const { return m_waiting; }
    QString pendingName() const { return m_pendingName; }
    QString pendingKind() const { return m_pendingKind; }

    void setIdentity(const QString &name, const QString &kind);
    void start();

    // Solicita conexão ao aparelho no endereço dado.
    Q_INVOKABLE void requestConnection(const QString &address,
                                       const QString &deviceName,
                                       const QString &deviceKind);
    // Responde à solicitação recebida (aceitar/recusar).
    Q_INVOKABLE void answerRequest(bool accept);

signals:
    void waitingChanged();
    void pendingChanged();
    // O outro lado aceitou: pode salvar a conexão e abrir o chat.
    void connectionAccepted(const QString &deviceName,
                            const QString &deviceKind);
    void connectionDeclined(const QString &deviceName);
    void connectionFailed(const QString &deviceName);
    // Chegou solicitação: a interface pergunta à pessoa.
    void incomingRequest(const QString &deviceName,
                         const QString &deviceKind);

private:
    void onNewConnection();
    void setWaiting(bool waiting);

    QTcpServer m_server;
    QTcpSocket *m_incoming = nullptr;  // solicitação aguardando resposta
    QTcpSocket *m_outgoing = nullptr;  // nossa solicitação aguardando aceite
    QTimer m_timeout;
    QString m_myName;
    QString m_myKind = QStringLiteral("PC");
    QString m_pendingName;
    QString m_pendingKind;
    QString m_targetName;
    QString m_targetKind;
    bool m_waiting = false;
};
