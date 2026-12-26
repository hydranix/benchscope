// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/CaptureMode.h"
#include "camera/DeviceInfo.h"
#include "camera/FrameSource.h"

#include <QElapsedTimer>
#include <QObject>
#include <QSize>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>
#include <atomic>
#include <memory>

namespace benchscope {

class DeviceMonitor;

// Decides which camera runs in which mode and hands its newest frame to the interface.
class CameraController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)
    Q_PROPERTY(QString devicePath READ devicePath NOTIFY deviceChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY deviceChanged)
    Q_PROPERTY(bool testPattern READ isTestPattern NOTIFY deviceChanged)
    Q_PROPERTY(QStringList modeLabels READ modeLabels NOTIFY modesChanged)
    Q_PROPERTY(int modeIndex READ modeIndex NOTIFY modesChanged)
    Q_PROPERTY(QSize frameSize READ frameSize NOTIFY frameSizeChanged)
    Q_PROPERTY(bool frozen READ isFrozen WRITE setFrozen NOTIFY frozenChanged)
    Q_PROPERTY(double framesPerSecond READ framesPerSecond NOTIFY statisticsChanged)
    Q_PROPERTY(double latency READ latency NOTIFY statisticsChanged)
    Q_PROPERTY(double decodeTime READ decodeTime NOTIFY statisticsChanged)
    Q_PROPERTY(int droppedFrames READ droppedFrames NOTIFY statisticsChanged)

public:
    enum class State {
        Idle,
        Starting,
        Streaming,
        Disconnected,
        Failed,
    };
    Q_ENUM(State)

    explicit CameraController(DeviceMonitor *monitor, QObject *parent = nullptr);
    ~CameraController() override;

    // Opens the given device, or the best guess when the path is empty.
    void startInitial(const QString &path);

    Q_INVOKABLE void selectDevice(const QString &path);
    Q_INVOKABLE void selectTestPattern();
    Q_INVOKABLE void selectMode(int index);
    Q_INVOKABLE void retry();

    State state() const { return m_state; }
    QString errorText() const { return m_errorText; }
    QString devicePath() const { return m_device.path; }
    QString deviceName() const;
    QString deviceIdentity() const
    {
        return m_device.path.isEmpty() ? QString() : m_device.identity();
    }
    bool isTestPattern() const { return m_testPattern; }
    QStringList modeLabels() const;
    int modeIndex() const { return m_modeIndex; }
    QSize frameSize() const { return m_frame ? m_frame->size() : QSize(); }
    bool isFrozen() const { return m_frozen; }
    void setFrozen(bool frozen);

    double framesPerSecond() const { return m_framesPerSecond; }
    double latency() const { return m_latencyMs; }
    double decodeTime() const;
    int droppedFrames() const;

    // The frame on screen: the newest one, or the held one while frozen.
    const FramePtr &frame() const { return m_frame; }
    // The newest frame even while the picture is frozen.
    FramePtr liveFrame() const { return m_source ? m_source->latest() : nullptr; }
    void setTap(FrameSource::Tap tap);
    void setMeasuringSharpness(bool enabled);

    // Called from the render thread once a frame reached the screen.
    void reportPresented(qint64 timestampNs);

Q_SIGNALS:
    void stateChanged();
    void deviceChanged();
    void modesChanged();
    void frameChanged();
    void frameSizeChanged();
    void frozenChanged();
    void statisticsChanged();

private:
    void openDevice(const DeviceInfo &device);
    void startSource(std::unique_ptr<FrameSource> source);
    void stopSource();
    void setState(State state, const QString &errorText = { });
    void takeFrame();
    void updateStatistics();
    void handleDeviceAdded(const DeviceInfo &device);
    void handleDeviceRemoved(const QString &path);
    void handleLost();

    DeviceMonitor *m_monitor;
    // Set once every camera is known, so the first one found is not opened blindly.
    bool m_followsHotplug = false;
    // From the command line, empty for the best guess.
    QString m_requestedPath;
    std::unique_ptr<FrameSource> m_source;
    DeviceInfo m_device;
    QList<CaptureMode> m_modes;
    int m_modeIndex = -1;
    int m_generation = 0;
    bool m_testPattern = false;
    State m_state = State::Idle;
    QString m_errorText;
    FramePtr m_frame;
    bool m_frozen = false;
    FrameSource::Tap m_tap;
    bool m_measureSharpness = false;

    QTimer m_statisticsTimer;
    QElapsedTimer m_statisticsClock;
    quint64 m_countedFrames = 0;
    double m_framesPerSecond = 0.0;
    double m_latencyMs = 0.0;
    std::atomic<double> m_presentedLatencyMs = 0.0;
};

} // namespace benchscope
