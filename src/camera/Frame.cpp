// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/Frame.h"

#include <QImage>
#include <algorithm>
#include <atomic>
#include <ctime>

namespace benchscope {

void Frame::allocate(QSize pictureSize, QSize chromaSize)
{
    // Texture uploads want rows aligned to four bytes.
    const auto alignedStride = [](int bytes) { return (bytes + 3) & ~3; };

    width = pictureSize.width();
    height = pictureSize.height();
    qsizetype total = 0;
    for (int i = 0; i < 3; ++i) {
        const QSize size = i == 0 ? pictureSize : chromaSize;
        planes[i] = { total, size.width(), size.height(), alignedStride(size.width()) };
        total += static_cast<qsizetype>(planes[i].stride) * size.height();
    }
    pixels.resize(static_cast<size_t>(total));
}

std::shared_ptr<Frame> FramePool::acquire()
{
    for (const std::shared_ptr<Frame> &frame : m_frames) {
        if (frame.use_count() == 1) {
            // Pairs with the release of the last outside reference on another thread.
            std::atomic_thread_fence(std::memory_order_acquire);
            frame->jpeg.resize(0);
            frame->sharpness = -1.0;
            return frame;
        }
    }
    constexpr size_t maximumIdleFrames = 8;
    auto frame = std::make_shared<Frame>();
    if (m_frames.size() < maximumIdleFrames) {
        m_frames.push_back(frame);
    }
    return frame;
}

void assignImage(Frame &frame, const QImage &image)
{
    const QImage source = image.convertToFormat(QImage::Format_RGB32);
    const QSize chroma((source.width() + 1) / 2, (source.height() + 1) / 2);
    frame.allocate(source.size(), chroma);
    frame.fullRange = true;
    frame.rec709 = false;

    const auto clampByte
        = [](float value) { return static_cast<quint8>(std::clamp(value + 0.5F, 0.0F, 255.0F)); };
    for (int y = 0; y < source.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(source.constScanLine(y));
        quint8 *luma = frame.plane(0) + static_cast<qsizetype>(y) * frame.planes[0].stride;
        for (int x = 0; x < source.width(); ++x) {
            const auto r = static_cast<float>(qRed(line[x]));
            const auto g = static_cast<float>(qGreen(line[x]));
            const auto b = static_cast<float>(qBlue(line[x]));
            luma[x] = clampByte(0.299F * r + 0.587F * g + 0.114F * b);
        }
    }
    for (int y = 0; y < chroma.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(source.constScanLine(y * 2));
        quint8 *u = frame.plane(1) + static_cast<qsizetype>(y) * frame.planes[1].stride;
        quint8 *v = frame.plane(2) + static_cast<qsizetype>(y) * frame.planes[2].stride;
        for (int x = 0; x < chroma.width(); ++x) {
            const auto r = static_cast<float>(qRed(line[x * 2]));
            const auto g = static_cast<float>(qGreen(line[x * 2]));
            const auto b = static_cast<float>(qBlue(line[x * 2]));
            u[x] = clampByte(-0.168736F * r - 0.331264F * g + 0.5F * b + 128.0F);
            v[x] = clampByte(0.5F * r - 0.418688F * g - 0.081312F * b + 128.0F);
        }
    }
}

double measureSharpness(const Frame &frame)
{
    const int left = std::max(1, frame.width / 4);
    const int top = std::max(1, frame.height / 4);
    const int right = std::min(frame.width - 1, frame.width - frame.width / 4);
    const int bottom = std::min(frame.height - 1, frame.height - frame.height / 4);
    if (!frame.hasPixels() || right <= left || bottom <= top) {
        return 0.0;
    }
    const int stride = frame.planes[0].stride;
    qint64 sum = 0;
    qint64 squares = 0;
    for (int y = top; y < bottom; ++y) {
        const quint8 *row = frame.plane(0) + static_cast<qsizetype>(y) * stride;
        qint32 rowSum = 0;
        qint32 rowSquares = 0;
        qint64 rowSquaresTotal = 0;
        int pending = 0;
        for (int x = left; x < right; ++x) {
            const qint32 value
                = 4 * row[x] - row[x - 1] - row[x + 1] - row[x - stride] - row[x + stride];
            rowSum += value;
            rowSquares += value * value;
            // 1020 squared fits 2000 times into 32 bits.
            if (++pending == 2000) {
                rowSquaresTotal += rowSquares;
                rowSquares = 0;
                pending = 0;
            }
        }
        sum += rowSum;
        squares += rowSquaresTotal + rowSquares;
    }
    const double count = static_cast<double>(right - left) * (bottom - top);
    const double mean = static_cast<double>(sum) / count;
    return static_cast<double>(squares) / count - mean * mean;
}

qint64 monotonicNow()
{
    timespec now { };
    clock_gettime(CLOCK_MONOTONIC, &now);
    return static_cast<qint64>(now.tv_sec) * 1'000'000'000 + now.tv_nsec;
}

} // namespace benchscope
