// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Inhibitor.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace benchscope {

namespace {

QDBusMessage callTo(Inhibitor::Target target, const QString &method)
{
    if (target == Inhibitor::Target::Sleep) {
        return QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.PowerManagement"),
            QStringLiteral("/org/freedesktop/PowerManagement/Inhibit"),
            QStringLiteral("org.freedesktop.PowerManagement.Inhibit"), method);
    }
    const QString name = QStringLiteral("org.freedesktop.ScreenSaver");
    return QDBusMessage::createMethodCall(
        name, QStringLiteral("/org/freedesktop/ScreenSaver"), name, method);
}

} // namespace

Inhibitor::Inhibitor(Target target, QObject *parent)
    : QObject(parent)
    , m_target(target)
{
}

Inhibitor::~Inhibitor() { release(); }

void Inhibitor::setActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    if (active) {
        inhibit();
    } else {
        release();
    }
}

void Inhibitor::inhibit()
{
    QDBusMessage call = callTo(m_target, QStringLiteral("Inhibit"));
    call.setArguments({ QStringLiteral("BenchScope"),
        m_target == Target::Sleep ? tr("Recording") : tr("The microscope is running") });
    auto *watcher
        = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<uint> reply = *watcher;
        if (reply.isError()) {
            return;
        }
        release();
        m_cookie = reply.value();
        if (!m_active) {
            // Switched off again before the answer came.
            release();
        }
    });
}

void Inhibitor::release()
{
    if (m_cookie) {
        QDBusMessage call = callTo(m_target, QStringLiteral("UnInhibit"));
        call.setArguments({ *m_cookie });
        QDBusConnection::sessionBus().send(call);
        m_cookie.reset();
    }
}

} // namespace benchscope
