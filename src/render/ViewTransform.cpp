// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/ViewTransform.h"

#include "app/Settings.h"

#include <algorithm>

namespace benchscope {

ViewTransform::ViewTransform(QObject *parent)
    : QObject(parent)
{
    const Settings settings;
    m_quarterTurns = std::clamp(settings.value(QStringLiteral("view/quarterTurns")).toInt(), 0, 3);
    m_mirrored = settings.value(QStringLiteral("view/mirrored")).toBool();
    m_flipped = settings.value(QStringLiteral("view/flipped")).toBool();
}

void ViewTransform::saveOrientation()
{
    Settings settings;
    settings.setValue(QStringLiteral("view/quarterTurns"), m_quarterTurns);
    settings.setValue(QStringLiteral("view/mirrored"), m_mirrored);
    settings.setValue(QStringLiteral("view/flipped"), m_flipped);
    Q_EMIT orientationChanged();
}

void ViewTransform::setImageSize(QSize size)
{
    if (m_imageSize == size) {
        return;
    }
    m_imageSize = size;
    constrainOffset();
    Q_EMIT changed();
}

void ViewTransform::setViewportSize(QSizeF size)
{
    if (m_viewportSize == size) {
        return;
    }
    m_viewportSize = size;
    constrainOffset();
    Q_EMIT changed();
}

void ViewTransform::setDevicePixelRatio(double ratio)
{
    if (ratio <= 0.0 || qFuzzyCompare(m_devicePixelRatio, ratio)) {
        return;
    }
    m_devicePixelRatio = ratio;
    constrainOffset();
    Q_EMIT changed();
}

double ViewTransform::fittedZoom() const
{
    if (m_imageSize.isEmpty() || m_viewportSize.isEmpty()) {
        return 1.0;
    }
    const QSize upright = m_quarterTurns % 2 == 0 ? m_imageSize : m_imageSize.transposed();
    return std::min(
               m_viewportSize.width() / upright.width(), m_viewportSize.height() / upright.height())
        * m_devicePixelRatio;
}

double ViewTransform::zoom() const { return m_fitted ? fittedZoom() : m_zoom; }

QSizeF ViewTransform::scaledSize() const
{
    const QSizeF upright = m_quarterTurns % 2 == 0 ? m_imageSize : m_imageSize.transposed();
    return upright * (zoom() / m_devicePixelRatio);
}

bool ViewTransform::isPannable() const
{
    const QSizeF size = scaledSize();
    return size.width() > m_viewportSize.width() + 0.5
        || size.height() > m_viewportSize.height() + 0.5;
}

QTransform ViewTransform::imageToView() const
{
    const double scale = zoom() / m_devicePixelRatio;
    QTransform transform;
    transform.translate(
        m_viewportSize.width() / 2.0 + m_offset.x(), m_viewportSize.height() / 2.0 + m_offset.y());
    transform.scale(m_mirrored ? -scale : scale, m_flipped ? -scale : scale);
    transform.rotate(rotation());
    transform.translate(-m_imageSize.width() / 2.0, -m_imageSize.height() / 2.0);
    return transform;
}

QTransform ViewTransform::orientation(
    QSize imageSize, int quarterTurns, bool mirrored, bool flipped)
{
    const QSize upright = quarterTurns % 2 == 0 ? imageSize : imageSize.transposed();
    QTransform transform;
    transform.translate(upright.width() / 2.0, upright.height() / 2.0);
    transform.scale(mirrored ? -1.0 : 1.0, flipped ? -1.0 : 1.0);
    transform.rotate(quarterTurns * 90.0);
    transform.translate(-imageSize.width() / 2.0, -imageSize.height() / 2.0);
    return transform;
}

QTransform ViewTransform::orientation() const
{
    return orientation(m_imageSize, m_quarterTurns, m_mirrored, m_flipped);
}

QPointF ViewTransform::toImage(QPointF viewPoint) const
{
    return imageToView().inverted().map(viewPoint);
}

QPointF ViewTransform::toView(QPointF imagePoint) const { return imageToView().map(imagePoint); }

void ViewTransform::fit()
{
    m_fitted = true;
    m_offset = { };
    Q_EMIT changed();
}

void ViewTransform::showActualSize()
{
    setZoom(1.0, { m_viewportSize.width() / 2.0, m_viewportSize.height() / 2.0 });
}

void ViewTransform::zoomBy(double factor, QPointF anchor) { setZoom(zoom() * factor, anchor); }

void ViewTransform::zoomBy(double factor)
{
    zoomBy(factor, { m_viewportSize.width() / 2.0, m_viewportSize.height() / 2.0 });
}

void ViewTransform::setZoom(double zoom, QPointF anchor)
{
    const QPointF held = toImage(anchor);
    m_zoom = std::clamp(zoom, kMinimumZoom, kMaximumZoom);
    m_fitted = false;
    m_offset += anchor - toView(held);
    constrainOffset();
    Q_EMIT changed();
}

void ViewTransform::panBy(double dx, double dy)
{
    m_offset += QPointF(dx, dy);
    constrainOffset();
    Q_EMIT changed();
}

void ViewTransform::constrainOffset()
{
    const QSizeF size = scaledSize();
    const double x = std::max(0.0, (size.width() - m_viewportSize.width()) / 2.0);
    const double y = std::max(0.0, (size.height() - m_viewportSize.height()) / 2.0);
    m_offset = { std::clamp(m_offset.x(), -x, x), std::clamp(m_offset.y(), -y, y) };
}

void ViewTransform::turn(int quarters)
{
    // A picture mirrored along one axis turns the other way round.
    const int direction = m_mirrored != m_flipped ? -quarters : quarters;
    m_quarterTurns = (m_quarterTurns + direction + 4) % 4;
    constrainOffset();
    saveOrientation();
    Q_EMIT changed();
}

void ViewTransform::rotateRight() { turn(1); }

void ViewTransform::rotateLeft() { turn(-1); }

void ViewTransform::setMirrored(bool mirrored)
{
    if (m_mirrored != mirrored) {
        m_mirrored = mirrored;
        saveOrientation();
        Q_EMIT changed();
    }
}

void ViewTransform::setFlipped(bool flipped)
{
    if (m_flipped != flipped) {
        m_flipped = flipped;
        saveOrientation();
        Q_EMIT changed();
    }
}

void ViewTransform::resetOrientation()
{
    m_quarterTurns = 0;
    m_mirrored = false;
    m_flipped = false;
    constrainOffset();
    saveOrientation();
    Q_EMIT changed();
}

} // namespace benchscope
