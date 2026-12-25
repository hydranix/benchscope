// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "overlay/Scale.h"

#include <QColor>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QTransform>

class QPainter;

namespace benchscope {

// A drawing or measurement. Points are picture pixels, so shapes stick to the board.
struct Shape {
    enum Type {
        Pen,
        Line,
        Arrow,
        Rectangle,
        Ellipse,
        Text,
        Marker,
        Distance,
        Angle,
        Circle,
        Area,
    };

    Type type = Line;
    QList<QPointF> points;
    QColor color = Qt::red;
    double width = 3.0;
    QString text;
    int number = 0;

    bool operator==(const Shape &) const = default;

    bool isMeasurement() const { return type >= Distance; }
    // Length, degrees, diameter or square pixels, depending on the type.
    double measure() const;
    QString label(const Scale &scale) const;

    // Distance of a point to the drawn outline.
    double distanceTo(QPointF point) const;
    // Shapes with few points can be reshaped by dragging one of them.
    bool hasHandles() const { return type != Pen && type != Text && type != Marker; }
};

struct PaintStyle {
    // Picture pixels to painter coordinates.
    QTransform transform;
    // Size of one logical pixel in painter units; captures use more than one.
    double unit = 1.0;
    Scale scale;
};

// Area covered by a text or marker in painter coordinates.
QRectF labelBounds(const Shape &shape, const PaintStyle &style);

void paintShape(QPainter &painter, const Shape &shape, const PaintStyle &style);
void paintHandles(QPainter &painter, const Shape &shape, const PaintStyle &style);

} // namespace benchscope
