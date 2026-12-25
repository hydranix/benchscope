// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Workbench.h"

#include "app/Settings.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QJSEngine>

namespace benchscope {

namespace {

const QString kPanelKey = QStringLiteral("window/panel");

} // namespace

Workbench *Workbench::s_instance = nullptr;

Workbench::Workbench(QObject *parent)
    : QObject(parent)
    , m_camera(&m_monitor)
    , m_capture(&m_camera, [this] { return captureLook(); })
    , m_panel(Settings().value(kPanelKey, QStringLiteral("image")).toString())
{
    s_instance = this;
    m_devices.attach(&m_monitor);
    connect(&m_camera, &CameraController::frameSizeChanged, &m_view,
        [this] { m_view.setImageSize(m_camera.frameSize()); });
    connect(&m_camera, &CameraController::deviceChanged, &m_controls, [this] {
        if (m_camera.devicePath().isEmpty()) {
            m_controls.detach();
        } else {
            m_controls.attach(m_camera.devicePath(), m_camera.deviceIdentity());
        }
    });
    connect(&m_camera, &CameraController::stateChanged, &m_controls, [this] {
        if (m_camera.state() == CameraController::State::Disconnected) {
            m_controls.detach();
        }
    });

    const auto updateLook = [this] { m_capture.updateLook(); };
    connect(&m_adjustments, &Adjustments::changed, &m_capture, updateLook);
    connect(&m_view, &ViewTransform::orientationChanged, &m_capture, updateLook);
    connect(&m_annotations, &Annotations::changed, &m_capture, updateLook);
    connect(&m_calibration, &Calibration::changed, &m_capture, updateLook);
    connect(&m_guides, &Guides::changed, &m_capture, updateLook);
}

Workbench::~Workbench() { s_instance = nullptr; }

Workbench *Workbench::create(QQmlEngine * /*engine*/, QJSEngine * /*scriptEngine*/)
{
    Q_ASSERT(s_instance != nullptr);
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void Workbench::start(const Options &options)
{
    m_monitor.startMonitoring();
    m_monitor.enumerate();
    if (options.testPattern) {
        m_camera.selectTestPattern();
    } else {
        m_camera.startInitial(options.devicePath);
    }
}

CaptureLook Workbench::captureLook() const
{
    CaptureLook look;
    look.colors = m_adjustments.pipeline();
    look.quarterTurns = m_view.rotation() / 90;
    look.mirrored = m_view.isMirrored();
    look.flipped = m_view.isFlipped();
    if (m_annotations.isShown()) {
        look.shapes = m_annotations.shapes();
    }
    look.marks = m_guides.marks();
    look.scale = m_calibration.scaleFor(m_view.imageSize().width());
    return look;
}

void Workbench::setPanel(const QString &panel)
{
    if (m_panel == panel) {
        return;
    }
    m_panel = panel;
    Settings().setValue(kPanelKey, panel);
    Q_EMIT panelChanged();
}

void Workbench::balanceWhite(QPointF viewPoint)
{
    if (const FramePtr frame = m_camera.frame()) {
        m_adjustments.balanceWhite(*frame, m_view.toImage(viewPoint));
    }
}

void Workbench::calibrate(double length)
{
    m_calibration.calibrate(m_annotations.selectedLength(), length, m_view.imageSize().width());
}

void Workbench::copyMeasurements() const
{
    const Scale scale = m_calibration.scaleFor(m_view.imageSize().width());
    QGuiApplication::clipboard()->setText(m_annotations.report(scale));
}

} // namespace benchscope
