// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QObject>
#include <QPointF>
#include <QSize>
#include <QSizeF>
#include <QTransform>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

// Places the picture in the viewport. Zoom 1 shows one camera pixel on one screen pixel.
class ViewTransform : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(QSizeF viewportSize READ viewportSize WRITE setViewportSize NOTIFY changed)
    Q_PROPERTY(
        double devicePixelRatio READ devicePixelRatio WRITE setDevicePixelRatio NOTIFY changed)
    Q_PROPERTY(double zoom READ zoom NOTIFY changed)
    Q_PROPERTY(bool fitted READ isFitted NOTIFY changed)
    Q_PROPERTY(bool pannable READ isPannable NOTIFY changed)
    Q_PROPERTY(int rotation READ rotation NOTIFY changed)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY changed)
    Q_PROPERTY(bool flipped READ isFlipped WRITE setFlipped NOTIFY changed)

public:
    static constexpr double kMinimumZoom = 0.1;
    static constexpr double kMaximumZoom = 16.0;

    explicit ViewTransform(QObject *parent = nullptr);

    QSize imageSize() const { return m_imageSize; }
    void setImageSize(QSize size);
    QSizeF viewportSize() const { return m_viewportSize; }
    void setViewportSize(QSizeF size);
    double devicePixelRatio() const { return m_devicePixelRatio; }
    void setDevicePixelRatio(double ratio);

    double zoom() const;
    bool isFitted() const { return m_fitted; }
    bool isPannable() const;
    int rotation() const { return m_quarterTurns * 90; }
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    bool isFlipped() const { return m_flipped; }
    void setFlipped(bool flipped);

    // Picture pixels to viewport coordinates.
    QTransform imageToView() const;
    // Picture pixels to an upright picture in native resolution, for saving.
    static QTransform orientation(QSize imageSize, int quarterTurns, bool mirrored, bool flipped);
    QTransform orientation() const;

    Q_INVOKABLE QPointF toImage(QPointF viewPoint) const;
    Q_INVOKABLE QPointF toView(QPointF imagePoint) const;
    Q_INVOKABLE void fit();
    Q_INVOKABLE void showActualSize();
    // Scales by the factor and keeps the picture under the given viewport point in place.
    Q_INVOKABLE void zoomBy(double factor, QPointF anchor);
    Q_INVOKABLE void zoomBy(double factor);
    Q_INVOKABLE void panBy(double dx, double dy);
    Q_INVOKABLE void rotateRight();
    Q_INVOKABLE void rotateLeft();
    Q_INVOKABLE void resetOrientation();

Q_SIGNALS:
    void changed();
    void orientationChanged();

private:
    double fittedZoom() const;
    QSizeF scaledSize() const;
    void setZoom(double zoom, QPointF anchor);
    void turn(int quarters);
    void constrainOffset();
    void saveOrientation();

    QSize m_imageSize;
    QSizeF m_viewportSize;
    double m_devicePixelRatio = 1.0;
    double m_zoom = 1.0;
    QPointF m_offset;
    bool m_fitted = true;
    int m_quarterTurns = 0;
    bool m_mirrored = false;
    bool m_flipped = false;
};

} // namespace benchscope
