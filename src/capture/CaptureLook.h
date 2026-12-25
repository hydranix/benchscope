// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/Frame.h"
#include "overlay/Guides.h"
#include "overlay/Shape.h"
#include "render/ColorPipeline.h"

#include <QImage>
#include <QList>

namespace benchscope {

// Everything that turns a camera frame into the picture on screen. It is a plain value, so
// captures can be rendered on any thread while the user keeps working.
struct CaptureLook {
    ColorPipeline colors;
    int quarterTurns = 0;
    bool mirrored = false;
    bool flipped = false;
    bool overlays = true;
    QList<Shape> shapes;
    Guides::Marks marks;
    Scale scale;

    // Renders in the full resolution of the camera.
    QImage render(const Frame &frame) const;
};

QByteArray encodeJpeg(const QImage &image, int quality);

} // namespace benchscope
