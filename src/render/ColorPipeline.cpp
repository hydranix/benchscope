// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/ColorPipeline.h"

#include "camera/Frame.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace benchscope {

QMatrix4x4 ColorPipeline::neutralMatrix()
{
    // Full-range BT.601, the encoding of every JPEG picture.
    return { 1.0F, 0.0F, 1.402F, 0.0F, //
        1.0F, -0.344136F, -0.714136F, 0.0F, //
        1.0F, 1.772F, 0.0F, 0.0F, //
        0.0F, 0.0F, 0.0F, 1.0F };
}

std::array<QRgb, 256> ColorPipeline::neutralTable()
{
    std::array<QRgb, 256> table { };
    for (int i = 0; i < 256; ++i) {
        table[static_cast<size_t>(i)] = qRgb(i, i, i);
    }
    return table;
}

QMatrix4x4 ColorPipeline::matrixFor(const Frame &frame) const
{
    QMatrix4x4 result = adjustment;
    if (frame.rec709) {
        const QMatrix4x4 rec709 { 1.0F, 0.0F, 1.5748F, 0.0F, //
            1.0F, -0.187324F, -0.468124F, 0.0F, //
            1.0F, 1.8556F, 0.0F, 0.0F, //
            0.0F, 0.0F, 0.0F, 1.0F };
        // Express BT.709 samples in BT.601 before the adjustment sees them.
        result = result * neutralMatrix().inverted() * rec709;
    }
    if (!frame.fullRange) {
        result.scale(255.0F / 219.0F, 255.0F / 224.0F, 255.0F / 224.0F);
        result.translate(-16.0F / 255.0F, 0.0F, 0.0F);
    }
    // Texture samples store zero chroma as 128.
    const float center = frame.hasChroma() ? 128.0F / 255.0F : 0.0F;
    result.translate(0.0F, -center, -center);
    return result;
}

QImage renderFrame(const Frame &frame, const ColorPipeline &pipeline)
{
    if (!frame.hasPixels()) {
        return { };
    }
    QImage image(frame.width, frame.height, QImage::Format_RGB32);
    const QMatrix4x4 matrix = pipeline.matrixFor(frame);

    // 16.16 fixed point for samples from 0 to 255.
    const auto fixed
        = [](float value) { return static_cast<qint32>(std::lround(value * 65536.0F)); };
    std::array<std::array<qint32, 4>, 3> m { };
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            m[row][column] = fixed(matrix(row, column));
        }
        m[row][3] = fixed(matrix(row, 3) * 255.0F + 0.5F);
    }
    std::array<quint8, 256> red { };
    std::array<quint8, 256> green { };
    std::array<quint8, 256> blue { };
    for (size_t i = 0; i < 256; ++i) {
        red[i] = static_cast<quint8>(qRed(pipeline.toneTable[i]));
        green[i] = static_cast<quint8>(qGreen(pipeline.toneTable[i]));
        blue[i] = static_cast<quint8>(qBlue(pipeline.toneTable[i]));
    }

    const Frame::Plane &luma = frame.planes[0];
    const Frame::Plane &chroma = frame.planes[1];
    const bool sharpen = pipeline.sharpening > 0.0F;
    const qint32 amount = fixed(pipeline.sharpening / 8.0F);
    std::vector<qint32> ys(static_cast<size_t>(frame.width));
    std::vector<qint32> us(static_cast<size_t>(frame.width));
    std::vector<qint32> vs(static_cast<size_t>(frame.width));

    for (int y = 0; y < frame.height; ++y) {
        const quint8 *row = frame.plane(0) + static_cast<qsizetype>(y) * luma.stride;
        if (sharpen) {
            const quint8 *above = y > 0 ? row - luma.stride : row;
            const quint8 *below = y + 1 < frame.height ? row + luma.stride : row;
            for (int x = 0; x < frame.width; ++x) {
                const int l = std::max(x - 1, 0);
                const int r = std::min(x + 1, frame.width - 1);
                const qint32 around = above[l] + above[x] + above[r] + row[l] + row[r] + below[l]
                    + below[x] + below[r];
                ys[x] = row[x] + ((amount * (8 * row[x] - around)) >> 16);
            }
        } else {
            std::copy_n(row, frame.width, ys.begin());
        }
        if (frame.hasChroma()) {
            const int line = std::min(y * chroma.height / frame.height, chroma.height - 1);
            const quint8 *u = frame.plane(1) + static_cast<qsizetype>(line) * chroma.stride;
            const quint8 *v = frame.plane(2) + static_cast<qsizetype>(line) * chroma.stride;
            for (int x = 0; x < frame.width; ++x) {
                const int column = x * chroma.width / frame.width;
                us[x] = u[column];
                vs[x] = v[column];
            }
        }

        QRgb *out = reinterpret_cast<QRgb *>(image.scanLine(y));
        const auto channel = [&](const std::array<qint32, 4> &c, int x) {
            const qint64 value = static_cast<qint64>(c[0]) * ys[x]
                + static_cast<qint64>(c[1]) * us[x] + static_cast<qint64>(c[2]) * vs[x] + c[3];
            return static_cast<size_t>(std::clamp<qint64>(value >> 16, 0, 255));
        };
        for (int x = 0; x < frame.width; ++x) {
            out[x] = qRgb(red[channel(m[0], x)], green[channel(m[1], x)], blue[channel(m[2], x)]);
        }
    }
    return image;
}

} // namespace benchscope
