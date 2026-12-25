// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/VideoMaterial.h"

#include <QSGMaterialShader>
#include <cstring>
#include <rhi/qrhi.h>

namespace benchscope {

namespace {

// Mirrors the uniform block of the shaders, std140 layout.
struct Parameters {
    float matrix[16];
    float colorMatrix[16];
    float referenceMatrix[16];
    float detail[4];
    float peaking[4];
    float reference[4];
};

void store(float (&target)[16], const QMatrix4x4 &matrix)
{
    std::memcpy(target, matrix.constData(), sizeof(target));
}

class VideoShader : public QSGMaterialShader {
public:
    VideoShader()
    {
        setShaderFileName(VertexStage, QStringLiteral(":/benchscope/shaders/video.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/benchscope/shaders/video.frag.qsb"));
    }

    bool updateUniformData(
        RenderState &state, QSGMaterial *newMaterial, QSGMaterial * /*oldMaterial*/) override
    {
        const auto *material = static_cast<VideoMaterial *>(newMaterial);
        const VideoMaterial::Look &look = material->look();
        const Frame &frame = *material->frame();

        Parameters parameters { };
        store(parameters.matrix, state.combinedMatrix());
        store(parameters.colorMatrix, look.colors.matrixFor(frame));
        store(parameters.referenceMatrix, look.referenceMatrix);
        parameters.detail[0] = 1.0F / static_cast<float>(frame.width);
        parameters.detail[1] = 1.0F / static_cast<float>(frame.height);
        parameters.detail[2] = look.colors.sharpening;
        parameters.detail[3] = state.opacity();
        parameters.peaking[0] = look.peakingColor.redF();
        parameters.peaking[1] = look.peakingColor.greenF();
        parameters.peaking[2] = look.peakingColor.blueF();
        parameters.peaking[3] = look.peakingSensitivity;
        parameters.reference[0] = static_cast<float>(look.referenceMode);
        parameters.reference[1] = look.referenceAmount;
        Q_ASSERT(state.uniformData()->size() >= static_cast<qsizetype>(sizeof(parameters)));
        std::memcpy(state.uniformData()->data(), &parameters, sizeof(parameters));
        return true;
    }

    void updateSampledImage(RenderState &state, int binding, QSGTexture **texture,
        QSGMaterial *newMaterial, QSGMaterial * /*oldMaterial*/) override
    {
        StreamTexture *stream = static_cast<VideoMaterial *>(newMaterial)->texture(binding);
        if (stream != nullptr) {
            stream->commitTextureOperations(state.rhi(), state.resourceUpdateBatch());
            *texture = stream;
        }
    }
};

QImage transparentPixel()
{
    QImage image(1, 1, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    return image;
}

} // namespace

StreamTexture::StreamTexture(Format format)
    : m_format(format)
{
    setFiltering(QSGTexture::Linear);
    setHorizontalWrapMode(QSGTexture::ClampToEdge);
    setVerticalWrapMode(QSGTexture::ClampToEdge);
}

StreamTexture::~StreamTexture() = default;

void StreamTexture::setPlane(const FramePtr &frame, int plane)
{
    static const QByteArray neutral(4, '\0');
    const Frame::Plane &layout = frame->planes[plane];
    if (layout.width == 0) {
        m_size = { 1, 1 };
        m_stride = 4;
        m_pending = neutral;
        m_frame.reset();
        return;
    }
    m_size = { layout.width, layout.height };
    m_stride = layout.stride;
    m_pending = QByteArray::fromRawData(reinterpret_cast<const char *>(frame->plane(plane)),
        static_cast<qsizetype>(layout.stride) * layout.height);
    m_frame = frame;
}

void StreamTexture::setImage(const QImage &image)
{
    m_image = image.convertToFormat(QImage::Format_ARGB32);
    m_size = m_image.size();
    m_stride = static_cast<int>(m_image.bytesPerLine());
    m_pending = QByteArray::fromRawData(
        reinterpret_cast<const char *>(m_image.constBits()), m_image.sizeInBytes());
}

qint64 StreamTexture::comparisonKey() const
{
    return m_texture ? qint64(m_texture.get()) : qint64(this);
}

QRhiTexture *StreamTexture::rhiTexture() const { return m_texture.get(); }

void StreamTexture::commitTextureOperations(QRhi *rhi, QRhiResourceUpdateBatch *batch)
{
    if (m_pending.isEmpty()) {
        return;
    }
    if (!m_texture || m_texture->pixelSize() != m_size) {
        m_texture.reset(rhi->newTexture(
            m_format == Format::Red ? QRhiTexture::R8 : QRhiTexture::BGRA8, m_size));
        if (!m_texture->create()) {
            m_texture.reset();
            return;
        }
    }
    QRhiTextureSubresourceUploadDescription upload(m_pending);
    upload.setDataStride(static_cast<quint32>(m_stride));
    upload.setSourceSize(m_size);
    batch->uploadTexture(m_texture.get(), QRhiTextureUploadEntry(0, 0, upload));
    m_pending.clear();
}

VideoMaterial::VideoMaterial()
    : m_toneTable(std::make_unique<StreamTexture>(StreamTexture::Format::Bgra))
    , m_reference(std::make_unique<StreamTexture>(StreamTexture::Format::Bgra))
{
    for (auto &plane : m_planes) {
        plane = std::make_unique<StreamTexture>(StreamTexture::Format::Red);
    }
    m_toneTable->setImage(QImage(reinterpret_cast<const uchar *>(m_look.colors.toneTable.data()),
        256, 1, QImage::Format_RGB32));
    m_reference->setImage(transparentPixel());
}

VideoMaterial::~VideoMaterial() = default;

void VideoMaterial::setFrame(const FramePtr &frame)
{
    if (m_frame == frame) {
        return;
    }
    m_frame = frame;
    for (int i = 0; i < 3; ++i) {
        m_planes[static_cast<size_t>(i)]->setPlane(frame, i);
    }
}

void VideoMaterial::setLook(const Look &look)
{
    const bool newTable = look.colors.toneTable != m_look.colors.toneTable;
    m_look = look;
    if (newTable) {
        m_toneTable->setImage(
            QImage(reinterpret_cast<const uchar *>(m_look.colors.toneTable.data()), 256, 1,
                QImage::Format_RGB32));
    }
}

void VideoMaterial::setReferenceImage(const QImage &image)
{
    m_reference->setImage(image.isNull() ? transparentPixel() : image);
}

void VideoMaterial::setSmooth(bool smooth)
{
    for (const auto &plane : m_planes) {
        plane->setFiltering(smooth ? QSGTexture::Linear : QSGTexture::Nearest);
    }
}

StreamTexture *VideoMaterial::texture(int binding) const
{
    switch (binding) {
    case 1:
    case 2:
    case 3:
        return m_planes[static_cast<size_t>(binding - 1)].get();
    case 4:
        return m_toneTable.get();
    case 5:
        return m_reference.get();
    default:
        return nullptr;
    }
}

QSGMaterialType *VideoMaterial::type() const
{
    static QSGMaterialType type;
    return &type;
}

QSGMaterialShader *VideoMaterial::createShader(QSGRendererInterface::RenderMode /*mode*/) const
{
    return new VideoShader;
}

int VideoMaterial::compare(const QSGMaterial *other) const
{
    return this == other ? 0 : (this < other ? -1 : 1);
}

} // namespace benchscope
