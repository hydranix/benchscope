// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QAbstractListModel>
#include <QKeySequence>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

// Every action that can be bound to a key. USB foot pedals act as keyboards, so they are
// configured the same way.
class ShortcutModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")

public:
    enum Role {
        ActionRole = Qt::UserRole + 1,
        LabelRole,
        SequenceRole,
        KeyTextRole,
        CustomizedRole,
    };
    Q_ENUM(Role)

    explicit ShortcutModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = { }) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // The key of an action in readable form, for tooltips.
    Q_INVOKABLE QString keyText(const QString &action) const;
    // Binds a key press from QML. A key already in use moves to this action.
    Q_INVOKABLE void assign(int row, int key, int modifiers);
    Q_INVOKABLE void clear(int row);
    Q_INVOKABLE void reset(int row);
    Q_INVOKABLE void resetAll();

Q_SIGNALS:
    void keysChanged();

private:
    struct Entry {
        QString action;
        QString label;
        QKeySequence standard;
        QKeySequence current;
    };

    void add(const QString &action, const QString &label, const QKeySequence &standard);
    void setSequence(int row, const QKeySequence &sequence);

    QList<Entry> m_entries;
};

} // namespace benchscope
