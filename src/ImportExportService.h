#pragma once

#include "PasswordEntry.h"
#include "CryptoService.h"

#include <QVector>

/**
 * @file ImportExportService.h
 * @brief Сервис импорта и экспорта хранилища паролей в файлы JSON и XML.
 *
 * Назначение:
 *   Предоставляет статические методы для сериализации списка записей
 *   PasswordEntry в файлы форматов JSON и XML и обратной десериализации.
 *   Перед записью данные шифруются через переданный CryptoService,
 *   а при чтении — расшифровываются им же, чтобы на диске не оказалось
 *   открытых паролей.
 *
 * Особенности:
 *   - Все методы статические, состояние не хранится.
 *   - Формат файла (JSON/XML) определяется вызывающим кодом через выбор
 *     соответствующего метода; расширение файла не анализируется.
 *   - При любой ошибке (нет доступа к файлу, некорректный формат,
 *     ошибка шифрования/расшифровки, невалидный payload) метод возвращает
 *     false и заполняет строку error понятным описанием причины.
 *   - При успешном импорте entries заменяется/дополняется прочитанными
 *     записями (конкретное поведение — по реализации .cpp).
 *
 * Пример использования:
 *   QString err;
 *   if (!ImportExportService::exportJson(path, entries, crypto, err)) {
 *       qWarning() << "Экспорт не удался:" << err;
 *   }
 */


class ImportExportService {
public:
    static bool exportJson(const QString &path, const QVector<PasswordEntry> &entries,
                           const CryptoService &crypto, QString &error);
    static bool importJson(const QString &path, QVector<PasswordEntry> &entries,
                           const CryptoService &crypto, QString &error);
    static bool exportXml(const QString &path, const QVector<PasswordEntry> &entries,
                          const CryptoService &crypto, QString &error);
    static bool importXml(const QString &path, QVector<PasswordEntry> &entries,
                          const CryptoService &crypto, QString &error);
};
