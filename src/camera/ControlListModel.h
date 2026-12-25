// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/DeviceInfo.h"
#include "camera/V4l2Device.h"

#include <QAbstractListModel>
#include <QHash>
#include <QMutex>
#include <QStringList>
#include <QThreadPool>
#include <QtQmlIntegration/qqmlintegration.h>
#include <optional>

class QSocketNotifier;

namespace benchscope {

// The settings built into the camera, read from the driver. Changes are written on a
// background thread, because slow USB devices would stall the live view otherwise.
class ControlListModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum class Type {
        Integer,
        Boolean,
        Menu,
        Button,
    };
    Q_ENUM(Type)

    enum Role {
        LabelRole = Qt::UserRole + 1,
        TypeRole,
        MinimumRole,
        MaximumRole,
        StepRole,
        StandardRole,
        ValueRole,
        ActiveRole,
        OptionsRole,
        OptionIndexRole,
    };

    explicit ControlListModel(QObject *parent = nullptr);
    ~ControlListModel() override;

    // Shows the controls of a device and restores the values chosen for it earlier.
    void attach(const QString &path, const QString &identity);
    void detach();

    int rowCount(const QModelIndex &parent = { }) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return static_cast<int>(m_controls.size()); }

    Q_INVOKABLE void setValue(int row, double value);
    Q_INVOKABLE void selectOption(int row, int option);
    Q_INVOKABLE void press(int row);
    Q_INVOKABLE void resetAll();

Q_SIGNALS:
    void countChanged();

private:
    struct Control {
        quint32 id = 0;
        Type type = Type::Integer;
        QString label;
        qint64 minimum = 0;
        qint64 maximum = 0;
        qint64 step = 1;
        qint64 standard = 0;
        qint64 value = 0;
        bool active = true;
        QList<qint64> optionValues;
        QStringList optionLabels;
    };

    void load();
    void restore();
    void store(const Control &control);
    void write(quint32 id, qint64 value);
    void flushWrites();
    void refresh();
    void drainEvents();
    QString settingsGroup() const;

    std::optional<V4l2Device> m_device;
    QString m_identity;
    QList<Control> m_controls;
    QSocketNotifier *m_notifier = nullptr;

    QThreadPool m_writer;
    QMutex m_pendingMutex;
    QList<std::pair<quint32, qint64>> m_pending;
};

} // namespace benchscope
