#include "PasswordStrengthWidget.h"

#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>

namespace {
constexpr int MIN_HEIGHT = 54;
constexpr int PREFERRED_WIDTH = 260;
constexpr int ANIMATION_MS = 320;
constexpr int MAX_SCORE = 100;
constexpr int LENGTH_WEIGHT = 4;
constexpr int LENGTH_SCORE_LIMIT = 40;
constexpr int LOWERCASE_BONUS = 10;
constexpr int UPPERCASE_BONUS = 15;
constexpr int DIGIT_BONUS = 15;
constexpr int SYMBOL_BONUS = 20;
constexpr int EXCELLENT_SCORE = 80;
constexpr int GOOD_SCORE = 60;
constexpr int FAIR_SCORE = 35;
constexpr int BORDER_MARGIN = 8;
constexpr int CORNER_RADIUS = 6;
} // namespace

PasswordStrengthWidget::PasswordStrengthWidget(QWidget *parent)
    : QWidget(parent), m_animation(this, "score") {
    setMinimumHeight(MIN_HEIGHT);
    m_animation.setDuration(ANIMATION_MS);
    m_animation.setEasingCurve(QEasingCurve::OutCubic);
}

// Возвращает текущую оценку силы пароля (0..100).
int PasswordStrengthWidget::score() const {
    return m_score;
}

// Мгновенно обновляет оценку без анимации.
void PasswordStrengthWidget::setScore(int score) {
    score = qBound(0, score, MAX_SCORE);
    if (m_score == score)
        return;
    m_score = score;
    update();
}

// Плавно изменяет оценку через QPropertyAnimation.
void PasswordStrengthWidget::animateToScore(int score) {
    score = qBound(0, score, MAX_SCORE);
    if (m_score == score)
        return;
    m_animation.stop();
    m_animation.setStartValue(m_score);
    m_animation.setEndValue(score);
    m_animation.start();
}

// Эвристическая оценка: длина плюс бонусы за классы символов.
int PasswordStrengthWidget::calculate(const QString &password) {
    if (password.isEmpty())
        return 0;
    int score = qMin(LENGTH_SCORE_LIMIT, password.size() * LENGTH_WEIGHT);
    if (password.contains(QRegularExpression("[a-z]"))) score += LOWERCASE_BONUS;
    if (password.contains(QRegularExpression("[A-Z]"))) score += UPPERCASE_BONUS;
    if (password.contains(QRegularExpression("[0-9]"))) score += DIGIT_BONUS;
    if (password.contains(QRegularExpression("[^A-Za-z0-9]"))) score += SYMBOL_BONUS;
    return qMin(MAX_SCORE, score);
}

// Предпочтительный размер виджета.
QSize PasswordStrengthWidget::sizeHint() const {
    return {PREFERRED_WIDTH, MIN_HEIGHT};
}

// Отрисовывает шкалу силы с цветовой градацией и подписью.
void PasswordStrengthWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRect bounds = rect().adjusted(BORDER_MARGIN, BORDER_MARGIN,
                                          -BORDER_MARGIN, -BORDER_MARGIN);

    QColor color = QColor("#ef4444");
    QString label = tr("Слабый");
    if (m_score >= EXCELLENT_SCORE) {
        color = QColor("#22c55e");
        label = tr("Отличный");
    } else if (m_score >= GOOD_SCORE) {
        color = QColor("#eab308");
        label = tr("Хороший");
    } else if (m_score >= FAIR_SCORE) {
        color = QColor("#f97316");
        label = tr("Средний");
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#263447"));
    const QRect barBounds = bounds.adjusted(0, 15, 0, -10);
    painter.drawRoundedRect(barBounds, CORNER_RADIUS, CORNER_RADIUS);
    painter.setBrush(color);
    painter.drawRoundedRect(barBounds.adjusted(
                                0, 0, -barBounds.width() * (MAX_SCORE - m_score) / MAX_SCORE, 0),
                            CORNER_RADIUS, CORNER_RADIUS);
    painter.setPen(QColor("#dbe7f4"));
    painter.setFont(QFont("Segoe UI", 10, QFont::DemiBold));
    painter.drawText(bounds.adjusted(0, -4, 0, 0), Qt::AlignLeft | Qt::AlignTop,
                     tr("Сила пароля"));
    painter.drawText(bounds.adjusted(0, -4, 0, 0), Qt::AlignRight | Qt::AlignTop,
                     QString("%1 — %2").arg(m_score).arg(label));
}
