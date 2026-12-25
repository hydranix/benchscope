// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "capture/VideoRecorder.h"

#include "app/Log.h"
#include "capture/MkvWriter.h"

#include <QFileInfo>
#include <QStorageInfo>

namespace benchscope {

namespace {

// Compressed pictures are small, decoded ones are not.
constexpr qsizetype kMaximumQueuedJpegs = 120;
constexpr qsizetype kMaximumQueuedFrames = 12;
constexpr qint64 kReservedBytes = 200LL * 1024 * 1024;

} // namespace

VideoRecorder::VideoRecorder(QString path, Content content, QObject *parent)
    : QThread(parent)
    , m_path(std::move(path))
    , m_content(content)
{
}

VideoRecorder::~VideoRecorder() { finish(); }

void VideoRecorder::setLook(const CaptureLook &look)
{
    const QMutexLocker lock(&m_mutex);
    m_look = look;
}

void VideoRecorder::setPaused(bool paused)
{
    const QMutexLocker lock(&m_mutex);
    m_paused = paused;
}

void VideoRecorder::push(const FramePtr &frame)
{
    const QMutexLocker lock(&m_mutex);
    if (m_finishing) {
        return;
    }
    if (m_firstTimestamp < 0) {
        m_firstTimestamp = frame->timestampNs;
        m_lastTimestamp = frame->timestampNs;
    }
    if (m_paused) {
        // The gap disappears from the video.
        m_pausedNs += frame->timestampNs - m_lastTimestamp;
        m_lastTimestamp = frame->timestampNs;
        return;
    }
    m_lastTimestamp = frame->timestampNs;

    const bool copies = m_content == Content::Original && !frame->jpeg.isEmpty();
    if (m_queue.size() >= (copies ? kMaximumQueuedJpegs : kMaximumQueuedFrames)) {
        ++m_dropped;
        return;
    }
    Entry entry;
    entry.size = frame->size();
    if (copies) {
        entry.jpeg = frame->jpeg;
    } else {
        entry.frame = frame;
    }
    entry.milliseconds = m_fixedRate > 0
        ? m_accepted * 1000 / m_fixedRate
        : (frame->timestampNs - m_firstTimestamp - m_pausedNs) / 1'000'000;
    ++m_accepted;
    m_milliseconds = entry.milliseconds;
    m_queue.append(entry);
    m_wake.wakeOne();
}

void VideoRecorder::finish()
{
    {
        const QMutexLocker lock(&m_mutex);
        m_finishing = true;
        m_wake.wakeOne();
    }
    wait();
}

void VideoRecorder::run()
{
    MkvWriter writer;
    QSize sourceSize;
    const QStorageInfo storage(QFileInfo(m_path).absolutePath());
    const auto fail = [this](const QString &message) {
        qCWarning(lcCapture) << message;
        {
            const QMutexLocker lock(&m_mutex);
            m_finishing = true;
            m_queue.clear();
        }
        Q_EMIT failed(message);
    };

    while (true) {
        Entry entry;
        CaptureLook look;
        {
            QMutexLocker lock(&m_mutex);
            while (m_queue.isEmpty() && !m_finishing) {
                m_wake.wait(&m_mutex);
            }
            if (m_queue.isEmpty()) {
                break;
            }
            entry = m_queue.takeFirst();
            look = m_look;
        }

        if (!sourceSize.isEmpty() && entry.size != sourceSize) {
            continue;
        }
        QByteArray jpeg = entry.jpeg;
        QSize pictureSize = entry.size;
        if (jpeg.isEmpty()) {
            const QImage image = m_content == Content::AsShown ? look.render(*entry.frame)
                                                               : renderFrame(*entry.frame, { });
            pictureSize = image.size();
            jpeg = encodeJpeg(image, 92);
        }
        if (sourceSize.isEmpty()) {
            sourceSize = entry.size;
            if (!writer.open(m_path, pictureSize)) {
                fail(tr("Cannot write %1: %2").arg(m_path, writer.errorText()));
                return;
            }
        }
        if (!writer.writeFrame(jpeg, entry.milliseconds)) {
            fail(tr("Cannot write the video: %1").arg(writer.errorText()));
            return;
        }
        m_bytes = writer.bytesWritten();
        if (++m_written % 30 == 0) {
            QStorageInfo current(storage);
            current.refresh();
            if (current.isValid() && current.bytesAvailable() < kReservedBytes) {
                writer.finish();
                fail(tr("The recording stopped because the disk is almost full."));
                return;
            }
        }
    }
    if (m_written > 0 && !writer.finish()) {
        fail(tr("Cannot complete the video: %1").arg(writer.errorText()));
    }
}

} // namespace benchscope
