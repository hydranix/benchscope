// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/V4l2Device.h"

#include "app/Log.h"

#include <QByteArray>
#include <QByteArrayView>
#include <QCoreApplication>
#include <QFile>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace benchscope {

int retryingIoctl(int fd, unsigned long request, void *argument)
{
    int result = 0;
    do {
        result = ::ioctl(fd, request, argument);
    } while (result == -1 && errno == EINTR);
    return result;
}

Error systemError(const QString &message, int errorNumber)
{
    return Error { QCoreApplication::translate("V4l2Device", "%1: %2")
                       .arg(message, QString::fromLocal8Bit(std::strerror(errorNumber))),
        errorNumber };
}

namespace {

// Upper bound for every ENUM_* index loop, so a misbehaving driver cannot stall the caller.
constexpr quint32 kMaxEnumerationIndex = 1024;

template <size_t N>
QString fieldToString(const __u8 (&field)[N])
{
    const char *text = reinterpret_cast<const char *>(field);
    return QString::fromUtf8(QByteArrayView(text, static_cast<qsizetype>(strnlen(text, N))));
}

FrameInterval toInterval(const v4l2_fract &fraction)
{
    return FrameInterval { fraction.numerator, fraction.denominator };
}

void enumerateIntervals(int fd, quint32 pixelFormat, FrameSize &size)
{
    const quint32 width = size.isRange ? size.maxWidth : size.width;
    const quint32 height = size.isRange ? size.maxHeight : size.height;
    for (quint32 index = 0; index < kMaxEnumerationIndex; ++index) {
        v4l2_frmivalenum interval { };
        interval.index = index;
        interval.pixel_format = pixelFormat;
        interval.width = width;
        interval.height = height;
        if (retryingIoctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &interval) != 0) {
            return;
        }
        if (interval.type == V4L2_FRMIVAL_TYPE_DISCRETE) {
            size.intervals.append(toInterval(interval.discrete));
            continue;
        }
        size.intervalsAreRange = true;
        size.intervals.append(toInterval(interval.stepwise.min));
        size.intervals.append(toInterval(interval.stepwise.max));
        return;
    }
}

void enumerateSizes(int fd, PixelFormat &format)
{
    for (quint32 index = 0; index < kMaxEnumerationIndex; ++index) {
        v4l2_frmsizeenum entry { };
        entry.index = index;
        entry.pixel_format = format.fourcc;
        if (retryingIoctl(fd, VIDIOC_ENUM_FRAMESIZES, &entry) != 0) {
            return;
        }
        FrameSize size;
        if (entry.type == V4L2_FRMSIZE_TYPE_DISCRETE) {
            size.width = entry.discrete.width;
            size.height = entry.discrete.height;
        } else {
            size.isRange = true;
            size.width = entry.stepwise.min_width;
            size.height = entry.stepwise.min_height;
            size.maxWidth = entry.stepwise.max_width;
            size.maxHeight = entry.stepwise.max_height;
            size.stepWidth = entry.stepwise.step_width;
            size.stepHeight = entry.stepwise.step_height;
        }
        enumerateIntervals(fd, format.fourcc, size);
        format.sizes.append(size);
        if (entry.type != V4L2_FRMSIZE_TYPE_DISCRETE) {
            return;
        }
    }
}

void enumerateFormats(int fd, quint32 bufferType, DeviceInfo &info)
{
    for (quint32 index = 0; index < kMaxEnumerationIndex; ++index) {
        v4l2_fmtdesc description { };
        description.index = index;
        description.type = bufferType;
        if (retryingIoctl(fd, VIDIOC_ENUM_FMT, &description) != 0) {
            return;
        }
        PixelFormat format;
        format.fourcc = description.pixelformat;
        format.description = fieldToString(description.description);
        format.compressed = (description.flags & V4L2_FMT_FLAG_COMPRESSED) != 0;
        enumerateSizes(fd, format);
        info.formats.append(format);
    }
}

} // namespace

V4l2Device::V4l2Device(QString path, int fd)
    : m_path(std::move(path))
    , m_fd(fd)
{
}

V4l2Device::V4l2Device(V4l2Device &&other) noexcept
    : m_path(std::move(other.m_path))
    , m_fd(std::exchange(other.m_fd, -1))
{
}

V4l2Device &V4l2Device::operator=(V4l2Device &&other) noexcept
{
    if (this != &other) {
        close();
        m_path = std::move(other.m_path);
        m_fd = std::exchange(other.m_fd, -1);
    }
    return *this;
}

V4l2Device::~V4l2Device() { close(); }

void V4l2Device::close()
{
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
}

Result<V4l2Device> V4l2Device::open(const QString &path)
{
    const int fd = ::open(QFile::encodeName(path).constData(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        return systemError(
            QCoreApplication::translate("V4l2Device", "Cannot open %1").arg(path), errno);
    }
    return V4l2Device(path, fd);
}

Result<DeviceInfo> V4l2Device::describe() const
{
    v4l2_capability capability { };
    if (retryingIoctl(m_fd, VIDIOC_QUERYCAP, &capability) != 0) {
        return systemError(
            QCoreApplication::translate("V4l2Device", "Cannot query %1").arg(m_path), errno);
    }

    DeviceInfo info;
    info.path = m_path;
    info.cardName = fieldToString(capability.card);
    info.driver = fieldToString(capability.driver);
    info.busInfo = fieldToString(capability.bus_info);
    info.capabilities = (capability.capabilities & V4L2_CAP_DEVICE_CAPS) != 0
        ? capability.device_caps
        : capability.capabilities;

    if ((info.capabilities & V4L2_CAP_VIDEO_CAPTURE) != 0) {
        enumerateFormats(m_fd, V4L2_BUF_TYPE_VIDEO_CAPTURE, info);
    } else if ((info.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE) != 0) {
        enumerateFormats(m_fd, V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE, info);
    }
    return info;
}

Result<DeviceInfo> probeDevice(const QString &path)
{
    auto device = V4l2Device::open(path);
    if (!device) {
        qCDebug(lcCamera) << device.error().message;
        return device.error();
    }
    return device.value().describe();
}

} // namespace benchscope
