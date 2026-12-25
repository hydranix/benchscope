// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/DeviceListModel.h"

#include "camera/DeviceMonitor.h"

#include <algorithm>

namespace benchscope {

DeviceListModel::DeviceListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void DeviceListModel::attach(DeviceMonitor *monitor)
{
    for (const DeviceInfo &device : monitor->devices()) {
        addDevice(device);
    }
    connect(monitor, &DeviceMonitor::deviceAdded, this, &DeviceListModel::addDevice,
        Qt::UniqueConnection);
    connect(monitor, &DeviceMonitor::deviceRemoved, this, &DeviceListModel::removeDevice,
        Qt::UniqueConnection);
}

int DeviceListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant DeviceListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return { };
    }
    const DeviceInfo &device = m_devices.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return device.displayName();
    case PathRole:
        return device.path;
    case VidPidRole:
        return device.vidPid();
    case BusInfoRole:
        return device.busInfo;
    case FormatSummaryRole:
        return device.formatSummary();
    default:
        return { };
    }
}

QHash<int, QByteArray> DeviceListModel::roleNames() const
{
    return {
        { PathRole, "path" },
        { NameRole, "name" },
        { VidPidRole, "vidPid" },
        { BusInfoRole, "busInfo" },
        { FormatSummaryRole, "formatSummary" },
    };
}

int DeviceListModel::indexOfPath(const QString &path) const
{
    const auto found = std::ranges::find(m_devices, path, &DeviceInfo::path);
    return found == m_devices.end() ? -1 : static_cast<int>(found - m_devices.begin());
}

void DeviceListModel::addDevice(const DeviceInfo &device)
{
    const int existing = indexOfPath(device.path);
    if (existing >= 0) {
        m_devices[existing] = device;
        const QModelIndex changed = index(existing);
        Q_EMIT dataChanged(changed, changed);
        return;
    }
    const auto position = std::ranges::find_if(m_devices,
        [&](const DeviceInfo &other) { return devicePathLess(device.path, other.path); });
    const int row = static_cast<int>(position - m_devices.begin());
    beginInsertRows({ }, row, row);
    m_devices.insert(position, device);
    endInsertRows();
    Q_EMIT countChanged();
}

void DeviceListModel::removeDevice(const QString &path)
{
    const int row = indexOfPath(path);
    if (row < 0) {
        return;
    }
    beginRemoveRows({ }, row, row);
    m_devices.removeAt(row);
    endRemoveRows();
    Q_EMIT countChanged();
}

} // namespace benchscope
