// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/TestPatternSource.h"

#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace benchscope {

namespace {

constexpr QSize kPictureSize(1280, 720);
constexpr int kFrameRate = 30;

const QColor kSolder(196, 200, 204);
const QColor kSilk(226, 232, 226);

void drawTrace(QPainter &painter, const QList<QPointF> &points, double width)
{
    QPainterPath path(points.constFirst());
    for (const QPointF &point : points.sliced(1)) {
        path.lineTo(point);
    }
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(38, 122, 84), width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(path);
}

void drawVia(QPainter &painter, QPointF center)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(206, 176, 98));
    painter.drawEllipse(center, 9, 9);
    painter.setBrush(QColor(14, 34, 26));
    painter.drawEllipse(center, 4, 4);
}

void drawPad(QPainter &painter, const QRectF &pad)
{
    QLinearGradient shine(pad.topLeft(), pad.bottomRight());
    shine.setColorAt(0.0, kSolder.lighter(118));
    shine.setColorAt(0.5, kSolder);
    shine.setColorAt(1.0, kSolder.darker(150));
    painter.setPen(Qt::NoPen);
    painter.setBrush(shine);
    painter.drawRoundedRect(pad, 2, 2);
}

void drawChip(QPainter &painter, const QRectF &body, int pinsPerSide, const QString &label)
{
    const double pitch = body.width() / pinsPerSide;
    for (int i = 0; i < pinsPerSide; ++i) {
        const double x = body.left() + pitch * (i + 0.5) - pitch * 0.28;
        drawPad(painter, { x, body.top() - 24, pitch * 0.56, 28 });
        drawPad(painter, { x, body.bottom() - 4, pitch * 0.56, 28 });
    }
    QLinearGradient shade(body.topLeft(), body.bottomLeft());
    shade.setColorAt(0.0, QColor(58, 60, 64));
    shade.setColorAt(1.0, QColor(30, 31, 34));
    painter.setBrush(shade);
    painter.setPen(QPen(QColor(20, 20, 22), 2));
    painter.drawRoundedRect(body, 4, 4);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(22, 22, 24));
    painter.drawEllipse(QPointF(body.left() + 18, body.bottom() - 18), 7, 7);
    painter.setPen(QColor(168, 170, 172));
    painter.drawText(body, Qt::AlignCenter, label);
}

void drawPassive(QPainter &painter, const QRectF &body, const QColor &color, const QString &label)
{
    const double cap = body.width() * 0.24;
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRect(body);
    drawPad(painter, { body.left() - 4, body.top() - 3, cap, body.height() + 6 });
    drawPad(painter, { body.right() - cap + 4, body.top() - 3, cap, body.height() + 6 });
    painter.setPen(kSilk);
    painter.drawText(
        body.adjusted(-30, body.height() + 4, 30, body.height() + 10), Qt::AlignCenter, label);
}

} // namespace

TestPatternSource::TestPatternSource(QObject *parent)
    : FrameSource(parent)
{
}

TestPatternSource::~TestPatternSource() { stop(); }

