// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Settings.h"
#include "overlay/Annotations.h"
#include "overlay/Calibration.h"

#include <QImage>
#include <QLocale>
#include <QPainter>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using namespace benchscope;

class AnnotationsTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QLocale::setDefault(QLocale::c());
    }

    void init() { Settings().clear(); }

    void drawsAndUndoes()
    {
        Annotations annotations;
        draw(annotations, Annotations::ArrowTool, { 10, 10 }, { 100, 50 });
        draw(annotations, Annotations::PenTool, { 10, 10 }, { 60, 60 });
        QCOMPARE(annotations.count(), 2);
        annotations.undo();
        QCOMPARE(annotations.count(), 1);
        annotations.redo();
        QCOMPARE(annotations.count(), 2);
        annotations.clear();
        QCOMPARE(annotations.count(), 0);
        annotations.undo();
        QCOMPARE(annotations.count(), 2);
    }

    void ignoresAccidentalClicks()
    {
        Annotations annotations;
        draw(annotations, Annotations::RectangleTool, { 10, 10 }, { 10, 10 });
        QCOMPARE(annotations.count(), 0);
        QVERIFY(!annotations.canUndo());
    }

    void measuresAngleByClicking()
    {
        Annotations annotations;
        annotations.setTool(Annotations::AngleTool);
        for (const QPointF point : { QPointF(100, 0), QPointF(0, 0), QPointF(0, 100) }) {
            annotations.hover(point);
            annotations.press(point, { });
            annotations.release({ });
        }
        QCOMPARE(annotations.count(), 1);
        QCOMPARE(annotations.shapes().constFirst().measure(), 90.0);
    }

    void measuresAreaByClicking()
    {
        Annotations annotations;
        annotations.setTool(Annotations::AreaTool);
        // The last click hits the first corner and closes the polygon.
        for (const QPointF point :
            { QPointF(0, 0), QPointF(100, 0), QPointF(100, 50), QPointF(0, 50), QPointF(2, 1) }) {
            annotations.hover(point);
            annotations.press(point, { });
            annotations.release({ });
        }
        QCOMPARE(annotations.count(), 1);
        QVERIFY(qAbs(annotations.shapes().constFirst().measure() - 5000.0) < 150.0);
    }

    void constrainsWithShift()
    {
        Annotations annotations;
        annotations.setTool(Annotations::DistanceTool);
        annotations.press({ 0, 0 }, { });
        annotations.drag({ 100, 4 }, true);
        annotations.release({ });
        const QPointF end = annotations.shapes().constFirst().points.at(1);
        QVERIFY(qAbs(end.y()) < 1e-6);
        QVERIFY(annotations.isLineSelected());
    }

    void movesAndReshapes()
    {
        Annotations annotations;
        draw(annotations, Annotations::LineTool, { 0, 0 }, { 100, 0 });
        annotations.setTool(Annotations::SelectTool);
        annotations.press({ 50, 3 }, { });
        annotations.drag({ 50, 23 }, false);
        annotations.release({ });
        QCOMPARE(annotations.shapes().constFirst().points.at(0), QPointF(0, 20));
        annotations.press({ 100, 20 }, { });
        annotations.drag({ 100, 80 }, false);
        annotations.release({ });
        QCOMPARE(annotations.shapes().constFirst().points.at(0), QPointF(0, 20));
        QCOMPARE(annotations.shapes().constFirst().points.at(1), QPointF(100, 80));
        annotations.undo();
        annotations.undo();
        QCOMPARE(annotations.shapes().constFirst().points.at(1), QPointF(100, 0));
        annotations.press({ 50, 60 }, { });
        QVERIFY(!annotations.hasSelection());
    }

    void markersCountUp()
    {
        Annotations annotations;
        annotations.setTool(Annotations::MarkerTool);
        annotations.press({ 10, 10 }, { });
        annotations.press({ 90, 10 }, { });
        QCOMPARE(annotations.shapes().at(1).number, 2);
    }

    void textComesFromTheInterface()
    {
        Annotations annotations;
        QSignalSpy requested(&annotations, &Annotations::textRequested);
        annotations.setTool(Annotations::TextTool);
        annotations.press({ 40, 40 }, { });
        QCOMPARE(requested.count(), 1);
        annotations.addText({ 40, 40 }, QStringLiteral("  "));
        QCOMPARE(annotations.count(), 0);
        annotations.addText({ 40, 40 }, QStringLiteral("Cracked joint"));
        annotations.setTool(Annotations::SelectTool);
        annotations.press({ 90, 50 }, { });
        QVERIFY(annotations.hasSelection());
    }

    void calibratesAcrossResolutions()
    {
        {
            Calibration calibration;
            QCOMPARE(calibration.scaleFor(1280).length(120), QStringLiteral("120.0 px"));
            // Two header pins at 1280 pixels width.
            calibration.calibrate(52.0, 2.54, 1280);
        }
        Calibration calibration;
        QVERIFY(calibration.isCalibrated());
        QCOMPARE(calibration.scaleFor(1280).length(104.0), QStringLiteral("5.080 mm"));
        QCOMPARE(calibration.scaleFor(640).length(26.0), QStringLiteral("2.540 mm"));
        calibration.setUnit(Scale::Mils);
        QCOMPARE(calibration.scaleFor(1280).length(52.0), QStringLiteral("100.0 mil"));
        calibration.removeCurrent();
        QVERIFY(!calibration.isCalibrated());
    }

    void reportsMeasurements()
    {
        Annotations annotations;
        draw(annotations, Annotations::DistanceTool, { 0, 0 }, { 100, 0 });
        draw(annotations, Annotations::ArrowTool, { 0, 0 }, { 100, 0 });
        draw(annotations, Annotations::CircleTool, { 0, 0 }, { 0, 50 });
        QCOMPARE(annotations.report({ 0.01, Scale::Millimeters }),
            QStringLiteral("1\t1.000 mm\n2\t⌀ 0.500 mm"));
    }

    void niceSteps()
    {
        QCOMPARE(Scale::niceStep(0.7), 1.0);
        QCOMPARE(Scale::niceStep(1.2), 2.0);
        QCOMPARE(Scale::niceStep(30.0), 50.0);
        QCOMPARE(Scale::niceStep(0.02), 0.02);
        QCOMPARE(Scale::niceStep(700.0), 1000.0);
    }

private:
    static void draw(Annotations &annotations, Annotations::Tool tool, QPointF from, QPointF to)
    {
        annotations.setTool(tool);
        annotations.press(from, { });
        annotations.drag((from + to) / 2.0, false);
        annotations.drag(to, false);
        annotations.release({ });
    }
};

QTEST_MAIN(AnnotationsTest)
#include "tst_annotations.moc"
