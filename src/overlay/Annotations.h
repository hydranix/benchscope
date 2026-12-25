// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "overlay/Shape.h"

#include <QColor>
#include <QObject>
#include <QUndoStack>
#include <QtQmlIntegration/qqmlintegration.h>
#include <optional>

namespace benchscope {

// The drawings on the picture and the tool that edits them. All positions are picture pixels.
class Annotations : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(Tool tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY styleChanged)
    Q_PROPERTY(double lineWidth READ lineWidth WRITE setLineWidth NOTIFY styleChanged)
    Q_PROPERTY(bool shown READ isShown WRITE setShown NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY changed)
    Q_PROPERTY(bool drafting READ isDrafting NOTIFY changed)
    Q_PROPERTY(bool lineSelected READ isLineSelected NOTIFY changed)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY changed)

public:
    enum Tool {
        NoTool,
        SelectTool,
        PenTool,
        LineTool,
        ArrowTool,
        RectangleTool,
        EllipseTool,
        TextTool,
        MarkerTool,
        DistanceTool,
        AngleTool,
        CircleTool,
        AreaTool,
    };
    Q_ENUM(Tool)

    explicit Annotations(QObject *parent = nullptr);

    Tool tool() const { return m_tool; }
    void setTool(Tool tool);
    QColor color() const { return m_color; }
    // Also recolors the selected shape, like the width does.
    void setColor(const QColor &color);
    double lineWidth() const { return m_lineWidth; }
    void setLineWidth(double width);
    bool isShown() const { return m_shown; }
    void setShown(bool shown);

    const QList<Shape> &shapes() const { return m_shapes; }
    // The shape being drawn, not part of shapes() yet.
    const std::optional<Shape> &draft() const { return m_draft; }
    bool isDrafting() const { return m_draft.has_value(); }
    int selected() const { return m_selected; }
    int count() const { return static_cast<int>(m_shapes.size()); }
    bool hasSelection() const { return m_selected >= 0; }
    // A selected distance can be used to calibrate.
    bool isLineSelected() const;
    double selectedLength() const;
    bool canUndo() const { return m_undo.canUndo() || m_draft; }
    bool canRedo() const { return m_undo.canRedo(); }

    // Pointer input. The transform decides how far a finger's width reaches in the picture.
    void press(QPointF point, const QTransform &imageToView);
    void drag(QPointF point, bool constrained);
    void hover(QPointF point);
    void release(const QTransform &imageToView);

    // Completes a shape with any number of points.
    Q_INVOKABLE void finish();
    // Drops the shape in progress, then the selection. Returns false when there was neither.
    Q_INVOKABLE bool cancel();
    Q_INVOKABLE void addText(QPointF point, const QString &text);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void removeSelected();
    Q_INVOKABLE void clear();

    // One line per measurement, for the clipboard.
    QString report(const Scale &scale) const;

Q_SIGNALS:
    void changed();
    void toolChanged();
    void styleChanged();
    void textRequested(QPointF point);

private:
    class ReplaceCommand;

    void commit(const QList<Shape> &shapes, int selected);
    void addShape(Shape shape);
    void pressSelect(QPointF point, const QTransform &imageToView);
    void restyleSelected();

    Tool m_tool = NoTool;
    QColor m_color;
    double m_lineWidth = 3.0;
    bool m_shown = true;

    QList<Shape> m_shapes;
    std::optional<Shape> m_draft;
    int m_selected = -1;
    QUndoStack m_undo;

    // State while the select tool moves something.
    QList<Shape> m_beforeMove;
    QPointF m_grabbedAt;
    int m_grabbedHandle = -1;
    bool m_moving = false;
};

} // namespace benchscope
