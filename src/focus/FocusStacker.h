// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QImage>
#include <QList>
#include <atomic>
#include <functional>

namespace benchscope {

// Merges pictures taken at different focus positions into one that is sharp everywhere.
// Pictures must be in the order they were taken. Those that cannot be aligned are left out.
// Returns a null image when canceled or when fewer than two pictures match.
QImage stackFocus(const QList<QImage> &pictures, const std::atomic<bool> &canceled,
    const std::function<void(double)> &progress);

} // namespace benchscope
