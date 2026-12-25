// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QImage>
#include <QTransform>
#include <optional>

namespace benchscope {

// Finds the shift, rotation and scale that map pixels of the fixed picture to the matching
// pixels of the moving one. Turning the focus knob changes all three a little. Returns nothing
// when the pictures do not match.
std::optional<QTransform> alignImages(const QImage &fixed, const QImage &moving);

} // namespace benchscope
