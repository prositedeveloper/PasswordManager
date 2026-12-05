#ifndef DRAWINGSHAPE_H
#define DRAWINGSHAPE_H

#include <QColor>
#include <QPoint>

enum class DrawingTool {
    Line,
    Rect,
    Ellipse
};

struct DrawingShape
{
    DrawingTool tool = DrawingTool::Line;
    QPoint start;
    QPoint end;
    QColor penColor = Qt::black;
    QColor fillColor = Qt::transparent;
    int penWidth = 2;
};

#endif
