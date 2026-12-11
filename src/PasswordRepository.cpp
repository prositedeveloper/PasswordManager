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
    const QString sql =
        "CREATE TABLE IF NOT EXISTS passwords ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT NOT NULL,"
        "username TEXT NOT NULL,"
        "\"password\" TEXT NOT NULL,"
        "url TEXT NOT NULL,"
        "notes TEXT NOT NULL,"
        "category TEXT NOT NULL,"
        "created_at TEXT NOT NULL,"
        "updated_at TEXT NOT NOT NULL"
        ")";
    if (!query.exec("CREATE TABLE IF NOT EXISTS passwords "
                    "(id INTEGER PRIMARY KEY AUTOINCREMENT,title TEXT,username TEXT,"
                    "password TEXT,url TEXT,notes TEXT,category TEXT,"
                    "created_at TEXT,updated_at TEXT)")) {
        m_lastError = query.lastError().text();
        return false;
    }
    return true;
}

QVector<PasswordEntry> PasswordRepository::loadAll() {
    QVector<PasswordEntry> entries;
    QSqlQuery query(m_database);
    query.prepare("SELECT id,title,username,\"password\",url,notes,category,created_at,updated_at "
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
        entry.createdAt = QDateTime::fromString(query.value(7).toString(), Qt::ISODateWithMs);
        entry.updatedAt = QDateTime::fromString(query.value(8).toString(), Qt::ISODateWithMs);
        entries.append(entry);
    }
    return entries;
}

bool PasswordRepository::insert(PasswordEntry &entry) {
    QSqlQuery query(m_database);
    query.prepare("INSERT INTO passwords "
                  "(title,username,\"password\",url,notes,category,created_at,updated_at) "
                  "VALUES (?,?,?,?,?,?,?,?)");
    query.addBindValue(entry.title);
    query.addBindValue(entry.username);
    query.addBindValue(entry.password);
    query.addBindValue(entry.url);
    query.addBindValue(entry.notes);
    query.addBindValue(entry.category);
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
                  "updated_at=? WHERE id=?");
    query.addBindValue(entry.title);
    query.addBindValue(entry.username);
    query.addBindValue(entry.password);
    query.addBindValue(entry.url);
    query.addBindValue(entry.notes);
    query.addBindValue(entry.category);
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
