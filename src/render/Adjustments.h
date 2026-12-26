// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/Frame.h"
#include "render/ColorPipeline.h"

#include <QAbstractListModel>
#include <QPointF>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>
#include <array>

namespace benchscope {

// The software side of the picture settings. The sliders are the rows of the model.
class Adjustments : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(bool inverted READ isInverted WRITE setInverted NOTIFY changed)
    Q_PROPERTY(int palette READ palette WRITE setPalette NOTIFY changed)
    Q_PROPERTY(QStringList paletteNames READ paletteNames CONSTANT)
    Q_PROPERTY(bool bypassed READ isBypassed WRITE setBypassed NOTIFY changed)
    Q_PROPERTY(bool neutral READ isNeutral NOTIFY changed)
    Q_PROPERTY(QStringList presetNames READ presetNames NOTIFY presetsChanged)
    Q_PROPERTY(QStringList userPresetNames READ userPresetNames NOTIFY presetsChanged)

public:
    enum Slider {
        Brightness,
        Contrast,
        Gamma,
        Saturation,
        Hue,
        Warmth,
        Tint,
        Sharpness,
    };
    static constexpr int kSliderCount = Sharpness + 1;

    enum Palette {
        FullColor,
        Greyscale,
        Heat,
        Spectrum,
    };
    Q_ENUM(Palette)

    enum Role {
        LabelRole = Qt::UserRole + 1,
        MinimumRole,
        MaximumRole,
        ValueRole,
    };

    struct Values {
        std::array<int, kSliderCount> sliders { };
        bool inverted = false;
        int palette = FullColor;

        bool operator==(const Values &) const = default;
    };

    explicit Adjustments(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = { }) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void setValue(int row, int value);
    Q_INVOKABLE void reset();
    Q_INVOKABLE void applyPreset(const QString &name);
    Q_INVOKABLE void savePreset(const QString &name);
    Q_INVOKABLE void removePreset(const QString &name);

    // Stretches the brightness of the frame over the full range. Returns false and changes nothing
    // when the picture is too even for that.
    bool spreadLevels(const Frame &frame);
    // Neutralizes the color found around a point of the picture.
    void balanceWhite(const Frame &frame, QPointF imagePoint);

    bool isInverted() const { return m_values.inverted; }
    void setInverted(bool inverted);
    int palette() const { return m_values.palette; }
    void setPalette(int palette);
    QStringList paletteNames() const;
    bool isBypassed() const { return m_bypassed; }
    void setBypassed(bool bypassed);
    bool isNeutral() const { return m_values == Values(); }
    QStringList presetNames() const;
    QStringList userPresetNames() const;

    static ColorPipeline pipelineFor(const Values &values);
    // What the live view and every capture use right now.
    const ColorPipeline &pipeline() const { return m_pipeline; }

Q_SIGNALS:
    void changed();
    void presetsChanged();

private:
    void apply(const Values &values);

    Values m_values;
    bool m_bypassed = false;
    ColorPipeline m_pipeline;
};

} // namespace benchscope
