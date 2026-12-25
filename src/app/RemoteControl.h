// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QObject>
#include <QString>

namespace benchscope {

// Lets other programs run actions over D-Bus. Desktop-wide shortcuts and foot pedals use this,
// so they work while another window has the focus.
class RemoteControl : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.hydranix.benchscope")

public:
    explicit RemoteControl(QObject *parent = nullptr);

    // Runs an action in the application that is already open. Returns false without one.
    static bool send(const QString &action);

public Q_SLOTS:
    Q_SCRIPTABLE void Trigger(const QString &action) { Q_EMIT triggered(action); }

Q_SIGNALS:
    void triggered(const QString &action);
};

} // namespace benchscope
