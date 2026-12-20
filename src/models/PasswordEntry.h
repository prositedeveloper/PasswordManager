#pragma once

#include <QString>
#include <QStringList>
#include <QDateTime>

/**
 * @file PasswordEntry.h
 * @brief Структура данных одной записи хранилища паролей.
 *
 * Назначение:
 *   Простой value-тип (POCO) для хранения одной учётной записи:
 *   название сервиса, логин, пароль, URL, заметки, категория и метки
 *   времени создания/обновления. Используется моделью (PasswordModel),
 *   репозиторием (PasswordRepository) и сервисом импорта/экспорта
 *   (ImportExportService).
 *
 * Поля:
 *   - id         — идентификатор записи в хранилище; -1 означает
 *                  «ещё не сохранена» (новая запись).
 *   - title      — название сервиса/сайта (обязательное поле).
 *   - username   — логин/имя пользователя.
 *   - password   — пароль (обязательное поле).
 *   - url        — ссылка на сайт/ресурс (необязательно).
 *   - notes      — произвольные заметки.
 *   - category   — категория/группа для фильтрации.
 *   - createdAt  — момент создания записи.
 *   - updatedAt  — момент последнего изменения записи.
 *
 * Примечание по безопасности:
 *   Структура хранит пароль в открытом виде в памяти; шифрование
 *   выполняется CryptoService при сохранении/чтении хранилища
 *   и при экспорте/импорте. Не логируйте экземпляры целиком.
 */


struct PasswordEntry {
    int id = -1;
    QString title;
    QString username;
    QString password;
    QString url;
    QString notes;
    QString category;
    QString status = QStringLiteral("Активен");
    QDateTime createdAt;
    QDateTime updatedAt;

    /** Допустимые значения статуса записи. */
    static QStringList statuses() {
        return {QStringLiteral("Активен"), QStringLiteral("Архив")};
    }

    bool isValid() const {
        return !title.trimmed().isEmpty() && !password.isEmpty();
    }
};
