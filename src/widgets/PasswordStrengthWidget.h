#pragma once

#include <QPropertyAnimation>
#include <QWidget>

/**
 * @file PasswordStrengthWidget.h
 * @brief Виджет-индикатор стойкости пароля.
 *
 * Назначение:
 *   Визуально отображает оценку стойкости пароля в виде полосы/сегментов
 *   (конкретный вид — в paintEvent). Используется в PasswordEntryDialog
 *   для обратной связи при вводе или генерации пароля.
 *
 * Оценка стойкости:
 *   - calculate(password) — статическая функция, вычисляющая оценку
 *     (обычно от 0 до 4) по длине пароля, наличию разных классов символов
 *     и т.п. Точная шкала определяется реализацией в .cpp.
 *   - setScore(score)     — мгновенно устанавливает оценку и перерисовывает
 *                           виджет.
 *   - animateToScore(score) — плавно анимирует переход от текущего
 *                             значения к новому через QPropertyAnimation
 *                             по свойству "score".
 *
 * Свойство Q_PROPERTY:
 *   score (int, чтение/запись) — используется анимацией и внешним кодом.
 *
 * Использование:
 *   auto *w = new PasswordStrengthWidget(parent);
 *   connect(passwordEdit, &QLineEdit::textChanged, this, [w](const QString &p) {
 *       w->animateToScore(PasswordStrengthWidget::calculate(p));
 *   });
 *
 * Потокобезопасность:
 *   Виджет должен использоваться в UI-потоке.
 */

class PasswordStrengthWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int score READ score WRITE setScore)

public:
    explicit PasswordStrengthWidget(QWidget *parent = nullptr);

    int score() const;
    void setScore(int score);
    void animateToScore(int score);
    static int calculate(const QString &password);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_score = 0;
    QPropertyAnimation m_animation;
};
