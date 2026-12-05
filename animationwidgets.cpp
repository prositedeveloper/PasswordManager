#include "animationwidgets.h"

#include <QDebug>
#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QPaintEvent>
#include <QPainter>
#include <QPropertyAnimation>

LoadingSpinner::LoadingSpinner(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(72, 72);

    m_opacity = new QGraphicsOpacityEffect(this);
    m_opacity->setOpacity(0.0);
    setGraphicsEffect(m_opacity);

    m_rotation = new QPropertyAnimation(this, "angle", this);
    m_rotation->setStartValue(0);
    m_rotation->setEndValue(360);
    m_rotation->setDuration(1000);
    m_rotation->setLoopCount(-1);
    m_rotation->setEasingCurve(QEasingCurve::Linear);
    qDebug() << "[LAB8] LoadingSpinner created";
}

int LoadingSpinner::angle() const
{
    return m_angle;
}

void LoadingSpinner::setAngle(int angle)
{
    m_angle = angle;
    update();
}

QColor LoadingSpinner::spinnerColor() const
{
    return m_spinnerColor;
}

void LoadingSpinner::setSpinnerColor(const QColor &color)
{
    m_spinnerColor = color;
    update();
}

void LoadingSpinner::start()
{
    m_rotation->start();
    qDebug() << "[LAB8] spinner start";
}

void LoadingSpinner::stop()
{
    m_rotation->stop();
    qDebug() << "[LAB8] spinner stop";
}

bool LoadingSpinner::isRunning() const
{
    return m_rotation->state() == QAbstractAnimation::Running;
}

void LoadingSpinner::fadeIn(int duration)
{
    auto *animation = new QPropertyAnimation(m_opacity, "opacity", this);
    animation->setDuration(duration);
    animation->setStartValue(m_opacity->opacity());
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutQuad);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void LoadingSpinner::fadeOut(int duration)
{
    auto *animation = new QPropertyAnimation(m_opacity, "opacity", this);
    animation->setDuration(duration);
    animation->setStartValue(m_opacity->opacity());
    animation->setEndValue(0.0);
    animation->setEasingCurve(QEasingCurve::OutQuad);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void LoadingSpinner::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.save();
    painter.translate(rect().center());
    painter.rotate(m_angle);

    const int radius = 24;
    const int dotSize = 7;
    for (int i = 0; i < 12; ++i) {
        painter.save();
        painter.rotate(i * 30);
        QColor color = m_spinnerColor;
        color.setAlpha(35 + (220 * i) / 11);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(QRect(-dotSize / 2, -radius - dotSize / 2,
                                  dotSize, dotSize));
        painter.restore();
    }
    painter.restore();
}
