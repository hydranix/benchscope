// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/CameraController.h"

#include "app/Log.h"
#include "app/Settings.h"
#include "camera/DeviceMonitor.h"
#include "camera/TestPatternSource.h"

#include <QFileInfo>
#include <algorithm>

namespace benchscope {

namespace {

const QString kLastDeviceKey = QStringLiteral("camera/lastDevice");

QString modeKey(const DeviceInfo &device)
{
    return QStringLiteral("devices/%1/mode").arg(device.identity());
}

} // namespace

CameraController::CameraController(DeviceMonitor *monitor, QObject *parent)
    : QObject(parent)
    , m_monitor(monitor)
{
    connect(monitor, &DeviceMonitor::deviceAdded, this, &CameraController::handleDeviceAdded);
    connect(monitor, &DeviceMonitor::deviceRemoved, this, &CameraController::handleDeviceRemoved);
    m_statisticsTimer.setInterval(1000);
    connect(&m_statisticsTimer, &QTimer::timeout, this, &CameraController::updateStatistics);
}

CameraController::~CameraController() { stopSource(); }

void CameraController::startInitial(const QString &path)
{
    m_followsHotplug = true;
    m_requestedPath = path;
    const QList<DeviceInfo> &devices = m_monitor->devices();
    if (!path.isEmpty()) {
        const auto wanted = std::ranges::find(devices, path, &DeviceInfo::path);
        if (wanted != devices.end()) {
            openDevice(*wanted);
        } else if (!QFileInfo::exists(path)) {
            // Not plugged in yet; it opens as soon as it appears.
            setState(State::Idle);
        } else {
            setState(State::Failed, tr("%1 is not a camera BenchScope can use.").arg(path));
        }
        return;
    }
    const QString last = Settings().value(kLastDeviceKey).toString();
    auto choice = std::ranges::find(devices, last, &DeviceInfo::identity);
    if (choice == devices.end()) {
        // A laptop webcam is never the microscope, so it has to be picked by hand once.
        choice = std::ranges::find(devices, false, &DeviceInfo::builtIn);
    }
    if (choice != devices.end()) {
        openDevice(*choice);
    }
}

void CameraController::selectDevice(const QString &path)
{
    const QList<DeviceInfo> &devices = m_monitor->devices();
    const auto wanted = std::ranges::find(devices, path, &DeviceInfo::path);
    if (wanted == devices.end()) {
        return;
    }
    const DeviceInfo device = *wanted;
    Settings().setValue(kLastDeviceKey, device.identity());
    openDevice(device);
}

void CameraController::openDevice(const DeviceInfo &device)
{
    stopSource();
    m_testPattern = false;
    m_device = device;
    m_modes = captureModes(device);
    const QString remembered = Settings().value(modeKey(device)).toString();
    const auto known = std::ranges::find(m_modes, remembered, &CaptureMode::key);
    m_modeIndex = known != m_modes.end() ? static_cast<int>(known - m_modes.begin())
                                         : preferredMode(m_modes);
    Q_EMIT deviceChanged();
    Q_EMIT modesChanged();
    if (m_modeIndex < 0) {
        setState(State::Failed, tr("This camera offers no picture format BenchScope can show."));
        return;
    }
    startSource(std::make_unique<V4l2Source>(m_device.path, m_modes.at(m_modeIndex)));
}

void CameraController::selectTestPattern()
{
    m_followsHotplug = true;
    stopSource();
    m_testPattern = true;
    m_device = { };
    m_modes.clear();
    m_modeIndex = -1;
    Q_EMIT deviceChanged();
    Q_EMIT modesChanged();
    startSource(std::make_unique<TestPatternSource>());
}

void CameraController::selectMode(int index)
{
    if (index < 0 || index >= m_modes.size() || index == m_modeIndex) {
        return;
    }
    m_modeIndex = index;
    Settings().setValue(modeKey(m_device), m_modes.at(index).key());
    Q_EMIT modesChanged();
    startSource(std::make_unique<V4l2Source>(m_device.path, m_modes.at(index)));
}

void CameraController::retry()
{
    if (m_modeIndex >= 0) {
        startSource(std::make_unique<V4l2Source>(m_device.path, m_modes.at(m_modeIndex)));
    } else {
        startInitial(m_requestedPath);
    }
}

void CameraController::startSource(std::unique_ptr<FrameSource> source)
{
    stopSource();
    setFrozen(false);
    m_source = std::move(source);
    m_source->setTap(m_tap);
    m_source->setMeasuringSharpness(m_measureSharpness);
    // Signals queued by a source that was replaced meanwhile must not reach the new state.
    const int generation = ++m_generation;
    connect(m_source.get(), &FrameSource::frameArrived, this, &CameraController::takeFrame);
    connect(m_source.get(), &FrameSource::lost, this, [this, generation] {
        if (generation == m_generation) {
            handleLost();
        }
    });
    connect(m_source.get(), &FrameSource::failed, this, [this, generation](const QString &message) {
        if (generation == m_generation) {
            qCWarning(lcCamera) << message;
            setState(State::Failed, message);
        }
    });
    setState(State::Starting);
    m_countedFrames = 0;
    m_statisticsClock.start();
    m_statisticsTimer.start();
    m_source->start();
}

void CameraController::stopSource()
{
    m_statisticsTimer.stop();
    if (!m_source) {
        return;
    }
    ++m_generation;
    m_source.reset();
    m_framesPerSecond = 0.0;
    m_latencyMs = 0.0;
    Q_EMIT statisticsChanged();
}

void CameraController::setState(State state, const QString &errorText)
{
    if (m_state == state && m_errorText == errorText) {
        return;
    }
    m_state = state;
    m_errorText = errorText;
    Q_EMIT stateChanged();
}

void CameraController::takeFrame()
{
    if (!m_source) {
        return;
    }
    m_source->acknowledge();
    const FramePtr newest = m_source->latest();
    if (!newest) {
        return;
    }
    setState(State::Streaming);
    if (m_frozen) {
        return;
    }
    const QSize previous = frameSize();
    m_frame = newest;
    if (frameSize() != previous) {
        Q_EMIT frameSizeChanged();
    }
    Q_EMIT frameChanged();
}

void CameraController::setFrozen(bool frozen)
{
    if (m_frozen == frozen || (frozen && !m_frame)) {
        return;
    }
    m_frozen = frozen;
    Q_EMIT frozenChanged();
}

QString CameraController::deviceName() const
{
    return m_testPattern ? tr("Test pattern") : m_device.displayName();
}

QStringList CameraController::modeLabels() const
{
    QStringList labels;
    for (const CaptureMode &mode : m_modes) {
        labels.append(mode.label());
    }
    return labels;
}

double CameraController::decodeTime() const
{
    return m_source ? m_source->decodeMilliseconds() : 0.0;
}

int CameraController::droppedFrames() const
{
    return m_source ? static_cast<int>(m_source->framesDropped()) : 0;
}

void CameraController::setTap(FrameSource::Tap tap)
{
    m_tap = std::move(tap);
    if (m_source) {
        m_source->setTap(m_tap);
    }
}

void CameraController::setMeasuringSharpness(bool enabled)
{
    m_measureSharpness = enabled;
    if (m_source) {
        m_source->setMeasuringSharpness(enabled);
    }
}

void CameraController::reportPresented(qint64 timestampNs)
{
    m_presentedLatencyMs = static_cast<double>(monotonicNow() - timestampNs) / 1e6;
}

void CameraController::updateStatistics()
{
    if (!m_source) {
        return;
    }
    const quint64 delivered = m_source->framesDelivered();
    const double seconds = static_cast<double>(m_statisticsClock.restart()) / 1000.0;
    m_framesPerSecond
        = seconds > 0.0 ? static_cast<double>(delivered - m_countedFrames) / seconds : 0.0;
    m_countedFrames = delivered;
    m_latencyMs = m_frozen ? 0.0 : m_presentedLatencyMs.load();
    Q_EMIT statisticsChanged();
}

void CameraController::handleDeviceAdded(const DeviceInfo &device)
{
    if (!m_followsHotplug) {
        return;
    }
    const bool returned
        = m_state == State::Disconnected && device.identity() == m_device.identity();
    const bool idle = m_state == State::Idle || m_state == State::Disconnected;
    const bool wanted
        = !device.builtIn || Settings().value(kLastDeviceKey).toString() == device.identity();
    if (returned || (idle && wanted)) {
        openDevice(device);
    }
}

void CameraController::handleDeviceRemoved(const QString &path)
{
    if (!m_testPattern && path == m_device.path) {
        handleLost();
    }
}

void CameraController::handleLost()
{
    stopSource();
    setState(State::Disconnected);
}

} // namespace benchscope
