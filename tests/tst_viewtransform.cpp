// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/ViewTransform.h"

#include <QStandardPaths>
#include <QTest>

using namespace benchscope;

class ViewTransformTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void init()
    {
        ViewTransform view;
        view.resetOrientation();
    }

    void fitsWholePicture()
    {
        ViewTransform view;
        prepare(view);
        QCOMPARE(view.zoom(), 0.5);
        QCOMPARE(view.toView({ 0, 0 }), QPointF(0, 0));
        QCOMPARE(view.toView({ 1000, 500 }), QPointF(500, 250));
        QVERIFY(!view.isPannable());
    }

    void zoomKeepsAnchorInPlace()
    {
        ViewTransform view;
        prepare(view);
        const QPointF anchor(120, 80);
        const QPointF before = view.toImage(anchor);
        view.zoomBy(4.0, anchor);
        QCOMPARE(view.zoom(), 2.0);
        const QPointF after = view.toImage(anchor);
        QVERIFY((after - before).manhattanLength() < 1e-6);
        QVERIFY(view.isPannable());
    }

    void panStopsAtTheEdge()
    {
        ViewTransform view;
        prepare(view);
        view.showActualSize();
        view.panBy(10000, 10000);
        QCOMPARE(view.toView({ 0, 0 }), QPointF(0, 0));
        view.panBy(-10000, -10000);
        QCOMPARE(view.toView({ 1000, 500 }), QPointF(500, 250));
    }

    void actualSizeHonorsPixelRatio()
    {
        ViewTransform view;
        prepare(view);
        view.setDevicePixelRatio(2.0);
        view.showActualSize();
        const double width = view.toView({ 1000, 0 }).x() - view.toView({ 0, 0 }).x();
        QCOMPARE(width, 500.0);
    }

    void rotatesClockwiseOnScreen_data()
    {
        QTest::addColumn<bool>("mirrored");
        QTest::newRow("plain") << false;
        QTest::newRow("mirrored") << true;
    }

    void rotatesClockwiseOnScreen()
    {
        QFETCH(bool, mirrored);
        ViewTransform view;
        prepare(view);
        view.setViewportSize({ 500, 500 });
        view.setMirrored(mirrored);
        const QPointF center(250, 250);
        const QPointF before = view.toView({ 100, 50 }) - center;
        view.rotateRight();
        const QPointF after = view.toView({ 100, 50 }) - center;
        // Clockwise on a screen whose y axis points down: (x, y) becomes (-y, x).
        QVERIFY((after - QPointF(-before.y(), before.x())).manhattanLength() < 1e-6);
    }

    void orientationCoversThePicture()
    {
        const QTransform turned = ViewTransform::orientation({ 1000, 500 }, 1, true, false);
        QCOMPARE(turned.mapRect(QRectF(0, 0, 1000, 500)), QRectF(0, 0, 500, 1000));
    }

private:
    static void prepare(ViewTransform &view)
    {
        view.setImageSize({ 1000, 500 });
        view.setViewportSize({ 500, 250 });
    }
};

QTEST_GUILESS_MAIN(ViewTransformTest)
#include "tst_viewtransform.moc"
