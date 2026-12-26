// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/Adjustments.h"

#include "app/Settings.h"

#include <QImage>
#include <algorithm>
#include <cmath>

namespace benchscope {

namespace {

const QString kCurrentKey = QStringLiteral("adjustments/current");
const QString kPresetGroup = QStringLiteral("presets");

struct SliderInfo {
    const char *label;
    int minimum;
    int maximum;
};

constexpr std::array<SliderInfo, Adjustments::kSliderCount> kSliders { {
    { QT_TRANSLATE_NOOP("Adjustments", "Brightness"), -100, 100 },
    { QT_TRANSLATE_NOOP("Adjustments", "Contrast"), -100, 100 },
    { QT_TRANSLATE_NOOP("Adjustments", "Gamma"), -100, 100 },
    { QT_TRANSLATE_NOOP("Adjustments", "Saturation"), -100, 100 },
    { QT_TRANSLATE_NOOP("Adjustments", "Hue"), -180, 180 },
    { QT_TRANSLATE_NOOP("Adjustments", "Warmth"), -100, 100 },
    { QT_TRANSLATE_NOOP("Adjustments", "Tint"), -100, 100 },
    { QT_TRANSLATE_NOOP("Adjustments", "Sharpness"), 0, 100 },
} };

struct Preset {
    const char *name;
    Adjustments::Values values;
};

// Slider order: brightness, contrast, gamma, saturation, hue, warmth, tint, sharpness.
const std::array<Preset, 5> kPresets { {
    { QT_TRANSLATE_NOOP("Adjustments", "Solder joints"),
        { { -8, 24, -14, -20, 0, 0, 0, 35 }, false, Adjustments::FullColor } },
    { QT_TRANSLATE_NOOP("Adjustments", "Chip markings"),
        { { 10, 60, 25, -100, 0, 0, 0, 70 }, false, Adjustments::Greyscale } },
    { QT_TRANSLATE_NOOP("Adjustments", "Traces and copper"),
        { { 4, 30, 10, 45, 0, 0, 0, 40 }, false, Adjustments::FullColor } },
    { QT_TRANSLATE_NOOP("Adjustments", "Dark board"),
        { { 14, 10, 50, 10, 0, 0, 0, 20 }, false, Adjustments::FullColor } },
    { QT_TRANSLATE_NOOP("Adjustments", "Negative"),
        { { 0, 30, 0, 0, 0, 0, 0, 30 }, true, Adjustments::Greyscale } },
} };

// The gains of warmth and tint in stops: red +w, blue -w, green -t.
constexpr double kWarmthStops = 0.7;
constexpr double kTintStops = 0.5;

QRgb gradient(std::initializer_list<QRgb> stops, double position)
{
    const double scaled = position * static_cast<double>(stops.size() - 1);
    const auto index = std::min(static_cast<size_t>(scaled), stops.size() - 2);
    const double t = scaled - static_cast<double>(index);
    const QRgb a = stops.begin()[index];
    const QRgb b = stops.begin()[index + 1];
    const auto mix
        = [t](int from, int to) { return static_cast<int>(std::lround(from + (to - from) * t)); };
    return qRgb(mix(qRed(a), qRed(b)), mix(qGreen(a), qGreen(b)), mix(qBlue(a), qBlue(b)));
}

QStringList serialize(const Adjustments::Values &values)
{
    QStringList list;
    for (int value : values.sliders) {
        list.append(QString::number(value));
    }
    list.append(QString::number(values.inverted ? 1 : 0));
    list.append(QString::number(values.palette));
    return list;
}

Adjustments::Values deserialize(const QStringList &list)
{
    Adjustments::Values values;
    if (list.size() != Adjustments::kSliderCount + 2) {
        return values;
    }
    for (int i = 0; i < Adjustments::kSliderCount; ++i) {
        const SliderInfo &info = kSliders[static_cast<size_t>(i)];
        values.sliders[static_cast<size_t>(i)]
            = std::clamp(list.at(i).toInt(), info.minimum, info.maximum);
    }
    values.inverted = list.at(Adjustments::kSliderCount).toInt() != 0;
    values.palette = std::clamp(list.at(Adjustments::kSliderCount + 1).toInt(),
        int(Adjustments::FullColor), int(Adjustments::Spectrum));
    return values;
}

} // namespace

Adjustments::Adjustments(QObject *parent)
    : QAbstractListModel(parent)
    , m_values(deserialize(Settings().value(kCurrentKey).toStringList()))
    , m_pipeline(pipelineFor(m_values))
{
}

ColorPipeline Adjustments::pipelineFor(const Values &values)
{
    const auto slider
        = [&](Slider which) { return static_cast<double>(values.sliders[which]) / 100.0; };
    const auto f = [](double value) { return static_cast<float>(value); };

    ColorPipeline pipeline;

    const double angle = values.sliders[Hue] * M_PI / 180.0;
    const QMatrix4x4 hue { 1.0F, 0.0F, 0.0F, 0.0F, //
        0.0F, f(std::cos(angle)), f(-std::sin(angle)), 0.0F, //
        0.0F, f(std::sin(angle)), f(std::cos(angle)), 0.0F, //
        0.0F, 0.0F, 0.0F, 1.0F };

    QMatrix4x4 gains;
    gains.scale(f(std::exp2(kWarmthStops * slider(Warmth))),
        f(std::exp2(-kTintStops * slider(Tint))), f(std::exp2(-kWarmthStops * slider(Warmth))));

    double s
        = slider(Saturation) >= 0.0 ? 1.0 + 2.0 * slider(Saturation) : 1.0 + slider(Saturation);
    if (values.palette != FullColor) {
        s = 0.0;
    }
    const float r = f(0.299 * (1.0 - s));
    const float g = f(0.587 * (1.0 - s));
    const float b = f(0.114 * (1.0 - s));
    const QMatrix4x4 saturation { r + f(s), g, b, 0.0F, //
        r, g + f(s), b, 0.0F, //
        r, g, b + f(s), 0.0F, //
        0.0F, 0.0F, 0.0F, 1.0F };

    const double c = std::pow(4.0, slider(Contrast));
    const float offset = f(0.5 - 0.5 * c + 0.5 * slider(Brightness));
    QMatrix4x4 contrast;
    contrast.translate(offset, offset, offset);
    contrast.scale(f(c));

    pipeline.adjustment = contrast * saturation * gains * ColorPipeline::neutralMatrix() * hue;
    pipeline.sharpening = f(3.0 * slider(Sharpness));

    const double exponent = std::pow(3.0, -slider(Gamma));
    for (int i = 0; i < 256; ++i) {
        double level = std::pow(i / 255.0, exponent);
        if (values.inverted) {
            level = 1.0 - level;
        }
        QRgb entry { };
        switch (values.palette) {
        case Heat:
            entry = gradient({ qRgb(0, 0, 4), qRgb(66, 10, 104), qRgb(147, 38, 103),
                                 qRgb(221, 81, 58), qRgb(252, 165, 10), qRgb(252, 255, 164) },
                level);
            break;
        case Spectrum:
            entry = gradient(
                { qRgb(48, 18, 59), qRgb(65, 125, 224), qRgb(27, 208, 213), qRgb(98, 252, 108),
                    qRgb(210, 233, 53), qRgb(254, 155, 45), qRgb(219, 58, 7), qRgb(122, 4, 3) },
                level);
            break;
        default: {
            const int grey = static_cast<int>(std::lround(level * 255.0));
            entry = qRgb(grey, grey, grey);
        }
        }
        pipeline.toneTable[static_cast<size_t>(i)] = entry;
    }
    return pipeline;
}

int Adjustments::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : kSliderCount;
}

