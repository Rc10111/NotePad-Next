#include "LSPClient.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>

LSPClient::LSPClient(const QString& serverPath, const QStringList& serverArgs, QObject* parent)
    : QObject(parent)
    , m_process(new QProcess(this))
    , m_serverPath(serverPath)
    , m_serverArgs(serverArgs)
    , m_messageId(0)
    , m_initialized(false)
{
    connect(m_process, &QProcess::readyReadStandardOutput, this, &LSPClient::onProcessReadyRead);
    connect(m_process, &QProcess::errorOccurred, this, &LSPClient::onProcessError);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &LSPClient::onProcessFinished);
}

bool LSPClient::initialize(const QString& rootUri)
{
    if (m_process->state() == QProcess::Running) {
        return true;
    }

    m_rootUri = rootUri;
    m_process->start(m_serverPath, m_serverArgs);

    if (!m_process->waitForStarted(5000)) {
        return false;
    }

    // 发送初始化请求
    QJsonObject initParams = {
        {"processId", QCoreApplication::applicationPid()},
        {"rootUri", rootUri},
        {"capabilities", QJsonObject{
                             {"textDocument", QJsonObject{
                                                  {"completion", QJsonObject{
                                                                     {"completionItem", QJsonObject{
                                                                                            {"snippetSupport", true}
                                                                                        }}
                                                                 }},
                                                  {"signatureHelp", QJsonObject{}},
                                                  {"definition", QJsonObject{}}
                                              }},
                             {"workspace", QJsonObject{}}
                         }},
        {"initializationOptions", QJsonObject()}
    };

    QJsonObject initMessage = {
        {"jsonrpc", "2.0"},
        {"id", ++m_messageId},
        {"method", "initialize"},
        {"params", initParams}
    };

    sendMessage(initMessage);
    m_pendingRequests[m_messageId] = "initialize";

    return true;
}

void LSPClient::didOpenTextDocument(const QString& uri, const QString& languageId, const QString& text, int version)
{
    QJsonObject params = {
        {"textDocument", LSP::TextDocumentItem{uri, languageId, version, text}.toJson()}
    };

    QJsonObject message = {
        {"jsonrpc", "2.0"},
        {"method", "textDocument/didOpen"},
        {"params", params}
    };

    sendMessage(message);
}

void LSPClient::requestCompletion(const QString& uri, const LSP::Position& position, int requestId)
{
    QJsonObject params = {
        {"textDocument", LSP::TextDocumentIdentifier{uri}.toJson()},
        {"position", position.toJson()}
    };

    QJsonObject message = {
        {"jsonrpc", "2.0"},
        {"id", ++m_messageId},
        {"method", "textDocument/completion"},
        {"params", params}
    };

    m_pendingRequests[m_messageId] = "completion";
    sendMessage(message);
}

void LSPClient::sendMessage(const QJsonObject& message)
{
    QJsonDocument doc(message);
    QByteArray data = doc.toJson(QJsonDocument::Compact);
    QByteArray header = "Content-Length: " + QByteArray::number(data.length()) + "\r\n\r\n";

    m_process->write(header);
    m_process->write(data);
}

void LSPClient::onProcessReadyRead()
{
    m_buffer.append(m_process->readAllStandardOutput());

    while (true) {
        // 解析 LSP 消息头
        int headerEnd = m_buffer.indexOf("\r\n\r\n");
        if (headerEnd == -1) break;

        QByteArray header = m_buffer.left(headerEnd);
        int contentLength = -1;

        // 提取 Content-Length
        int lengthIndex = header.indexOf("Content-Length: ");
        if (lengthIndex != -1) {
            int start = lengthIndex + 16;
            int end = header.indexOf("\r\n", start);
            contentLength = header.mid(start, end - start).toInt();
        }

        if (contentLength == -1 || m_buffer.length() < headerEnd + 4 + contentLength) {
            break;
        }

        QByteArray messageData = m_buffer.mid(headerEnd + 4, contentLength);
        m_buffer = m_buffer.mid(headerEnd + 4 + contentLength);

        processMessage(messageData);
    }
}

void LSPClient::processMessage(const QByteArray& messageData)
{
    QJsonDocument doc = QJsonDocument::fromJson(messageData);
    if (doc.isNull()) return;

    QJsonObject message = doc.object();

    if (message.contains("method")) {
        handleNotification(message);
    } else if (message.contains("id")) {
        handleResponse(message);
    }
}

void LSPClient::handleResponse(const QJsonObject& response)
{
    int id = response["id"].toInt();
    QString method = m_pendingRequests.value(id);
    m_pendingRequests.remove(id);

    if (method == "initialize") {
        if (response.contains("result")) {
            m_initialized = true;
            emit initialized();

            // 发送 initialized 通知
            QJsonObject initializedMsg = {
                {"jsonrpc", "2.0"},
                {"method", "initialized"},
                {"params", QJsonObject()}
            };
            sendMessage(initializedMsg);
        }
    } else if (method == "completion") {
        if (response.contains("result")) {
            QList<LSP::CompletionItem> items;
            QJsonValue result = response["result"];

            if (result.isArray()) {
                for (const auto& item : result.toArray()) {
                    items.append(LSP::CompletionItem::fromJson(item.toObject()));
                }
            }

            emit completionResponse(id, items);
        }
    }
}
