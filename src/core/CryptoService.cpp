#include "CryptoService.h"

#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>

namespace {
constexpr char PREFIX[] = "PM1:";
constexpr int NONCE_SIZE = 12;
constexpr int TAG_SIZE = 32;
constexpr int SALT_SIZE = 16;
constexpr int KEY_SIZE = 32;
constexpr int PBKDF2_ITERATIONS = 250000;
constexpr int BLOCK_SIZE = 64;
constexpr int KEY_WORDS = 8;
constexpr int NONCE_WORDS = 3;
constexpr int STATE_WORDS = 16;
constexpr int DOUBLE_ROUNDS = 10;
constexpr int BYTE_BITS = 8;
constexpr quint32 BYTE_MASK = 0xffU;

// Один раунд перестановки ChaCha20: сложение, XOR и циклический сдвиг.
void quarterRound(quint32 &a, quint32 &b, quint32 &c, quint32 &d) {
    a += b; d ^= a; d = (d << 16) | (d >> 16);
    c += d; b ^= c; b = (b << 12) | (b >> 20);
    a += b; d ^= a; d = (d << 8) | (d >> 24);
    c += d; b ^= c; b = (b << 7) | (b >> 25);
}

// Формирует 64-байтовый блок гаммы ChaCha20 для заданного счётчика.
void chacha20Block(const quint32 key[KEY_WORDS], quint32 counter,
                   const quint32 nonce[NONCE_WORDS], QByteArray &output) {
    const quint32 constants[4] = {0x61707865U, 0x3320646eU, 0x79622d32U, 0x6b206574U};
    quint32 state[STATE_WORDS] = {
        constants[0], constants[1], constants[2], constants[3],
        key[0], key[1], key[2], key[3], key[4], key[5], key[6], key[7],
        counter, nonce[0], nonce[1], nonce[2]
    };
    quint32 work[STATE_WORDS];
    std::copy(std::begin(state), std::end(state), std::begin(work));
    for (int i = 0; i < DOUBLE_ROUNDS; ++i) {
        quarterRound(work[0], work[4], work[8], work[12]);
        quarterRound(work[1], work[5], work[9], work[13]);
        quarterRound(work[2], work[6], work[10], work[14]);
        quarterRound(work[3], work[7], work[11], work[15]);
        quarterRound(work[0], work[5], work[10], work[15]);
        quarterRound(work[1], work[6], work[11], work[12]);
        quarterRound(work[2], work[7], work[8], work[13]);
        quarterRound(work[3], work[4], work[9], work[14]);
    }
    output.resize(BLOCK_SIZE);
    for (int i = 0; i < STATE_WORDS; ++i) {
        const quint32 value = work[i] + state[i];
        for (int byte = 0; byte < static_cast<int>(sizeof(quint32)); ++byte)
            output[i * static_cast<int>(sizeof(quint32)) + byte] =
                static_cast<char>((value >> (byte * BYTE_BITS)) & BYTE_MASK);
    }
}

// Потоковое шифрование: XOR данных с последовательностью блоков гаммы.
QByteArray chacha20(const QByteArray &key, const QByteArray &nonce, const QByteArray &data) {
    quint32 words[KEY_WORDS]{};
    for (int i = 0; i < KEY_WORDS; ++i)
        words[i] = static_cast<quint8>(key[i * sizeof(quint32)])
                   | (static_cast<quint8>(key[i * sizeof(quint32) + 1]) << BYTE_BITS)
                   | (static_cast<quint8>(key[i * sizeof(quint32) + 2]) << (2 * BYTE_BITS))
                   | (static_cast<quint8>(key[i * sizeof(quint32) + 3]) << (3 * BYTE_BITS));
    quint32 nonceWords[NONCE_WORDS]{};
    for (int i = 0; i < NONCE_WORDS; ++i)
        nonceWords[i] = static_cast<quint8>(nonce[i * sizeof(quint32)])
                        | (static_cast<quint8>(nonce[i * sizeof(quint32) + 1]) << BYTE_BITS)
                        | (static_cast<quint8>(nonce[i * sizeof(quint32) + 2]) << (2 * BYTE_BITS))
                        | (static_cast<quint8>(nonce[i * sizeof(quint32) + 3]) << (3 * BYTE_BITS));

    QByteArray result(data.size(), '\0');
    for (qsizetype offset = 0; offset < data.size(); offset += BLOCK_SIZE) {
        QByteArray block;
        chacha20Block(words, static_cast<quint32>(offset / BLOCK_SIZE + 1), nonceWords, block);
        const qsizetype length = qMin<qsizetype>(BLOCK_SIZE, data.size() - offset);
        for (qsizetype i = 0; i < length; ++i)
            result[offset + i] = data[offset + i] ^ block[i];
    }
    return result;
}
}

