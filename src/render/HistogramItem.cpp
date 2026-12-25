// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/HistogramItem.h"

#include "camera/Frame.h"

#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

namespace benchscope {

namespace {

// Every n-th sample in both directions; plenty for a histogram.
Frame thinOut(const Frame &frame)
{
    const int step = std::max(1, frame.width / 240);
    Frame small;
    small.allocate({ frame.width / step, frame.height / step },
        frame.hasChroma() ? QSize(frame.width / step, frame.height / step) : QSize());
    small.fullRange = frame.fullRange;
    small.rec709 = frame.rec709;
    for (int plane = 0; plane < (frame.hasChroma() ? 3 : 1); ++plane) {
        const Frame::Plane &from = frame.planes[plane];
        const Frame::Plane &to = small.planes[plane];
        for (int y = 0; y < to.height; ++y) {
            const quint8 *source = frame.plane(plane)
                + static_cast<qsizetype>(y * from.height / to.height) * from.stride;
            quint8 *target = small.plane(plane) + static_cast<qsizetype>(y) * to.stride;
            for (int x = 0; x < to.width; ++x) {
                target[x] = source[x * from.width / to.width];
            }
        }
    }
    return small;
}

} // namespace

HistogramItem::HistogramItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &HistogramItem::refresh);
    m_timer.start(200);
}

HistogramItem::Counts HistogramItem::count(const Frame &frame, const ColorPipeline &pipeline)
{
    Counts counts { };
    const QImage image = renderFrame(thinOut(frame), pipeline);
    for (int y = 0; y < image.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            ++counts[0][static_cast<size_t>(qRed(line[x]))];
            ++counts[1][static_cast<size_t>(qGreen(line[x]))];
            ++counts[2][static_cast<size_t>(qBlue(line[x]))];
        }
    }
    return counts;
}

void HistogramItem::refresh()
{
    if (isVisible() && m_camera && m_adjustments && m_camera->frame()) {
        m_counts = count(*m_camera->frame(), m_adjustments->pipeline());
        update();
    }
}

void HistogramItem::paint(QPainter *painter)
{
    // A single dominant level must not flatten the rest, so the height is a square root.
    int peak = 1;
    for (const auto &channel : m_counts) {
        peak = std::max(peak, *std::ranges::max_element(channel));
    }
    const double scale = height() / std::sqrt(static_cast<double>(peak));
    const double step = width() / 255.0;

    painter->setRenderHint(QPainter::Antialiasing);
    painter->setCompositionMode(QPainter::CompositionMode_Plus);
    painter->setPen(Qt::NoPen);
    constexpr QRgb colors[] = { 0xffc0392b, 0xff27a052, 0xff2d6fc4 };
    for (size_t channel = 0; channel < m_counts.size(); ++channel) {
        QPainterPath path(QPointF(0.0, height()));
        for (size_t level = 0; level < 256; ++level) {
            path.lineTo(static_cast<double>(level) * step,
                height() - scale * std::sqrt(static_cast<double>(m_counts[channel][level])));
        }
        path.lineTo(width(), height());
        path.closeSubpath();
        painter->fillPath(path, QColor::fromRgb(colors[channel]));
    }
}

} // namespace benchscope
