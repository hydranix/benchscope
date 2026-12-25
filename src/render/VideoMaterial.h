// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/Frame.h"
#include "render/ColorPipeline.h"

#include <QColor>
#include <QImage>
#include <QMatrix4x4>
#include <QSGMaterial>
#include <QSGTexture>
#include <array>
#include <memory>

class QRhiTexture;

namespace benchscope {

// A texture that is refilled in place, so streaming needs no new GPU memory.
class StreamTexture : public QSGTexture {
public:
    enum class Format {
        Red,
        Bgra,
    };

    explicit StreamTexture(Format format);
    ~StreamTexture() override;

    // References one plane of the frame until it is uploaded.
    void setPlane(const FramePtr &frame, int plane);
    void setImage(const QImage &image);

    qint64 comparisonKey() const override;
    QRhiTexture *rhiTexture() const override;
    QSize textureSize() const override { return m_size; }
    bool hasAlphaChannel() const override { return m_format == Format::Bgra; }
    bool hasMipmaps() const override { return false; }
    void commitTextureOperations(QRhi *rhi, QRhiResourceUpdateBatch *batch) override;

private:
    Format m_format;
    QSize m_size;
    int m_stride = 0;
    QByteArray m_pending;
    FramePtr m_frame;
    QImage m_image;
    std::unique_ptr<QRhiTexture> m_texture;
};

class VideoMaterial : public QSGMaterial {
public:
    enum class ReferenceMode {
        Off,
        Blend,
        Difference,
        Split,
    };

    struct Look {
        ColorPipeline colors;
        QColor peakingColor;
        float peakingSensitivity = 0.0F;
        ReferenceMode referenceMode = ReferenceMode::Off;
        float referenceAmount = 0.0F;
        QMatrix4x4 referenceMatrix;
    };

    VideoMaterial();
    ~VideoMaterial() override;

    void setFrame(const FramePtr &frame);
    void setLook(const Look &look);
    void setReferenceImage(const QImage &image);
    void setSmooth(bool smooth);

    const Look &look() const { return m_look; }
    const FramePtr &frame() const { return m_frame; }
    StreamTexture *texture(int binding) const;

    QSGMaterialType *type() const override;
    QSGMaterialShader *createShader(QSGRendererInterface::RenderMode mode) const override;
    int compare(const QSGMaterial *other) const override;

private:
    FramePtr m_frame;
    Look m_look;
    std::array<std::unique_ptr<StreamTexture>, 3> m_planes;
    std::unique_ptr<StreamTexture> m_toneTable;
    std::unique_ptr<StreamTexture> m_reference;
};

} // namespace benchscope
