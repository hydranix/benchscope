// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "overlay/Annotations.h"

#include "app/Settings.h"

#include <QLineF>
#include <algorithm>
#include <cmath>

namespace benchscope {

namespace {

const QString kColorKey = QStringLiteral("annotations/color");
const QString kWidthKey = QStringLiteral("annotations/width");

std::optional<Shape::Type> shapeOf(Annotations::Tool tool)
{
    switch (tool) {
    case Annotations::PenTool:
        return Shape::Pen;
    case Annotations::LineTool:
        return Shape::Line;
    case Annotations::ArrowTool:
        return Shape::Arrow;
    case Annotations::RectangleTool:
        return Shape::Rectangle;
    case Annotations::EllipseTool:
        return Shape::Ellipse;
    case Annotations::TextTool:
        return Shape::Text;
    case Annotations::MarkerTool:
        return Shape::Marker;
    case Annotations::DistanceTool:
        return Shape::Distance;
    case Annotations::AngleTool:
        return Shape::Angle;
    case Annotations::CircleTool:
        return Shape::Circle;
    case Annotations::AreaTool:
        return Shape::Area;
    default:
        return std::nullopt;
    }
}

// How close to a shape a click still counts, in picture pixels.
double reachIn(const QTransform &imageToView)
{
    constexpr double viewPixels = 9.0;
    return viewPixels / std::sqrt(std::abs(imageToView.determinant()));
}

// Lines snap to steps of 45 degrees, boxes become squares.
QPointF constrain(Shape::Type type, QPointF anchor, QPointF point)
{
    const QPointF delta = point - anchor;
    if (type == Shape::Rectangle || type == Shape::Ellipse) {
        const double side = std::max(std::abs(delta.x()), std::abs(delta.y()));
        return anchor + QPointF(std::copysign(side, delta.x()), std::copysign(side, delta.y()));
    }
    QLineF line(anchor, point);
    line.setAngle(std::round(line.angle() / 45.0) * 45.0);
    return line.p2();
}

} // namespace

// Lists share their data, so keeping both states is cheap and every edit undoes the same way.
class Annotations::ReplaceCommand : public QUndoCommand {
public:
    ReplaceCommand(Annotations *owner, QList<Shape> before, QList<Shape> after)
        : m_owner(owner)
        , m_before(std::move(before))
        , m_after(std::move(after))
    {
    }

    void undo() override { apply(m_before); }
    void redo() override { apply(m_after); }

private:
    void apply(const QList<Shape> &shapes)
    {
        m_owner->m_shapes = shapes;
        m_owner->m_selected = -1;
    }

