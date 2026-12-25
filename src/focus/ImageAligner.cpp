// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "focus/ImageAligner.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace benchscope {

namespace {

// Brightness normalized to mean 0 and deviation 1, so exposure changes do not matter.
struct Plane {
    int width = 0;
    int height = 0;
    std::vector<float> values;

    float at(int x, int y) const
    {
        return values[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)];
    }

    // Bilinear; the position must lie at least one pixel inside.
    float sample(double x, double y) const
    {
        const int left = static_cast<int>(x);
        const int top = static_cast<int>(y);
        const auto fx = static_cast<float>(x - left);
        const auto fy = static_cast<float>(y - top);
        const float upper = at(left, top) * (1.0F - fx) + at(left + 1, top) * fx;
        const float lower = at(left, top + 1) * (1.0F - fx) + at(left + 1, top + 1) * fx;
        return upper * (1.0F - fy) + lower * fy;
    }
};

Plane planeOf(const QImage &image, int width)
{
    const int height = std::max(8, image.height() * width / image.width());
    const QImage small
        = image.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
              .convertToFormat(QImage::Format_Grayscale8);
    Plane plane { width, height, { } };
    plane.values.reserve(static_cast<size_t>(width) * static_cast<size_t>(height));
    double sum = 0.0;
    double squares = 0.0;
    for (int y = 0; y < height; ++y) {
        const uchar *line = small.constScanLine(y);
        for (int x = 0; x < width; ++x) {
            const double value = line[x];
            plane.values.push_back(static_cast<float>(value));
            sum += value;
            squares += value * value;
        }
    }
    const double count = static_cast<double>(plane.values.size());
    const double mean = sum / count;
    const double deviation = std::sqrt(std::max(squares / count - mean * mean, 1.0));
    for (float &value : plane.values) {
        value = static_cast<float>((value - mean) / deviation);
    }
    return plane;
}

// x' = a x - b y + tx, y' = b x + a y + ty, measured from the picture center in units of
// the picture width. That makes it independent of the resolution.
struct Similarity {
    double a = 1.0;
    double b = 0.0;
    double tx = 0.0;
    double ty = 0.0;
};

// Correlation of the overlap, 1 for a perfect match.
double correlation(const Plane &fixed, const Plane &moving, const Similarity &s)
{
    const double cx = fixed.width / 2.0;
    const double cy = fixed.height / 2.0;
    double products = 0.0;
    double fixedSquares = 0.0;
    double movingSquares = 0.0;
    qint64 count = 0;
    for (int y = 0; y < fixed.height; ++y) {
        for (int x = 0; x < fixed.width; ++x) {
            const double dx = x - cx;
            const double dy = y - cy;
            const double mx = s.a * dx - s.b * dy + s.tx * fixed.width + cx;
            const double my = s.b * dx + s.a * dy + s.ty * fixed.width + cy;
            if (mx < 0 || my < 0 || mx >= moving.width - 1 || my >= moving.height - 1) {
                continue;
            }
            const double f = fixed.at(x, y);
            const double m = moving.sample(mx, my);
            products += f * m;
            fixedSquares += f * f;
            movingSquares += m * m;
            ++count;
        }
    }
    const qint64 total = static_cast<qint64>(fixed.width) * fixed.height;
    if (count * 4 < total || fixedSquares <= 0.0 || movingSquares <= 0.0) {
        return -1.0;
    }
    return products / std::sqrt(fixedSquares * movingSquares);
}

Similarity bestShift(const Plane &fixed, const Plane &moving)
{
    Similarity best;
    double bestScore = correlation(fixed, moving, best);
    const int reach = fixed.width / 4;
    for (int dy = -reach; dy <= reach; ++dy) {
        for (int dx = -reach; dx <= reach; ++dx) {
            Similarity candidate;
            candidate.tx = static_cast<double>(dx) / fixed.width;
            candidate.ty = static_cast<double>(dy) / fixed.width;
            const double score = correlation(fixed, moving, candidate);
            if (score > bestScore) {
                bestScore = score;
                best = candidate;
            }
        }
    }
    return best;
}

