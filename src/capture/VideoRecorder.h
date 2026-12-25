// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/Frame.h"
#include "capture/CaptureLook.h"

#include <QList>
#include <QMutex>
#include <QString>
#include <QThread>
#include <QWaitCondition>
#include <atomic>

namespace benchscope {

// Writes frames to a video file on its own thread.
class VideoRecorder : public QThread {
    Q_OBJECT

public:
    enum class Content {
        // The pictures of the camera without any change.
        Original,
        // With adjustments, orientation and drawings.
        AsShown,
    };

    VideoRecorder(QString path, Content content, QObject *parent = nullptr);
    ~VideoRecorder() override;

    // Plays back at a fixed rate instead of the original speed, for time lapses.
    void setFixedRate(int framesPerSecond) { m_fixedRate = framesPerSecond; }
    void setLook(const CaptureLook &look);
    void setPaused(bool paused);

    // May be called from any thread. Drops the frame when the disk cannot keep up.
    void push(const FramePtr &frame);
    // Writes what is queued and closes the file.
    void finish();

    const QString &path() const { return m_path; }
    qint64 milliseconds() const { return m_milliseconds; }
    qint64 bytes() const { return m_bytes; }
    int framesDropped() const { return m_dropped; }
    int framesWritten() const { return m_written; }

Q_SIGNALS:
    void failed(const QString &message);

protected:
    void run() override;

private:
    struct Entry {
        // Only set when the picture has to be rendered or encoded.
        FramePtr frame;
        QByteArray jpeg;
        QSize size;
        qint64 milliseconds = 0;
    };

    QString m_path;
    Content m_content;
    int m_fixedRate = 0;

    QMutex m_mutex;
    QWaitCondition m_wake;
    QList<Entry> m_queue;
    CaptureLook m_look;
    bool m_finishing = false;
    bool m_paused = false;
    qint64 m_firstTimestamp = -1;
    qint64 m_lastTimestamp = 0;
    qint64 m_pausedNs = 0;
    qint64 m_accepted = 0;

    std::atomic<qint64> m_milliseconds = 0;
    std::atomic<qint64> m_bytes = 0;
    std::atomic<int> m_dropped = 0;
    std::atomic<int> m_written = 0;
};

} // namespace benchscope