// Генерирует случайную соль нужной длины.
QByteArray CryptoService::createSalt() {
    QByteArray salt(SALT_SIZE, '\0');
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(salt.data()),
                                          salt.size() / sizeof(quint32));
    return salt;
}

// Выводит ключ из мастер-пароля через HMAC-SHA256 (PBKDF2, один блок).
QByteArray CryptoService::deriveKey(const QString &masterPassword, const QByteArray &salt) {
    const QByteArray password = masterPassword.toUtf8();
    QByteArray result;
    result.reserve(KEY_SIZE);
    for (quint32 block = 1; block <= 1; ++block) {
        QByteArray input = salt;
        input.append(static_cast<char>((block >> 24) & 0xffU));
        input.append(static_cast<char>((block >> 16) & 0xffU));
        input.append(static_cast<char>((block >> 8) & 0xffU));
        input.append(static_cast<char>(block & 0xffU));
        QByteArray accumulated = QMessageAuthenticationCode::hash(
            input, password, QCryptographicHash::Sha256);
        QByteArray previous = accumulated;
        for (int iteration = 1; iteration < PBKDF2_ITERATIONS; ++iteration) {
            previous = QMessageAuthenticationCode::hash(
                previous, password, QCryptographicHash::Sha256);
            for (int byte = 0; byte < accumulated.size(); ++byte)
                accumulated[byte] = static_cast<char>(
                    static_cast<quint8>(accumulated[byte])
                    ^ static_cast<quint8>(previous[byte]));
        }
        result.append(accumulated);
    }
    return result;
}

// Инициализирует ключ; возвращает false, если вывод ключа не удался.
bool CryptoService::initialize(const QString &masterPassword, const QByteArray &salt) {
    m_key = deriveKey(masterPassword, salt);
    return m_key.size() == KEY_SIZE;
}

// Шифрует данные и добавляет HMAC-тег в формате «PM1:<base64>».
QByteArray CryptoService::encrypt(const QByteArray &plainText) const {
    if (m_key.size() != KEY_SIZE)
        return {};

    QByteArray nonce(NONCE_SIZE, '\0');
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(nonce.data()),
                                          nonce.size() / sizeof(quint32));
    const QByteArray cipherText = chacha20(m_key, nonce, plainText);
    const QByteArray authenticated = nonce + cipherText;
    const QByteArray tag = QMessageAuthenticationCode::hash(
        authenticated, m_key, QCryptographicHash::Sha256);
    return QByteArray(PREFIX) + (authenticated + tag).toBase64();
}

// Проверяет HMAC и расшифровывает данные; пустой результат = ошибка.
QByteArray CryptoService::decrypt(const QByteArray &payload) const {
    if (m_key.size() != KEY_SIZE || !isValidPayload(payload))
        return {};

    const QByteArray decoded = QByteArray::fromBase64(payload.mid(sizeof(PREFIX) - 1));
    if (decoded.size() < NONCE_SIZE + TAG_SIZE)
        return {};

    const QByteArray authenticated = decoded.left(decoded.size() - TAG_SIZE);
    const QByteArray suppliedTag = decoded.right(TAG_SIZE);
    const QByteArray expectedTag = QMessageAuthenticationCode::hash(
        authenticated, m_key, QCryptographicHash::Sha256);
    if (suppliedTag.size() != expectedTag.size())
        return {};
    int difference = 0;
    for (int i = 0; i < suppliedTag.size(); ++i)
        difference |= static_cast<quint8>(suppliedTag[i])
                      ^ static_cast<quint8>(expectedTag[i]);
    if (difference != 0)
        return {};

    const QByteArray nonce = authenticated.left(NONCE_SIZE);
    const QByteArray cipherText = authenticated.mid(NONCE_SIZE);
    return chacha20(m_key, nonce, cipherText);
}

// Быстрая проверка формата полезной нагрузки перед расшифровкой.
bool CryptoService::isValidPayload(const QByteArray &payload) {
    return payload.startsWith(PREFIX);
}
