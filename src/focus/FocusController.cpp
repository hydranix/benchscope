// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "focus/FocusController.h"

#include "app/Settings.h"
#include "focus/FocusStacker.h"

#include <algorithm>
#include <cmath>

namespace benchscope {

namespace {

const QString kPeakingKey = QStringLiteral("focus/peaking");
const QString kColorKey = QStringLiteral("focus/peakingColor");
const QString kSensitivityKey = QStringLiteral("focus/sensitivity");
const QString kMeteringKey = QStringLiteral("focus/metering");

} // namespace

FocusController::FocusController(
    CameraController *camera, PipelineProvider pipeline, QObject *parent)
    : QObject(parent)
    , m_camera(camera)
    , m_pipeline(std::move(pipeline))
{
    const Settings settings;
    m_peaking = settings.value(kPeakingKey).toBool();
    m_peakingColor = QColor(settings.value(kColorKey, QStringLiteral("#ff3b30")).toString());
    m_sensitivity = std::clamp(settings.value(kSensitivityKey, 0.6).toDouble(), 0.05, 1.0);
    m_metering = settings.value(kMeteringKey).toBool();
    m_worker.setMaxThreadCount(1);
    m_camera->setMeasuringSharpness(m_metering);
    connect(camera, &CameraController::frameChanged, this, &FocusController::readSharpness);
    connect(camera, &CameraController::deviceChanged, this, &FocusController::resetMeter);
    connect(camera, &CameraController::frameSizeChanged, this, [this] {
        resetMeter();
        clearStack();
    });
}

FocusController::~FocusController()
{
    m_canceled = true;
    m_worker.waitForDone();
}

void FocusController::save()
{
    Settings settings;
    settings.setValue(kPeakingKey, m_peaking);
    settings.setValue(kColorKey, m_peakingColor.name());
    settings.setValue(kSensitivityKey, m_sensitivity);
    settings.setValue(kMeteringKey, m_metering);
    Q_EMIT changed();
}

void FocusController::setPeaking(bool peaking)
{
    if (m_peaking != peaking) {
        m_peaking = peaking;
        save();
    }
}

void FocusController::setPeakingColor(const QColor &color)
{
    if (color.isValid() && m_peakingColor != color) {
        m_peakingColor = color;
        save();
    }
}

void FocusController::setSensitivity(double sensitivity)
{
    const double clamped = std::clamp(sensitivity, 0.05, 1.0);
    if (!qFuzzyCompare(m_sensitivity, clamped)) {
        m_sensitivity = clamped;
        save();
    }
}

void FocusController::setMetering(bool metering)
{
    if (m_metering != metering) {
        m_metering = metering;
        m_camera->setMeasuringSharpness(metering);
        resetMeter();
        save();
    }
}

void FocusController::resetMeter()
{
    m_current = 0.0;
    m_best = 0.0;
    Q_EMIT levelChanged();
}

void FocusController::readSharpness()
{
    if (!m_metering || !m_camera->frame() || m_camera->frame()->sharpness < 0.0) {
        return;
    }
    // The square root makes the scale even; the average hides sensor noise.
    const double sharpness = std::sqrt(m_camera->frame()->sharpness);
    m_current = m_current > 0.0 ? 0.7 * m_current + 0.3 * sharpness : sharpness;
    m_best = std::max(m_best, m_current);
    Q_EMIT levelChanged();
}

void FocusController::addToStack()
{
    if (m_merging || !m_camera->frame() || stackCount() >= kMaximumStack) {
        return;
    }
    m_stack.append(renderFrame(*m_camera->frame(), m_pipeline()));
    Q_EMIT stackChanged();
}

void FocusController::clearStack()
{
    if (!m_merging && !m_stack.isEmpty()) {
        m_stack.clear();
        Q_EMIT stackChanged();
    }
}

void FocusController::mergeStack()
{
    if (m_merging || stackCount() < 2) {
        return;
    }
    m_merging = true;
    m_canceled = false;
    m_progress = 0.0;
    Q_EMIT stackChanged();
    Q_EMIT progressChanged();

    m_worker.start([this, pictures = m_stack] {
        const QImage image = stackFocus(pictures, m_canceled, [this](double progress) {
            QMetaObject::invokeMethod(
                this,
                [this, progress] {
                    m_progress = progress;
                    Q_EMIT progressChanged();
                },
                Qt::QueuedConnection);
        });
        QMetaObject::invokeMethod(
            this,
            [this, image] {
                m_merging = false;
                if (!image.isNull()) {
                    m_stack.clear();
                    Q_EMIT merged(image);
                } else if (!m_canceled) {
                    Q_EMIT failed(tr("The pictures do not match. Keep the board and the microscope "
                                     "still while turning the focus ring."));
                }
                Q_EMIT stackChanged();
            },
            Qt::QueuedConnection);
    });
}

} // namespace benchscope
