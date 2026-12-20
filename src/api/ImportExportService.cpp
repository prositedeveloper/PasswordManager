#include "ImportExportService.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {
QJsonObject toJson(const PasswordEntry &entry, const CryptoService &crypto) {
    return {
        {"title", entry.title},
        {"username", entry.username},
        {"password", QString::fromLatin1(crypto.encrypt(entry.password.toUtf8()))},
        {"url", entry.url},
        {"notes", entry.notes},
        {"category", entry.category},
        {"status", entry.status},
        {"createdAt", entry.createdAt.toUTC().toString(Qt::ISODateWithMs)},
        {"updatedAt", entry.updatedAt.toUTC().toString(Qt::ISODateWithMs)}
    };
}

PasswordEntry fromJson(const QJsonObject &object, const CryptoService &crypto) {
    PasswordEntry entry;
    entry.title = object.value("title").toString();
    entry.username = object.value("username").toString();
    entry.password = QString::fromUtf8(
        crypto.decrypt(object.value("password").toString().toLatin1()));
    entry.url = object.value("url").toString();
    entry.notes = object.value("notes").toString();
    entry.category = object.value("category").toString();
    entry.status = object.value("status").toString(QStringLiteral("Активен"));
    entry.createdAt = QDateTime::fromString(object.value("createdAt").toString(),
                                             Qt::ISODateWithMs);
    entry.updatedAt = QDateTime::fromString(object.value("updatedAt").toString(),
                                             Qt::ISODateWithMs);
    return entry;
}
}

bool ImportExportService::exportJson(const QString &path,
                                     const QVector<PasswordEntry> &entries,
                                     const CryptoService &crypto, QString &error) {
    QJsonArray array;
    for (const auto &entry : entries)
        array.append(toJson(entry, crypto));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    return true;
}

bool ImportExportService::importJson(const QString &path,
                                     QVector<PasswordEntry> &entries,
                                     const CryptoService &crypto, QString &error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
        error = parseError.errorString();
        return false;
    }
    entries.clear();
    for (const auto &value : document.array()) {
        const auto entry = fromJson(value.toObject(), crypto);
        if (entry.isValid())
            entries.append(entry);
    }
    return true;
}

bool ImportExportService::exportXml(const QString &path,
                                    const QVector<PasswordEntry> &entries,
                                    const CryptoService &crypto, QString &error) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        error = file.errorString();
        return false;
    }
    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.writeStartDocument();
    writer.writeStartElement("passwords");
    for (const auto &entry : entries) {
        writer.writeStartElement("entry");
        writer.writeTextElement("title", entry.title);
        writer.writeTextElement("username", entry.username);
        writer.writeTextElement("password",
                                QString::fromLatin1(crypto.encrypt(entry.password.toUtf8())));
        writer.writeTextElement("url", entry.url);
        writer.writeTextElement("notes", entry.notes);
        writer.writeTextElement("category", entry.category);
        writer.writeTextElement("status", entry.status);
        writer.writeTextElement("createdAt", entry.createdAt.toUTC().toString(Qt::ISODateWithMs));
        writer.writeTextElement("updatedAt", entry.updatedAt.toUTC().toString(Qt::ISODateWithMs));
        writer.writeEndElement();
    }
    writer.writeEndElement();
    writer.writeEndDocument();
    return true;
}

bool ImportExportService::importXml(const QString &path,
                                    QVector<PasswordEntry> &entries,
                                    const CryptoService &crypto, QString &error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    QXmlStreamReader reader(&file);
    entries.clear();
    PasswordEntry entry;
    QString currentElement;
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement()) {
            currentElement = reader.name().toString();
            if (currentElement == "entry")
                entry = {};
        } else if (reader.isCharacters() && !reader.isWhitespace()) {
            const QString text = reader.text().toString();
            if (currentElement == "title") entry.title = text;
            else if (currentElement == "username") entry.username = text;
            else if (currentElement == "password")
                entry.password = QString::fromUtf8(
                    crypto.decrypt(text.toLatin1()));
            else if (currentElement == "url") entry.url = text;
            else if (currentElement == "notes") entry.notes = text;
            else if (currentElement == "category") entry.category = text;
            else if (currentElement == "status") entry.status = text;
            else if (currentElement == "createdAt")
                entry.createdAt = QDateTime::fromString(text, Qt::ISODateWithMs);
            else if (currentElement == "updatedAt")
                entry.updatedAt = QDateTime::fromString(text, Qt::ISODateWithMs);
        } else if (reader.isEndElement()
                   && reader.name() == QStringLiteral("entry")) {
            if (entry.isValid())
                entries.append(entry);
        }
    }
    if (reader.hasError()) {
        error = reader.errorString();
        return false;
    }
    return true;
}
