// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "focus/FocusStacker.h"

#include "focus/ImageAligner.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>

namespace benchscope {

namespace {

// Running-sum box filter along one axis; twice both ways comes close to a Gaussian.
void blur(std::vector<float> &values, int width, int height, int radius)
{
    std::vector<float> line(static_cast<size_t>(std::max(width, height)));
    const auto pass = [&](float *first, int count, int stride) {
        const auto clamped = [&](int i) { return first[std::clamp(i, 0, count - 1) * stride]; };
        float sum = 0.0F;
        for (int i = -radius; i <= radius; ++i) {
            sum += clamped(i);
        }
        for (int i = 0; i < count; ++i) {
            line[static_cast<size_t>(i)] = sum / static_cast<float>(2 * radius + 1);
            sum += clamped(i + radius + 1) - clamped(i - radius);
        }
        for (int i = 0; i < count; ++i) {
            first[i * stride] = line[static_cast<size_t>(i)];
        }
    };
    for (int round = 0; round < 2; ++round) {
        for (int y = 0; y < height; ++y) {
            pass(values.data() + static_cast<ptrdiff_t>(y) * width, width, 1);
        }
        for (int x = 0; x < width; ++x) {
            pass(values.data() + x, height, width);
        }
    }
}

// Local contrast around every pixel.
std::vector<float> sharpnessMap(const QImage &picture)
{
    const QImage grey = picture.convertToFormat(QImage::Format_Grayscale8);
    const int width = grey.width();
    const int height = grey.height();
    std::vector<float> map(static_cast<size_t>(width) * static_cast<size_t>(height), 0.0F);
    for (int y = 1; y + 1 < height; ++y) {
        const uchar *above = grey.constScanLine(y - 1);
        const uchar *row = grey.constScanLine(y);
        const uchar *below = grey.constScanLine(y + 1);
        float *out = map.data() + static_cast<ptrdiff_t>(y) * width;
        for (int x = 1; x + 1 < width; ++x) {
            out[x] = static_cast<float>(
                std::abs(4 * row[x] - row[x - 1] - row[x + 1] - above[x] - below[x]));
        }
    }
    blur(map, width, height, std::max(2, width / 200));
    return map;
}

// Catmull-Rom weights. Averaging just the neighbors would blur what the user just focused.
std::array<float, 4> cubicWeights(float t)
{
    return { ((-0.5F * t + 1.0F) * t - 0.5F) * t, (1.5F * t - 2.5F) * t * t + 1.0F,
        ((-1.5F * t + 2.0F) * t + 0.5F) * t, (0.5F * t - 0.5F) * t * t };
}

// Looks up every pixel of the result in the picture. Uncovered pixels become transparent.
QImage warp(const QImage &picture, const QTransform &toPicture)
{
    QImage result(picture.size(), QImage::Format_ARGB32);
    result.fill(Qt::transparent);
    const int width = picture.width();
    const int height = picture.height();
    for (int y = 0; y < height; ++y) {
        QRgb *out = reinterpret_cast<QRgb *>(result.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const QPointF source = toPicture.map(QPointF(x, y));
            const int left = static_cast<int>(std::floor(source.x()));
            const int top = static_cast<int>(std::floor(source.y()));
            if (left < 0 || top < 0 || left >= width - 1 || top >= height - 1) {
                continue;
            }
            const auto across = cubicWeights(static_cast<float>(source.x() - left));
            const auto down = cubicWeights(static_cast<float>(source.y() - top));
            std::array<float, 3> color { };
            for (int row = 0; row < 4; ++row) {
                const QRgb *line = reinterpret_cast<const QRgb *>(
                    picture.constScanLine(std::clamp(top + row - 1, 0, height - 1)));
                for (int column = 0; column < 4; ++column) {
                    const QRgb pixel = line[std::clamp(left + column - 1, 0, width - 1)];
                    const float weight
                        = down[static_cast<size_t>(row)] * across[static_cast<size_t>(column)];
                    color[0] += weight * static_cast<float>(qRed(pixel));
                    color[1] += weight * static_cast<float>(qGreen(pixel));
                    color[2] += weight * static_cast<float>(qBlue(pixel));
                }
            }
            const auto byte = [](float value) {
                return static_cast<int>(std::clamp(value + 0.5F, 0.0F, 255.0F));
            };
            out[x] = qRgb(byte(color[0]), byte(color[1]), byte(color[2]));
        }
    }
    return result;
}

} // namespace

QImage stackFocus(const QList<QImage> &pictures, const std::atomic<bool> &canceled,
    const std::function<void(double)> &progress)
{
    if (pictures.size() < 2) {
        return { };
    }
    const qsizetype count = pictures.size();
    const qsizetype middle = count / 2;
    const double steps = static_cast<double>(2 * count);
    double done = 0.0;

    // Neighbors look alike even when the ends of the series do not, so align along the chain.
    std::vector<std::optional<QTransform>> transforms(static_cast<size_t>(count));
    transforms[static_cast<size_t>(middle)] = QTransform();
    for (const int direction : { 1, -1 }) {
        qsizetype previous = middle;
        for (qsizetype i = middle + direction; i >= 0 && i < count; i += direction) {
            if (canceled) {
                return { };
            }
            const auto step = alignImages(pictures.at(previous), pictures.at(i));
            if (step) {
                transforms[static_cast<size_t>(i)]
                    = *transforms[static_cast<size_t>(previous)] * *step;
                previous = i;
            }
            progress(++done / steps);
        }
    }
    if (std::ranges::count_if(transforms, [](const auto &t) { return t.has_value(); }) < 2) {
        return { };
    }

    const QSize size = pictures.at(middle).size();
    const size_t pixels = static_cast<size_t>(size.width()) * static_cast<size_t>(size.height());
    std::vector<float> weights(pixels, 0.0F);
    std::vector<std::array<float, 3>> sums(pixels, { 0.0F, 0.0F, 0.0F });
    for (qsizetype i = 0; i < count; ++i) {
        if (canceled) {
            return { };
        }
        const auto &transform = transforms[static_cast<size_t>(i)];
        progress(++done / steps);
        if (!transform) {
            continue;
        }
        const QImage source = pictures.at(i).convertToFormat(QImage::Format_RGB32);
        const QImage picture = i == middle ? source : warp(source, *transform);
        const std::vector<float> map = sharpnessMap(picture);
        for (int y = 0; y < size.height(); ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(picture.constScanLine(y));
            const size_t row = static_cast<size_t>(y) * static_cast<size_t>(size.width());
            for (int x = 0; x < size.width(); ++x) {
                if (qAlpha(line[x]) == 0) {
                    continue;
                }
                // The high power lets the sharpest picture win but keeps the seams soft.
                const size_t index = row + static_cast<size_t>(x);
                const float contrast = map[index] / 16.0F + 0.01F;
                const float squared = contrast * contrast;
                const float weight = squared * squared * squared;
                weights[index] += weight;
                sums[index][0] += weight * static_cast<float>(qRed(line[x]));
                sums[index][1] += weight * static_cast<float>(qGreen(line[x]));
                sums[index][2] += weight * static_cast<float>(qBlue(line[x]));
            }
        }
    }

    QImage result(size, QImage::Format_RGB32);
    for (int y = 0; y < size.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(result.scanLine(y));
        const size_t row = static_cast<size_t>(y) * static_cast<size_t>(size.width());
        for (int x = 0; x < size.width(); ++x) {
            const size_t index = row + static_cast<size_t>(x);
            const float weight = std::max(weights[index], 1e-20F);
            const auto channel = [&](size_t which) {
                return std::clamp(
                    static_cast<int>(std::lround(sums[index][which] / weight)), 0, 255);
            };
            line[x] = qRgb(channel(0), channel(1), channel(2));
        }
    }
    return result;
}

} // namespace benchscope
