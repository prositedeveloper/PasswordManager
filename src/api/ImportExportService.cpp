#include "ImportExportService.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPair>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {
constexpr auto STATUS_DEFAULT = "Активен";
using Field = QPair<QString, QString>;

// Единый список полей для JSON и XML: шифрование пароля выполняется один раз.
QVector<Field> serializedFields(const PasswordEntry &entry, const CryptoService &crypto) {
    return {
        {QStringLiteral("title"), entry.title},
        {QStringLiteral("username"), entry.username},
        {QStringLiteral("password"),
         QString::fromLatin1(crypto.encrypt(entry.password.toUtf8()))},
        {QStringLiteral("url"), entry.url},
        {QStringLiteral("notes"), entry.notes},
        {QStringLiteral("category"), entry.category},
        {QStringLiteral("status"), entry.status},
        {QStringLiteral("createdAt"), entry.createdAt.toUTC().toString(Qt::ISODateWithMs)},
        {QStringLiteral("updatedAt"), entry.updatedAt.toUTC().toString(Qt::ISODateWithMs)}
    };
}

// Применяет имя/значение поля к записи; общая точка для JSON и XML.
void applyField(PasswordEntry &entry, const QString &key, const QString &value,
                const CryptoService &crypto) {
    if (key == QStringLiteral("title")) entry.title = value;
    else if (key == QStringLiteral("username")) entry.username = value;
    else if (key == QStringLiteral("password"))
        entry.password = QString::fromUtf8(crypto.decrypt(value.toLatin1()));
    else if (key == QStringLiteral("url")) entry.url = value;
    else if (key == QStringLiteral("notes")) entry.notes = value;
    else if (key == QStringLiteral("category")) entry.category = value;
    else if (key == QStringLiteral("status"))
        entry.status = value.isEmpty() ? QString::fromUtf8(STATUS_DEFAULT) : value;
    else if (key == QStringLiteral("createdAt"))
        entry.createdAt = QDateTime::fromString(value, Qt::ISODateWithMs);
    else if (key == QStringLiteral("updatedAt"))
        entry.updatedAt = QDateTime::fromString(value, Qt::ISODateWithMs);
}

QJsonObject toJson(const PasswordEntry &entry, const CryptoService &crypto) {
    QJsonObject object;
    for (const auto &field : serializedFields(entry, crypto))
        object.insert(field.first, field.second);
    return object;
}

PasswordEntry fromJson(const QJsonObject &object, const CryptoService &crypto) {
    PasswordEntry entry;
    for (auto it = object.constBegin(); it != object.constEnd(); ++it)
        applyField(entry, it.key(), it.value().toString(), crypto);
    if (entry.status.isEmpty())
        entry.status = QString::fromUtf8(STATUS_DEFAULT);
    return entry;
}
}

// Экспортирует записи в JSON.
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

// Импортирует записи из JSON.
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

// Экспортирует записи в XML.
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
        for (const auto &field : serializedFields(entry, crypto))
            writer.writeTextElement(field.first, field.second);
        writer.writeEndElement();
    }
    writer.writeEndElement();
    writer.writeEndDocument();
    return true;
}

// Импортирует записи из XML.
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
            applyField(entry, currentElement, reader.text().toString(), crypto);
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
