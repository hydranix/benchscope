// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/CameraController.h"
#include "render/ColorPipeline.h"

#include <QColor>
#include <QImage>
#include <QList>
#include <QObject>
#include <QThreadPool>
#include <QtQmlIntegration/qqmlintegration.h>
#include <atomic>
#include <functional>

namespace benchscope {

// Helps to find the sharp point of a manual focus ring, and merges several of them.
class FocusController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(bool peaking READ isPeaking WRITE setPeaking NOTIFY changed)
    Q_PROPERTY(QColor peakingColor READ peakingColor WRITE setPeakingColor NOTIFY changed)
    Q_PROPERTY(double sensitivity READ sensitivity WRITE setSensitivity NOTIFY changed)
    Q_PROPERTY(bool metering READ isMetering WRITE setMetering NOTIFY changed)
    // Current sharpness relative to the best one seen, 0 to 1.
    Q_PROPERTY(double level READ level NOTIFY levelChanged)
    Q_PROPERTY(int stackCount READ stackCount NOTIFY stackChanged)
    Q_PROPERTY(bool merging READ isMerging NOTIFY stackChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)

public:
    static constexpr int kMaximumStack = 30;

    using PipelineProvider = std::function<ColorPipeline()>;

    FocusController(CameraController *camera, PipelineProvider pipeline, QObject *parent = nullptr);
    ~FocusController() override;

    bool isPeaking() const { return m_peaking; }
    void setPeaking(bool peaking);
    QColor peakingColor() const { return m_peakingColor; }
    void setPeakingColor(const QColor &color);
    double sensitivity() const { return m_sensitivity; }
    void setSensitivity(double sensitivity);

    bool isMetering() const { return m_metering; }
    void setMetering(bool metering);
    double level() const { return m_best > 0.0 ? m_current / m_best : 0.0; }
    Q_INVOKABLE void resetMeter();

    int stackCount() const { return static_cast<int>(m_stack.size()); }
    bool isMerging() const { return m_merging; }
    double progress() const { return m_progress; }
    Q_INVOKABLE void addToStack();
    Q_INVOKABLE void clearStack();
    Q_INVOKABLE void mergeStack();
    Q_INVOKABLE void cancelMerge() { m_canceled = true; }

Q_SIGNALS:
    void changed();
    void levelChanged();
    void stackChanged();
    void progressChanged();
    void merged(const QImage &image);
    void failed(const QString &message);

private:
    void save();
    void readSharpness();

    CameraController *m_camera;
    PipelineProvider m_pipeline;
    bool m_peaking = false;
    QColor m_peakingColor;
    double m_sensitivity = 0.6;
    bool m_metering = false;
    double m_current = 0.0;
    double m_best = 0.0;

    QList<QImage> m_stack;
    bool m_merging = false;
    double m_progress = 0.0;
    std::atomic<bool> m_canceled = false;
    QThreadPool m_worker;
};

} // namespace benchscope
