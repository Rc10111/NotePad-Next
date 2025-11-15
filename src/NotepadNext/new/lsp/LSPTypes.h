#ifndef LSPTYPES_H
#define LSPTYPES_H

#include <QString>
#include <QList>
#include <QJsonObject>

namespace LSP {

struct Position {
    int line;
    int character;

    QJsonObject toJson() const {
        return QJsonObject{
            {"line", line},
            {"character", character}
        };
    }
};

struct TextDocumentIdentifier {
    QString uri;

    QJsonObject toJson() const {
        return QJsonObject{
            {"uri", uri}
        };
    }
};

struct TextDocumentItem {
    QString uri;
    QString languageId;
    int version;
    QString text;

    QJsonObject toJson() const {
        return QJsonObject{
            {"uri", uri},
            {"languageId", languageId},
            {"version", version},
            {"text", text}
        };
    }
};

struct CompletionItem {
    QString label;
    QString kind;
    QString detail;
    QString insertText;
    QJsonObject documentation;

    static CompletionItem fromJson(const QJsonObject& json);
};

struct PublishDiagnosticsParams {
    QString uri;
    QList<QJsonObject> diagnostics;
};

} // namespace LSP

#endif
