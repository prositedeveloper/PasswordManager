#pragma once

#include "PasswordEntry.h"

#include <QSqlDatabase>
#include <QVector>

/**
 * @file PasswordRepository.h
 * @brief Слой доступа к данным (репозиторий) для хранилища паролей.
 *
 * Назначение:
 *   Инкапсулирует работу с SQLite-базой данных, в которой хранятся
 *   записи PasswordEntry. Предоставляет CRUD-операции (loadAll,
 *   insert, update, remove) и управление соединением/схемой.
 *   Остальные части приложения (MainWindow, ImportExportService)
 *   работают с хранилищем только через этот класс.
 *
 * Схема работы:
 *   1. Конструктор получает путь к файлу БД (QString databasePath).
 *   2. open() открывает соединение QSqlDatabase и вызывает
 *      initializeSchema() для создания таблиц при первом запуске.
 *   3. Далее вызываются loadAll()/insert()/update()/remove().
 *   4. При любой ошибке метод возвращает false (или пустой вектор),
 *      а текст ошибки доступен через lastError().
 *
 * Примечание по безопасности:
 *   Пароли в БД должны храниться в зашифрованном виде; шифрование/
 *   расшифровка выполняются на уровне выше (CryptoService) перед
 *   передачей PasswordEntry в репозиторий и после чтения из него.
 *
 * Потокобезопасность:
 *   Экземпляр и QSqlDatabase привязаны к потоку, в котором созданы;
 *   используйте репозиторий в одном потоке (обычно UI-потоке).
 */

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
