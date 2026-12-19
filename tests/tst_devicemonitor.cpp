// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/DeviceListModel.h"
#include "camera/DeviceMonitor.h"

#include <QSignalSpy>
#include <QTest>
#include <cerrno>
#include <linux/videodev2.h>

using namespace benchscope;

namespace {

DeviceInfo fakeDevice(const QString &path, quint32 caps, bool withFormat)
{
    DeviceInfo info;
    info.path = path;
    info.cardName = QStringLiteral("Fake Scope");
    info.capabilities = caps;
    if (withFormat) {
        PixelFormat format;
        format.fourcc = V4L2_PIX_FMT_MJPEG;
        info.formats = { format };
    }
    return info;
}

Result<DeviceInfo> fakeProbe(const QString &path)
{
    if (path == QLatin1String("/dev/video0") || path == QLatin1String("/dev/video10")
        || path == QLatin1String("/dev/video2")) {
        return fakeDevice(path, V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_STREAMING, true);
    }
    if (path == QLatin1String("/dev/video1")) {
        return fakeDevice(path, V4L2_CAP_META_CAPTURE, true);
    }
    if (path == QLatin1String("/dev/video3")) {
        return fakeDevice(path, V4L2_CAP_VIDEO_CAPTURE, false);
    }
    return Error { QStringLiteral("no such device"), ENODEV };
}

} // namespace

class DeviceMonitorTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void addCaptureDevice()
    {
        DeviceMonitor monitor(fakeProbe);
        QSignalSpy added(&monitor, &DeviceMonitor::deviceAdded);
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video0"),
            { { QStringLiteral("ID_VENDOR_ID"), QStringLiteral("0c45") },
                { QStringLiteral("ID_MODEL_ID"), QStringLiteral("6366") },
                { QStringLiteral("ID_SERIAL_SHORT"), QStringLiteral("ABC") } });

        QCOMPARE(added.count(), 1);
        QCOMPARE(monitor.devices().size(), 1);
        const DeviceInfo &device = monitor.devices().constFirst();
        QCOMPARE(device.vidPid(), QStringLiteral("0c45:6366"));
        QCOMPARE(device.serial, QStringLiteral("ABC"));
    }

    void ignoresUnusableNodes()
    {
        DeviceMonitor monitor(fakeProbe);
        QSignalSpy added(&monitor, &DeviceMonitor::deviceAdded);
        for (const char *node : { "/dev/video1", "/dev/video3", "/dev/video99" }) {
            monitor.handleUdevEvent(QStringLiteral("add"), QString::fromLatin1(node), { });
        }
        QCOMPARE(added.count(), 0);
        QVERIFY(monitor.devices().isEmpty());
    }

    void duplicateAddIsIgnored()
    {
        DeviceMonitor monitor(fakeProbe);
        QSignalSpy added(&monitor, &DeviceMonitor::deviceAdded);
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video0"), { });
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video0"), { });
        QCOMPARE(added.count(), 1);
    }

    void removeDevice()
    {
        DeviceMonitor monitor(fakeProbe);
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video0"), { });
        QSignalSpy removed(&monitor, &DeviceMonitor::deviceRemoved);

        monitor.handleUdevEvent(QStringLiteral("remove"), QStringLiteral("/dev/video7"), { });
        QCOMPARE(removed.count(), 0);

        monitor.handleUdevEvent(QStringLiteral("remove"), QStringLiteral("/dev/video0"), { });
        QCOMPARE(removed.count(), 1);
        QCOMPARE(removed.constFirst().constFirst().toString(), QStringLiteral("/dev/video0"));
        QVERIFY(monitor.devices().isEmpty());
    }

    void unknownActionsAreIgnored()
    {
        DeviceMonitor monitor(fakeProbe);
        monitor.handleUdevEvent(QStringLiteral("bind"), QStringLiteral("/dev/video0"), { });
        QVERIFY(monitor.devices().isEmpty());
    }

    void changeRetriesFailedProbe()
    {
        bool ready = false;
        DeviceMonitor monitor([&](const QString &path) -> Result<DeviceInfo> {
            if (!ready) {
                return Error { QStringLiteral("busy"), EBUSY };
            }
            return fakeDevice(path, V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_STREAMING, true);
        });
        QSignalSpy added(&monitor, &DeviceMonitor::deviceAdded);
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video0"), { });
        QCOMPARE(added.count(), 0);

        ready = true;
        monitor.handleUdevEvent(QStringLiteral("change"), QStringLiteral("/dev/video0"), { });
        QCOMPARE(added.count(), 1);
        monitor.handleUdevEvent(QStringLiteral("change"), QStringLiteral("/dev/video0"), { });
        QCOMPARE(added.count(), 1);
    }

    void attachTwiceKeepsOneRow()
    {
        DeviceMonitor monitor(fakeProbe);
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video0"), { });
        DeviceListModel model;
        model.attach(&monitor);
        model.attach(&monitor);
        QCOMPARE(model.rowCount(), 1);
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video2"), { });
        QCOMPARE(model.rowCount(), 2);
    }

    void modelFollowsMonitor()
    {
        DeviceMonitor monitor(fakeProbe);
        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video10"), { });
        DeviceListModel model;
        model.attach(&monitor);
        QCOMPARE(model.rowCount(), 1);

        monitor.handleUdevEvent(QStringLiteral("add"), QStringLiteral("/dev/video2"), { });
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.data(model.index(0), DeviceListModel::PathRole).toString(),
            QStringLiteral("/dev/video2"));
        QCOMPARE(model.data(model.index(1), DeviceListModel::FormatSummaryRole).toString(),
            QStringLiteral("MJPG"));
        QCOMPARE(model.indexOfPath(QStringLiteral("/dev/video10")), 1);

        monitor.handleUdevEvent(QStringLiteral("remove"), QStringLiteral("/dev/video2"), { });
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.count(), 1);
        QCOMPARE(model.indexOfPath(QStringLiteral("/dev/video2")), -1);
        QVERIFY(model.roleNames().values().contains("vidPid"));
    }
};

QTEST_GUILESS_MAIN(DeviceMonitorTest)
#include "tst_devicemonitor.moc"
