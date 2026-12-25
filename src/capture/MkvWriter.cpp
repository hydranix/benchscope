// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "capture/MkvWriter.h"

#include "version.h"

#include <QtEndian>
#include <algorithm>
#include <bit>

namespace benchscope {

namespace {

// Matroska element identifiers, https://www.matroska.org/technical/elements.html
constexpr quint32 kEbml = 0x1A45DFA3;
constexpr quint32 kSegment = 0x18538067;
constexpr quint32 kSeekHead = 0x114D9B74;
constexpr quint32 kInfo = 0x1549A966;
constexpr quint32 kTracks = 0x1654AE6B;
constexpr quint32 kCluster = 0x1F43B675;
constexpr quint32 kCues = 0x1C53BB6B;
constexpr quint32 kVoid = 0xEC;
constexpr quint32 kDuration = 0x4489;

// Room for the seek head, which is only known at the end.
constexpr qsizetype kSeekHeadSpace = 160;
constexpr qint64 kClusterMilliseconds = 1000;
constexpr qsizetype kClusterBytes = 4 * 1024 * 1024;

QByteArray idBytes(quint32 id)
{
    QByteArray bytes;
    for (int shift = 24; shift >= 0; shift -= 8) {
        const auto byte = static_cast<char>((id >> shift) & 0xff);
        if (byte != 0 || !bytes.isEmpty()) {
            bytes.append(byte);
        }
    }
    return bytes;
}

// Sizes always take eight bytes, which keeps them patchable.
QByteArray sizeBytes(quint64 size)
{
    QByteArray bytes(8, '\0');
    qToBigEndian(size | (quint64(1) << 56), bytes.data());
    return bytes;
}

QByteArray element(quint32 id, const QByteArray &payload)
{
    return idBytes(id) + sizeBytes(static_cast<quint64>(payload.size())) + payload;
}

QByteArray number(quint32 id, quint64 value)
{
    QByteArray bytes(8, '\0');
    qToBigEndian(value, bytes.data());
    return element(id, bytes);
}

QByteArray real(quint32 id, double value)
{
    QByteArray bytes(8, '\0');
    qToBigEndian(std::bit_cast<quint64>(value), bytes.data());
    return element(id, bytes);
}

const QByteArray kUnknownSize("\x01\xFF\xFF\xFF\xFF\xFF\xFF\xFF", 8);

// Fills exactly the given number of bytes.
QByteArray filler(qsizetype size) { return element(kVoid, QByteArray(size - 9, '\0')); }

QByteArray seekEntry(quint32 id, qint64 position)
{
    return element(
        0x4DBB, element(0x53AB, idBytes(id)) + number(0x53AC, static_cast<quint64>(position)));
}

} // namespace

MkvWriter::~MkvWriter()
{
    if (m_file.isOpen()) {
        finish();
    }
}

bool MkvWriter::open(const QString &path, QSize pictureSize)
{
    m_file.setFileName(path);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        return false;
    }

    const QByteArray header = element(kEbml,
        number(0x4286, 1) + number(0x42F7, 1) + number(0x42F2, 4) + number(0x42F3, 8)
            + element(0x4282, "matroska") + number(0x4287, 4) + number(0x4285, 2));
    m_file.write(header + idBytes(kSegment) + kUnknownSize);
    m_segmentStart = m_file.pos();
    m_file.write(filler(kSeekHeadSpace));

    const QByteArray application = QByteArray("BenchScope ") + kVersion;
    const QByteArray info
        = number(0x2AD7B1, 1'000'000) + element(0x4D80, application) + element(0x5741, application);
    m_infoPosition = m_file.pos();
    // The duration comes last, so its value ends where the element ends.
    m_file.write(element(kInfo, info + real(kDuration, 0.0)));
    m_durationPosition = m_file.pos() - 8;

    const QByteArray video = number(0xB0, static_cast<quint64>(pictureSize.width()))
        + number(0xBA, static_cast<quint64>(pictureSize.height()));
    const QByteArray track = number(0xD7, 1) + number(0x73C5, 1) + number(0x83, 1) + number(0x9C, 0)
        + element(0x86, "V_MJPEG") + element(0xE0, video);
    m_tracksPosition = m_file.pos();
    return m_file.write(element(kTracks, element(0xAE, track))) > 0 && m_file.flush();
}

bool MkvWriter::writeFrame(const QByteArray &jpeg, qint64 milliseconds)
{
    const qint64 time = std::max(milliseconds, m_lastTime);
    if (m_clusterTime >= 0
        && (time - m_clusterTime >= kClusterMilliseconds || m_cluster.size() >= kClusterBytes)
        && !flushCluster()) {
        return false;
    }
    if (m_clusterTime < 0) {
        m_clusterTime = time;
        m_cluster = number(0xE7, static_cast<quint64>(time));
    }
    QByteArray block(4, '\0');
    block[0] = '\x81'; // track 1
    qToBigEndian(static_cast<qint16>(time - m_clusterTime), block.data() + 1);
    block[3] = '\x80'; // every picture stands alone
    m_cluster += idBytes(0xA3) + sizeBytes(static_cast<quint64>(block.size() + jpeg.size())) + block
        + jpeg;
    m_lastTime = time;
    ++m_frames;
    return true;
}

bool MkvWriter::flushCluster()
{
    if (m_clusterTime < 0) {
        return true;
    }
    m_cues.append({ m_clusterTime, m_file.pos() - m_segmentStart });
    const QByteArray cluster = element(kCluster, m_cluster);
    m_cluster.clear();
    m_clusterTime = -1;
    return m_file.write(cluster) == cluster.size() && m_file.flush();
}

bool MkvWriter::patch(qint64 position, const QByteArray &data)
{
    return m_file.seek(position) && m_file.write(data) == data.size();
}

bool MkvWriter::finish()
{
    if (!m_file.isOpen()) {
        return false;
    }
    bool ok = flushCluster();
    const qint64 cuesPosition = m_file.pos();
    QByteArray points;
    for (const Cue &cue : std::as_const(m_cues)) {
        points += element(0xBB,
            number(0xB3, static_cast<quint64>(cue.time))
                + element(
                    0xB7, number(0xF7, 1) + number(0xF1, static_cast<quint64>(cue.position))));
    }
    if (!points.isEmpty()) {
        ok = m_file.write(element(kCues, points)) > 0 && ok;
    }
    const qint64 end = m_file.pos();

    QByteArray seekHead = seekEntry(kInfo, m_infoPosition - m_segmentStart)
        + seekEntry(kTracks, m_tracksPosition - m_segmentStart);
    if (!points.isEmpty()) {
        seekHead += seekEntry(kCues, cuesPosition - m_segmentStart);
    }
    seekHead = element(kSeekHead, seekHead);
    ok = patch(m_segmentStart, seekHead + filler(kSeekHeadSpace - seekHead.size())) && ok;

    // Each frame lasts until the next one, so the last one needs an assumed length.
    const double frameTime
        = m_frames > 1 ? static_cast<double>(m_lastTime) / static_cast<double>(m_frames - 1) : 40.0;
    QByteArray duration(8, '\0');
    qToBigEndian(
        std::bit_cast<quint64>(static_cast<double>(m_lastTime) + frameTime), duration.data());
    ok = patch(m_durationPosition, duration) && ok;
    ok = patch(m_segmentStart - 8, sizeBytes(static_cast<quint64>(end - m_segmentStart))) && ok;
    m_file.close();
    return ok && m_file.error() == QFileDevice::NoError;
}

} // namespace benchscope
