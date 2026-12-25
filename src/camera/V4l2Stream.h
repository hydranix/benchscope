// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/CaptureMode.h"
#include "camera/V4l2Device.h"

#include <optional>
#include <vector>

namespace benchscope {

// What the driver agreed to deliver.
struct StreamFormat {
    quint32 fourcc = 0;
    int width = 0;
    int height = 0;
    int stride = 0;
    bool fullRange = false;
    bool rec709 = false;
    FrameInterval interval;
};

// Memory-mapped streaming on an open device. The device must outlive the stream.
class V4l2Stream {
public:
    struct Buffer {
        quint32 index = 0;
        const quint8 *data = nullptr;
        size_t size = 0;
        qint64 timestampNs = 0;
        quint32 sequence = 0;
        bool corrupt = false;
    };

    V4l2Stream(const V4l2Stream &) = delete;
    V4l2Stream &operator=(const V4l2Stream &) = delete;
    V4l2Stream(V4l2Stream &&other) noexcept;
    V4l2Stream &operator=(V4l2Stream &&other) = delete;
    ~V4l2Stream();

    static Result<V4l2Stream> start(const V4l2Device &device, const CaptureMode &mode);

    const StreamFormat &format() const { return m_format; }

    // Takes the oldest filled buffer without waiting; empty when none is ready.
    Result<std::optional<Buffer>> dequeue();
    // Hands a buffer back to the driver, which invalidates its data.
    bool requeue(quint32 index);

private:
    struct Mapping {
        void *address = nullptr;
        size_t length = 0;
    };

    explicit V4l2Stream(int fd)
        : m_fd(fd)
    {
    }

    int m_fd = -1;
    bool m_streaming = false;
    StreamFormat m_format;
    std::vector<Mapping> m_mappings;
};

} // namespace benchscope
