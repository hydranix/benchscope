// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/Frame.h"

#include <cstddef>
#include <memory>

namespace benchscope {

struct StreamFormat;

// Turns camera buffers into planar frames. One instance per thread.
class Decoder {
public:
    Decoder();
    ~Decoder();
    Decoder(const Decoder &) = delete;
    Decoder &operator=(const Decoder &) = delete;

    static bool supports(quint32 fourcc);
    static bool isJpeg(quint32 fourcc);

    // Returns false for damaged or incomplete data; the frame content is then undefined.
    bool decode(const quint8 *data, size_t size, const StreamFormat &format, Frame &frame);

private:
    struct Jpeg;
    bool decodeJpeg(const quint8 *data, size_t size, Frame &frame);

    std::unique_ptr<Jpeg> m_jpeg;
    int m_damagedInARow = 0;
};

} // namespace benchscope
