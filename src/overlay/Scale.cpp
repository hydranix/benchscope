// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "overlay/Scale.h"

#include <QLocale>
#include <algorithm>
#include <cmath>

namespace benchscope {

namespace {

// Four significant digits are more than any of these cameras resolve.
QString number(double value)
{
    const int magnitude = value > 0.0 ? static_cast<int>(std::floor(std::log10(value))) : 0;
    return QLocale().toString(value, 'f', std::clamp(3 - magnitude, 0, 3));
}

} // namespace

double Scale::millimetersPer(int unit)
{
    switch (unit) {
    case Micrometers:
        return 0.001;
    case Mils:
        return 0.0254;
    case Inches:
        return 25.4;
    default:
        return 1.0;
    }
}

QString Scale::unitName() const
{
    if (!isCalibrated()) {
        return QStringLiteral("px");
    }
    switch (unit) {
    case Micrometers:
        return QStringLiteral("µm");
    case Mils:
        return QStringLiteral("mil");
    case Inches:
        return QStringLiteral("in");
    default:
        return QStringLiteral("mm");
    }
}

double Scale::pixelsPerUnit() const
{
    return isCalibrated() ? millimetersPer(unit) / millimetersPerPixel : 1.0;
}

QString Scale::length(double pixels) const
{
    return number(pixels / pixelsPerUnit()) + QLatin1Char(' ') + unitName();
}

QString Scale::area(double squarePixels) const
{
    const double factor = pixelsPerUnit();
    return number(squarePixels / (factor * factor)) + QLatin1Char(' ') + unitName()
        + QStringLiteral("²");
}

double Scale::niceStep(double minimum)
{
    if (minimum <= 0.0) {
        return 1.0;
    }
    const double decade = std::pow(10.0, std::floor(std::log10(minimum)));
    for (const double factor : { 1.0, 2.0, 5.0 }) {
        if (factor * decade >= minimum * (1.0 - 1e-9)) {
            return factor * decade;
        }
    }
    return 10.0 * decade;
}

} // namespace benchscope
