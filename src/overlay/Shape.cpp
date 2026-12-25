// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "overlay/Shape.h"

#include <QFontMetricsF>
#include <QLineF>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <algorithm>
#include <cmath>
#include <limits>

namespace benchscope {

namespace {

double segmentDistance(QPointF point, QPointF a, QPointF b)
{
    const QPointF along = b - a;
    const double squared = QPointF::dotProduct(along, along);
    const double t = squared > 0.0
        ? std::clamp(QPointF::dotProduct(point - a, along) / squared, 0.0, 1.0)
        : 0.0;
    return QLineF(point, a + t * along).length();
}

double pathDistance(QPointF point, const QList<QPointF> &points, bool closed)
{
    double nearest = points.isEmpty() ? std::numeric_limits<double>::max()
                                      : QLineF(point, points.constFirst()).length();
    for (qsizetype i = 1; i < points.size(); ++i) {
        nearest = std::min(nearest, segmentDistance(point, points.at(i - 1), points.at(i)));
    }
    if (closed && points.size() > 2) {
        nearest
            = std::min(nearest, segmentDistance(point, points.constLast(), points.constFirst()));
    }
    return nearest;
}

QList<QPointF> corners(const Shape &shape)
{
    const QRectF box = QRectF(shape.points.at(0), shape.points.at(1)).normalized();
    return { box.topLeft(), box.topRight(), box.bottomRight(), box.bottomLeft() };
}

// An ellipse as a polygon, so rotated views need no special case.
QList<QPointF> outline(const Shape &shape)
{
    const QPointF a = shape.points.at(0);
    const QPointF b = shape.points.at(1);
    const QPointF center = (a + b) / 2.0;
    double rx = std::abs(b.x() - a.x()) / 2.0;
    double ry = std::abs(b.y() - a.y()) / 2.0;
    if (shape.type == Shape::Circle) {
        rx = ry = QLineF(a, b).length() / 2.0;
    }
    constexpr int steps = 72;
    QList<QPointF> points;
    for (int i = 0; i < steps; ++i) {
        const double angle = 2.0 * M_PI * i / steps;
        points.append(center + QPointF(rx * std::cos(angle), ry * std::sin(angle)));
    }
    return points;
}

double polygonArea(const QList<QPointF> &points)
{
    double doubled = 0.0;
    for (qsizetype i = 0; i < points.size(); ++i) {
        const QPointF &a = points.at(i);
        const QPointF &b = points.at((i + 1) % points.size());
        doubled += a.x() * b.y() - b.x() * a.y();
    }
    return std::abs(doubled) / 2.0;
}

QFont labelFont(double unit, double pixels)
{
    QFont font;
    font.setPixelSize(std::max(1, static_cast<int>(std::lround(pixels * unit))));
    font.setWeight(QFont::DemiBold);
    return font;
}

QFont textFont(const Shape &shape, double unit)
{
    return labelFont(unit, 14.0 + 3.0 * shape.width);
}

double markerRadius(const Shape &shape, double unit) { return (11.0 + shape.width) * unit; }

// Draws every line twice: a dark, wider one below keeps it readable on any board.
void strokePath(QPainter &painter, const QPainterPath &path, const Shape &shape, double unit)
{
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(0, 0, 0, 110), (shape.width + 2.0) * unit, Qt::SolidLine,
        Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(path);
    painter.setPen(
        QPen(shape.color, shape.width * unit, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(path);
}

void paintLabel(QPainter &painter, QPointF center, const QString &text, double unit)
{
    const QFont font = labelFont(unit, 13.0);
    const QFontMetricsF metrics(font);
    QRectF box(0, 0, metrics.horizontalAdvance(text) + 12.0 * unit, metrics.height() + 4.0 * unit);
    box.moveCenter(center);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(16, 18, 20, 215));
    painter.drawRoundedRect(box, 4.0 * unit, 4.0 * unit);
    painter.setPen(Qt::white);
    painter.setFont(font);
    painter.drawText(box, Qt::AlignCenter, text);
}

void addEndTick(QPainterPath &path, QPointF end, QPointF other, double size)
{
    const QLineF line(end, other);
    if (line.length() <= 0.0) {
        return;
    }
    const QPointF normal(-line.dy() / line.length(), line.dx() / line.length());
    path.moveTo(end - normal * size);
    path.lineTo(end + normal * size);
}

QPainterPath polyline(const QList<QPointF> &points, bool closed)
{
    QPainterPath path;
    if (points.isEmpty()) {
        return path;
    }
    path.moveTo(points.constFirst());
    for (qsizetype i = 1; i < points.size(); ++i) {
        path.lineTo(points.at(i));
    }
    if (closed) {
        path.closeSubpath();
    }
    return path;
}

// A freehand line smoothed through the midpoints of its samples.
QPainterPath smoothLine(const QList<QPointF> &points)
{
    if (points.size() < 3) {
        return polyline(points, false);
    }
    QPainterPath path(points.constFirst());
    for (qsizetype i = 1; i + 1 < points.size(); ++i) {
        path.quadTo(points.at(i), (points.at(i) + points.at(i + 1)) / 2.0);
    }
    path.lineTo(points.constLast());
    return path;
}

} // namespace

double Shape::measure() const
{
    switch (type) {
    case Distance:
    case Circle:
        return points.size() >= 2 ? QLineF(points.at(0), points.at(1)).length() : 0.0;
    case Angle: {
        if (points.size() < 3) {
            return 0.0;
        }
        const double angle
            = QLineF(points.at(1), points.at(0)).angleTo(QLineF(points.at(1), points.at(2)));
        return std::min(angle, 360.0 - angle);
    }
    case Area:
        return polygonArea(points);
    default:
        return 0.0;
    }
}

QString Shape::label(const Scale &scale) const
{
    switch (type) {
    case Distance:
        return scale.length(measure());
    case Circle:
        return QStringLiteral("⌀ ") + scale.length(measure());
    case Angle:
        return QLocale().toString(measure(), 'f', 1) + QStringLiteral("°");
    case Area:
        return scale.area(measure());
    default:
        return { };
    }
}

double Shape::distanceTo(QPointF point) const
{
    if (points.isEmpty()) {
        return std::numeric_limits<double>::max();
    }
    switch (type) {
    case Rectangle:
        return pathDistance(point, corners(*this), true);
    case Ellipse:
    case Circle:
        return std::min(pathDistance(point, outline(*this), true),
            type == Circle ? pathDistance(point, points, false)
                           : std::numeric_limits<double>::max());
    case Area:
        return pathDistance(point, points, true);
    default:
        return pathDistance(point, points, false);
    }
}

QRectF labelBounds(const Shape &shape, const PaintStyle &style)
{
    if (shape.points.isEmpty()) {
        return { };
    }
    const QPointF anchor = style.transform.map(shape.points.constFirst());
    if (shape.type == Shape::Marker) {
        const double radius = markerRadius(shape, style.unit);
        return { anchor - QPointF(radius, radius), QSizeF(2.0 * radius, 2.0 * radius) };
    }
    const QFontMetricsF metrics(textFont(shape, style.unit));
    double width = 0.0;
    const QStringList lines = shape.text.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        width = std::max(width, metrics.horizontalAdvance(line));
    }
    return { anchor, QSizeF(width, metrics.lineSpacing() * static_cast<double>(lines.size())) };
}

void paintShape(QPainter &painter, const Shape &shape, const PaintStyle &style)
{
    if (shape.points.isEmpty()) {
        return;
    }
    const double unit = style.unit;
    const auto mapped = [&](const QList<QPointF> &points) {
        QList<QPointF> result;
        result.reserve(points.size());
        for (const QPointF &point : points) {
            result.append(style.transform.map(point));
        }
        return result;
    };
    const QList<QPointF> points = mapped(shape.points);
    const bool isPair = points.size() >= 2;
    painter.setRenderHint(QPainter::Antialiasing);

    switch (shape.type) {
    case Shape::Pen:
        strokePath(painter, smoothLine(points), shape, unit);
        break;
    case Shape::Line:
        strokePath(painter, polyline(points, false), shape, unit);
        break;
    case Shape::Arrow:
        if (isPair) {
            QPainterPath path = polyline(points, false);
            const QLineF shaft(points.at(1), points.at(0));
            const double head = std::min((10.0 + 3.0 * shape.width) * unit, shaft.length() * 0.6);
            for (const double angle : { 28.0, -28.0 }) {
                QLineF barb = shaft;
                barb.setLength(head);
                barb.setAngle(shaft.angle() + angle);
                path.moveTo(barb.p1());
                path.lineTo(barb.p2());
            }
            strokePath(painter, path, shape, unit);
        }
        break;
    case Shape::Rectangle:
        if (isPair) {
            strokePath(painter, polyline(mapped(corners(shape)), true), shape, unit);
        }
        break;
    case Shape::Ellipse:
        if (isPair) {
            strokePath(painter, polyline(mapped(outline(shape)), true), shape, unit);
        }
        break;
    case Shape::Text: {
        QPainterPath path;
        const QFont font = textFont(shape, unit);
        const QFontMetricsF metrics(font);
        double baseline = points.constFirst().y() + metrics.ascent();
        for (const QString &line : shape.text.split(QLatin1Char('\n'))) {
            path.addText(QPointF(points.constFirst().x(), baseline), font, line);
            baseline += metrics.lineSpacing();
        }
        painter.strokePath(path,
            QPen(QColor(0, 0, 0, 170), 3.0 * unit, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.fillPath(path, shape.color);
        break;
    }
    case Shape::Marker: {
        const double radius = markerRadius(shape, unit);
        painter.setPen(QPen(QColor(0, 0, 0, 140), 1.5 * unit));
        painter.setBrush(shape.color);
        painter.drawEllipse(points.constFirst(), radius, radius);
        painter.setPen(shape.color.lightnessF() > 0.62 ? Qt::black : Qt::white);
        painter.setFont(labelFont(unit, 12.0 + shape.width));
        painter.drawText(QRectF(points.constFirst() - QPointF(radius, radius),
                             QSizeF(2.0 * radius, 2.0 * radius)),
            Qt::AlignCenter, QString::number(shape.number));
        break;
    }
    case Shape::Distance:
        if (isPair) {
            QPainterPath path = polyline(points, false);
            addEndTick(path, points.at(0), points.at(1), 7.0 * unit);
            addEndTick(path, points.at(1), points.at(0), 7.0 * unit);
            strokePath(painter, path, shape, unit);
            // Beside the line, so the measured detail stays visible.
            const QLineF line(points.at(0), points.at(1));
            QPointF normal(0.0, -1.0);
            if (line.length() > 0.0) {
                normal = QPointF(line.dy(), -line.dx()) / line.length();
                if (normal.y() > 0.0) {
                    normal = -normal;
                }
            }
            paintLabel(
                painter, line.center() + normal * 20.0 * unit, shape.label(style.scale), unit);
        }
        break;
    case Shape::Angle:
        strokePath(painter, polyline(points, false), shape, unit);
        if (points.size() >= 3) {
            const QPointF vertex = points.at(1);
            QLineF first(vertex, points.at(0));
            QLineF second(vertex, points.at(2));
            const double radius = std::min({ 28.0 * unit, first.length(), second.length() });
            double sweep = first.angleTo(second);
            if (sweep > 180.0) {
                sweep -= 360.0;
            }
            QPainterPath arc;
            const QRectF box(vertex - QPointF(radius, radius), QSizeF(2 * radius, 2 * radius));
            arc.arcMoveTo(box, first.angle());
            arc.arcTo(box, first.angle(), sweep);
            strokePath(painter, arc, shape, unit);
            QLineF middle(vertex, vertex + QPointF(1.0, 0.0));
            middle.setAngle(first.angle() + sweep / 2.0);
            middle.setLength(radius + 26.0 * unit);
            paintLabel(painter, middle.p2(), shape.label(style.scale), unit);
        }
        break;
    case Shape::Circle:
        if (isPair) {
            strokePath(painter, polyline(mapped(outline(shape)), true), shape, unit);
            Shape thin = shape;
            thin.width = 1.0;
            strokePath(painter, polyline(points, false), thin, unit);
            // Above the circle when it is too small to hold the text.
            const double radius = QLineF(points.at(0), points.at(1)).length() / 2.0;
            const double lift = radius < 60.0 * unit ? radius + 18.0 * unit : 0.0;
            paintLabel(painter, (points.at(0) + points.at(1)) / 2.0 - QPointF(0.0, lift),
                shape.label(style.scale), unit);
        }
        break;
    case Shape::Area:
        if (points.size() >= 3) {
            QColor fill = shape.color;
            fill.setAlphaF(0.18F);
            painter.fillPath(polyline(points, true), fill);
        }
        strokePath(painter, polyline(points, points.size() >= 3), shape, unit);
        if (points.size() >= 3) {
            paintLabel(
                painter, QPolygonF(points).boundingRect().center(), shape.label(style.scale), unit);
        }
        break;
    }
}

void paintHandles(QPainter &painter, const Shape &shape, const PaintStyle &style)
{
    painter.setRenderHint(QPainter::Antialiasing);
    if (!shape.hasHandles()) {
        if (!shape.points.isEmpty()) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(Qt::white, 1.5 * style.unit, Qt::DashLine));
            const QRectF box = shape.type == Shape::Pen
                ? style.transform.mapRect(QPolygonF(shape.points).boundingRect())
                : labelBounds(shape, style);
            const double margin = 6.0 * style.unit;
            painter.drawRoundedRect(box.adjusted(-margin, -margin, margin, margin), 4.0, 4.0);
        }
        return;
    }
    painter.setPen(QPen(QColor(20, 22, 24), 1.5 * style.unit));
    painter.setBrush(Qt::white);
    for (const QPointF &point : shape.points) {
        painter.drawEllipse(style.transform.map(point), 5.0 * style.unit, 5.0 * style.unit);
    }
}

} // namespace benchscope
