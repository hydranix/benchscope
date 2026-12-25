// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QImage>
#include <QMatrix4x4>
#include <QRgb>
#include <array>

namespace benchscope {

struct Frame;

// The complete way from camera YUV to the picture on screen. The shader and renderFrame()
// evaluate the same three steps, so saved pictures match the live view:
// sharpen the luma, apply the matrix, look every channel up in the tone table.
struct ColorPipeline {
    // Applied to full-range (Y, U - 0.5, V - 0.5, 1).
    QMatrix4x4 adjustment = neutralMatrix();
    std::array<QRgb, 256> toneTable = neutralTable();
    float sharpening = 0.0F;

    static QMatrix4x4 neutralMatrix();
    static std::array<QRgb, 256> neutralTable();

    // Includes the range expansion and color encoding of the frame.
    QMatrix4x4 matrixFor(const Frame &frame) const;
    bool operator==(const ColorPipeline &) const = default;
};

// Renders in native resolution on the calling thread.
QImage renderFrame(const Frame &frame, const ColorPipeline &pipeline);

} // namespace benchscope
