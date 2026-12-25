// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/Decoder.h"

#include "app/Log.h"
#include "camera/V4l2Stream.h"

#include <algorithm>
#include <cstring>
#include <linux/videodev2.h>
#include <turbojpeg.h>

namespace benchscope {

namespace {

struct TurboJpegDeleter {
    void operator()(void *handle) const { tj3Destroy(handle); }
};

void copyPlane(const quint8 *source, int sourceStride, Frame &frame, int index)
{
    const Frame::Plane &plane = frame.planes[index];
    for (int y = 0; y < plane.height; ++y) {
        std::memcpy(frame.plane(index) + static_cast<qsizetype>(y) * plane.stride,
            source + static_cast<qsizetype>(y) * sourceStride, static_cast<size_t>(plane.width));
    }
}

// lumaOffset is 0 for YUYV and 1 for UYVY.
void splitPacked(const quint8 *data, int stride, int lumaOffset, Frame &frame)
{
    const int chromaOffset = 1 - lumaOffset;
    for (int y = 0; y < frame.height; ++y) {
        const quint8 *source = data + static_cast<qsizetype>(y) * stride;
        quint8 *luma = frame.plane(0) + static_cast<qsizetype>(y) * frame.planes[0].stride;
        quint8 *u = frame.plane(1) + static_cast<qsizetype>(y) * frame.planes[1].stride;
        quint8 *v = frame.plane(2) + static_cast<qsizetype>(y) * frame.planes[2].stride;
        for (int x = 0; x < frame.width; ++x) {
            luma[x] = source[2 * x + lumaOffset];
        }
        for (int x = 0; x < frame.width / 2; ++x) {
            u[x] = source[4 * x + chromaOffset];
            v[x] = source[4 * x + chromaOffset + 2];
        }
    }
}

void splitInterleavedChroma(const quint8 *data, int stride, Frame &frame)
{
    for (int y = 0; y < frame.planes[1].height; ++y) {
        const quint8 *source = data + static_cast<qsizetype>(y) * stride;
        quint8 *u = frame.plane(1) + static_cast<qsizetype>(y) * frame.planes[1].stride;
        quint8 *v = frame.plane(2) + static_cast<qsizetype>(y) * frame.planes[2].stride;
        for (int x = 0; x < frame.planes[1].width; ++x) {
            u[x] = source[2 * x];
            v[x] = source[2 * x + 1];
        }
    }
}

} // namespace

struct Decoder::Jpeg {
    std::unique_ptr<void, TurboJpegDeleter> handle { tj3Init(TJINIT_DECOMPRESS) };
};

Decoder::Decoder()
    : m_jpeg(std::make_unique<Jpeg>())
{
    if (m_jpeg->handle) {
        tj3Set(m_jpeg->handle.get(), TJPARAM_FASTDCT, 1);
    }
}

Decoder::~Decoder() = default;

bool Decoder::isJpeg(quint32 fourcc)
{
    return fourcc == V4L2_PIX_FMT_MJPEG || fourcc == V4L2_PIX_FMT_JPEG;
}

bool Decoder::supports(quint32 fourcc)
{
    constexpr quint32 formats[] = { V4L2_PIX_FMT_MJPEG, V4L2_PIX_FMT_JPEG, V4L2_PIX_FMT_YUYV,
        V4L2_PIX_FMT_UYVY, V4L2_PIX_FMT_NV12, V4L2_PIX_FMT_YUV420, V4L2_PIX_FMT_GREY };
    return std::ranges::find(formats, fourcc) != std::end(formats);
}

bool Decoder::decode(const quint8 *data, size_t size, const StreamFormat &format, Frame &frame)
{
    if (isJpeg(format.fourcc)) {
        return decodeJpeg(data, size, frame);
    }

    const QSize picture(format.width, format.height);
    const QSize halfChroma((format.width + 1) / 2, (format.height + 1) / 2);
    const bool packed = format.fourcc == V4L2_PIX_FMT_YUYV || format.fourcc == V4L2_PIX_FMT_UYVY;
    const int stride = std::max(format.stride, packed ? format.width * 2 : format.width);
    const size_t lumaSize = static_cast<size_t>(stride) * static_cast<size_t>(format.height);
    frame.fullRange = format.fullRange;
    frame.rec709 = format.rec709;

    switch (format.fourcc) {
    case V4L2_PIX_FMT_YUYV:
    case V4L2_PIX_FMT_UYVY:
        if (size < lumaSize) {
            return false;
        }
        frame.allocate(picture, { format.width / 2, format.height });
        splitPacked(data, stride, format.fourcc == V4L2_PIX_FMT_YUYV ? 0 : 1, frame);
        return true;
    case V4L2_PIX_FMT_NV12:
        if (size < lumaSize + static_cast<size_t>(stride) * halfChroma.height()) {
            return false;
        }
        frame.allocate(picture, halfChroma);
        copyPlane(data, stride, frame, 0);
        splitInterleavedChroma(data + lumaSize, stride, frame);
        return true;
    case V4L2_PIX_FMT_YUV420: {
        const int chromaStride = stride / 2;
        const size_t chromaSize = static_cast<size_t>(chromaStride) * halfChroma.height();
        if (chromaStride < halfChroma.width() || size < lumaSize + 2 * chromaSize) {
            return false;
        }
        frame.allocate(picture, halfChroma);
        copyPlane(data, stride, frame, 0);
        copyPlane(data + lumaSize, chromaStride, frame, 1);
        copyPlane(data + lumaSize + chromaSize, chromaStride, frame, 2);
        return true;
    }
    case V4L2_PIX_FMT_GREY:
        if (size < lumaSize) {
            return false;
        }
        frame.allocate(picture, { });
        frame.fullRange = true;
        copyPlane(data, stride, frame, 0);
        return true;
    default:
        return false;
    }
}

bool Decoder::decodeJpeg(const quint8 *data, size_t size, Frame &frame)
{
    tjhandle handle = m_jpeg->handle.get();
    if (handle == nullptr || tj3DecompressHeader(handle, data, size) != 0) {
        return false;
    }
    const int width = tj3Get(handle, TJPARAM_JPEGWIDTH);
    const int height = tj3Get(handle, TJPARAM_JPEGHEIGHT);
    const int subsampling = tj3Get(handle, TJPARAM_SUBSAMP);
    if (width <= 0 || height <= 0 || subsampling == TJSAMP_UNKNOWN
        || tj3Get(handle, TJPARAM_PRECISION) != 8) {
        return false;
    }

    QSize chroma;
    if (subsampling != TJSAMP_GRAY) {
        chroma = { tj3YUVPlaneWidth(1, width, subsampling),
            tj3YUVPlaneHeight(1, height, subsampling) };
    }
    // The luma plane is padded to whole chroma samples, so decode into the padded size.
    const QSize padded(
        tj3YUVPlaneWidth(0, width, subsampling), tj3YUVPlaneHeight(0, height, subsampling));
    frame.allocate(padded, chroma);
    frame.width = width;
    frame.height = height;
    frame.planes[0].width = width;
    frame.planes[0].height = height;
    frame.fullRange = true;
    frame.rec709 = false;

    unsigned char *planes[3] = { frame.plane(0), frame.plane(1), frame.plane(2) };
    int strides[3] = { frame.planes[0].stride, frame.planes[1].stride, frame.planes[2].stride };
    if (tj3DecompressToYUVPlanes8(handle, data, size, planes, strides) == 0) {
        m_damagedInARow = 0;
        return true;
    }

    // Reading the message resets it.
    const QByteArray message(tj3GetErrorStr(handle));
    // Padding between the markers is harmless and common.
    if (message.contains("extraneous bytes")) {
        return true;
    }
    // One truncated picture would flash up half grey, so it is dropped. A camera that damages
    // every single frame is better shown with its flaws than not at all.
    constexpr int toleratedInARow = 10;
    const bool partial = message.startsWith("Corrupt JPEG") || message.startsWith("Premature end");
    if (partial && ++m_damagedInARow > toleratedInARow) {
        return true;
    }
    qCDebug(lcCamera) << "Dropping a damaged frame:" << message;
    return false;
}

} // namespace benchscope
