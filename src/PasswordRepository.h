#pragma once

#include "PasswordEntry.h"

#include <QSqlDatabase>
#include <QVector>

class PasswordRepository {
public:
    explicit PasswordRepository(QString databasePath);

    bool open();
    QVector<PasswordEntry> loadAll();
    bool insert(PasswordEntry &entry);
    bool update(const PasswordEntry &entry);
    bool remove(int id);
    QString lastError() const;

private:
    QString m_databasePath;
    QSqlDatabase m_database;
    QString m_lastError;

    bool initializeSchema();
};
