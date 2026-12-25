// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/FrameSource.h"

#include "app/Log.h"
#include "camera/Decoder.h"

#include <QCoreApplication>
#include <cerrno>
#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>

namespace benchscope {

FrameSource::FrameSource(QObject *parent)
    : QThread(parent)
{
}

FramePtr FrameSource::latest() const
{
    const QMutexLocker lock(&m_mutex);
    return m_latest;
}

void FrameSource::setTap(Tap tap)
{
    const QMutexLocker lock(&m_tapMutex);
    m_tap = std::move(tap);
    m_hasTap = static_cast<bool>(m_tap);
}

void FrameSource::feedTap(const FramePtr &frame)
{
    if (!m_hasTap) {
        return;
    }
    const QMutexLocker lock(&m_tapMutex);
    if (m_tap) {
        m_tap(frame);
    }
}

void FrameSource::publish(const std::shared_ptr<Frame> &frame, qint64 decodeNs)
{
    if (m_measureSharpness) {
        frame->sharpness = measureSharpness(*frame);
    }
    {
        const QMutexLocker lock(&m_mutex);
        m_latest = frame;
    }
    ++m_delivered;
    m_decodeMs = static_cast<double>(decodeNs) / 1e6;
    if (!m_announced.exchange(true, std::memory_order_acq_rel)) {
        Q_EMIT frameArrived();
    }
    feedTap(frame);
}

void FrameSource::stop()
{
    requestInterruption();
    wake();
    wait();
}

V4l2Source::V4l2Source(QString path, CaptureMode mode, QObject *parent)
    : FrameSource(parent)
    , m_path(std::move(path))
    , m_mode(mode)
    , m_wakeFd(::eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK))
{
}

V4l2Source::~V4l2Source()
{
    stop();
    if (m_wakeFd >= 0) {
        ::close(m_wakeFd);
    }
}

void V4l2Source::wake()
{
    if (m_wakeFd >= 0) {
        ::eventfd_write(m_wakeFd, 1);
    }
}

void V4l2Source::run()
{
    const auto device = V4l2Device::open(m_path);
    if (!device) {
        Q_EMIT failed(device.error().message);
        return;
    }
    auto opened = V4l2Stream::start(device.value(), m_mode);
    if (!opened) {
        Q_EMIT failed(opened.error().message);
        return;
    }
    V4l2Stream &stream = opened.value();

    // Slow sensors need a few seconds before the first picture.
    constexpr int silenceLimitMs = 5000;
    Decoder decoder;
    pollfd waits[2] = { { device.value().fd(), POLLIN, 0 }, { m_wakeFd, POLLIN, 0 } };
    while (!isInterruptionRequested()) {
        const int ready = ::poll(waits, 2, silenceLimitMs);
        if (ready < 0 && errno == EINTR) {
            continue;
        }
        if (isInterruptionRequested()) {
            return;
        }
        if (ready == 0) {
            Q_EMIT failed(QCoreApplication::translate(
                "FrameSource", "The camera is connected but sends no pictures."));
            return;
        }

        // Empty the queue and show only the newest picture: anything older is latency.
        std::optional<V4l2Stream::Buffer> newest;
        while (true) {
            const auto next = stream.dequeue();
            if (!next) {
                qCInfo(lcCamera) << m_path << next.error().message;
                Q_EMIT lost();
                return;
            }
            if (!next.value()) {
                break;
            }
            if (newest) {
                handleBuffer(decoder, *newest, stream.format(), false);
                stream.requeue(newest->index);
            }
            newest = next.value();
        }
        if (newest) {
            handleBuffer(decoder, *newest, stream.format(), true);
            stream.requeue(newest->index);
        } else if ((waits[0].revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) {
            Q_EMIT lost();
            return;
        }
    }
}

void V4l2Source::handleBuffer(
    Decoder &decoder, const V4l2Stream::Buffer &buffer, const StreamFormat &format, bool newest)
{
    if (buffer.corrupt) {
        countDropped();
        return;
    }
    if (!newest && !hasTap()) {
        countDropped();
        return;
    }

    const std::shared_ptr<Frame> frame = newFrame();
    frame->timestampNs = buffer.timestampNs;
    frame->sequence = buffer.sequence;
    const bool jpeg = Decoder::isJpeg(format.fourcc);
    if (jpeg) {
        frame->jpeg.append(
            reinterpret_cast<const char *>(buffer.data), static_cast<qsizetype>(buffer.size));
    }
    const qint64 begin = monotonicNow();
    if (!decoder.decode(buffer.data, buffer.size, format, *frame)) {
        countDropped();
        return;
    }
    if (newest) {
        publish(frame, monotonicNow() - begin);
    } else {
        feedTap(frame);
    }
}

} // namespace benchscope