QVariant Adjustments::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return { };
    }
    const SliderInfo &info = kSliders[static_cast<size_t>(index.row())];
    switch (role) {
    case Qt::DisplayRole:
    case LabelRole:
        return tr(info.label);
    case MinimumRole:
        return info.minimum;
    case MaximumRole:
        return info.maximum;
    case ValueRole:
        return m_values.sliders[static_cast<size_t>(index.row())];
    default:
        return { };
    }
}

QHash<int, QByteArray> Adjustments::roleNames() const
{
    return {
        { LabelRole, "label" },
        { MinimumRole, "minimum" },
        { MaximumRole, "maximum" },
        { ValueRole, "value" },
    };
}

void Adjustments::apply(const Values &values)
{
    if (m_values == values) {
        return;
    }
    m_values = values;
    Settings().setValue(kCurrentKey, serialize(values));
    m_bypassed = false;
    m_pipeline = pipelineFor(values);
    Q_EMIT dataChanged(index(0), index(kSliderCount - 1), { ValueRole });
    Q_EMIT changed();
}

void Adjustments::setValue(int row, int value)
{
    if (row < 0 || row >= kSliderCount) {
        return;
    }
    const SliderInfo &info = kSliders[static_cast<size_t>(row)];
    Values values = m_values;
    values.sliders[static_cast<size_t>(row)] = std::clamp(value, info.minimum, info.maximum);
    apply(values);
}

void Adjustments::reset() { apply({ }); }

void Adjustments::setInverted(bool inverted)
{
    Values values = m_values;
    values.inverted = inverted;
    apply(values);
}

void Adjustments::setPalette(int palette)
{
    Values values = m_values;
    values.palette = std::clamp(palette, int(FullColor), int(Spectrum));
    apply(values);
}

