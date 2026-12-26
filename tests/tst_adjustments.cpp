// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Settings.h"
#include "render/Adjustments.h"
#include "render/HistogramItem.h"

#include <QStandardPaths>
#include <QTest>
#include <cstdlib>
#include <numeric>

using namespace benchscope;

namespace {

Frame solid(const QColor &color)
{
    QImage image(64, 64, QImage::Format_RGB32);
    image.fill(color);
    Frame frame;
    assignImage(frame, image);
    return frame;
}

QColor shown(const Frame &frame, const ColorPipeline &pipeline)
{
    return renderFrame(frame, pipeline).pixelColor(32, 32);
}

} // namespace

class AdjustmentsTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init() { Settings().clear(); }

    void neutralChangesNothing()
    {
        const QColor color = shown(solid(QColor(120, 80, 200)), Adjustments::pipelineFor({ }));
        QVERIFY(std::abs(color.red() - 120) <= 2);
        QVERIFY(std::abs(color.green() - 80) <= 2);
        QVERIFY(std::abs(color.blue() - 200) <= 2);
    }

    void slidersPointTheRightWay()
    {
        const Frame grey = solid(QColor(100, 100, 100));
        const auto with = [&](Adjustments::Slider slider, int value) {
            Adjustments::Values values;
            values.sliders[slider] = value;
            return shown(grey, Adjustments::pipelineFor(values));
        };
        QVERIFY(with(Adjustments::Brightness, 40).green() > 120);
        QVERIFY(with(Adjustments::Contrast, 50).green() < 90);
        QVERIFY(with(Adjustments::Gamma, 50).green() > 120);
        const QColor warm = with(Adjustments::Warmth, 60);
        QVERIFY(warm.red() > 110 && warm.blue() < 90);
        QVERIFY(with(Adjustments::Tint, 60).green() < 90);
    }

    void palettesAndNegative()
    {
        Adjustments::Values values;
        values.inverted = true;
        QVERIFY(shown(solid(Qt::black), Adjustments::pipelineFor(values)).green() > 250);
        values = { };
        values.palette = Adjustments::Greyscale;
        const QColor grey = shown(solid(QColor(200, 40, 40)), Adjustments::pipelineFor(values));
        QVERIFY(
            std::abs(grey.red() - grey.blue()) <= 1 && std::abs(grey.red() - grey.green()) <= 1);
        values.palette = Adjustments::Heat;
        const QColor hot = shown(solid(QColor(180, 180, 180)), Adjustments::pipelineFor(values));
        QVERIFY(hot.red() > 200 && hot.blue() < 80);
    }

    void whiteBalanceNeutralizes()
    {
        const Frame yellowish = solid(QColor(190, 170, 120));
        Adjustments adjustments;
        adjustments.balanceWhite(yellowish, { 32, 32 });
        const QColor balanced = shown(yellowish, adjustments.pipeline());
        QVERIFY(std::abs(balanced.red() - balanced.green()) <= 4);
        QVERIFY(std::abs(balanced.blue() - balanced.green()) <= 4);
        // Clicking beside the picture must not change anything.
        adjustments.reset();
        adjustments.balanceWhite(yellowish, { -500, 0 });
        QVERIFY(adjustments.isNeutral());
    }

    void automaticContrastUsesTheFullRange()
    {
        // A washed out picture between 32 and 140, like cheap scopes deliver.
        QImage image(256, 64, QImage::Format_RGB32);
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const int level = 32 + x * 108 / 255;
                image.setPixel(x, y, qRgb(level, level, level));
            }
        }
        Frame frame;
        assignImage(frame, image);
        Adjustments adjustments;
        QVERIFY(adjustments.spreadLevels(frame));
        const QImage result = renderFrame(frame, adjustments.pipeline());
        QVERIFY(qGreen(result.pixel(2, 30)) < 16);
        QVERIFY(qGreen(result.pixel(253, 30)) > 239);

        adjustments.reset();
        QVERIFY(!adjustments.spreadLevels(solid(QColor(32, 32, 32))));
        QVERIFY(adjustments.isNeutral());
    }

    void presetsSurviveRestart()
    {
        {
            Adjustments adjustments;
            adjustments.setValue(Adjustments::Contrast, 33);
            adjustments.savePreset(QStringLiteral("My/preset"));
        }
        Adjustments adjustments;
        QCOMPARE(
            adjustments.data(adjustments.index(Adjustments::Contrast), Adjustments::ValueRole), 33);
        adjustments.reset();
        QCOMPARE(adjustments.userPresetNames(), QStringList(QStringLiteral("My-preset")));
        adjustments.applyPreset(QStringLiteral("My-preset"));
        QVERIFY(!adjustments.isNeutral());
        adjustments.removePreset(QStringLiteral("My-preset"));
        QVERIFY(adjustments.userPresetNames().isEmpty());
    }

    void histogramCountsLevels()
    {
        const auto counts = HistogramItem::count(solid(QColor(100, 100, 100)), { });
        QCOMPARE(std::accumulate(counts[1].begin(), counts[1].end(), 0), 64 * 64);
        QVERIFY(counts[1][99] + counts[1][100] + counts[1][101] == 64 * 64);
    }
};

QTEST_GUILESS_MAIN(AdjustmentsTest)
#include "tst_adjustments.moc"
