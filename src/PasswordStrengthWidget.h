#pragma once

#include <QPropertyAnimation>
#include <QWidget>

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
