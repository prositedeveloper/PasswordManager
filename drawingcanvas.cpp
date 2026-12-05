#include "drawingcanvas.h"

#include <QDebug>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>

DrawingCanvas::DrawingCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(480, 240);
    QPalette palette = this->palette();
    palette.setColor(QPalette::Window, Qt::white);
    setPalette(palette);
    setAutoFillBackground(true);
    qDebug() << "[DRAW_CREATE] DrawingCanvas";
}

void DrawingCanvas::setTool(DrawingTool tool)
{
    m_tool = tool;
    qDebug() << "[DRAW_TOOL]" << int(tool);
}

void DrawingCanvas::setColor(const QColor &color)
{
    m_color = color;
    qDebug() << "[DRAW_COLOR]" << color.name();
}

void DrawingCanvas::setAntialiasing(bool on)
{
    m_antialiasing = on;
    update();
    qDebug() << "[DRAW_AA]" << on;
}

void DrawingCanvas::clear()
{
    m_shapes.clear();
    m_drawing = false;
    update();
    emit shapesChanged(0);
    qDebug() << "[DRAW_CLEAR]";
}

void DrawingCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, m_antialiasing);

    for (const DrawingShape &shape : m_shapes)
        drawShape(painter, shape);
    if (m_drawing)
        drawShape(painter, m_current);

    qDebug() << "[DRAW_PAINT] фигур:" << m_shapes.size()
             << (m_drawing ? "+ резина" : "")
             << "| AA:" << m_antialiasing;
}

void DrawingCanvas::drawShape(QPainter &painter, const DrawingShape &shape) const
{
    painter.setPen(QPen(shape.penColor, shape.penWidth));
    const QRect rect = QRect(shape.start, shape.end).normalized();

    switch (shape.tool) {
    case DrawingTool::Line:
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(shape.start, shape.end);
        break;
    case DrawingTool::Rect:
        painter.setBrush(QBrush(shape.fillColor));
        painter.drawRect(rect);
        break;
    case DrawingTool::Ellipse:
        painter.setBrush(QBrush(shape.fillColor));
        painter.drawEllipse(rect);
        break;
    }
}

void DrawingCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    m_drawing = true;
    m_current = DrawingShape();
    m_current.tool = m_tool;
    m_current.penColor = m_color;
    m_current.fillColor = m_color;
    m_current.fillColor.setAlpha(60);
    m_current.start = event->position().toPoint();
    m_current.end = m_current.start;
    qDebug() << "[DRAW_MOUSE] press" << m_current.start;
    update();
}

void DrawingCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_drawing) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    m_current.end = event->position().toPoint();
    update();
}

void DrawingCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_drawing) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    m_current.end = event->position().toPoint();
    m_shapes.append(m_current);
    m_drawing = false;
    qDebug() << "[DRAW_MOUSE] release" << m_current.end
             << "| фигур:" << m_shapes.size();
    update();
    emit shapesChanged(m_shapes.size());
}
