// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/DeviceMonitor.h"

#include "app/Log.h"

#include <QSocketNotifier>
#include <algorithm>
#include <libudev.h>

namespace benchscope {

namespace {

struct UdevDeleter {
    void operator()(udev *handle) const { udev_unref(handle); }
    void operator()(udev_monitor *handle) const { udev_monitor_unref(handle); }
    void operator()(udev_enumerate *handle) const { udev_enumerate_unref(handle); }
    void operator()(udev_device *handle) const { udev_device_unref(handle); }
};

template <typename T>
using UdevPtr = std::unique_ptr<T, UdevDeleter>;

constexpr const char *kSubsystem = "video4linux";
constexpr QLatin1StringView kRemovableProperty("BENCHSCOPE_REMOVABLE");

DeviceMonitor::Properties readProperties(udev_device *device)
{
    DeviceMonitor::Properties properties;
    for (udev_list_entry *entry = udev_device_get_properties_list_entry(device); entry != nullptr;
        entry = udev_list_entry_get_next(entry)) {
        const char *value = udev_list_entry_get_value(entry);
        properties.insert(QString::fromUtf8(udev_list_entry_get_name(entry)),
            value != nullptr ? QString::fromUtf8(value) : QString());
    }
    // The parent belongs to the device, so it is not released here.
    udev_device *usb = udev_device_get_parent_with_subsystem_devtype(device, "usb", "usb_device");
    const char *removable
        = usb != nullptr ? udev_device_get_sysattr_value(usb, "removable") : nullptr;
    if (removable != nullptr) {
        properties.insert(kRemovableProperty, QString::fromUtf8(removable));
    }
    return properties;
}

} // namespace

struct DeviceMonitor::Udev {
    UdevPtr<udev> context;
    UdevPtr<udev_monitor> monitor;
};

DeviceMonitor::DeviceMonitor(Probe probe, QObject *parent)
    : QObject(parent)
    , m_probe(std::move(probe))
{
}

DeviceMonitor::~DeviceMonitor() = default;

bool DeviceMonitor::ensureContext()
{
    if (m_udev) {
        return true;
    }
    auto session = std::make_unique<Udev>();
    session->context.reset(udev_new());
    if (!session->context) {
        qCWarning(lcCamera) << "Cannot create a udev context";
        return false;
    }
    m_udev = std::move(session);
    return true;
}

bool DeviceMonitor::enumerate()
{
    if (!ensureContext()) {
        return false;
    }
    UdevPtr<udev_enumerate> enumeration(udev_enumerate_new(m_udev->context.get()));
    if (!enumeration) {
        qCWarning(lcCamera) << "Cannot enumerate udev devices";
        return false;
    }
    udev_enumerate_add_match_subsystem(enumeration.get(), kSubsystem);
    udev_enumerate_scan_devices(enumeration.get());
    for (udev_list_entry *entry = udev_enumerate_get_list_entry(enumeration.get());
        entry != nullptr; entry = udev_list_entry_get_next(entry)) {
        UdevPtr<udev_device> device(
            udev_device_new_from_syspath(m_udev->context.get(), udev_list_entry_get_name(entry)));
        const char *node = device ? udev_device_get_devnode(device.get()) : nullptr;
        if (node != nullptr) {
            addDevice(QString::fromUtf8(node), readProperties(device.get()));
        }
    }
    return true;
}

bool DeviceMonitor::startMonitoring()
{
    if (!ensureContext()) {
        return false;
    }
    if (m_notifier != nullptr) {
        return true;
    }
    UdevPtr<udev_monitor> monitor(udev_monitor_new_from_netlink(m_udev->context.get(), "udev"));
    if (!monitor
        || udev_monitor_filter_add_match_subsystem_devtype(monitor.get(), kSubsystem, nullptr) < 0
        || udev_monitor_enable_receiving(monitor.get()) < 0) {
        qCWarning(lcCamera) << "Cannot listen for udev events";
        return false;
    }
    m_udev->monitor = std::move(monitor);
    m_notifier = new QSocketNotifier(
        udev_monitor_get_fd(m_udev->monitor.get()), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &DeviceMonitor::drainMonitor);
    return true;
}

void DeviceMonitor::drainMonitor()
{
    while (true) {
        UdevPtr<udev_device> device(udev_monitor_receive_device(m_udev->monitor.get()));
        if (!device) {
            return;
        }
        const char *action = udev_device_get_action(device.get());
        const char *node = udev_device_get_devnode(device.get());
        if (action != nullptr && node != nullptr) {
            handleUdevEvent(
                QString::fromUtf8(action), QString::fromUtf8(node), readProperties(device.get()));
        }
    }
}

void DeviceMonitor::handleUdevEvent(
    const QString &action, const QString &devnode, const Properties &properties)
{
    if (action == QLatin1String("add") || action == QLatin1String("change")) {
        addDevice(devnode, properties);
    } else if (action == QLatin1String("remove")) {
        removeDevice(devnode);
    }
}

void DeviceMonitor::addDevice(const QString &devnode, const Properties &properties)
{
    const auto known = std::ranges::find(m_devices, devnode, &DeviceInfo::path);
    if (known != m_devices.end()) {
        return;
    }

    auto probed = m_probe(devnode);
    if (!probed) {
        qCDebug(lcCamera) << "Skipping" << devnode << probed.error().message;
        return;
    }
    DeviceInfo info = std::move(probed.value());
    if (!info.isCaptureDevice() || !info.hasFormats()) {
        qCDebug(lcCamera) << "Skipping" << devnode << "(no capture formats)";
        return;
    }
    info.vendorId = properties.value(QStringLiteral("ID_VENDOR_ID"));
    info.productId = properties.value(QStringLiteral("ID_MODEL_ID"));
    info.serial = properties.value(QStringLiteral("ID_SERIAL_SHORT"));
    info.builtIn = properties.value(kRemovableProperty) == QLatin1String("fixed");

    const auto position = std::ranges::find_if(
        m_devices, [&](const DeviceInfo &other) { return devicePathLess(info.path, other.path); });
    m_devices.insert(position, info);
    qCInfo(lcCamera) << "Camera added:" << info.path << info.cardName;
    Q_EMIT deviceAdded(info);
}

void DeviceMonitor::removeDevice(const QString &devnode)
{
    const auto known = std::ranges::find(m_devices, devnode, &DeviceInfo::path);
    if (known == m_devices.end()) {
        return;
    }
    m_devices.erase(known);
    qCInfo(lcCamera) << "Camera removed:" << devnode;
    Q_EMIT deviceRemoved(devnode);
}

} // namespace benchscope
