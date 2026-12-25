// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/DeviceInfo.h"

#include <QList>
#include <QString>

namespace benchscope {

// A pixel format, size and frame rate the camera can deliver together.
struct CaptureMode {
    quint32 fourcc = 0;
    quint32 width = 0;
    quint32 height = 0;
    FrameInterval interval;

    QString label() const;
    // Stable text form for the settings file.
    QString key() const;
    bool operator==(const CaptureMode &) const = default;
};

// Every mode BenchScope can decode, largest picture first.
QList<CaptureMode> captureModes(const DeviceInfo &device);

// The largest fluid mode, or -1 for an empty list.
int preferredMode(const QList<CaptureMode> &modes);

} // namespace benchscope
