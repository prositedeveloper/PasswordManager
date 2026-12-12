#include "PasswordStrengthWidget.h"

#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>

PasswordStrengthWidget::PasswordStrengthWidget(QWidget *parent)
    : QWidget(parent), m_animation(this, "score") {
    setMinimumHeight(54);
    m_animation.setDuration(320);
    m_animation.setEasingCurve(QEasingCurve::OutCubic);
}

int PasswordStrengthWidget::score() const {
    return m_score;
}

void PasswordStrengthWidget::setScore(int score) {
    score = qBound(0, score, 100);
    if (m_score == score)
        return;
    m_score = score;
    update();
}

void PasswordStrengthWidget::animateToScore(int score) {
    score = qBound(0, score, 100);
    if (m_score == score)
        return;
    m_animation.stop();
    m_animation.setStartValue(m_score);
    m_animation.setEndValue(score);
    m_animation.start();
}

int PasswordStrengthWidget::calculate(const QString &password) {
    if (password.isEmpty())
        return 0;
    int score = qMin(40, password.size() * 4);
    if (password.contains(QRegularExpression("[a-z]"))) score += 10;
    if (password.contains(QRegularExpression("[A-Z]"))) score += 15;
    if (password.contains(QRegularExpression("[0-9]"))) score += 15;
    if (password.contains(QRegularExpression("[^A-Za-z0-9]"))) score += 20;
    return qMin(100, score);
}

QSize PasswordStrengthWidget::sizeHint() const {
    return {260, 54};
}

void PasswordStrengthWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRect bounds = rect().adjusted(8, 8, -8, -8);

    QColor color = QColor("#ef4444");
    QString label = tr("Слабый");
    if (m_score >= 80) {
        color = QColor("#22c55e");
        label = tr("Отличный");
    } else if (m_score >= 60) {
        color = QColor("#eab308");
        label = tr("Хороший");
    } else if (m_score >= 35) {
        color = QColor("#f97316");
        label = tr("Средний");
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#263447"));
    const QRect barBounds = bounds.adjusted(0, 15, 0, -10);
    painter.drawRoundedRect(barBounds, 6, 6);
    painter.setBrush(color);
    painter.drawRoundedRect(barBounds.adjusted(
                                0, 0, -barBounds.width() * (100 - m_score) / 100, 0),
                            6, 6);
    painter.setPen(QColor("#dbe7f4"));
    painter.setFont(QFont("Segoe UI", 10, QFont::DemiBold));
    painter.drawText(bounds.adjusted(0, -4, 0, 0), Qt::AlignLeft | Qt::AlignTop,
                     tr("Сила пароля"));
    painter.drawText(bounds.adjusted(0, -4, 0, 0), Qt::AlignRight | Qt::AlignTop,
                     QString("%1 — %2").arg(m_score).arg(label));
}
