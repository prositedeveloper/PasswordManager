#ifndef DRAWINGCANVAS_H
#define DRAWINGCANVAS_H

#include <QList>
#include <QWidget>

#include "drawingshape.h"

class QMouseEvent;
class QPaintEvent;
class QPainter;

class DrawingCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit DrawingCanvas(QWidget *parent = nullptr);

    void setTool(DrawingTool tool);
    void setColor(const QColor &color);
    void setAntialiasing(bool on);
    void clear();
    int shapeCount() const { return m_shapes.size(); }

signals:
    void shapesChanged(int count);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void drawShape(QPainter &painter, const DrawingShape &shape) const;

    QList<DrawingShape> m_shapes;
    DrawingShape m_current;
    bool m_drawing = false;
    DrawingTool m_tool = DrawingTool::Line;
    QColor m_color = Qt::black;
    bool m_antialiasing = true;
};

#endif
