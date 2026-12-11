#include "CryptoService.h"

#include <QTest>

class CryptoServiceTest : public QObject {
    Q_OBJECT

private slots:
    void encryptDecryptRoundTrip();
    void tamperedPayloadIsRejected();
};

void CryptoServiceTest::encryptDecryptRoundTrip() {
    const QByteArray salt = CryptoService::createSalt();
    CryptoService crypto;
    QVERIFY(crypto.initialize("correct horse battery staple", salt));
    const QByteArray plain = "Секретный пароль";
    const QByteArray encrypted = crypto.encrypt(plain);
    QVERIFY(CryptoService::isValidPayload(encrypted));
    QCOMPARE(crypto.decrypt(encrypted), plain);
}

void CryptoServiceTest::tamperedPayloadIsRejected() {
    const QByteArray salt = CryptoService::createSalt();
    CryptoService crypto;
    QVERIFY(crypto.initialize("master-password", salt));
    QByteArray encrypted = crypto.encrypt("private");
    const int position = 20;
    encrypted[position] = encrypted.at(position) == 'A' ? 'B' : 'A';
    QVERIFY(crypto.decrypt(encrypted).isEmpty());
}

QTEST_APPLESS_MAIN(CryptoServiceTest)
#include "CryptoServiceTest.moc"