QImage TestPatternSource::board(QSize size)
{
    QImage image(size, QImage::Format_RGB32);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(size.width() / 1280.0, size.height() / 720.0);

    QRadialGradient light(QPointF(560, 300), 900);
    light.setColorAt(0.0, QColor(24, 96, 66));
    light.setColorAt(1.0, QColor(10, 48, 36));
    painter.fillRect(QRectF(0, 0, 1280, 720), light);

    QFont font(QStringLiteral("monospace"));
    font.setPixelSize(15);
    painter.setFont(font);

    for (int i = 0; i < 9; ++i) {
        const double x = 422 + i * 48.0;
        drawTrace(painter,
            { { x, 236 }, { x, 150 - i * 9.0 }, { x + 70, 80 - i * 9.0 }, { x + 70, -10 } },
            i % 3 == 0 ? 9 : 5);
        drawTrace(painter,
            { { x, 480 }, { x, 540 + i * 10.0 }, { x - 60, 600 + i * 10.0 },
                { -10, 600 + i * 10.0 } },
            i % 4 == 0 ? 8 : 5);
    }
    drawTrace(
        painter, { { 150, 200 }, { 260, 200 }, { 330, 270 }, { 330, 420 }, { 150, 420 } }, 12);
    drawTrace(
        painter, { { 1000, 180 }, { 930, 250 }, { 930, 470 }, { 1010, 550 }, { 1290, 550 } }, 12);
    drawTrace(painter, { { 1040, 330 }, { 1290, 330 } }, 7);

    drawChip(painter, { 398, 256, 432, 204 }, 9, QStringLiteral("BENCHSCOPE\nTEST PATTERN"));
    drawChip(painter, { 1010, 210, 150, 96 }, 4, QStringLiteral("U2"));
    drawPassive(painter, { 110, 176, 92, 46 }, QColor(34, 34, 38), QStringLiteral("R14"));
    drawPassive(painter, { 110, 396, 92, 46 }, QColor(176, 142, 100), QStringLiteral("C7"));
    drawPassive(painter, { 1000, 420, 78, 40 }, QColor(176, 142, 100), QStringLiteral("C9"));
    drawPassive(painter, { 1140, 420, 78, 40 }, QColor(34, 34, 38), QStringLiteral("R3"));

    // A 2.54 mm header, handy for trying the calibration.
    for (int i = 0; i < 6; ++i) {
        const QPointF pin(960 + i * 52.0, 640);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(206, 176, 98));
        painter.drawEllipse(pin, 19, 19);
        painter.setBrush(kSolder);
        painter.drawEllipse(pin, 11, 11);
    }
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(kSilk, 2));
    painter.drawRect(QRectF(930, 610, 320, 60));
    painter.drawText(QPointF(930, 600), QStringLiteral("J1  2.54 mm"));

    for (const QPointF via : { QPointF(262, 300), QPointF(262, 340), QPointF(870, 120),
             QPointF(900, 160), QPointF(1220, 140), QPointF(300, 90), QPointF(80, 520) }) {
        drawVia(painter, via);
    }
    painter.end();

    // A little sensor noise keeps focus and sharpening tools honest.
    QRandomGenerator random(7);
    for (int y = 0; y < image.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const int noise = static_cast<int>(random.bounded(7U)) - 3;
            line[x] = qRgb(std::clamp(qRed(line[x]) + noise, 0, 255),
                std::clamp(qGreen(line[x]) + noise, 0, 255),
                std::clamp(qBlue(line[x]) + noise, 0, 255));
        }
    }
    return image;
}

void TestPatternSource::run()
{
    Frame background;
    assignImage(background, board(kPictureSize));

    constexpr qint64 frameNs = 1'000'000'000 / kFrameRate;
    qint64 due = monotonicNow();
    for (quint32 sequence = 0; !isInterruptionRequested(); ++sequence) {
        const std::shared_ptr<Frame> frame = newFrame();
        frame->allocate(
            background.size(), { background.planes[1].width, background.planes[1].height });
        frame->fullRange = true;
        frame->rec709 = false;
        frame->pixels = background.pixels;
        frame->sequence = sequence;

        // A light bar that sweeps across every four seconds.
        const Frame::Plane &luma = frame->planes[0];
        const double phase = static_cast<double>(sequence % (4 * kFrameRate)) / (4 * kFrameRate);
        const int left = static_cast<int>(phase * luma.width);
        const int right = std::min(left + 6, luma.width);
        for (int y = 0; y < luma.height; ++y) {
            quint8 *row = frame->plane(0) + static_cast<qsizetype>(y) * luma.stride;
            for (int x = left; x < right; ++x) {
                row[x] = static_cast<quint8>(std::min(255, row[x] + 60));
            }
        }
        frame->timestampNs = monotonicNow();
        publish(frame, 0);

        due += frameNs;
        const qint64 remaining = due - monotonicNow();
        if (remaining > 0) {
            QThread::usleep(static_cast<unsigned long>(remaining / 1000));
        } else {
            due = monotonicNow();
        }
    }
}

} // namespace benchscope
