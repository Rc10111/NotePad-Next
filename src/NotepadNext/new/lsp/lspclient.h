#ifndef LSPCLIENT_H
#define LSPCLIENT_H

#include <QObject>
#include <QProcess>
#include <QJsonRpc>
#include "LSPTypes.h"

class LSPClient : public QObject
{
    Q_OBJECT

public:
    explicit LSPClient(const QString& serverPath, const QStringList& serverArgs, QObject* parent = nullptr);
    ~LSPClient();

    bool initialize(const QString& rootUri);
    void shutdown();

    void didOpenTextDocument(const QString& uri, const QString& languageId, const QString& text, int version);
    void didChangeTextDocument(const QString& uri, const QString& text, int version);
    void didCloseTextDocument(const QString& uri);

    void requestCompletion(const QString& uri, const LSP::Position& position, int requestId);
    void requestSignatureHelp(const QString& uri, const LSP::Position& position, int requestId);
    void requestDefinition(const QString& uri, const LSP::Position& position, int requestId);

    bool isRunning() const;
    QString getLanguageId() const;

signals:
    void initialized();
    void completionResponse(int requestId, const QList<LSP::CompletionItem>& items);
    void diagnosticsPublished(const LSP::PublishDiagnosticsParams& diagnostics);
    void errorOccurred(const QString& error);
    void serverExited(int exitCode);

private slots:
    void onProcessReadyRead();
    void onProcessError(QProcess::ProcessError error);
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    void sendMessage(const QJsonObject& message);
    void processMessage(const QByteArray& message);
    void handleResponse(const QJsonObject& response);
    void handleNotification(const QJsonObject& notification);

    QProcess* m_process;
    QString m_serverPath;
    QStringList m_serverArgs;
    QString m_rootUri;

    int m_messageId;
    bool m_initialized;

    QHash<int, QString> m_pendingRequests;
    QByteArray m_buffer;
};

#endif
