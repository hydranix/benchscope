// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/CameraController.h"
#include "render/Adjustments.h"

#include <QPointer>
#include <QQuickPaintedItem>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>
#include <array>

namespace benchscope {

// Red, green and blue histogram of the adjusted picture, refreshed a few times per second.
class HistogramItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(benchscope::CameraController *camera MEMBER m_camera REQUIRED)
    Q_PROPERTY(benchscope::Adjustments *adjustments MEMBER m_adjustments REQUIRED)

public:
    using Counts = std::array<std::array<int, 256>, 3>;

    explicit HistogramItem(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    static Counts count(const Frame &frame, const ColorPipeline &pipeline);

private:
    void refresh();

    QPointer<CameraController> m_camera;
    QPointer<Adjustments> m_adjustments;
    QTimer m_timer;
    Counts m_counts { };
};

} // namespace benchscope
