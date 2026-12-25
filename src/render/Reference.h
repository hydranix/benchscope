// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "render/VideoMaterial.h"

#include <QImage>
#include <QObject>
#include <QThreadPool>
#include <QTimer>
#include <QTransform>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

// A still picture laid over the live view, to compare a board with a good one.
class Reference : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(bool loaded READ isLoaded NOTIFY changed)
    Q_PROPERTY(Mode mode READ mode WRITE setMode NOTIFY changed)
    Q_PROPERTY(double amount READ amount WRITE setAmount NOTIFY changed)
    Q_PROPERTY(double offsetX READ offsetX WRITE setOffsetX NOTIFY changed)
    Q_PROPERTY(double offsetY READ offsetY WRITE setOffsetY NOTIFY changed)
    Q_PROPERTY(double zoom READ zoom WRITE setZoom NOTIFY changed)
    Q_PROPERTY(bool aligning READ isAligning NOTIFY changed)

public:
    enum Mode {
        Blend,
        Difference,
        Split,
        Blink,
    };
    Q_ENUM(Mode)

    explicit Reference(QObject *parent = nullptr);
    ~Reference() override;

    // The picture must be in camera orientation.
    void setImage(const QImage &image);
    const QImage &image() const { return m_image; }
    Q_INVOKABLE void clear() { setImage({ }); }

    // Moves the reference to where it matches the given picture.
    void alignTo(const QImage &picture);
    Q_INVOKABLE void resetAlignment();

    bool isLoaded() const { return !m_image.isNull(); }
    Mode mode() const { return m_mode; }
    void setMode(Mode mode);
    double amount() const { return m_amount; }
    void setAmount(double amount);
    // Shift in percent of the picture and size in percent.
    double offsetX() const { return m_offset.x(); }
    void setOffsetX(double percent);
    double offsetY() const { return m_offset.y(); }
    void setOffsetY(double percent);
    double zoom() const { return m_zoom; }
    void setZoom(double percent);
    bool isAligning() const { return m_aligning; }

    // Adds the reference to what the live view draws.
    void applyTo(VideoMaterial::Look &look) const;

Q_SIGNALS:
    void changed();
    void failed(const QString &message);

private:
    QImage m_image;
    Mode m_mode = Blend;
    double m_amount = 0.5;
    QPointF m_offset;
    double m_zoom = 100.0;
    // Relative picture coordinates to relative reference coordinates.
    QTransform m_alignment;
    bool m_aligning = false;
    bool m_blinkOn = false;
    QTimer m_blinkTimer;
    QThreadPool m_worker;
};

} // namespace benchscope
