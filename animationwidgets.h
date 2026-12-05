#ifndef ANIMATIONWIDGETS_H
#define ANIMATIONWIDGETS_H

#include <QColor>
#include <QWidget>

class QGraphicsOpacityEffect;
class QPropertyAnimation;

class LoadingSpinner : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int angle READ angle WRITE setAngle)
    Q_PROPERTY(QColor spinnerColor READ spinnerColor WRITE setSpinnerColor)

public:
    explicit LoadingSpinner(QWidget *parent = nullptr);

    int angle() const;
    void setAngle(int angle);
    QColor spinnerColor() const;
    void setSpinnerColor(const QColor &color);

    void start();
    void stop();
    bool isRunning() const;
    void fadeIn(int duration = 250);
    void fadeOut(int duration = 250);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_angle = 0;
    QColor m_spinnerColor = QColor("#3498db");
    QPropertyAnimation *m_rotation = nullptr;
    QGraphicsOpacityEffect *m_opacity = nullptr;
};

#endif
