// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/CaptureMode.h"
#include "camera/Frame.h"
#include "camera/V4l2Stream.h"

#include <QMutex>
#include <QString>
#include <QThread>
#include <atomic>
#include <functional>

namespace benchscope {

class Decoder;

// A thread that produces frames. Only the newest frame is kept, so a slow consumer skips
// pictures instead of falling behind.
class FrameSource : public QThread {
    Q_OBJECT

public:
    // Runs on the source thread for every frame, including those the viewer skips.
    using Tap = std::function<void(const FramePtr &)>;

    explicit FrameSource(QObject *parent = nullptr);

    FramePtr latest() const;
    // Allows the next frameArrived(). Call it before fetching latest().
    void acknowledge() { m_announced.store(false, std::memory_order_release); }

    void setTap(Tap tap);
    void setMeasuringSharpness(bool enabled) { m_measureSharpness = enabled; }

    quint64 framesDelivered() const { return m_delivered; }
    quint64 framesDropped() const { return m_dropped; }
    double decodeMilliseconds() const { return m_decodeMs; }

    // Asks the thread to finish and waits for it.
    void stop();

Q_SIGNALS:
    void frameArrived();
    void failed(const QString &message);
    void lost();

protected:
    virtual void wake() { }

    std::shared_ptr<Frame> newFrame() { return m_pool.acquire(); }
    void publish(const std::shared_ptr<Frame> &frame, qint64 decodeNs);
    bool hasTap() const { return m_hasTap; }
    void feedTap(const FramePtr &frame);
    void countDropped() { ++m_dropped; }

private:
    mutable QMutex m_mutex;
    FramePtr m_latest;
    QMutex m_tapMutex;
    Tap m_tap;
    FramePool m_pool;
    std::atomic<bool> m_hasTap = false;
    std::atomic<bool> m_announced = false;
    std::atomic<bool> m_measureSharpness = false;
    std::atomic<quint64> m_delivered = 0;
    std::atomic<quint64> m_dropped = 0;
    std::atomic<double> m_decodeMs = 0.0;
};

class V4l2Source : public FrameSource {
    Q_OBJECT

public:
    V4l2Source(QString path, CaptureMode mode, QObject *parent = nullptr);
    ~V4l2Source() override;

protected:
    void run() override;
    void wake() override;

private:
    void handleBuffer(Decoder &decoder, const V4l2Stream::Buffer &buffer,
        const StreamFormat &format, bool newest);

    QString m_path;
    CaptureMode m_mode;
    int m_wakeFd = -1;
};

} // namespace benchscope
