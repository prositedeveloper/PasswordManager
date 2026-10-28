#include "CryptoService.h"

#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>

namespace {
constexpr char kPrefix[] = "PM1:";
constexpr int kNonceSize = 12;
constexpr int kTagSize = 32;

void quarterRound(quint32 &a, quint32 &b, quint32 &c, quint32 &d) {
    a += b; d ^= a; d = (d << 16) | (d >> 16);
    c += d; b ^= c; b = (b << 12) | (b >> 20);
    a += b; d ^= a; d = (d << 8) | (d >> 24);
    c += d; b ^= c; b = (b << 7) | (b >> 25);
}

void chacha20Block(const quint32 key[8], quint32 counter, const quint32 nonce[3],
                   QByteArray &output) {
    const quint32 constants[4] = {0x61707865U, 0x3320646eU, 0x79622d32U, 0x6b206574U};
    quint32 state[16] = {
        constants[0], constants[1], constants[2], constants[3],
        key[0], key[1], key[2], key[3], key[4], key[5], key[6], key[7],
        counter, nonce[0], nonce[1], nonce[2]
    };
    quint32 work[16];
    std::copy(std::begin(state), std::end(state), std::begin(work));
    for (int i = 0; i < 10; ++i) {
        quarterRound(work[0], work[4], work[8], work[12]);
        quarterRound(work[1], work[5], work[9], work[13]);
        quarterRound(work[2], work[6], work[10], work[14]);
        quarterRound(work[3], work[7], work[11], work[15]);
        quarterRound(work[0], work[5], work[10], work[15]);
        quarterRound(work[1], work[6], work[11], work[12]);
        quarterRound(work[2], work[7], work[8], work[13]);
        quarterRound(work[3], work[4], work[9], work[14]);
    }
    output.resize(64);
    for (int i = 0; i < 16; ++i) {
        const quint32 value = work[i] + state[i];
        for (int byte = 0; byte < 4; ++byte)
            output[i * 4 + byte] = static_cast<char>((value >> (byte * 8)) & 0xffU);
    }
}

QByteArray chacha20(const QByteArray &key, const QByteArray &nonce, const QByteArray &data) {
    quint32 words[8]{};
    for (int i = 0; i < 8; ++i)
        words[i] = static_cast<quint8>(key[i * 4])
                   | (static_cast<quint8>(key[i * 4 + 1]) << 8)
                   | (static_cast<quint8>(key[i * 4 + 2]) << 16)
                   | (static_cast<quint8>(key[i * 4 + 3]) << 24);
    quint32 nonceWords[3]{};
    for (int i = 0; i < 3; ++i)
        nonceWords[i] = static_cast<quint8>(nonce[i * 4])
                        | (static_cast<quint8>(nonce[i * 4 + 1]) << 8)
                        | (static_cast<quint8>(nonce[i * 4 + 2]) << 16)
                        | (static_cast<quint8>(nonce[i * 4 + 3]) << 24);

    QByteArray result(data.size(), '\0');
    for (qsizetype offset = 0; offset < data.size(); offset += 64) {
        QByteArray block;
        chacha20Block(words, static_cast<quint32>(offset / 64 + 1), nonceWords, block);
        const qsizetype length = qMin<qsizetype>(64, data.size() - offset);
        for (qsizetype i = 0; i < length; ++i)
            result[offset + i] = data[offset + i] ^ block[i];
    }
    return result;
}
}

QByteArray CryptoService::createSalt() {
    QByteArray salt(16, '\0');
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(salt.data()),
                                          salt.size() / sizeof(quint32));
    return salt;
}

QByteArray CryptoService::deriveKey(const QString &masterPassword, const QByteArray &salt) {
    const QByteArray password = masterPassword.toUtf8();
    QByteArray result;
    result.reserve(32);
    for (quint32 block = 1; block <= 1; ++block) {
        QByteArray input = salt;
        input.append(static_cast<char>((block >> 24) & 0xffU));
        input.append(static_cast<char>((block >> 16) & 0xffU));
        input.append(static_cast<char>((block >> 8) & 0xffU));
        input.append(static_cast<char>(block & 0xffU));
        QByteArray accumulated = QMessageAuthenticationCode::hash(
            input, password, QCryptographicHash::Sha256);
        QByteArray previous = accumulated;
        for (int iteration = 1; iteration < 250000; ++iteration) {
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

bool CryptoService::initialize(const QString &masterPassword, const QByteArray &salt) {
    m_key = deriveKey(masterPassword, salt);
    return m_key.size() == 32;
}

QByteArray CryptoService::encrypt(const QByteArray &plainText) const {
    if (m_key.size() != 32)
        return {};

    QByteArray nonce(kNonceSize, '\0');
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(nonce.data()),
                                          nonce.size() / sizeof(quint32));
    const QByteArray cipherText = chacha20(m_key, nonce, plainText);
    const QByteArray authenticated = nonce + cipherText;
    const QByteArray tag = QMessageAuthenticationCode::hash(
        authenticated, m_key, QCryptographicHash::Sha256);
    return QByteArray(kPrefix) + (authenticated + tag).toBase64();
}

QByteArray CryptoService::decrypt(const QByteArray &payload) const {
    if (m_key.size() != 32 || !isValidPayload(payload))
        return {};

    const QByteArray decoded = QByteArray::fromBase64(payload.mid(sizeof(kPrefix) - 1));
    if (decoded.size() < kNonceSize + kTagSize)
        return {};

    const QByteArray authenticated = decoded.left(decoded.size() - kTagSize);
    const QByteArray suppliedTag = decoded.right(kTagSize);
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

    const QByteArray nonce = authenticated.left(kNonceSize);
    const QByteArray cipherText = authenticated.mid(kNonceSize);
    return chacha20(m_key, nonce, cipherText);
}

bool CryptoService::isValidPayload(const QByteArray &payload) {
    return payload.startsWith(kPrefix);
}
