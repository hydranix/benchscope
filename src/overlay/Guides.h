// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "overlay/Shape.h"

#include <QObject>
#include <QSize>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

// The fixed marks on top of the picture: crosshair, grid and scale bar.
class Guides : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(bool crosshair READ hasCrosshair WRITE setCrosshair NOTIFY changed)
    Q_PROPERTY(bool grid READ hasGrid WRITE setGrid NOTIFY changed)
    Q_PROPERTY(bool scaleBar READ hasScaleBar WRITE setScaleBar NOTIFY changed)

public:
    struct Marks {
        bool crosshair = false;
        bool grid = false;
        bool scaleBar = false;
    };

    explicit Guides(QObject *parent = nullptr);

    const Marks &marks() const { return m_marks; }
    bool hasCrosshair() const { return m_marks.crosshair; }
    void setCrosshair(bool shown) { set(m_marks.crosshair, shown); }
    bool hasGrid() const { return m_marks.grid; }
    void setGrid(bool shown) { set(m_marks.grid, shown); }
    bool hasScaleBar() const { return m_marks.scaleBar; }
    void setScaleBar(bool shown) { set(m_marks.scaleBar, shown); }

Q_SIGNALS:
    void changed();

private:
    void set(bool &mark, bool shown);

    Marks m_marks;
};

// Paints the marks for a picture of the given size into the visible area.
void paintGuides(QPainter &painter, const Guides::Marks &marks, QSize imageSize,
    const QRectF &visible, const PaintStyle &style);

} // namespace benchscope
