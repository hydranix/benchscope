// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QString>

namespace benchscope {

// Converts picture pixels to physical lengths. Without a calibration it counts pixels.
struct Scale {
    enum Unit {
        Millimeters,
        Micrometers,
        Mils,
        Inches,
    };

    double millimetersPerPixel = 0.0;
    int unit = Millimeters;

    bool isCalibrated() const { return millimetersPerPixel > 0.0; }
    // Size of one unit in picture pixels.
    double pixelsPerUnit() const;

    QString length(double pixels) const;
    QString area(double squarePixels) const;
    QString unitName() const;

    static double millimetersPer(int unit);
    // The smallest 1, 2 or 5 times a power of ten that is not below the minimum.
    static double niceStep(double minimum);

    bool operator==(const Scale &) const = default;
};

} // namespace benchscope
