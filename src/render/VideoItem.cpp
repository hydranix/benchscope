// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "render/VideoItem.h"

#include "render/VideoMaterial.h"

#include <QQuickWindow>
#include <QSGGeometryNode>

namespace benchscope {

namespace {

class VideoNode : public QSGGeometryNode {
public:
    VideoNode()
        : m_geometry(QSGGeometry::defaultAttributes_TexturedPoint2D(), 4)
    {
        m_geometry.setDrawingMode(QSGGeometry::DrawTriangleStrip);
        setGeometry(&m_geometry);
        setMaterial(&m_material);
    }

    VideoMaterial &videoMaterial() { return m_material; }

    void place(QSize size, const QTransform &imageToView)
    {
        QSGGeometry::TexturedPoint2D *points = m_geometry.vertexDataAsTexturedPoint2D();
        for (int i = 0; i < 4; ++i) {
            const int u = i % 2;
            const int v = i / 2;
            const QPointF point = imageToView.map(QPointF(u * size.width(), v * size.height()));
            points[i].set(static_cast<float>(point.x()), static_cast<float>(point.y()),
                static_cast<float>(u), static_cast<float>(v));
        }
        markDirty(DirtyGeometry);
    }

private:
    QSGGeometry m_geometry;
    VideoMaterial m_material;
};

} // namespace

VideoItem::VideoItem(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    setClip(true);
}

void VideoItem::setCamera(CameraController *camera)
{
    if (follow(m_camera, camera, &CameraController::frameChanged)) {
        Q_EMIT cameraChanged();
    }
}

void VideoItem::setView(ViewTransform *view)
{
    if (follow(m_view, view, &ViewTransform::changed)) {
        if (view != nullptr) {
            view->setViewportSize(size());
        }
        updateDevicePixelRatio();
        Q_EMIT viewChanged();
    }
}

void VideoItem::setAdjustments(Adjustments *adjustments)
{
    if (follow(m_adjustments, adjustments, &Adjustments::changed)) {
        Q_EMIT adjustmentsChanged();
    }
}

void VideoItem::setFocusAids(FocusController *focusAids)
{
    if (follow(m_focusAids, focusAids, &FocusController::changed)) {
        Q_EMIT focusAidsChanged();
    }
}

void VideoItem::setReference(Reference *reference)
{
    if (follow(m_reference, reference, &Reference::changed)) {
        Q_EMIT referenceChanged();
    }
}

void VideoItem::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (m_view) {
        m_view->setViewportSize(newGeometry.size());
    }
}

void VideoItem::itemChange(ItemChange change, const ItemChangeData &data)
{
    if (change == ItemSceneChange && data.window != nullptr) {
        connect(data.window, &QQuickWindow::frameSwapped, this, &VideoItem::reportSwap,
            Qt::ConnectionType(Qt::DirectConnection | Qt::UniqueConnection));
    }
    if (change == ItemSceneChange || change == ItemDevicePixelRatioHasChanged) {
        updateDevicePixelRatio();
    }
    QQuickItem::itemChange(change, data);
}

void VideoItem::updateDevicePixelRatio()
{
    if (m_view && window() != nullptr) {
        m_view->setDevicePixelRatio(window()->effectiveDevicePixelRatio());
    }
}

void VideoItem::reportSwap()
{
    // Runs on the render thread. The controller lives as long as the window does.
    const qint64 timestamp = m_renderedTimestamp.exchange(0);
    if (timestamp != 0 && m_camera) {
        m_camera->reportPresented(timestamp);
    }
}

QSGNode *VideoItem::updatePaintNode(QSGNode *node, UpdatePaintNodeData * /*data*/)
{
    // The GUI thread is blocked while this runs on the render thread.
    const FramePtr frame = m_camera ? m_camera->frame() : nullptr;
    if (!frame || !m_view) {
        delete node;
        return nullptr;
    }
    auto *video = static_cast<VideoNode *>(node);
    if (video == nullptr) {
        video = new VideoNode;
        m_uploadedReference = 0;
    }
    VideoMaterial &material = video->videoMaterial();
    material.setFrame(frame);
    VideoMaterial::Look look;
    if (m_adjustments) {
        look.colors = m_adjustments->pipeline();
    }
    if (m_focusAids && m_focusAids->isPeaking()) {
        look.peakingColor = m_focusAids->peakingColor();
        look.peakingSensitivity = static_cast<float>(m_focusAids->sensitivity());
    }
    if (m_reference) {
        m_reference->applyTo(look);
        const QImage &image = m_reference->image();
        const qint64 key = image.isNull() ? 0 : image.cacheKey();
        if (key != m_uploadedReference) {
            material.setReferenceImage(image);
            m_uploadedReference = key;
        }
    }
    material.setLook(look);
    // Show real pixels instead of a blur once they are large enough to see.
    material.setSmooth(m_view->zoom() < 6.0);
    video->place(frame->size(), m_view->imageToView());
    video->markDirty(QSGNode::DirtyMaterial);

    if (frame->timestampNs != m_lastTimestamp) {
        m_lastTimestamp = frame->timestampNs;
        m_renderedTimestamp = frame->timestampNs;
    }
    return video;
}

} // namespace benchscope
