#include "PasswordRepository.h"

#include <QSqlDatabase>
#include <QTemporaryDir>
#include <QTest>

class PasswordRepositoryTest : public QObject {
    Q_OBJECT

private slots:
    void crudOperations();
};

void PasswordRepositoryTest::crudOperations() {
    QVERIFY2(QSqlDatabase::isDriverAvailable("QSQLITE"),
             "Qt SQLite driver is not available");
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    int id = -1;
    {
        PasswordRepository repository(directory.filePath("test.sqlite"));
        QVERIFY2(repository.open(), qPrintable(repository.lastError()));

        PasswordEntry entry;
        entry.title = "Example";
        entry.username = "student";
        entry.password = "encrypted-payload";
        entry.url = "https://example.com";
        entry.notes = "test";
        entry.category = "Work";
        entry.createdAt = QDateTime::currentDateTimeUtc();
        entry.updatedAt = entry.createdAt;
        QVERIFY(repository.insert(entry));
        QVERIFY(entry.id > 0);
        id = entry.id;

        auto entries = repository.loadAll();
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().title, QString("Example"));

        entry.title = "Updated";
        entry.updatedAt = QDateTime::currentDateTimeUtc();
        QVERIFY(repository.update(entry));
        entries = repository.loadAll();
        QCOMPARE(entries.first().title, QString("Updated"));

        QVERIFY(repository.remove(entry.id));
        QVERIFY(repository.loadAll().isEmpty());
    }
    QVERIFY(id > 0);
}

QTEST_MAIN(PasswordRepositoryTest)
#include "PasswordRepositoryTest.moc"
