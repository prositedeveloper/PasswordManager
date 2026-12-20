#pragma once

#include <QByteArray>
#include <QString>

/**
 * @file CryptoService.h
 * @brief Сервис симметричного шифрования данных.
 *
 * Назначение:
 *   Предоставляет интерфейс для шифрования и расшифровки произвольных
 *   бинарных данных (QByteArray) с использованием мастер-пароля.
 *   Ключ шифрования не хранится в открытом виде: он выводится из
 *   мастер-пароля и соли (salt) и удерживается в памяти только на время
 *   жизни объекта.
 *
 * Жизненный цикл:
 *   1. Создать экземпляр CryptoService.
 *   2. Вызвать initialize(masterPassword, salt) — производный ключ
 *      сохраняется внутри сервиса (m_key).
 *   3. Вызывать encrypt()/decrypt() для нужных данных.
 *   Если initialize() не был вызван успешно, encrypt()/decrypt()
 *   должны возвращать пустой результат (поведение — по реализации .cpp).
 *
 * Статические методы:
 *   - createSalt()       — генерация случайной соли для нового хранилища/пользователя.
 *   - deriveKey()        — вывод ключа из пароля и соли (KDF).
 *   - isValidPayload()   — проверка, что переданный буфер имеет корректный
 *                          формат зашифрованного payload'а (например, версия,
 *                          соль, nonce/IV, тег аутентификации и т.п.).
 *
 * Потокобезопасность:
 *   Класс не является потокобезопасным; экземпляр следует использовать
 *   в одном потоке или защищать внешней синхронизацией.
 */

class CryptoService {
public:
    bool initialize(const QString &masterPassword, const QByteArray &salt);
    QByteArray encrypt(const QByteArray &plainText) const;
    QByteArray decrypt(const QByteArray &payload) const;
    static QByteArray createSalt();
    static QByteArray deriveKey(const QString &masterPassword, const QByteArray &salt);
    static bool isValidPayload(const QByteArray &payload);

private:
    QByteArray m_key;
};