    Annotations *m_owner;
    QList<Shape> m_before;
    QList<Shape> m_after;
};

Annotations::Annotations(QObject *parent)
    : QObject(parent)
{
    const Settings settings;
    m_color = QColor(settings.value(kColorKey, QStringLiteral("#ff5252")).toString());
    m_lineWidth = std::clamp(settings.value(kWidthKey, 3.0).toDouble(), 1.0, 12.0);
    m_undo.setUndoLimit(200);
}

void Annotations::setTool(Tool tool)
{
    if (m_tool == tool) {
        return;
    }
    finish();
    m_draft.reset();
    m_tool = tool;
    if (tool != SelectTool) {
        m_selected = -1;
    }
    Q_EMIT toolChanged();
    Q_EMIT changed();
}

void Annotations::restyleSelected()
{
    if (m_selected < 0) {
        return;
    }
    QList<Shape> shapes = m_shapes;
    shapes[m_selected].color = m_color;
    shapes[m_selected].width = m_lineWidth;
    if (shapes != m_shapes) {
        commit(shapes, m_selected);
    }
}

void Annotations::setColor(const QColor &color)
{
    if (m_color == color || !color.isValid()) {
        return;
    }
    m_color = color;
    Settings().setValue(kColorKey, color.name());
    restyleSelected();
    Q_EMIT styleChanged();
}

void Annotations::setLineWidth(double width)
{
    const double clamped = std::clamp(width, 1.0, 12.0);
    if (qFuzzyCompare(m_lineWidth, clamped)) {
        return;
    }
    m_lineWidth = clamped;
    Settings().setValue(kWidthKey, clamped);
    restyleSelected();
    Q_EMIT styleChanged();
}

void Annotations::setShown(bool shown)
{
    if (m_shown != shown) {
        m_shown = shown;
        Q_EMIT changed();
    }
}

bool Annotations::isLineSelected() const
{
    return m_selected >= 0 && m_shapes.at(m_selected).type == Shape::Distance;
}

double Annotations::selectedLength() const
{
    return isLineSelected() ? m_shapes.at(m_selected).measure() : 0.0;
}

void Annotations::commit(const QList<Shape> &shapes, int selected)
{
    m_undo.push(new ReplaceCommand(this, m_shapes, shapes));
    m_selected = selected;
    Q_EMIT changed();
}

void Annotations::addShape(Shape shape)
{
    QList<Shape> shapes = m_shapes;
    shapes.append(std::move(shape));
    const int last = static_cast<int>(shapes.size()) - 1;
    // A fresh distance stays selected, ready to be used as the scale.
    commit(shapes, shapes.at(last).type == Shape::Distance ? last : -1);
}

void Annotations::press(QPointF point, const QTransform &imageToView)
{
    setShown(true);
    if (m_tool == SelectTool) {
        pressSelect(point, imageToView);
        return;
    }
    const auto type = shapeOf(m_tool);
    if (!type) {
        return;
    }
    m_selected = -1;
    if (*type == Shape::Text) {
        Q_EMIT textRequested(point);
        return;
    }
    if (m_draft && m_draft->type == *type) {
        // The last point follows the pointer and becomes fixed now.
        const bool closes = *type == Shape::Area && m_draft->points.size() > 3
            && QLineF(point, m_draft->points.constFirst()).length() <= reachIn(imageToView);
        if (closes) {
            finish();
            return;
        }
        m_draft->points.last() = point;
        if (*type == Shape::Angle && m_draft->points.size() == 3) {
            finish();
            return;
        }
        m_draft->points.append(point);
        Q_EMIT changed();
        return;
    }

    Shape shape;
    shape.type = *type;
    shape.color = m_color;
    shape.width = m_lineWidth;
    shape.points = { point };
    if (*type == Shape::Marker) {
        int highest = 0;
        for (const Shape &other : std::as_const(m_shapes)) {
            highest = std::max(highest, other.number);
        }
        shape.number = highest + 1;
        addShape(shape);
        return;
    }
    if (*type != Shape::Pen) {
        shape.points.append(point);
    }
    m_draft = shape;
    Q_EMIT changed();
}

void Annotations::pressSelect(QPointF point, const QTransform &imageToView)
{
    const double reach = reachIn(imageToView);
    m_grabbedHandle = -1;
    if (m_selected >= 0 && m_shapes.at(m_selected).hasHandles()) {
        const QList<QPointF> &points = m_shapes.at(m_selected).points;
        for (int i = 0; i < points.size(); ++i) {
            if (QLineF(point, points.at(i)).length() <= reach) {
                m_grabbedHandle = i;
            }
        }
    }
    if (m_grabbedHandle < 0) {
        m_selected = -1;
        double nearest = reach;
        for (int i = 0; i < m_shapes.size(); ++i) {
            const Shape &shape = m_shapes.at(i);
            const bool isLabel = shape.type == Shape::Text || shape.type == Shape::Marker;
            const bool inside = isLabel
                && labelBounds(shape, { imageToView, 1.0, { } }).contains(imageToView.map(point));
            const double distance = inside ? 0.0 : shape.distanceTo(point);
            // Later shapes lie on top, so they win a tie.
            if (distance <= nearest) {
                m_selected = i;
                nearest = distance;
            }
        }
    }
    m_moving = m_selected >= 0;
    m_beforeMove = m_shapes;
    m_grabbedAt = point;
    Q_EMIT changed();
}

void Annotations::drag(QPointF point, bool constrained)
{
    if (m_tool == SelectTool) {
        if (!m_moving) {
            return;
        }
        Shape shape = m_beforeMove.at(m_selected);
        if (m_grabbedHandle >= 0) {
            const bool isPair = shape.points.size() == 2;
            shape.points[m_grabbedHandle] = constrained && isPair
                ? constrain(shape.type, shape.points.at(1 - m_grabbedHandle), point)
                : point;
        } else {
            for (QPointF &corner : shape.points) {
                corner += point - m_grabbedAt;
            }
        }
        m_shapes[m_selected] = shape;
        Q_EMIT changed();
        return;
    }
    if (!m_draft) {
        return;
    }
    if (m_draft->type == Shape::Pen) {
        if (m_draft->points.constLast() != point) {
            m_draft->points.append(point);
        }
    } else {
        const qsizetype size = m_draft->points.size();
        m_draft->points.last()
            = constrained ? constrain(m_draft->type, m_draft->points.at(size - 2), point) : point;
    }
    Q_EMIT changed();
}

void Annotations::hover(QPointF point)
{
    if (m_draft && (m_draft->type == Shape::Angle || m_draft->type == Shape::Area)) {
        m_draft->points.last() = point;
        Q_EMIT changed();
    }
}

void Annotations::release(const QTransform &imageToView)
{
    if (m_tool == SelectTool) {
        if (m_moving && m_shapes != m_beforeMove) {
            const QList<Shape> moved = m_shapes;
            m_shapes = m_beforeMove;
            commit(moved, m_selected);
        }
        m_moving = false;
        return;
    }
    if (!m_draft) {
        return;
    }
    const QList<QPointF> &points = m_draft->points;
    if (m_draft->type == Shape::Angle || m_draft->type == Shape::Area) {
        // Dragging the first side works as well as clicking its two ends.
        if (points.size() == 2
            && QLineF(points.at(0), points.at(1)).length() > reachIn(imageToView)) {
            m_draft->points.append(points.at(1));
            Q_EMIT changed();
        }
        return;
    }
    finish();
}

void Annotations::finish()
{
    if (!m_draft) {
        return;
    }
    Shape shape = *m_draft;
    m_draft.reset();
    if (shape.type == Shape::Area || shape.type == Shape::Angle) {
        // A double click leaves the same corner twice.
        const auto repeated = std::ranges::unique(
            shape.points, [](QPointF a, QPointF b) { return QLineF(a, b).length() < 1.0; });
        shape.points.erase(repeated.begin(), repeated.end());
    }
    const qsizetype needed = shape.type == Shape::Pen             ? 1
        : shape.type == Shape::Area || shape.type == Shape::Angle ? 3
                                                                  : 2;
    const bool isPoint = shape.type != Shape::Pen && shape.points.size() == 2
        && QLineF(shape.points.at(0), shape.points.at(1)).length() < 1.0;
    if (shape.points.size() >= needed && !isPoint) {
        addShape(shape);
    } else {
        Q_EMIT changed();
    }
}

bool Annotations::cancel()
{
    if (!m_draft && m_selected < 0) {
        return false;
    }
    if (m_draft) {
        m_draft.reset();
    } else {
        m_selected = -1;
    }
    Q_EMIT changed();
    return true;
}

void Annotations::addText(QPointF point, const QString &text)
{
    if (text.trimmed().isEmpty()) {
        return;
    }
    Shape shape;
    shape.type = Shape::Text;
    shape.points = { point };
    shape.color = m_color;
    shape.width = m_lineWidth;
    shape.text = text.trimmed();
    addShape(shape);
}

void Annotations::undo()
{
    if (m_draft) {
        m_draft.reset();
    } else {
        m_undo.undo();
    }
    Q_EMIT changed();
}

void Annotations::redo()
{
    m_undo.redo();
    Q_EMIT changed();
}

void Annotations::removeSelected()
{
    if (m_selected >= 0) {
        QList<Shape> shapes = m_shapes;
        shapes.removeAt(m_selected);
        commit(shapes, -1);
    }
}

void Annotations::clear()
{
    m_draft.reset();
    if (!m_shapes.isEmpty()) {
        commit({ }, -1);
    }
}

QString Annotations::report(const Scale &scale) const
{
    QStringList lines;
    int number = 0;
    for (const Shape &shape : m_shapes) {
        if (shape.isMeasurement()) {
            lines.append(QStringLiteral("%1\t%2").arg(++number).arg(shape.label(scale)));
        }
    }
    return lines.join(QLatin1Char('\n'));
}

} // namespace benchscope
