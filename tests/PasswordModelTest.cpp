#include "PasswordEntry.h"
#include "PasswordModel.h"

#include <QTest>

class PasswordModelTest : public QObject {
    Q_OBJECT

private slots:
    void statusFilter();
    void categoryAndStatusTogether();
};

// Фильтр по статусу должен показывать только записи с выбранным статусом.
void PasswordModelTest::statusFilter() {
    const QString active = PasswordEntry::statuses().at(0);
    const QString archived = PasswordEntry::statuses().at(1);

    QVector<PasswordEntry> entries;
    PasswordEntry first;
    first.id = 1;
    first.title = QStringLiteral("Первая");
    first.status = active;
    entries.append(first);

    PasswordEntry second;
    second.id = 2;
    second.title = QStringLiteral("Вторая");
    second.status = archived;
    entries.append(second);

    PasswordModel model;
    model.setEntries(entries);
    QCOMPARE(model.rowCount(), 2);

    model.setStatusFilter(active);
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.entryAt(0).status, active);

    model.setStatusFilter(archived);
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.entryAt(0).status, archived);

    model.setStatusFilter(QString());
    QCOMPARE(model.rowCount(), 2);
}

// Категория и статус должны применяться одновременно.
void PasswordModelTest::categoryAndStatusTogether() {
    PasswordEntry entry;
    entry.id = 1;
    entry.title = QStringLiteral("Рабочая");
    entry.category = QStringLiteral("Работа");
    entry.status = PasswordEntry::statuses().at(1);

    PasswordModel model;
    model.setEntries({entry});
    model.setCategoryFilter(QStringLiteral("Работа"));
    model.setStatusFilter(PasswordEntry::statuses().at(1));
    QCOMPARE(model.rowCount(), 1);

    model.setStatusFilter(PasswordEntry::statuses().at(0));
    QCOMPARE(model.rowCount(), 0);
}

QTEST_MAIN(PasswordModelTest)
#include "PasswordModelTest.moc"
