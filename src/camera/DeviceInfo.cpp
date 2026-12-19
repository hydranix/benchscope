// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/DeviceInfo.h"

#include <QCollator>
#include <QStringList>
#include <linux/videodev2.h>

namespace benchscope {

QString PixelFormat::fourccString() const
{
    QString text;
    for (int shift = 0; shift < 32; shift += 8) {
        text.append(QChar::fromLatin1(static_cast<char>((fourcc >> shift) & 0xff)));
    }
    return text;
}

bool DeviceInfo::isCaptureDevice() const
{
    constexpr quint32 memoryToMemory = V4L2_CAP_VIDEO_M2M | V4L2_CAP_VIDEO_M2M_MPLANE;
    return (capabilities & (V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_VIDEO_CAPTURE_MPLANE)) != 0
        && (capabilities & memoryToMemory) == 0 && (capabilities & V4L2_CAP_STREAMING) != 0;
}

QString DeviceInfo::vidPid() const
{
    if (vendorId.isEmpty() || productId.isEmpty()) {
        return { };
    }
    return vendorId + QLatin1Char(':') + productId;
}

QString DeviceInfo::formatSummary() const
{
    QStringList names;
    for (const PixelFormat &format : formats) {
        names.append(format.fourccString());
    }
    return names.join(QStringLiteral(", "));
}

bool devicePathLess(const QString &a, const QString &b)
{
    static const QCollator collator = [] {
        QCollator c;
        c.setNumericMode(true);
        return c;
    }();
    return collator.compare(a, b) < 0;
}

} // namespace benchscope
