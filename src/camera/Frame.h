// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QByteArray>
#include <QSize>
#include <QtGlobal>
#include <array>
#include <memory>
#include <vector>

class QImage;

namespace benchscope {

// One picture as planar 8-bit YUV. Frames are immutable once published, so every thread can
// read them without locking.
struct Frame {
    struct Plane {
        qsizetype offset = 0;
        int width = 0;
        int height = 0;
        int stride = 0;
    };

    int width = 0;
    int height = 0;
    // Y, U and V. Greyscale frames leave the two chroma planes empty.
    std::array<Plane, 3> planes;
    std::vector<quint8> pixels;
    bool fullRange = true;
    bool rec709 = false;

    // The camera's own compressed picture, empty for uncompressed formats.
    QByteArray jpeg;

    qint64 timestampNs = 0;
    quint32 sequence = 0;
    // Focus measure of the picture center, negative when it was not requested.
    double sharpness = -1.0;

    bool hasPixels() const { return width > 0 && !pixels.empty(); }
    bool hasChroma() const { return planes[1].width > 0; }
    QSize size() const { return { width, height }; }
    const quint8 *plane(int index) const { return pixels.data() + planes[index].offset; }
    quint8 *plane(int index) { return pixels.data() + planes[index].offset; }

    // Lays the planes out for a picture whose chroma has the given size.
    void allocate(QSize pictureSize, QSize chromaSize);
};

using FramePtr = std::shared_ptr<const Frame>;

// Recycles frames nobody holds any more, so streaming does not allocate.
class FramePool {
public:
    std::shared_ptr<Frame> acquire();

private:
    std::vector<std::shared_ptr<Frame>> m_frames;
};

// Converts to full-range BT.601 with 4:2:0 chroma.
void assignImage(Frame &frame, const QImage &image);

// Variance of the Laplacian in the central quarter of the picture.
double measureSharpness(const Frame &frame);

qint64 monotonicNow();

} // namespace benchscope