QStringList Adjustments::paletteNames() const
{
    return { tr("Full color"), tr("Greyscale"), tr("Heat"), tr("Spectrum") };
}

void Adjustments::setBypassed(bool bypassed)
{
    if (m_bypassed == bypassed) {
        return;
    }
    m_bypassed = bypassed;
    m_pipeline = bypassed ? ColorPipeline() : pipelineFor(m_values);
    Q_EMIT changed();
}

QStringList Adjustments::userPresetNames() const
{
    Settings settings;
    settings.beginGroup(kPresetGroup);
    return settings.childKeys();
}

QStringList Adjustments::presetNames() const
{
    QStringList names;
    for (const Preset &preset : kPresets) {
        names.append(tr(preset.name));
    }
    return names + userPresetNames();
}

void Adjustments::applyPreset(const QString &name)
{
    for (const Preset &preset : kPresets) {
        if (tr(preset.name) == name) {
            apply(preset.values);
            return;
        }
    }
    const QVariant stored = Settings().value(kPresetGroup + QLatin1Char('/') + name);
    if (stored.isValid()) {
        apply(deserialize(stored.toStringList()));
    }
}

void Adjustments::savePreset(const QString &name)
{
    QString key = name.simplified();
    key.replace(QLatin1Char('/'), QLatin1Char('-')).replace(QLatin1Char('\\'), QLatin1Char('-'));
    if (key.isEmpty()) {
        return;
    }
    Settings().setValue(kPresetGroup + QLatin1Char('/') + key, serialize(m_values));
    Q_EMIT presetsChanged();
}

void Adjustments::removePreset(const QString &name)
{
    Settings().remove(kPresetGroup + QLatin1Char('/') + name);
    Q_EMIT presetsChanged();
}

bool Adjustments::spreadLevels(const Frame &frame)
{
    if (!frame.hasPixels()) {
        return false;
    }
    std::array<int, 256> counts { };
    const Frame::Plane &luma = frame.planes[0];
    for (int y = 0; y < luma.height; ++y) {
        const quint8 *row = frame.plane(0) + static_cast<qsizetype>(y) * luma.stride;
        for (int x = 0; x < luma.width; ++x) {
            ++counts[row[x]];
        }
    }
    // Ignore the outermost half percent: glints and dead pixels.
    const int ignored = luma.width * luma.height / 200;
    int low = 0;
    for (int seen = counts[0]; low < 255 && seen <= ignored;
        seen += counts[static_cast<size_t>(low)]) {
        ++low;
    }
    int high = 255;
    for (int seen = counts[255]; high > 0 && seen <= ignored;
        seen += counts[static_cast<size_t>(high)]) {
        --high;
    }
    // An evenly dark or bright picture would only become noise.
    constexpr int leastSpread = 24;
    if (high - low < leastSpread) {
        return false;
    }
    const double black = frame.fullRange ? 0.0 : 16.0;
    const double range = frame.fullRange ? 255.0 : 219.0;
    const double from = (low - black) / range;
    const double to = (high - black) / range;
    // The inverse of the contrast step in pipelineFor().
    const double factor = std::clamp(0.96 / (to - from), 0.25, 4.0);
    const double brightness = 2.0 * (0.02 - factor * from - 0.5 + 0.5 * factor);
    Values values = m_values;
    values.sliders[Contrast]
        = static_cast<int>(std::lround(100.0 * std::log(factor) / std::log(4.0)));
    values.sliders[Brightness]
        = std::clamp(static_cast<int>(std::lround(100.0 * brightness)), -100, 100);
    values.sliders[Gamma] = 0;
    apply(values);
    return true;
}

void Adjustments::balanceWhite(const Frame &frame, QPointF imagePoint)
{
    const QImage image = renderFrame(frame, { });
    const QRect area = QRect(imagePoint.toPoint() - QPoint(8, 8), QSize(17, 17)) & image.rect();
    if (area.isEmpty()) {
        return;
    }
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            const QRgb pixel = image.pixel(x, y);
            red += qRed(pixel);
            green += qGreen(pixel);
            blue += qBlue(pixel);
        }
    }
    // Solve the two gain equations for equal red, green and blue.
    const double redStops = std::log2(std::max(green, 1.0) / std::max(red, 1.0));
    const double blueStops = std::log2(std::max(green, 1.0) / std::max(blue, 1.0));
    Values values = m_values;
    const auto percent = [](double value) {
        return std::clamp(static_cast<int>(std::lround(value * 100.0)), -100, 100);
    };
    values.sliders[Warmth] = percent((redStops - blueStops) / (2.0 * kWarmthStops));
    values.sliders[Tint] = percent((redStops + blueStops) / (2.0 * kTintStops));
    apply(values);
}

} // namespace benchscope
