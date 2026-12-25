// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/Decoder.h"
#include "camera/Frame.h"
#include "camera/TestPatternSource.h"
#include "camera/V4l2Stream.h"
#include "render/ColorPipeline.h"

#include <QBuffer>
#include <QImage>
#include <QSignalSpy>
#include <QTest>
#include <cstdlib>
#include <linux/videodev2.h>

using namespace benchscope;

namespace {

QByteArray jpegOf(const QImage &image)
{
    QByteArray data;
    QBuffer buffer(&data);
    image.save(&buffer, "JPEG", 95);
    return data;
}

bool isClose(QRgb a, QRgb b, int tolerance)
{
    return std::abs(qRed(a) - qRed(b)) <= tolerance && std::abs(qGreen(a) - qGreen(b)) <= tolerance
        && std::abs(qBlue(a) - qBlue(b)) <= tolerance;
}

QImage twoColors()
{
    QImage image(64, 48, QImage::Format_RGB32);
    image.fill(QColor(200, 60, 30));
    for (int y = 0; y < 48; ++y) {
        for (int x = 32; x < 64; ++x) {
            image.setPixel(x, y, qRgb(20, 90, 210));
        }
    }
    return image;
}

StreamFormat formatOf(quint32 fourcc, int width, int height)
{
    StreamFormat format;
    format.fourcc = fourcc;
    format.width = width;
    format.height = height;
    return format;
}

} // namespace

class VideoTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void decodesJpeg()
    {
        const QByteArray data = jpegOf(twoColors());
        Decoder decoder;
        Frame frame;
        QVERIFY(decoder.decode(reinterpret_cast<const quint8 *>(data.constData()),
            static_cast<size_t>(data.size()), formatOf(V4L2_PIX_FMT_MJPEG, 64, 48), frame));
        QCOMPARE(frame.size(), QSize(64, 48));
        const QImage image = renderFrame(frame, { });
        QVERIFY(isClose(image.pixel(8, 24), qRgb(200, 60, 30), 6));
        QVERIFY(isClose(image.pixel(56, 24), qRgb(20, 90, 210), 6));
    }

    // Many UVC cameras leave the standard Huffman tables out to save bandwidth.
    void decodesJpegWithoutHuffmanTables()
    {
        QByteArray data = jpegOf(twoColors());
        qsizetype position = 2;
        while (position + 4 < data.size() && quint8(data.at(position + 1)) != 0xDA) {
            const qsizetype length
                = 2 + (quint8(data.at(position + 2)) << 8 | quint8(data.at(position + 3)));
            if (quint8(data.at(position + 1)) == 0xC4) {
                data.remove(position, length);
            } else {
                position += length;
            }
        }
        QVERIFY(!data.contains("\xFF\xC4"));
        Decoder decoder;
        Frame frame;
        QVERIFY(decoder.decode(reinterpret_cast<const quint8 *>(data.constData()),
            static_cast<size_t>(data.size()), formatOf(V4L2_PIX_FMT_MJPEG, 64, 48), frame));
        QVERIFY(isClose(renderFrame(frame, { }).pixel(8, 24), qRgb(200, 60, 30), 6));
    }

    void rejectsDamagedData()
    {
        const QByteArray data = jpegOf(TestPatternSource::board({ 320, 180 }));
        const StreamFormat format = formatOf(V4L2_PIX_FMT_MJPEG, 320, 180);
        const auto *bytes = reinterpret_cast<const quint8 *>(data.constData());
        Decoder decoder;
        Frame frame;
        QVERIFY(!decoder.decode(bytes, static_cast<size_t>(data.size() / 2), format, frame));
        QVERIFY(!decoder.decode(bytes, 3, format, frame));
        QVERIFY(decoder.decode(bytes, static_cast<size_t>(data.size()), format, frame));

        const QByteArray tooShort(100, '\x80');
        QVERIFY(!decoder.decode(reinterpret_cast<const quint8 *>(tooShort.constData()), 100,
            formatOf(V4L2_PIX_FMT_YUYV, 64, 48), frame));
    }

    void showsCamerasThatDamageEveryFrame()
    {
        const QByteArray data = jpegOf(TestPatternSource::board({ 320, 180 }));
        Decoder decoder;
        Frame frame;
        int shown = 0;
        for (int i = 0; i < 20; ++i) {
            shown += decoder.decode(reinterpret_cast<const quint8 *>(data.constData()),
                static_cast<size_t>(data.size() - 40), formatOf(V4L2_PIX_FMT_MJPEG, 320, 180),
                frame);
        }
        QCOMPARE(shown, 10);
    }

    void decodesLimitedRangeYuyv()
    {
        // Video white is Y = 235, video black Y = 16.
        const QByteArray data = QByteArray("\xEB\x80\x10\x80", 4).repeated(8 * 4);
        Decoder decoder;
        Frame frame;
        QVERIFY(decoder.decode(reinterpret_cast<const quint8 *>(data.constData()),
            static_cast<size_t>(data.size()), formatOf(V4L2_PIX_FMT_YUYV, 16, 4), frame));
        const QImage image = renderFrame(frame, { });
        QVERIFY(isClose(image.pixel(0, 0), qRgb(255, 255, 255), 1));
        QVERIFY(isClose(image.pixel(1, 0), qRgb(0, 0, 0), 1));
    }

    void decodesGreyscale()
    {
        const QByteArray data(64, '\x64');
        Decoder decoder;
        Frame frame;
        QVERIFY(decoder.decode(reinterpret_cast<const quint8 *>(data.constData()), 64,
            formatOf(V4L2_PIX_FMT_GREY, 8, 8), frame));
        QVERIFY(!frame.hasChroma());
        QVERIFY(isClose(renderFrame(frame, { }).pixel(3, 3), qRgb(100, 100, 100), 1));
    }

    void sharpnessPrefersDetail()
    {
        const QImage sharp = TestPatternSource::board({ 640, 360 });
        const QImage soft = sharp.scaled(80, 45, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                                .scaled(640, 360, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        Frame sharpFrame;
        Frame softFrame;
        assignImage(sharpFrame, sharp);
        assignImage(softFrame, soft);
        QVERIFY(measureSharpness(sharpFrame) > 4.0 * measureSharpness(softFrame));
        QCOMPARE(measureSharpness(Frame()), 0.0);
    }

    void poolReusesReleasedFrames()
    {
        FramePool pool;
        const std::shared_ptr<Frame> held = pool.acquire();
        const Frame *released = pool.acquire().get();
        QCOMPARE(pool.acquire().get(), released);
        QVERIFY(held.get() != released);
    }

    void testPatternStreams()
    {
        TestPatternSource source;
        std::atomic<int> tapped = 0;
        source.setTap([&](const FramePtr &) { ++tapped; });
        QSignalSpy arrived(&source, &FrameSource::frameArrived);
        source.start();
        QVERIFY(arrived.wait(5000));
        // Without acknowledge() no further signal may pile up.
        QTRY_VERIFY(tapped > 3);
        QCOMPARE(arrived.count(), 1);
        source.acknowledge();
        QVERIFY(arrived.wait(1000));
        source.stop();
        QVERIFY(source.latest()->hasPixels());
    }
};

QTEST_MAIN(VideoTest)
#include "tst_video.moc"
