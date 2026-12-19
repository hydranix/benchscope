// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/DeviceInfo.h"
#include "camera/V4l2Device.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <functional>
#include <memory>

class QSocketNotifier;

namespace benchscope {

class DeviceMonitor : public QObject {
    Q_OBJECT

public:
    using Probe = std::function<Result<DeviceInfo>(const QString &)>;
    using Properties = QHash<QString, QString>;

    explicit DeviceMonitor(Probe probe = probeDevice, QObject *parent = nullptr);
    ~DeviceMonitor() override;

    // Adds the video4linux devices present now. Needs sysfs only, never the udev netlink socket.
    bool enumerate();

    // Starts listening for hotplug events. Call it before enumerate() to miss no device.
    bool startMonitoring();

    // Applies one udev event. startMonitoring() feeds this from libudev; tests feed it directly.
    void handleUdevEvent(
        const QString &action, const QString &devnode, const Properties &properties);

    const QList<DeviceInfo> &devices() const { return m_devices; }

Q_SIGNALS:
    void deviceAdded(const benchscope::DeviceInfo &device);
    void deviceRemoved(const QString &path);

private:
    struct Udev;

    bool ensureContext();
    void addDevice(const QString &devnode, const Properties &properties);
    void removeDevice(const QString &devnode);
    void drainMonitor();

    Probe m_probe;
    QList<DeviceInfo> m_devices;
    std::unique_ptr<Udev> m_udev;
    QSocketNotifier *m_notifier = nullptr;
};

} // namespace benchscope
