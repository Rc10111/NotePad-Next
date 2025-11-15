#ifndef LSPMANAGER_H
#define LSPMANAGER_H

#include <QObject>
#include <QMap>
#include <QString>
#include "LSPClient.h"

class LSPManager : public QObject
{
    Q_OBJECT

public:
    static LSPManager& instance();

    void registerLanguageServer(const QString& languageId, const QString& serverPath, const QStringList& serverArgs = QStringList());
    void documentOpened(const QString& filePath, const QString& languageId, const QString& content);
    void documentChanged(const QString& filePath, const QString& content);
    void documentClosed(const QString& filePath);

    void requestCompletion(const QString& filePath, int line, int character, int requestId);

    bool hasServerForLanguage(const QString& languageId) const;

private:
    LSPManager(QObject* parent = nullptr);

    QString filePathToUri(const QString& filePath);
    QString getLanguageIdFromExtension(const QString& filePath);
    LSPClient* getClientForFile(const QString& filePath);

    QMap<QString, LSPClient*> m_servers; // languageId -> client
    QMap<QString, QString> m_documentLanguages; // filePath -> languageId
    QMap<QString, int> m_documentVersions; // filePath -> version

    static const QMap<QString, QString> m_languageMapping;
};

#endif
