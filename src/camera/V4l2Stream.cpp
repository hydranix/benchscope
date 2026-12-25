// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/V4l2Stream.h"

#include "app/Log.h"
#include "camera/Decoder.h"
#include "camera/Frame.h"

#include <QCoreApplication>
#include <cerrno>
#include <linux/videodev2.h>
#include <sys/mman.h>

namespace benchscope {

namespace {

constexpr quint32 kBufferCount = 4;

Error streamError(const char *message)
{
    const int number = errno;
    if (number == EBUSY) {
        return Error { QCoreApplication::translate(
                           "V4l2Stream", "The camera is in use by another application."),
            number };
    }
    return systemError(QCoreApplication::translate("V4l2Stream", message), number);
}

Result<StreamFormat> negotiate(int fd, const CaptureMode &mode)
{
    v4l2_format format { };
    format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    format.fmt.pix.pixelformat = mode.fourcc;
    format.fmt.pix.width = mode.width;
    format.fmt.pix.height = mode.height;
    format.fmt.pix.field = V4L2_FIELD_NONE;
    if (retryingIoctl(fd, VIDIOC_S_FMT, &format) != 0) {
        return streamError(QT_TRANSLATE_NOOP("V4l2Stream", "Cannot set the picture format"));
    }
    const v4l2_pix_format &agreed = format.fmt.pix;
    if (!Decoder::supports(agreed.pixelformat) || agreed.width == 0 || agreed.height == 0) {
        return Error { QCoreApplication::translate("V4l2Stream",
                           "The camera offers no picture format BenchScope can show."),
            EINVAL };
    }

    if (mode.interval.numerator != 0) {
        v4l2_streamparm parameters { };
        parameters.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        parameters.parm.capture.timeperframe
            = { mode.interval.numerator, mode.interval.denominator };
        if (retryingIoctl(fd, VIDIOC_S_PARM, &parameters) != 0) {
            qCInfo(lcCamera) << "The driver keeps its own frame rate";
        }
    }

    StreamFormat result;
    result.fourcc = agreed.pixelformat;
    result.width = static_cast<int>(agreed.width);
    result.height = static_cast<int>(agreed.height);
    result.stride = static_cast<int>(agreed.bytesperline);
    result.interval = mode.interval;

    quint32 encoding = agreed.ycbcr_enc;
    if (encoding == V4L2_YCBCR_ENC_DEFAULT) {
        encoding = V4L2_MAP_YCBCR_ENC_DEFAULT(agreed.colorspace);
    }
    quint32 quantization = agreed.quantization;
    if (quantization == V4L2_QUANTIZATION_DEFAULT) {
        quantization = V4L2_MAP_QUANTIZATION_DEFAULT(false, agreed.colorspace, encoding);
    }
    result.rec709 = encoding == V4L2_YCBCR_ENC_709;
    result.fullRange = quantization == V4L2_QUANTIZATION_FULL_RANGE;
    return result;
}

} // namespace

V4l2Stream::V4l2Stream(V4l2Stream &&other) noexcept
    : m_fd(std::exchange(other.m_fd, -1))
    , m_streaming(std::exchange(other.m_streaming, false))
    , m_format(other.m_format)
    , m_mappings(std::move(other.m_mappings))
{
    other.m_mappings.clear();
}

V4l2Stream::~V4l2Stream()
{
    if (m_streaming) {
        int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        retryingIoctl(m_fd, VIDIOC_STREAMOFF, &type);
    }
    for (const Mapping &mapping : m_mappings) {
        ::munmap(mapping.address, mapping.length);
    }
    if (m_fd >= 0) {
        v4l2_requestbuffers release { };
        release.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        release.memory = V4L2_MEMORY_MMAP;
        retryingIoctl(m_fd, VIDIOC_REQBUFS, &release);
    }
}

Result<V4l2Stream> V4l2Stream::start(const V4l2Device &device, const CaptureMode &mode)
{
    const auto format = negotiate(device.fd(), mode);
    if (!format) {
        return format.error();
    }

    V4l2Stream stream(device.fd());
    stream.m_format = format.value();

    v4l2_requestbuffers request { };
    request.count = kBufferCount;
    request.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    request.memory = V4L2_MEMORY_MMAP;
    if (retryingIoctl(stream.m_fd, VIDIOC_REQBUFS, &request) != 0) {
        return streamError(QT_TRANSLATE_NOOP("V4l2Stream", "Cannot reserve capture buffers"));
    }
    for (quint32 index = 0; index < request.count; ++index) {
        v4l2_buffer buffer { };
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buffer.memory = V4L2_MEMORY_MMAP;
        buffer.index = index;
        if (retryingIoctl(stream.m_fd, VIDIOC_QUERYBUF, &buffer) != 0) {
            return streamError(QT_TRANSLATE_NOOP("V4l2Stream", "Cannot query a capture buffer"));
        }
        void *address
            = ::mmap(nullptr, buffer.length, PROT_READ, MAP_SHARED, stream.m_fd, buffer.m.offset);
        if (address == MAP_FAILED) {
            return streamError(QT_TRANSLATE_NOOP("V4l2Stream", "Cannot map a capture buffer"));
        }
        stream.m_mappings.push_back({ address, buffer.length });
        if (!stream.requeue(index)) {
            return streamError(QT_TRANSLATE_NOOP("V4l2Stream", "Cannot queue a capture buffer"));
        }
    }

    int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (retryingIoctl(stream.m_fd, VIDIOC_STREAMON, &type) != 0) {
        return streamError(QT_TRANSLATE_NOOP("V4l2Stream", "Cannot start the camera"));
    }
    stream.m_streaming = true;
    return stream;
}

Result<std::optional<V4l2Stream::Buffer>> V4l2Stream::dequeue()
{
    v4l2_buffer buffer { };
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buffer.memory = V4L2_MEMORY_MMAP;
    if (retryingIoctl(m_fd, VIDIOC_DQBUF, &buffer) != 0) {
        if (errno == EAGAIN) {
            return std::optional<Buffer>();
        }
        return streamError(QT_TRANSLATE_NOOP("V4l2Stream", "Cannot read from the camera"));
    }

    const Mapping &mapping = m_mappings.at(buffer.index);
    Buffer result;
    result.index = buffer.index;
    result.data = static_cast<const quint8 *>(mapping.address);
    result.size = std::min<size_t>(buffer.bytesused, mapping.length);
    result.sequence = buffer.sequence;
    result.corrupt = (buffer.flags & V4L2_BUF_FLAG_ERROR) != 0 || buffer.bytesused == 0;
    const bool monotonic
        = (buffer.flags & V4L2_BUF_FLAG_TIMESTAMP_MASK) == V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC;
    result.timestampNs = monotonic ? static_cast<qint64>(buffer.timestamp.tv_sec) * 1'000'000'000
            + static_cast<qint64>(buffer.timestamp.tv_usec) * 1000
                                   : monotonicNow();
    return std::optional<Buffer>(result);
}

bool V4l2Stream::requeue(quint32 index)
{
    v4l2_buffer buffer { };
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buffer.memory = V4L2_MEMORY_MMAP;
    buffer.index = index;
    return retryingIoctl(m_fd, VIDIOC_QBUF, &buffer) == 0;
}

} // namespace benchscope
