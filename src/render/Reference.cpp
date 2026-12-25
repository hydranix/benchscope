// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/Reference.h"

#include "focus/ImageAligner.h"

#include <algorithm>

namespace benchscope {

Reference::Reference(QObject *parent)
    : QObject(parent)
{
    m_worker.setMaxThreadCount(1);
    m_blinkTimer.setInterval(600);
    connect(&m_blinkTimer, &QTimer::timeout, this, [this] {
        m_blinkOn = !m_blinkOn;
        Q_EMIT changed();
    });
}

Reference::~Reference() { m_worker.waitForDone(); }

void Reference::setImage(const QImage &image)
{
    // Large enough for every camera and small enough for every graphics card.
    constexpr int maximumSide = 4096;
    m_image = std::max(image.width(), image.height()) > maximumSide
        ? image.scaled(maximumSide, maximumSide, Qt::KeepAspectRatio, Qt::SmoothTransformation)
        : image;
    if (m_image.isNull()) {
        m_blinkTimer.stop();
    } else if (m_mode == Blink) {
        m_blinkTimer.start();
    }
    resetAlignment();
}

void Reference::setMode(Mode mode)
{
    if (m_mode == mode) {
        return;
    }
    m_mode = mode;
    if (mode == Blink && isLoaded()) {
        m_blinkTimer.start();
    } else {
        m_blinkTimer.stop();
    }
    Q_EMIT changed();
}

void Reference::setAmount(double amount)
{
    m_amount = std::clamp(amount, 0.0, 1.0);
    Q_EMIT changed();
}

void Reference::setOffsetX(double percent)
{
    m_offset.setX(std::clamp(percent, -50.0, 50.0));
    Q_EMIT changed();
}

void Reference::setOffsetY(double percent)
{
    m_offset.setY(std::clamp(percent, -50.0, 50.0));
    Q_EMIT changed();
}

void Reference::setZoom(double percent)
{
    m_zoom = std::clamp(percent, 50.0, 200.0);
    Q_EMIT changed();
}

void Reference::resetAlignment()
{
    m_alignment = { };
    m_offset = { };
    m_zoom = 100.0;
    Q_EMIT changed();
}

void Reference::alignTo(const QImage &picture)
{
    if (!isLoaded() || m_aligning || picture.isNull()) {
        return;
    }
    m_aligning = true;
    Q_EMIT changed();
    m_worker.start([this, picture, reference = m_image] {
        const auto found = alignImages(picture, reference);
        QMetaObject::invokeMethod(
            this,
            [this, found, picture, key = reference.cacheKey()] {
                m_aligning = false;
                if (!found) {
                    Q_EMIT failed(tr("The reference does not match the picture. Move it by hand."));
                } else if (m_image.cacheKey() == key) {
                    resetAlignment();
                    m_alignment = QTransform::fromScale(picture.width(), picture.height()) * *found
                        * QTransform::fromScale(1.0 / m_image.width(), 1.0 / m_image.height());
                }
                Q_EMIT changed();
            },
            Qt::QueuedConnection);
    });
}

void Reference::applyTo(VideoMaterial::Look &look) const
{
    if (!isLoaded()) {
        return;
    }
    switch (m_mode) {
    case Blend:
        look.referenceMode = VideoMaterial::ReferenceMode::Blend;
        look.referenceAmount = static_cast<float>(m_amount);
        break;
    case Difference:
        look.referenceMode = VideoMaterial::ReferenceMode::Difference;
        look.referenceAmount = static_cast<float>(m_amount);
        break;
    case Split:
        look.referenceMode = VideoMaterial::ReferenceMode::Split;
        look.referenceAmount = static_cast<float>(m_amount);
        break;
    case Blink:
        look.referenceMode = VideoMaterial::ReferenceMode::Blend;
        look.referenceAmount = m_blinkOn ? 1.0F : 0.0F;
        break;
    }
    // The manual shift moves the reference, so the lookup moves the other way.
    QTransform lookup;
    lookup.translate(0.5, 0.5);
    lookup.scale(100.0 / m_zoom, 100.0 / m_zoom);
    lookup.translate(-0.5 - m_offset.x() / 100.0, -0.5 - m_offset.y() / 100.0);
    look.referenceMatrix = QMatrix4x4(lookup * m_alignment);
}

} // namespace benchscope
