// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/RemoteControl.h"

#include "version.h"

#include <QDBusConnection>
#include <QDBusMessage>

namespace benchscope {

namespace {

const QString kObjectPath = QStringLiteral("/BenchScope");

} // namespace

RemoteControl::RemoteControl(QObject *parent)
    : QObject(parent)
{
    // With several windows open, the first one keeps the name.
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.registerService(QString::fromLatin1(kAppId))) {
        bus.registerObject(kObjectPath, this, QDBusConnection::ExportScriptableSlots);
    }
}

bool RemoteControl::send(const QString &action)
{
    const QString name = QString::fromLatin1(kAppId);
    QDBusMessage call
        = QDBusMessage::createMethodCall(name, kObjectPath, name, QStringLiteral("Trigger"));
    call.setAutoStartService(false);
    call.setArguments({ action });
    return QDBusConnection::sessionBus().call(call, QDBus::Block, 2000).type()
        == QDBusMessage::ReplyMessage;
}

} // namespace benchscope
