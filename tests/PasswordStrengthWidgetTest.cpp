#include "PasswordStrengthWidget.h"

#include <QTest>

class PasswordStrengthWidgetTest : public QObject {
    Q_OBJECT

private slots:
    void calculatesStrength();
    void propertySetterUpdatesImmediately();
    void animatedScoreReachesTarget();
};

void PasswordStrengthWidgetTest::calculatesStrength() {
    QCOMPARE(PasswordStrengthWidget::calculate(QString()), 0);
    QCOMPARE(PasswordStrengthWidget::calculate("abc"), 22);
    QCOMPARE(PasswordStrengthWidget::calculate("Abcdef12!"), 96);
}

void PasswordStrengthWidgetTest::propertySetterUpdatesImmediately() {
    PasswordStrengthWidget widget;
    widget.setScore(45);
    QCOMPARE(widget.score(), 45);
}

void PasswordStrengthWidgetTest::animatedScoreReachesTarget() {
    PasswordStrengthWidget widget;
    widget.animateToScore(80);
    QTRY_COMPARE_WITH_TIMEOUT(widget.score(), 80, 1000);
}

QTEST_MAIN(PasswordStrengthWidgetTest)
#include "PasswordStrengthWidgetTest.moc"
