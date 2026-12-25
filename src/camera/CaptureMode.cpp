// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/CaptureMode.h"

#include "camera/Decoder.h"
#include "camera/DeviceListing.h"

#include <QCoreApplication>
#include <algorithm>
#include <tuple>

namespace benchscope {

namespace {

QString fourccText(quint32 fourcc)
{
    PixelFormat format;
    format.fourcc = fourcc;
    return format.fourccString().trimmed();
}

void appendModes(
    QList<CaptureMode> &modes, quint32 fourcc, quint32 width, quint32 height, const FrameSize &size)
{
    if (size.intervals.isEmpty()) {
        modes.append({ fourcc, width, height, { } });
        return;
    }
    // A range starts with its shortest interval, which is the fastest rate.
    const qsizetype count = size.intervalsAreRange ? 1 : size.intervals.size();
    for (qsizetype i = 0; i < count; ++i) {
        modes.append({ fourcc, width, height, size.intervals.at(i) });
    }
}

bool fits(quint32 value, quint32 minimum, quint32 maximum, quint32 step)
{
    return value >= minimum && value <= maximum && (step <= 1 || (value - minimum) % step == 0);
}

} // namespace

QString CaptureMode::label() const
{
    const QString size = QStringLiteral("%1 × %2").arg(width).arg(height);
    if (interval.numerator == 0) {
        return QStringLiteral("%1, %2").arg(size, fourccText(fourcc));
    }
    return QCoreApplication::translate("CaptureMode", "%1, %2 fps, %3")
        .arg(size, formatFrameRate(interval), fourccText(fourcc));
}

QString CaptureMode::key() const
{
    return QStringLiteral("%1-%2x%3-%4/%5")
        .arg(fourccText(fourcc))
        .arg(width)
        .arg(height)
        .arg(interval.numerator)
        .arg(interval.denominator);
}

QList<CaptureMode> captureModes(const DeviceInfo &device)
{
    constexpr std::pair<quint32, quint32> commonSizes[] = { { 2592, 1944 }, { 1920, 1080 },
        { 1600, 1200 }, { 1280, 960 }, { 1280, 720 }, { 800, 600 }, { 640, 480 }, { 320, 240 } };

    QList<CaptureMode> modes;
    for (const PixelFormat &format : device.formats) {
        if (!Decoder::supports(format.fourcc)) {
            continue;
        }
        for (const FrameSize &size : format.sizes) {
            if (!size.isRange) {
                appendModes(modes, format.fourcc, size.width, size.height, size);
                continue;
            }
            appendModes(modes, format.fourcc, size.maxWidth, size.maxHeight, size);
            for (const auto &[width, height] : commonSizes) {
                const bool isMaximum = width == size.maxWidth && height == size.maxHeight;
                if (!isMaximum && fits(width, size.width, size.maxWidth, size.stepWidth)
                    && fits(height, size.height, size.maxHeight, size.stepHeight)) {
                    appendModes(modes, format.fourcc, width, height, size);
                }
            }
        }
    }
    std::ranges::stable_sort(modes, [](const CaptureMode &a, const CaptureMode &b) {
        return std::tuple(quint64(a.width) * a.height, a.interval.fps())
            > std::tuple(quint64(b.width) * b.height, b.interval.fps());
    });
    // Some firmware lists the same mode more than once.
    QList<CaptureMode> unique;
    for (const CaptureMode &mode : std::as_const(modes)) {
        if (!unique.contains(mode)) {
            unique.append(mode);
        }
    }
    return unique;
}

int preferredMode(const QList<CaptureMode> &modes)
{
    constexpr double fluidRate = 24.0;
    const auto score = [](const CaptureMode &mode) {
        const quint64 pixels = quint64(mode.width) * mode.height;
        return std::tuple(mode.interval.fps() >= fluidRate, pixels, mode.interval.fps(),
            Decoder::isJpeg(mode.fourcc));
    };
    const auto best = std::ranges::max_element(modes, { }, score);
    return best == modes.end() ? -1 : static_cast<int>(best - modes.begin());
}

} // namespace benchscope
