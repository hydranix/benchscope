// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "overlay/Annotations.h"
#include "overlay/Calibration.h"
#include "overlay/Guides.h"
#include "render/ViewTransform.h"

#include <QPointer>
#include <QQuickPaintedItem>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

// Draws guides and annotations over the video. It repaints only when one of them changes,
// never for a new frame.
class OverlayItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(
        benchscope::ViewTransform *view READ view WRITE setView NOTIFY sourcesChanged REQUIRED)
    Q_PROPERTY(benchscope::Annotations *annotations READ annotations WRITE setAnnotations NOTIFY
            sourcesChanged REQUIRED)
    Q_PROPERTY(benchscope::Calibration *calibration READ calibration WRITE setCalibration NOTIFY
            sourcesChanged REQUIRED)
    Q_PROPERTY(
        benchscope::Guides *guides READ guides WRITE setGuides NOTIFY sourcesChanged REQUIRED)

public:
    explicit OverlayItem(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    ViewTransform *view() const { return m_view; }
    void setView(ViewTransform *view) { follow(m_view, view); }
    Annotations *annotations() const { return m_annotations; }
    void setAnnotations(Annotations *annotations) { follow(m_annotations, annotations); }
    Calibration *calibration() const { return m_calibration; }
    void setCalibration(Calibration *calibration) { follow(m_calibration, calibration); }
    Guides *guides() const { return m_guides; }
    void setGuides(Guides *guides) { follow(m_guides, guides); }

    // Pointer input in item coordinates.
    Q_INVOKABLE void press(QPointF position);
    Q_INVOKABLE void drag(QPointF position, bool constrained);
    Q_INVOKABLE void hover(QPointF position);
    Q_INVOKABLE void release();

Q_SIGNALS:
    void sourcesChanged();

private:
    template <typename T>
    void follow(QPointer<T> &member, T *source)
    {
        if (member == source) {
            return;
        }
        if (member) {
            member->disconnect(this);
        }
        member = source;
        if (source != nullptr) {
            connect(source, &T::changed, this, [this] { update(); });
        }
        Q_EMIT sourcesChanged();
        update();
    }

    QPointer<ViewTransform> m_view;
    QPointer<Annotations> m_annotations;
    QPointer<Calibration> m_calibration;
    QPointer<Guides> m_guides;
};

} // namespace benchscope
