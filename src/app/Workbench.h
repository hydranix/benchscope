// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "app/Inhibitor.h"
#include "app/RemoteControl.h"
#include "app/ShortcutModel.h"
#include "camera/CameraController.h"
#include "camera/ControlListModel.h"
#include "camera/DeviceListModel.h"
#include "camera/DeviceMonitor.h"
#include "capture/CaptureController.h"
#include "focus/FocusController.h"
#include "overlay/Annotations.h"
#include "overlay/Calibration.h"
#include "overlay/Guides.h"
#include "render/Adjustments.h"
#include "render/Reference.h"
#include "render/ViewTransform.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace benchscope {

// Owns the parts of the application and connects them. The interface reaches everything
// through this singleton.
class Workbench : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(benchscope::DeviceListModel *devices READ devices CONSTANT)
    Q_PROPERTY(benchscope::CameraController *camera READ camera CONSTANT)
    Q_PROPERTY(benchscope::ControlListModel *controls READ controls CONSTANT)
    Q_PROPERTY(benchscope::ViewTransform *view READ view CONSTANT)
    Q_PROPERTY(benchscope::Adjustments *adjustments READ adjustments CONSTANT)
    Q_PROPERTY(benchscope::Annotations *annotations READ annotations CONSTANT)
    Q_PROPERTY(benchscope::Calibration *calibration READ calibration CONSTANT)
    Q_PROPERTY(benchscope::Guides *guides READ guides CONSTANT)
    Q_PROPERTY(benchscope::CaptureController *capture READ capture CONSTANT)
    Q_PROPERTY(benchscope::FocusController *focusAids READ focusAids CONSTANT)
    Q_PROPERTY(benchscope::Reference *reference READ reference CONSTANT)
    Q_PROPERTY(benchscope::ShortcutModel *shortcuts READ shortcuts CONSTANT)
    // Name of the open side panel, empty when it is closed.
    Q_PROPERTY(QString panel READ panel WRITE setPanel NOTIFY panelChanged)
    Q_PROPERTY(
        bool keepsScreenOn READ keepsScreenOn WRITE setKeepsScreenOn NOTIFY keepsScreenOnChanged)
    Q_PROPERTY(QSize windowSize READ windowSize WRITE setWindowSize NOTIFY windowSizeChanged)

public:
    struct Options {
        QString devicePath;
        bool testPattern = false;
    };

    // QML would create its own instance if this constructor needed no argument.
    explicit Workbench(QObject *parent);
    ~Workbench() override;

    // Hands QML the instance main() created.
    static Workbench *create(QQmlEngine *engine, QJSEngine *scriptEngine);

    void start(const Options &options);

    DeviceListModel *devices() { return &m_devices; }
    CameraController *camera() { return &m_camera; }
    ControlListModel *controls() { return &m_controls; }
    ViewTransform *view() { return &m_view; }
    Adjustments *adjustments() { return &m_adjustments; }
    Annotations *annotations() { return &m_annotations; }
    Calibration *calibration() { return &m_calibration; }
    Guides *guides() { return &m_guides; }
    CaptureController *capture() { return &m_capture; }
    FocusController *focusAids() { return &m_focusAids; }
    Reference *reference() { return &m_reference; }
    ShortcutModel *shortcuts() { return &m_shortcuts; }
    QString panel() const { return m_panel; }
    void setPanel(const QString &panel);

    bool keepsScreenOn() const { return m_keepsScreenOn; }
    void setKeepsScreenOn(bool keeps);
    // Size of the window when it was last closed, empty on the first start.
    QSize windowSize() const { return m_windowSize; }
    void setWindowSize(QSize size);

    // Makes the color under a viewport point neutral.
    Q_INVOKABLE void balanceWhite(QPointF viewPoint);
    Q_INVOKABLE void spreadLevels();
    // Uses the selected distance as the ruler for the current scale.
    Q_INVOKABLE void calibrate(double length);
    Q_INVOKABLE void copyMeasurements() const;
    Q_INVOKABLE void loadReference(const QUrl &file);
    // Uses the picture on screen as the reference.
    Q_INVOKABLE void keepAsReference();
    Q_INVOKABLE void alignReference();

Q_SIGNALS:
    void panelChanged();
    void keepsScreenOnChanged();
    void windowSizeChanged();
    // Another program asked for an action of the shortcut list.
    void actionRequested(const QString &action);
    void failed(const QString &message);

private:
    CaptureLook captureLook() const;
    void updateInhibitors();

    static Workbench *s_instance;

    // First, so they outlive the camera and the recorder that drive them.
    Inhibitor m_screenInhibitor { Inhibitor::Target::ScreenOff };
    Inhibitor m_sleepInhibitor { Inhibitor::Target::Sleep };
    DeviceMonitor m_monitor;
    DeviceListModel m_devices;
    CameraController m_camera;
    ControlListModel m_controls;
    ViewTransform m_view;
    Adjustments m_adjustments;
    Annotations m_annotations;
    Calibration m_calibration;
    Guides m_guides;
    CaptureController m_capture;
    FocusController m_focusAids;
    Reference m_reference;
    ShortcutModel m_shortcuts;
    RemoteControl m_remote;
    QString m_panel;
    bool m_keepsScreenOn = true;
    QSize m_windowSize;
};

} // namespace benchscope
