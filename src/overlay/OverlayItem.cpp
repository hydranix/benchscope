// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "overlay/OverlayItem.h"

#include <QPainter>

namespace benchscope {

OverlayItem::OverlayItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void OverlayItem::paint(QPainter *painter)
{
    if (!m_view || !m_annotations || !m_calibration || !m_guides || m_view->imageSize().isEmpty()) {
        return;
    }
    const QSize size = m_view->imageSize();
    PaintStyle style;
    style.transform = m_view->imageToView();
    style.scale = m_calibration->scaleFor(size.width());

    const QRectF visible = style.transform.mapRect(QRectF(QPointF(), size)) & boundingRect();
    paintGuides(*painter, m_guides->marks(), size, visible, style);
    if (!m_annotations->isShown()) {
        return;
    }
    const QList<Shape> &shapes = m_annotations->shapes();
    for (const Shape &shape : shapes) {
        paintShape(*painter, shape, style);
    }
    if (m_annotations->draft()) {
        paintShape(*painter, *m_annotations->draft(), style);
    }
    if (m_annotations->selected() >= 0) {
        paintHandles(*painter, shapes.at(m_annotations->selected()), style);
    }
}

void OverlayItem::press(QPointF position)
{
    m_annotations->press(m_view->toImage(position), m_view->imageToView());
}

void OverlayItem::drag(QPointF position, bool constrained)
{
    m_annotations->drag(m_view->toImage(position), constrained);
}

void OverlayItem::hover(QPointF position) { m_annotations->hover(m_view->toImage(position)); }

void OverlayItem::release() { m_annotations->release(m_view->imageToView()); }

} // namespace benchscope
