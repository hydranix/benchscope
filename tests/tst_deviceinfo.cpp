// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/DeviceInfo.h"
#include "camera/DeviceListing.h"

#include <QTest>
#include <linux/videodev2.h>

using namespace benchscope;

namespace {

PixelFormat mjpeg()
{
    FrameSize size;
    size.width = 1280;
    size.height = 720;
    size.intervals = { { 1, 30 }, { 1, 15 } };
    PixelFormat format;
    format.fourcc = V4L2_PIX_FMT_MJPEG;
    format.description = QStringLiteral("Motion-JPEG");
    format.compressed = true;
    format.sizes = { size };
    return format;
}

} // namespace

class DeviceInfoTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void fourccString() { QCOMPARE(mjpeg().fourccString(), QStringLiteral("MJPG")); }

    void captureCapability()
    {
        DeviceInfo info;
        QVERIFY(!info.isCaptureDevice());
        info.capabilities = V4L2_CAP_META_CAPTURE | V4L2_CAP_STREAMING;
        QVERIFY(!info.isCaptureDevice());
        info.capabilities = V4L2_CAP_VIDEO_CAPTURE_MPLANE;
        QVERIFY(!info.isCaptureDevice());
        info.capabilities = V4L2_CAP_VIDEO_CAPTURE_MPLANE | V4L2_CAP_STREAMING;
        QVERIFY(info.isCaptureDevice());
        info.capabilities = V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_STREAMING;
        QVERIFY(info.isCaptureDevice());
        info.capabilities = V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_STREAMING | V4L2_CAP_VIDEO_M2M;
        QVERIFY(!info.isCaptureDevice());
        info.capabilities
            = V4L2_CAP_VIDEO_CAPTURE_MPLANE | V4L2_CAP_STREAMING | V4L2_CAP_VIDEO_M2M_MPLANE;
        QVERIFY(!info.isCaptureDevice());
    }

    void vidPid()
    {
        DeviceInfo info;
        QVERIFY(info.vidPid().isEmpty());
        info.vendorId = QStringLiteral("0c45");
        QVERIFY(info.vidPid().isEmpty());
        info.productId = QStringLiteral("6366");
        QCOMPARE(info.vidPid(), QStringLiteral("0c45:6366"));
    }

    void formatSummary()
    {
        DeviceInfo info;
        info.formats = { mjpeg() };
        PixelFormat yuyv;
        yuyv.fourcc = V4L2_PIX_FMT_YUYV;
        info.formats.append(yuyv);
        QCOMPARE(info.formatSummary(), QStringLiteral("MJPG, YUYV"));
    }

    void pathsSortNumerically()
    {
        QVERIFY(devicePathLess(QStringLiteral("/dev/video2"), QStringLiteral("/dev/video10")));
        QVERIFY(!devicePathLess(QStringLiteral("/dev/video10"), QStringLiteral("/dev/video2")));
        QVERIFY(devicePathLess(QStringLiteral("/dev/video0"), QStringLiteral("/dev/video1")));
        QVERIFY(devicePathLess(QStringLiteral("/dev/video"), QStringLiteral("/dev/video0")));
        QVERIFY(!devicePathLess(QStringLiteral("/dev/video3"), QStringLiteral("/dev/video3")));
    }

    void frameRates()
    {
        QCOMPARE(formatFrameRate({ 1, 30 }), QStringLiteral("30"));
        QCOMPARE(formatFrameRate({ 1001, 30000 }), QStringLiteral("29.97"));
        QCOMPARE(formatFrameRate({ 2, 15 }), QStringLiteral("7.5"));
    }

    void listing()
    {
        DeviceInfo info;
        info.path = QStringLiteral("/dev/video0");
        info.cardName = QStringLiteral("Test Scope");
        info.driver = QStringLiteral("uvcvideo");
        info.busInfo = QStringLiteral("usb-1");
        info.vendorId = QStringLiteral("0c45");
        info.productId = QStringLiteral("6366");
        info.formats = { mjpeg() };

        const QString expected = QStringLiteral("/dev/video0: Test Scope\n"
                                                "  driver uvcvideo, bus usb-1, USB ID 0c45:6366\n"
                                                "  MJPG (Motion-JPEG, compressed)\n"
                                                "    1280x720: 30, 15 fps\n");
        QCOMPARE(formatDeviceListing({ info }), expected);
    }

    void listingWithoutIntervals()
    {
        DeviceInfo info;
        info.path = QStringLiteral("/dev/video0");
        info.cardName = QStringLiteral("Test Scope");
        FrameSize size;
        size.width = 640;
        size.height = 480;
        PixelFormat format;
        format.fourcc = V4L2_PIX_FMT_YUYV;
        format.description = QStringLiteral("YUYV");
        format.sizes = { size };
        info.formats = { format };
        QVERIFY(formatDeviceListing({ info }).contains(QStringLiteral("640x480: unknown fps\n")));
    }

    void emptyListing()
    {
        QCOMPARE(formatDeviceListing({ }), QStringLiteral("No capture devices found.\n"));
    }
};

QTEST_GUILESS_MAIN(DeviceInfoTest)
#include "tst_deviceinfo.moc"
