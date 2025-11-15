#include "LSPManager.h"
#include <QFileInfo>
#include <QDir>

LSPManager& LSPManager::instance()
{
    static LSPManager instance;
    return instance;
}

LSPManager::LSPManager(QObject* parent) : QObject(parent)
{
    // 预配置常用语言的服务器
    registerLanguageServer("cpp", "clangd", {"--background-index"});
    registerLanguageServer("java", "java", {
                                               "-jar",
                                               "/path/to/eclipse.jdt.ls/plugins/org.eclipse.equinox.launcher.jar",
                                               "-configuration", "/path/to/eclipse.jdt.ls/config_linux",
                                               "-data", "/tmp/jdt_workspace"
                                           });
}

void LSPManager::registerLanguageServer(const QString& languageId, const QString& serverPath, const QStringList& serverArgs)
{
    if (m_servers.contains(languageId)) {
        delete m_servers[languageId];
    }

    LSPClient* client = new LSPClient(serverPath, serverArgs, this);
    connect(client, &LSPClient::completionResponse, this, [this](int requestId, const QList<LSP::CompletionItem>& items) {
        // 转发补全响应
        emit completionResponse(requestId, items);
    });

    m_servers[languageId] = client;

    // 初始化服务器
    client->initialize("file://" + QDir::currentPath());
}

void LSPManager::documentOpened(const QString& filePath, const QString& languageId, const QString& content)
{
    QString lang = languageId.isEmpty() ? getLanguageIdFromExtension(filePath) : languageId;

    if (LSPClient* client = getClientForFile(filePath)) {
        m_documentLanguages[filePath] = lang;
        m_documentVersions[filePath] = 1;

        client->didOpenTextDocument(filePathToUri(filePath), lang, content, 1);
    }
}

void LSPManager::requestCompletion(const QString& filePath, int line, int character, int requestId)
{
    if (LSPClient* client = getClientForFile(filePath)) {
        LSP::Position pos{line, character};
        client->requestCompletion(filePathToUri(filePath), pos, requestId);
    }
}

QString LSPManager::filePathToUri(const QString& filePath)
{
    return "file://" + QFileInfo(filePath).absoluteFilePath();
}

QString LSPManager::getLanguageIdFromExtension(const QString& filePath)
{
    QFileInfo info(filePath);
    QString ext = info.suffix().toLower();

    static QMap<QString, QString> extensionMap = {
        {"cpp", "cpp"}, {"cc", "cpp"}, {"cxx", "cpp"}, {"h", "cpp"}, {"hpp", "cpp"},
        {"java", "java"},
        {"c", "c"},
        {"py", "python"},
        {"js", "javascript"},
        {"ts", "typescript"}
    };

    return extensionMap.value(ext, "plaintext");
}

LSPClient* LSPManager::getClientForFile(const QString& filePath)
{
    QString languageId = m_documentLanguages.value(filePath);
    if (languageId.isEmpty()) {
        languageId = getLanguageIdFromExtension(filePath);
    }

    return m_servers.value(languageId, nullptr);
}
