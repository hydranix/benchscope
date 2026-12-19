// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/DeviceInfo.h"

#include <QList>
#include <QString>

namespace benchscope {

QString formatFrameRate(const FrameInterval &interval);
QString formatDeviceListing(const QList<DeviceInfo> &devices);

} // namespace benchscope
