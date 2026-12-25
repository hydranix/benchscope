// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "app/ShortcutModel.h"
#include "camera/CameraController.h"
#include "camera/DeviceListModel.h"
#include "camera/DeviceMonitor.h"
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
    Q_PROPERTY(benchscope::ViewTransform *view READ view CONSTANT)
    Q_PROPERTY(benchscope::ShortcutModel *shortcuts READ shortcuts CONSTANT)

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
    ViewTransform *view() { return &m_view; }
    ShortcutModel *shortcuts() { return &m_shortcuts; }

private:
    static Workbench *s_instance;

    DeviceMonitor m_monitor;
    DeviceListModel m_devices;
    CameraController m_camera;
    ViewTransform m_view;
    ShortcutModel m_shortcuts;
};

} // namespace benchscope
