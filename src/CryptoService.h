#pragma once

#include <QByteArray>
#include <QString>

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
