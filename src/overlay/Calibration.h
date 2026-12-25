// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "overlay/Scale.h"

#include <QList>
#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

// Named scales, one for every magnification the user works with. The scopes cannot report
// their zoom, so it has to be chosen by hand.
class Calibration : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(QStringList names READ names NOTIFY changed)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY changed)
    Q_PROPERTY(bool calibrated READ isCalibrated NOTIFY changed)
    Q_PROPERTY(int unit READ unit WRITE setUnit NOTIFY changed)
    Q_PROPERTY(QStringList unitNames READ unitNames CONSTANT)

public:
    explicit Calibration(QObject *parent = nullptr);

    QStringList names() const;
    int currentIndex() const { return m_current; }
    void setCurrentIndex(int index);
    bool isCalibrated() const;
    int unit() const { return m_unit; }
    void setUnit(int unit);
    QStringList unitNames() const;

    Q_INVOKABLE void add(const QString &name);
    Q_INVOKABLE void removeCurrent();

    // Declares that the given number of pixels is this long in the current unit.
    void calibrate(double pixels, double length, int imageWidth);
    Scale scaleFor(int imageWidth) const;

Q_SIGNALS:
    void changed();

private:
    struct Profile {
        QString name;
        // Width of the whole picture, which stays the same in every resolution.
        double pictureMillimeters = 0.0;
    };

    void save();

    QList<Profile> m_profiles;
    int m_current = 0;
    int m_unit = Scale::Millimeters;
};

} // namespace benchscope
