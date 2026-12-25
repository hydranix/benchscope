// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/CameraController.h"
#include "focus/FocusController.h"
#include "render/Adjustments.h"
#include "render/Reference.h"
#include "render/ViewTransform.h"

#include <QPointer>
#include <QQuickItem>
#include <QtQmlIntegration/qqmlintegration.h>
#include <atomic>

namespace benchscope {

// Draws the newest camera frame.
class VideoItem : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(benchscope::CameraController *camera READ camera WRITE setCamera NOTIFY cameraChanged
            REQUIRED)
    Q_PROPERTY(benchscope::ViewTransform *view READ view WRITE setView NOTIFY viewChanged REQUIRED)
    Q_PROPERTY(benchscope::Adjustments *adjustments READ adjustments WRITE setAdjustments NOTIFY
            adjustmentsChanged REQUIRED)
    Q_PROPERTY(benchscope::FocusController *focusAids READ focusAids WRITE setFocusAids NOTIFY
            focusAidsChanged REQUIRED)
    Q_PROPERTY(benchscope::Reference *reference READ reference WRITE setReference NOTIFY
            referenceChanged REQUIRED)

public:
    explicit VideoItem(QQuickItem *parent = nullptr);

    CameraController *camera() const { return m_camera; }
    void setCamera(CameraController *camera);
    ViewTransform *view() const { return m_view; }
    void setView(ViewTransform *view);
    Adjustments *adjustments() const { return m_adjustments; }
    void setAdjustments(Adjustments *adjustments);
    FocusController *focusAids() const { return m_focusAids; }
    void setFocusAids(FocusController *focusAids);
    Reference *reference() const { return m_reference; }
    void setReference(Reference *reference);

Q_SIGNALS:
    void cameraChanged();
    void viewChanged();
    void adjustmentsChanged();
    void focusAidsChanged();
    void referenceChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *data) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &data) override;

private:
    // Repaints whenever the source announces a change.
    template <typename T, typename Signal>
    bool follow(QPointer<T> &member, T *source, Signal changeSignal)
    {
        if (member == source) {
            return false;
        }
        if (member) {
            member->disconnect(this);
        }
        member = source;
        if (source != nullptr) {
            connect(source, changeSignal, this, &QQuickItem::update);
        }
        update();
        return true;
    }

    void updateDevicePixelRatio();
    void reportSwap();

    QPointer<CameraController> m_camera;
    QPointer<ViewTransform> m_view;
    QPointer<Adjustments> m_adjustments;
    QPointer<FocusController> m_focusAids;
    QPointer<Reference> m_reference;
    // Identifies the reference picture the graphics card holds.
    qint64 m_uploadedReference = 0;
    // Capture time of the frame in the current scene graph pass, 0 when already reported.
    std::atomic<qint64> m_renderedTimestamp = 0;
    qint64 m_lastTimestamp = 0;
};

} // namespace benchscope
