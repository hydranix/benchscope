// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/DeviceInfo.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

class DeviceMonitor;

class DeviceListModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        PathRole = Qt::UserRole + 1,
        NameRole,
        VidPidRole,
        BusInfoRole,
        FormatSummaryRole,
    };
    Q_ENUM(Role)

    explicit DeviceListModel(QObject *parent = nullptr);

    // Mirrors the devices of the monitor and follows its hotplug signals.
    void attach(DeviceMonitor *monitor);

    int rowCount(const QModelIndex &parent = { }) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_devices.size()); }
    Q_INVOKABLE int indexOfPath(const QString &path) const;
    const DeviceInfo &deviceAt(int row) const { return m_devices.at(row); }

Q_SIGNALS:
    void countChanged();

private:
    void addDevice(const DeviceInfo &device);
    void removeDevice(const QString &path);

    QList<DeviceInfo> m_devices;
};

} // namespace benchscope
