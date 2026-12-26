// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Workbench.h"

#include "app/Settings.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QImageReader>
#include <QJSEngine>

namespace benchscope {

namespace {

const QString kPanelKey = QStringLiteral("window/panel");
const QString kSizeKey = QStringLiteral("window/size");
const QString kScreenKey = QStringLiteral("window/keepsScreenOn");

} // namespace

Workbench *Workbench::s_instance = nullptr;

Workbench::Workbench(QObject *parent)
    : QObject(parent)
    , m_camera(&m_monitor)
    , m_capture(&m_camera, [this] { return captureLook(); })
    , m_focusAids(&m_camera, [this] { return m_adjustments.pipeline(); })
    , m_panel(Settings().value(kPanelKey, QStringLiteral("image")).toString())
    , m_keepsScreenOn(Settings().value(kScreenKey, true).toBool())
    , m_windowSize(Settings().value(kSizeKey).toSize())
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

    connect(&m_camera, &CameraController::stateChanged, this, &Workbench::updateInhibitors);
    connect(&m_capture, &CaptureController::recordingChanged, this, &Workbench::updateInhibitors);
    connect(&m_capture, &CaptureController::timelapseChanged, this, &Workbench::updateInhibitors);
    connect(&m_remote, &RemoteControl::triggered, this, &Workbench::actionRequested);
    connect(&m_focusAids, &FocusController::merged, &m_capture, [this](const QImage &image) {
        // The stack is in camera orientation; save it the way it is seen.
        m_capture.saveImage(image.transformed(m_view.orientation()), QStringLiteral("-stack"));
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

void Workbench::setKeepsScreenOn(bool keeps)
{
    if (m_keepsScreenOn != keeps) {
        m_keepsScreenOn = keeps;
        Settings().setValue(kScreenKey, keeps);
        updateInhibitors();
        Q_EMIT keepsScreenOnChanged();
    }
}

void Workbench::updateInhibitors()
{
    m_screenInhibitor.setActive(
        m_keepsScreenOn && m_camera.state() == CameraController::State::Streaming);
    // A recording has to survive a long job even when the screen may turn off.
    m_sleepInhibitor.setActive(m_capture.isRecording() || m_capture.isTimelapseRunning());
}

void Workbench::setWindowSize(QSize size)
{
    if (m_windowSize != size) {
        m_windowSize = size;
        Settings().setValue(kSizeKey, size);
        Q_EMIT windowSizeChanged();
    }
}

void Workbench::balanceWhite(QPointF viewPoint)
{
    if (const FramePtr frame = m_camera.frame()) {
        m_adjustments.balanceWhite(*frame, m_view.toImage(viewPoint));
    }
}

void Workbench::spreadLevels()
{
    const FramePtr frame = m_camera.frame();
    if (frame && !m_adjustments.spreadLevels(*frame)) {
        Q_EMIT failed(tr("There is almost nothing to see in this picture. Check the light and the "
                         "lens cap of the microscope."));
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

void Workbench::loadReference(const QUrl &file)
{
    QImageReader reader(file.toLocalFile());
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        Q_EMIT m_reference.failed(tr("Cannot open the picture: %1").arg(reader.errorString()));
        return;
    }
    // Saved pictures have the orientation of the screen, the overlay needs the camera's.
    m_reference.setImage(image.transformed(m_view.orientation().inverted()));
}

void Workbench::keepAsReference()
{
    if (const FramePtr frame = m_camera.frame()) {
        m_reference.setImage(renderFrame(*frame, m_adjustments.pipeline()));
    }
}

void Workbench::alignReference()
{
    if (const FramePtr frame = m_camera.frame()) {
        m_reference.alignTo(renderFrame(*frame, m_adjustments.pipeline()));
    }
}

} // namespace benchscope
