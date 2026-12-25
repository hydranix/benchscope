// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Settings.h"
#include "camera/DeviceMonitor.h"
#include "camera/TestPatternSource.h"
#include "capture/CaptureController.h"
#include "capture/CaptureNaming.h"
#include "capture/MkvWriter.h"

#include <QDirIterator>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace benchscope;

class CaptureTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init() { Settings().clear(); }

    void namesAreSafe()
    {
        const NameContext context { QStringLiteral("A/B: 12"), QStringLiteral("Scope"),
            QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5)) };
        const QString pattern = QString::fromLatin1(kDefaultNameTemplate);
        QCOMPARE(expandNameTemplate(pattern, context), QStringLiteral("A-B-12-2026-01-02-030405"));
        QCOMPARE(expandNameTemplate(pattern, { { }, { }, context.time }),
            QStringLiteral("2026-01-02-030405"));
        QCOMPARE(expandNameTemplate(QStringLiteral("{job}"), { { }, { }, context.time }),
            QStringLiteral("2026-01-02-030405"));
        QCOMPARE(sanitizedName(QStringLiteral("../../etc")), QStringLiteral("-..-etc"));
    }

    void pathsDoNotCollide()
    {
        const QTemporaryDir folder;
        const QString first = freePath(folder.path(), QStringLiteral("a"), QStringLiteral("png"));
        QFile file(first);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(freePath(folder.path(), QStringLiteral("a"), QStringLiteral("png"))
                .endsWith(QStringLiteral("/a-2.png")));
    }

    void lookRendersOrientationAndDrawings()
    {
        Frame frame;
        assignImage(frame, TestPatternSource::board({ 320, 180 }));
        CaptureLook look;
        look.quarterTurns = 1;
        Shape shape;
        shape.type = Shape::Line;
        shape.color = QColor(255, 0, 255);
        shape.width = 5;
        shape.points = { { 10, 90 }, { 310, 90 } };
        look.shapes = { shape };
        const QImage image = look.render(frame);
        QCOMPARE(image.size(), QSize(180, 320));
        const QColor onLine = image.pixelColor(90, 160);
        QVERIFY(onLine.red() > 200 && onLine.green() < 60 && onLine.blue() > 200);
        look.overlays = false;
        QVERIFY(look.render(frame).pixelColor(90, 160) != onLine);
    }

    void videoIsPlayable()
    {
        const QTemporaryDir folder;
        const QString path = folder.filePath(QStringLiteral("video.mkv"));
        const QByteArray jpeg = encodeJpeg(TestPatternSource::board({ 320, 180 }), 85);
        QVERIFY(jpeg.startsWith("\xFF\xD8"));
        {
            MkvWriter writer;
            QVERIFY(writer.open(path, { 320, 180 }));
            for (int i = 0; i < 75; ++i) {
                QVERIFY(writer.writeFrame(jpeg, i * 40));
            }
            QVERIFY(writer.finish());
        }
        const QString probe = QStandardPaths::findExecutable(QStringLiteral("ffprobe"));
        if (probe.isEmpty()) {
            QSKIP("ffprobe is not installed");
        }
        QProcess process;
        process.start(probe,
            { QStringLiteral("-v"), QStringLiteral("warning"), QStringLiteral("-count_frames"),
                QStringLiteral("-show_entries"),
                QStringLiteral("stream=codec_name,width,height,nb_read_frames:format=duration"),
                QStringLiteral("-of"), QStringLiteral("csv=p=0"), path });
        QVERIFY(process.waitForFinished());
        QCOMPARE(process.readAllStandardError(), QByteArray());
        QCOMPARE(
            process.readAllStandardOutput().simplified(), QByteArray("mjpeg,320,180,75 3.000000"));
    }

    void takesPicturesAndVideos()
    {
        const QTemporaryDir folder;
        DeviceMonitor monitor;
        CameraController camera(&monitor);
        CaptureController capture(&camera, [] { return CaptureLook(); });
        capture.setFolder(folder.path());
        capture.setJob(QStringLiteral("Ticket 7"));
        QSignalSpy saved(&capture, &CaptureController::saved);
        QSignalSpy failed(&capture, &CaptureController::failed);

        camera.selectTestPattern();
        QTRY_VERIFY(camera.frame() != nullptr);
        capture.takePicture();
        capture.takePicture();
        QTRY_COMPARE(saved.count(), 2);

        capture.toggleRecording();
        QVERIFY(capture.isRecording());
        QTRY_VERIFY(capture.recordingSize() != QLocale().formattedDataSize(0, 1));
        capture.toggleRecording();
        QCOMPARE(saved.count(), 3);

        capture.setTimelapseLimit(1);
        capture.toggleTimelapse();
        QVERIFY(!capture.isTimelapseRunning());
        QCOMPARE(saved.count(), 4);
        QCOMPARE(failed.count(), 0);
        QCOMPARE(capture.gallery()->count(), 4);
        QVERIFY(QDir(folder.filePath(QStringLiteral("Ticket 7"))).exists());
    }

    void reportsUnwritableFolder()
    {
        DeviceMonitor monitor;
        CameraController camera(&monitor);
        CaptureController capture(&camera, [] { return CaptureLook(); });
        capture.setFolder(QStringLiteral("/proc/benchscope"));
        camera.selectTestPattern();
        QTRY_VERIFY(camera.frame() != nullptr);
        QSignalSpy failed(&capture, &CaptureController::failed);
        capture.takePicture();
        QCOMPARE(failed.count(), 1);
    }
};

QTEST_MAIN(CaptureTest)
#include "tst_capture.moc"
