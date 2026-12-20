#include "PasswordRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

PasswordRepository::PasswordRepository(QString databasePath)
    : m_databasePath(std::move(databasePath)) {
}

bool PasswordRepository::open() {
    m_database = QSqlDatabase::addDatabase("QSQLITE", "password_manager");
    m_database.setDatabaseName(m_databasePath);
    if (!m_database.open()) {
        m_lastError = m_database.lastError().text();
        return false;
    }
    return initializeSchema();
}

bool PasswordRepository::initializeSchema() {
    QSqlQuery query(m_database);
    // Схема v2: добавлено поле status. CREATE оставляет совместимость с v1,
    // а ALTER TABLE мигрирует уже существующую базу без потери данных.
    if (!query.exec("CREATE TABLE IF NOT EXISTS passwords "
                    "(id INTEGER PRIMARY KEY AUTOINCREMENT,title TEXT,username TEXT,"
                    "password TEXT,url TEXT,notes TEXT,category TEXT,status TEXT,"
                    "created_at TEXT,updated_at TEXT)")) {
        m_lastError = query.lastError().text();
        return false;
    }
    if (!query.exec("PRAGMA table_info(passwords)")) {
        m_lastError = query.lastError().text();
        return false;
    }
    bool hasStatus = false;
    while (query.next()) {
        if (query.value(QStringLiteral("name")).toString() == QStringLiteral("status")) {
            hasStatus = true;
            break;
        }
    }
    if (!hasStatus && !query.exec("ALTER TABLE passwords ADD COLUMN status TEXT NOT NULL DEFAULT 'Активен'")) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

QVector<PasswordEntry> PasswordRepository::loadAll() {
    QVector<PasswordEntry> entries;
    QSqlQuery query(m_database);
    query.prepare("SELECT id,title,username,\"password\",url,notes,category,status,created_at,updated_at "
                  "FROM passwords ORDER BY title COLLATE NOCASE");
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return entries;
    }
    while (query.next()) {
        PasswordEntry entry;
        entry.id = query.value(0).toInt();
        entry.title = query.value(1).toString();
        entry.username = query.value(2).toString();
        entry.password = query.value(3).toString();
        entry.url = query.value(4).toString();
        entry.notes = query.value(5).toString();
        entry.category = query.value(6).toString();
        entry.status = query.value(7).toString();
        if (entry.status.isEmpty())
            entry.status = QStringLiteral("Активен");
        entry.createdAt = QDateTime::fromString(query.value(8).toString(), Qt::ISODateWithMs);
        entry.updatedAt = QDateTime::fromString(query.value(9).toString(), Qt::ISODateWithMs);
        entries.append(entry);
    }
    return entries;
}

bool PasswordRepository::insert(PasswordEntry &entry) {
    QSqlQuery query(m_database);
    query.prepare("INSERT INTO passwords "
                  "(title,username,\"password\",url,notes,category,status,created_at,updated_at) "
                  "VALUES (?,?,?,?,?,?,?,?,?)");
    query.addBindValue(entry.title);
    query.addBindValue(entry.username);
    query.addBindValue(entry.password);
    query.addBindValue(entry.url);
    query.addBindValue(entry.notes);
    query.addBindValue(entry.category);
    query.addBindValue(entry.status.isEmpty() ? QStringLiteral("Активен") : entry.status);
    query.addBindValue(entry.createdAt.toUTC().toString(Qt::ISODateWithMs));
    query.addBindValue(entry.updatedAt.toUTC().toString(Qt::ISODateWithMs));
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    entry.id = query.lastInsertId().toInt();
    return true;
}

bool PasswordRepository::update(const PasswordEntry &entry) {
    QSqlQuery query(m_database);
    query.prepare("UPDATE passwords SET title=?,username=?,\"password\"=?,url=?,notes=?,category=?,"
                  "status=?,updated_at=? WHERE id=?");
    query.addBindValue(entry.title);
    query.addBindValue(entry.username);
    query.addBindValue(entry.password);
    query.addBindValue(entry.url);
    query.addBindValue(entry.notes);
    query.addBindValue(entry.category);
    query.addBindValue(entry.status.isEmpty() ? QStringLiteral("Активен") : entry.status);
    query.addBindValue(entry.updatedAt.toUTC().toString(Qt::ISODateWithMs));
    query.addBindValue(entry.id);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() == 1;
}

bool PasswordRepository::remove(int id) {
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM passwords WHERE id=?");
    query.addBindValue(id);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    return query.numRowsAffected() == 1;
}

QString PasswordRepository::lastError() const {
    return m_lastError;
}
