// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "overlay/Guides.h"

#include "app/Settings.h"

#include <QFontMetricsF>
#include <QLineF>
#include <QPainter>
#include <cmath>

namespace benchscope {

namespace {

const QString kCrosshairKey = QStringLiteral("guides/crosshair");
const QString kGridKey = QStringLiteral("guides/grid");
const QString kScaleBarKey = QStringLiteral("guides/scaleBar");

void drawContrasting(
    QPainter &painter, const QList<QLineF> &lines, const QColor &color, double width)
{
    painter.setPen(QPen(QColor(0, 0, 0, 120), width * 3.0));
    painter.drawLines(lines);
    painter.setPen(QPen(color, width));
    painter.drawLines(lines);
}

void paintGrid(QPainter &painter, QSize imageSize, double step, const PaintStyle &style)
{
    const QPointF center(imageSize.width() / 2.0, imageSize.height() / 2.0);
    QList<QLineF> lines;
    for (double x = std::fmod(center.x(), step); x <= imageSize.width(); x += step) {
        lines.append(style.transform.map(QLineF(x, 0, x, imageSize.height())));
    }
    for (double y = std::fmod(center.y(), step); y <= imageSize.height(); y += step) {
        lines.append(style.transform.map(QLineF(0, y, imageSize.width(), y)));
    }
    painter.setPen(QPen(QColor(255, 255, 255, 80), style.unit));
    painter.drawLines(lines);
}

void paintCrosshair(QPainter &painter, QSize imageSize, const PaintStyle &style)
{
    const double w = imageSize.width();
    const double h = imageSize.height();
    const QPointF center = style.transform.map(QPointF(w / 2.0, h / 2.0));
    QList<QLineF> lines;
    for (const QPointF end :
        { QPointF(0, h / 2.0), QPointF(w, h / 2.0), QPointF(w / 2.0, 0), QPointF(w / 2.0, h) }) {
        QLineF line(center, style.transform.map(end));
        // The center itself stays free, that is what the user looks at.
        const double gap = 10.0 * style.unit;
        if (line.length() > gap) {
            line.setP1(line.pointAt(gap / line.length()));
            lines.append(line);
        }
    }
    drawContrasting(painter, lines, QColor(80, 227, 194), style.unit);
}

} // namespace

Guides::Guides(QObject *parent)
    : QObject(parent)
{
    const Settings settings;
    m_marks.crosshair = settings.value(kCrosshairKey).toBool();
    m_marks.grid = settings.value(kGridKey).toBool();
    m_marks.scaleBar = settings.value(kScaleBarKey).toBool();
}

void Guides::set(bool &mark, bool shown)
{
    if (mark == shown) {
        return;
    }
    mark = shown;
    Settings settings;
    settings.setValue(kCrosshairKey, m_marks.crosshair);
    settings.setValue(kGridKey, m_marks.grid);
    settings.setValue(kScaleBarKey, m_marks.scaleBar);
    Q_EMIT changed();
}

void paintGuides(QPainter &painter, const Guides::Marks &marks, QSize imageSize,
    const QRectF &visible, const PaintStyle &style)
{
    if (imageSize.isEmpty()) {
        return;
    }
    painter.setRenderHint(QPainter::Antialiasing);
    // Painter units per picture pixel.
    const double zoom = std::sqrt(std::abs(style.transform.determinant()));
    const double unitSize = style.scale.pixelsPerUnit() * zoom;

    if (marks.grid) {
        const double step = Scale::niceStep(48.0 * style.unit / unitSize);
        paintGrid(painter, imageSize, step * style.scale.pixelsPerUnit(), style);
    }
    if (marks.crosshair) {
        paintCrosshair(painter, imageSize, style);
    }
    if (marks.scaleBar) {
        const double units = Scale::niceStep(90.0 * style.unit / unitSize);
        const double length = units * unitSize;
        const QString text = QStringLiteral("%1 %2").arg(units).arg(style.scale.unitName());
        const double margin = 18.0 * style.unit;
        const double tick = 6.0 * style.unit;
        const QPointF right(visible.right() - margin, visible.bottom() - margin);
        const QPointF left = right - QPointF(length, 0);

        QFont font;
        font.setPixelSize(static_cast<int>(std::lround(13.0 * style.unit)));
        font.setWeight(QFont::DemiBold);
        const QFontMetricsF metrics(font);
        const QRectF label(left.x(), left.y() - tick - metrics.height(), length, metrics.height());
        const double overhang
            = std::max(0.0, (metrics.horizontalAdvance(text) - length) / 2.0) + 8.0 * style.unit;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(16, 18, 20, 170));
        painter.drawRoundedRect(
            QRectF(label.topLeft(), right)
                .adjusted(-overhang, -4.0 * style.unit, overhang, tick + 4.0 * style.unit),
            4.0 * style.unit, 4.0 * style.unit);
        painter.setPen(QPen(Qt::white, 2.0 * style.unit, Qt::SolidLine, Qt::FlatCap));
        painter.drawLines(QList<QLineF> { { left, right },
            { left - QPointF(0, tick), left + QPointF(0, tick / 2.0) },
            { right - QPointF(0, tick), right + QPointF(0, tick / 2.0) } });
        painter.setFont(font);
        painter.drawText(label.adjusted(-overhang, 0, overhang, 0), Qt::AlignCenter, text);
    }
}

} // namespace benchscope
