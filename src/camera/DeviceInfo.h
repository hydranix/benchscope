// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QList>
#include <QString>
#include <QtGlobal>

namespace benchscope {

struct FrameInterval {
    quint32 numerator = 0;
    quint32 denominator = 0;

    double fps() const
    {
        return numerator == 0 ? 0.0 : static_cast<double>(denominator) / numerator;
    }
    bool operator==(const FrameInterval &) const = default;
};

struct FrameSize {
    quint32 width = 0;
    quint32 height = 0;
    // Stepwise and continuous sizes: [width x height] is the minimum, the fields below the
    // maximum and the step. For discrete sizes they stay zero and isRange is false.
    bool isRange = false;
    quint32 maxWidth = 0;
    quint32 maxHeight = 0;
    quint32 stepWidth = 0;
    quint32 stepHeight = 0;
    // Discrete intervals, or {minimum, maximum} when intervalsAreRange is set.
    bool intervalsAreRange = false;
    QList<FrameInterval> intervals;

    bool operator==(const FrameSize &) const = default;
};

struct PixelFormat {
    quint32 fourcc = 0;
    QString description;
    bool compressed = false;
    QList<FrameSize> sizes;

    QString fourccString() const;
    bool operator==(const PixelFormat &) const = default;
};

struct DeviceInfo {
    QString path;
    QString cardName;
    QString driver;
    QString busInfo;
    QString vendorId;
    QString productId;
    QString serial;
    quint32 capabilities = 0;
    // Wired into the computer, like a laptop webcam.
    bool builtIn = false;
    QList<PixelFormat> formats;

    bool isCaptureDevice() const;
    bool hasFormats() const { return !formats.isEmpty(); }
    // The card name without the parts that do not help to tell cameras apart.
    QString displayName() const;
    QString vidPid() const;
    // Recognizes the same camera after it was replugged or got another device node.
    QString identity() const;
    QString formatSummary() const;
    bool operator==(const DeviceInfo &) const = default;
};

bool devicePathLess(const QString &a, const QString &b);

} // namespace benchscope
