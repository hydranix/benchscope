// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QByteArray>
#include <QFile>
#include <QList>
#include <QSize>

namespace benchscope {

// Writes Motion JPEG video into a Matroska file. The camera's own pictures go in untouched.
// Data reaches the disk once per second, so a crash costs no more than the last second.
class MkvWriter {
public:
    ~MkvWriter();

    bool open(const QString &path, QSize pictureSize);
    // Times count from the start of the video and must not decrease.
    bool writeFrame(const QByteArray &jpeg, qint64 milliseconds);
    // Adds duration and seek index. Without it the file still plays.
    bool finish();

    qint64 bytesWritten() const { return m_file.pos() + m_cluster.size(); }
    QString errorText() const { return m_file.errorString(); }

private:
    struct Cue {
        qint64 time = 0;
        qint64 position = 0;
    };

    bool flushCluster();
    bool patch(qint64 position, const QByteArray &data);

    QFile m_file;
    qint64 m_segmentStart = 0;
    qint64 m_infoPosition = 0;
    qint64 m_tracksPosition = 0;
    qint64 m_durationPosition = 0;
    QByteArray m_cluster;
    qint64 m_clusterTime = -1;
    qint64 m_lastTime = 0;
    qint64 m_frames = 0;
    QList<Cue> m_cues;
};

} // namespace benchscope
