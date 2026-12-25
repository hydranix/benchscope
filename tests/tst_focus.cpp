// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/Frame.h"
#include "camera/TestPatternSource.h"
#include "focus/FocusStacker.h"
#include "focus/ImageAligner.h"

#include <QPainter>
#include <QTest>
#include <cmath>

using namespace benchscope;

namespace {

const QSize kSize(640, 360);

QImage soften(const QImage &image)
{
    return image.scaled(kSize / 10, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        .scaled(kSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        .convertToFormat(QImage::Format_RGB32);
}

// The scene as seen after the camera moved by the transform.
QImage moved(const QImage &image, const QTransform &transform)
{
    QImage result(kSize, QImage::Format_RGB32);
    result.fill(QColor(16, 60, 44));
    QPainter painter(&result);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setTransform(transform);
    painter.drawImage(0, 0, image);
    return result;
}

double sharpness(const QImage &image)
{
    Frame frame;
    assignImage(frame, image);
    return measureSharpness(frame);
}

// Mean difference per channel, away from the border.
double difference(const QImage &a, const QImage &b)
{
    double sum = 0.0;
    for (int y = 20; y < kSize.height() - 20; ++y) {
        for (int x = 20; x < kSize.width() - 20; ++x) {
            sum += std::abs(qGreen(a.pixel(x, y)) - qGreen(b.pixel(x, y)));
        }
    }
    return sum / ((kSize.width() - 40) * (kSize.height() - 40));
}

} // namespace

class FocusTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void findsShiftRotationAndScale()
    {
        const QImage board = TestPatternSource::board(kSize);
        QTransform motion;
        motion.translate(320, 180);
        motion.rotate(1.5);
        motion.scale(1.03, 1.03);
        motion.translate(-320 + 14, -180 - 9);
        const auto found = alignImages(board, moved(board, motion));
        QVERIFY(found.has_value());
        for (const QPointF corner : { QPointF(40, 40), QPointF(600, 320), QPointF(320, 180) }) {
            const QPointF error = found->map(corner) - motion.map(corner);
            QVERIFY2(std::hypot(error.x(), error.y()) < 0.7,
                qPrintable(QStringLiteral("off by %1, %2").arg(error.x()).arg(error.y())));
        }
    }

    void refusesOtherScenes()
    {
        QImage other(kSize, QImage::Format_RGB32);
        other.fill(Qt::black);
        QPainter painter(&other);
        painter.setPen(QPen(Qt::white, 5));
        for (int i = 0; i < 40; ++i) {
            painter.drawPoint((i * 197) % 640, (i * 131) % 360);
        }
        painter.end();
        QVERIFY(!alignImages(TestPatternSource::board(kSize), other).has_value());
        QVERIFY(!alignImages({ }, other).has_value());
    }

    void stackKeepsTheSharpHalves()
    {
        const QImage sharp = TestPatternSource::board(kSize);
        const QImage soft = soften(sharp);
        QImage left = soft;
        QImage right = soft;
        QPainter(&left).drawImage(QRect(0, 0, 320, 360), sharp, QRect(0, 0, 320, 360));
        QPainter(&right).drawImage(QRect(320, 0, 320, 360), sharp, QRect(320, 0, 320, 360));
        const QImage shifted = moved(right, QTransform::fromTranslate(4, 3));

        double last = 0.0;
        const QImage merged = stackFocus({ left, shifted }, false, [&](double p) { last = p; });
        QCOMPARE(merged.size(), kSize);
        QVERIFY(last > 0.7);
        QVERIFY(sharpness(merged) > 1.2 * sharpness(left));
        // The middle picture sets the position of the result.
        const QImage ideal = moved(sharp, QTransform::fromTranslate(4, 3));
        const double error = difference(merged, ideal);
        QVERIFY2(error < 0.35 * difference(shifted, ideal),
            qPrintable(QStringLiteral("%1 of %2").arg(error).arg(difference(shifted, ideal))));
    }

    void stackCanBeCanceled()
    {
        const QImage board = TestPatternSource::board(kSize);
        QVERIFY(stackFocus({ board, board }, true, [](double) { }).isNull());
        QVERIFY(stackFocus({ board }, false, [](double) { }).isNull());
    }
};

QTEST_MAIN(FocusTest)
#include "tst_focus.moc"
