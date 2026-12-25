// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "overlay/Calibration.h"

#include "app/Settings.h"

#include <algorithm>

namespace benchscope {

Calibration::Calibration(QObject *parent)
    : QObject(parent)
{
    Settings settings;
    const int count = settings.beginReadArray(QStringLiteral("scales"));
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        m_profiles.append({ settings.value(QStringLiteral("name")).toString(),
            settings.value(QStringLiteral("pictureMillimeters")).toDouble() });
    }
    settings.endArray();
    if (m_profiles.isEmpty()) {
        m_profiles.append({ tr("Standard"), 0.0 });
    }
    m_current = std::clamp(settings.value(QStringLiteral("measuring/scale")).toInt(), 0,
        static_cast<int>(m_profiles.size()) - 1);
    m_unit = std::clamp(settings.value(QStringLiteral("measuring/unit")).toInt(),
        int(Scale::Millimeters), int(Scale::Inches));
}

void Calibration::save()
{
    Settings settings;
    settings.remove(QStringLiteral("scales"));
    settings.beginWriteArray(QStringLiteral("scales"), static_cast<int>(m_profiles.size()));
    for (int i = 0; i < m_profiles.size(); ++i) {
        settings.setArrayIndex(i);
        settings.setValue(QStringLiteral("name"), m_profiles.at(i).name);
        settings.setValue(
            QStringLiteral("pictureMillimeters"), m_profiles.at(i).pictureMillimeters);
    }
    settings.endArray();
    settings.setValue(QStringLiteral("measuring/scale"), m_current);
    settings.setValue(QStringLiteral("measuring/unit"), m_unit);
    Q_EMIT changed();
}

QStringList Calibration::names() const
{
    QStringList names;
    for (const Profile &profile : m_profiles) {
        names.append(
            profile.pictureMillimeters > 0.0 ? profile.name : tr("%1 (not set)").arg(profile.name));
    }
    return names;
}

void Calibration::setCurrentIndex(int index)
{
    if (index >= 0 && index < m_profiles.size() && index != m_current) {
        m_current = index;
        save();
    }
}

bool Calibration::isCalibrated() const { return m_profiles.at(m_current).pictureMillimeters > 0.0; }

void Calibration::setUnit(int unit)
{
    if (unit != m_unit && unit >= Scale::Millimeters && unit <= Scale::Inches) {
        m_unit = unit;
        save();
    }
}

QStringList Calibration::unitNames() const
{
    QStringList names;
    for (int unit = Scale::Millimeters; unit <= Scale::Inches; ++unit) {
        names.append(Scale { 1.0, unit }.unitName());
    }
    return names;
}

void Calibration::add(const QString &name)
{
    if (name.simplified().isEmpty()) {
        return;
    }
    m_profiles.append({ name.simplified(), 0.0 });
    m_current = static_cast<int>(m_profiles.size()) - 1;
    save();
}

void Calibration::removeCurrent()
{
    if (m_profiles.size() == 1) {
        m_profiles[0].pictureMillimeters = 0.0;
    } else {
        m_profiles.removeAt(m_current);
        m_current = std::min(m_current, static_cast<int>(m_profiles.size()) - 1);
    }
    save();
}

void Calibration::calibrate(double pixels, double length, int imageWidth)
{
    if (pixels <= 0.0 || length <= 0.0 || imageWidth <= 0) {
        return;
    }
    m_profiles[m_current].pictureMillimeters
        = length * Scale::millimetersPer(m_unit) / pixels * imageWidth;
    save();
}

Scale Calibration::scaleFor(int imageWidth) const
{
    const double width = m_profiles.at(m_current).pictureMillimeters;
    return { imageWidth > 0 ? width / imageWidth : 0.0, m_unit };
}

} // namespace benchscope
