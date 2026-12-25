// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "capture/CaptureLook.h"

#include "render/ViewTransform.h"

#include <QPainter>
#include <algorithm>
#include <memory>
#include <turbojpeg.h>

namespace benchscope {

QImage CaptureLook::render(const Frame &frame) const
{
    const QImage picture = renderFrame(frame, colors);
    const QTransform transform
        = ViewTransform::orientation(picture.size(), quarterTurns, mirrored, flipped);
    QImage image = transform.isIdentity() ? picture : picture.transformed(transform);
    if (!overlays || image.isNull()) {
        return image;
    }

    PaintStyle style;
    style.transform = transform;
    // Lines keep the thickness they have when the picture fills a typical window.
    style.unit = std::max(1.0, std::max(image.width(), image.height()) / 1100.0);
    style.scale = scale;
    QPainter painter(&image);
    paintGuides(painter, marks, picture.size(), image.rect(), style);
    for (const Shape &shape : shapes) {
        paintShape(painter, shape, style);
    }
    return image;
}

QByteArray encodeJpeg(const QImage &image, int quality)
{
    struct Deleter {
        void operator()(void *handle) const { tj3Destroy(handle); }
    };
    const std::unique_ptr<void, Deleter> handle(tj3Init(TJINIT_COMPRESS));
    if (!handle || image.isNull()) {
        return { };
    }
    tj3Set(handle.get(), TJPARAM_QUALITY, quality);
    tj3Set(handle.get(), TJPARAM_SUBSAMP, TJSAMP_422);
    tj3Set(handle.get(), TJPARAM_FASTDCT, 1);

    const QImage source = image.convertToFormat(QImage::Format_RGB32);
    unsigned char *data = nullptr;
    size_t size = 0;
    // A 32-bit pixel is stored as blue, green, red, unused on little-endian machines.
    const int format = Q_BYTE_ORDER == Q_LITTLE_ENDIAN ? TJPF_BGRX : TJPF_XRGB;
    const int result = tj3Compress8(handle.get(), source.constBits(), source.width(),
        static_cast<int>(source.bytesPerLine()), source.height(), format, &data, &size);
    const QByteArray jpeg = result == 0
        ? QByteArray(reinterpret_cast<const char *>(data), static_cast<qsizetype>(size))
        : QByteArray();
    tj3Free(data);
    return jpeg;
}

} // namespace benchscope
