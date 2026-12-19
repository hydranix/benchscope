// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/DeviceListing.h"

#include <QCoreApplication>
#include <QStringList>

namespace benchscope {

namespace {

QString formatRates(const FrameSize &size)
{
    if (size.intervals.isEmpty()) {
        return QCoreApplication::translate("DeviceListing", "unknown fps");
    }
    QStringList rates;
    for (const FrameInterval &interval : size.intervals) {
        rates.append(formatFrameRate(interval));
    }
    const QString separator = size.intervalsAreRange ? QStringLiteral(" – ") : QStringLiteral(", ");
    return rates.join(separator) + QLatin1Char(' ')
        + QCoreApplication::translate("DeviceListing", "fps");
}

QString formatSize(const FrameSize &size)
{
    const auto dimensions = [](quint32 width, quint32 height) {
        return QStringLiteral("%1x%2").arg(width).arg(height);
    };
    if (!size.isRange) {
        return dimensions(size.width, size.height);
    }
    return QCoreApplication::translate("DeviceListing", "%1 – %2 (step %3)")
        .arg(dimensions(size.width, size.height), dimensions(size.maxWidth, size.maxHeight),
            dimensions(size.stepWidth, size.stepHeight));
}

} // namespace

QString formatFrameRate(const FrameInterval &interval)
{
    QString text = QString::number(interval.fps(), 'f', 2);
    while (text.endsWith(QLatin1Char('0'))) {
        text.chop(1);
    }
    if (text.endsWith(QLatin1Char('.'))) {
        text.chop(1);
    }
    return text;
}

QString formatDeviceListing(const QList<DeviceInfo> &devices)
{
    if (devices.isEmpty()) {
        return QCoreApplication::translate("DeviceListing", "No capture devices found.")
            + QLatin1Char('\n');
    }

    QString out;
    for (const DeviceInfo &device : devices) {
        out += QStringLiteral("%1: %2\n").arg(device.path, device.cardName);

        QStringList details {
            QCoreApplication::translate("DeviceListing", "driver %1").arg(device.driver),
            QCoreApplication::translate("DeviceListing", "bus %1").arg(device.busInfo)
        };
        if (!device.vidPid().isEmpty()) {
            details.append(
                QCoreApplication::translate("DeviceListing", "USB ID %1").arg(device.vidPid()));
        }
        if (!device.serial.isEmpty()) {
            details.append(
                QCoreApplication::translate("DeviceListing", "serial %1").arg(device.serial));
        }
        out += QStringLiteral("  ") + details.join(QStringLiteral(", ")) + QLatin1Char('\n');

        for (const PixelFormat &format : device.formats) {
            out += QStringLiteral("  %1 (%2%3)\n")
                       .arg(format.fourccString(), format.description,
                           format.compressed
                               ? QCoreApplication::translate("DeviceListing", ", compressed")
                               : QString());
            for (const FrameSize &size : format.sizes) {
                out += QStringLiteral("    %1: %2\n").arg(formatSize(size), formatRates(size));
            }
        }
        out += QLatin1Char('\n');
    }
    out.chop(1);
    return out;
}

} // namespace benchscope
