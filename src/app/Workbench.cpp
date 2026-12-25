// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Workbench.h"

#include <QJSEngine>

namespace benchscope {

Workbench *Workbench::s_instance = nullptr;

Workbench::Workbench(QObject *parent)
    : QObject(parent)
    , m_camera(&m_monitor)
{
    s_instance = this;
    m_devices.attach(&m_monitor);
    connect(&m_camera, &CameraController::frameSizeChanged, &m_view,
        [this] { m_view.setImageSize(m_camera.frameSize()); });
}

Workbench::~Workbench() { s_instance = nullptr; }

Workbench *Workbench::create(QQmlEngine * /*engine*/, QJSEngine * /*scriptEngine*/)
{
    Q_ASSERT(s_instance != nullptr);
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void Workbench::start(const Options &options)
{
    m_monitor.startMonitoring();
    m_monitor.enumerate();
    if (options.testPattern) {
        m_camera.selectTestPattern();
    } else {
        m_camera.startInitial(options.devicePath);
    }
}

} // namespace benchscope