// Solves the symmetric 4x4 system by elimination with pivoting.
std::optional<std::array<double, 4>> solve(std::array<std::array<double, 5>, 4> m)
{
    for (size_t column = 0; column < 4; ++column) {
        size_t pivot = column;
        for (size_t row = column + 1; row < 4; ++row) {
            if (std::abs(m[row][column]) > std::abs(m[pivot][column])) {
                pivot = row;
            }
        }
        if (std::abs(m[pivot][column]) < 1e-12) {
            return std::nullopt;
        }
        std::swap(m[pivot], m[column]);
        for (size_t row = 0; row < 4; ++row) {
            if (row != column) {
                const double factor = m[row][column] / m[column][column];
                for (size_t k = column; k < 5; ++k) {
                    m[row][k] -= factor * m[column][k];
                }
            }
        }
    }
    return std::array<double, 4> { m[0][4] / m[0][0], m[1][4] / m[1][1], m[2][4] / m[2][2],
        m[3][4] / m[3][3] };
}

// Gauss-Newton on the brightness difference.
void refine(const Plane &fixed, const Plane &moving, Similarity &s)
{
    const double width = fixed.width;
    const double cx = fixed.width / 2.0;
    const double cy = fixed.height / 2.0;
    for (int iteration = 0; iteration < 25; ++iteration) {
        std::array<std::array<double, 5>, 4> normal { };
        for (int y = 0; y < fixed.height; ++y) {
            for (int x = 0; x < fixed.width; ++x) {
                const double dx = x - cx;
                const double dy = y - cy;
                const double mx = s.a * dx - s.b * dy + s.tx * width + cx;
                const double my = s.b * dx + s.a * dy + s.ty * width + cy;
                if (mx < 1 || my < 1 || mx >= moving.width - 2 || my >= moving.height - 2) {
                    continue;
                }
                const double gx = 0.5 * (moving.sample(mx + 1, my) - moving.sample(mx - 1, my));
                const double gy = 0.5 * (moving.sample(mx, my + 1) - moving.sample(mx, my - 1));
                const double error = fixed.at(x, y) - moving.sample(mx, my);
                const std::array<double, 4> j { gx * dx + gy * dy, gy * dx - gx * dy, gx * width,
                    gy * width };
                for (size_t row = 0; row < 4; ++row) {
                    for (size_t column = 0; column < 4; ++column) {
                        normal[row][column] += j[row] * j[column];
                    }
                    normal[row][4] += j[row] * error;
                }
            }
        }
        const auto step = solve(normal);
        if (!step) {
            return;
        }
        s.a += (*step)[0];
        s.b += (*step)[1];
        s.tx += (*step)[2];
        s.ty += (*step)[3];
        const double motion = (std::abs((*step)[0]) + std::abs((*step)[1]) + std::abs((*step)[2])
                                  + std::abs((*step)[3]))
            * width;
        if (motion < 0.01) {
            return;
        }
    }
}

} // namespace

std::optional<QTransform> alignImages(const QImage &fixed, const QImage &moving)
{
    if (fixed.isNull() || moving.isNull()) {
        return std::nullopt;
    }
    Similarity s;
    double score = -1.0;
    for (const int width : { 64, 160, 400, 800 }) {
        if (width > 64 && width > fixed.width()) {
            break;
        }
        const Plane fixedPlane = planeOf(fixed, width);
        const Plane movingPlane = planeOf(
            moving.scaled(fixed.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation), width);
        if (width == 64) {
            s = bestShift(fixedPlane, movingPlane);
        }
        const Similarity before = s;
        refine(fixedPlane, movingPlane, s);
        score = correlation(fixedPlane, movingPlane, s);
        if (score < correlation(fixedPlane, movingPlane, before)) {
            s = before;
        }
    }
    const double scale = std::hypot(s.a, s.b);
    if (score < 0.5 || scale < 0.5 || scale > 2.0) {
        return std::nullopt;
    }
    const QPointF center(fixed.width() / 2.0, fixed.height() / 2.0);
    const QTransform centered(
        s.a, s.b, -s.b, s.a, s.tx * fixed.width() + center.x(), s.ty * fixed.width() + center.y());
    return QTransform::fromTranslate(-center.x(), -center.y()) * centered
        * QTransform::fromScale(static_cast<double>(moving.width()) / fixed.width(),
            static_cast<double>(moving.height()) / fixed.height());
}

} // namespace benchscope
