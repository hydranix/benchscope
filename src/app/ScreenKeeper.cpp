// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/ScreenKeeper.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace benchscope {

namespace {

QDBusMessage screenSaverCall(const QString &method)
{
    const QString name = QStringLiteral("org.freedesktop.ScreenSaver");
    return QDBusMessage::createMethodCall(
        name, QStringLiteral("/org/freedesktop/ScreenSaver"), name, method);
}

} // namespace

ScreenKeeper::ScreenKeeper(QObject *parent)
    : QObject(parent)
{
}

ScreenKeeper::~ScreenKeeper() { release(); }

void ScreenKeeper::setActive(bool active)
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

void ScreenKeeper::inhibit()
{
    QDBusMessage call = screenSaverCall(QStringLiteral("Inhibit"));
    call.setArguments({ QStringLiteral("BenchScope"), tr("The microscope is running") });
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

void ScreenKeeper::release()
{
    if (m_cookie) {
        QDBusMessage call = screenSaverCall(QStringLiteral("UnInhibit"));
        call.setArguments({ *m_cookie });
        QDBusConnection::sessionBus().send(call);
        m_cookie.reset();
    }
}

} // namespace benchscope
