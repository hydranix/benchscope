// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "camera/ControlListModel.h"

#include "app/Log.h"
#include "app/Settings.h"

#include <QSocketNotifier>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <linux/videodev2.h>

namespace benchscope {

namespace {

std::optional<ControlListModel::Type> typeOf(quint32 type)
{
    switch (type) {
    case V4L2_CTRL_TYPE_INTEGER:
        return ControlListModel::Type::Integer;
    case V4L2_CTRL_TYPE_BOOLEAN:
        return ControlListModel::Type::Boolean;
    case V4L2_CTRL_TYPE_MENU:
    case V4L2_CTRL_TYPE_INTEGER_MENU:
        return ControlListModel::Type::Menu;
    case V4L2_CTRL_TYPE_BUTTON:
        return ControlListModel::Type::Button;
    default:
        return std::nullopt;
    }
}

bool isActive(quint32 flags)
{
    return (flags & (V4L2_CTRL_FLAG_INACTIVE | V4L2_CTRL_FLAG_GRABBED | V4L2_CTRL_FLAG_READ_ONLY))
        == 0;
}

} // namespace

ControlListModel::ControlListModel(QObject *parent)
    : QAbstractListModel(parent)
{
    // One thread keeps the writes in order.
    m_writer.setMaxThreadCount(1);
}

ControlListModel::~ControlListModel() { detach(); }

QString ControlListModel::settingsGroup() const
{
    return QStringLiteral("devices/%1/controls/").arg(m_identity);
}

void ControlListModel::attach(const QString &path, const QString &identity)
{
    detach();
    auto device = V4l2Device::open(path);
    if (!device) {
        qCInfo(lcCamera) << device.error().message;
        return;
    }
    m_device.emplace(std::move(device.value()));
    m_identity = identity;

    beginResetModel();
    load();
    endResetModel();
    Q_EMIT countChanged();

    for (const Control &control : std::as_const(m_controls)) {
        v4l2_event_subscription subscription { };
        subscription.type = V4L2_EVENT_CTRL;
        subscription.id = control.id;
        retryingIoctl(m_device->fd(), VIDIOC_SUBSCRIBE_EVENT, &subscription);
    }
    m_notifier = new QSocketNotifier(m_device->fd(), QSocketNotifier::Exception, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &ControlListModel::drainEvents);
    restore();
}

void ControlListModel::detach()
{
    {
        const QMutexLocker lock(&m_pendingMutex);
        m_pending.clear();
    }
    m_writer.waitForDone();
    delete m_notifier;
    m_notifier = nullptr;
    m_device.reset();
    if (!m_controls.isEmpty()) {
        beginResetModel();
        m_controls.clear();
        endResetModel();
        Q_EMIT countChanged();
    }
}

void ControlListModel::load()
{
    const int fd = m_device->fd();
    v4l2_query_ext_ctrl query { };
    query.id = V4L2_CTRL_FLAG_NEXT_CTRL;
    while (retryingIoctl(fd, VIDIOC_QUERY_EXT_CTRL, &query) == 0) {
        const quint32 id = query.id;
        const auto type = typeOf(query.type);
        if (type && (query.flags & V4L2_CTRL_FLAG_DISABLED) == 0) {
            Control control;
            control.id = id;
            control.type = *type;
            control.label = QString::fromUtf8(query.name);
            control.minimum = query.minimum;
            control.maximum = query.maximum;
            control.step = static_cast<qint64>(std::max<quint64>(query.step, 1));
            control.standard = query.default_value;
            control.value = query.default_value;
            control.active = isActive(query.flags);
            if (control.type == Type::Menu) {
                for (qint64 index = control.minimum; index <= control.maximum; ++index) {
                    v4l2_querymenu item { };
                    item.id = id;
                    item.index = static_cast<quint32>(index);
                    if (retryingIoctl(fd, VIDIOC_QUERYMENU, &item) == 0) {
                        control.optionValues.append(index);
                        control.optionLabels.append(query.type == V4L2_CTRL_TYPE_INTEGER_MENU
                                ? QString::number(item.value)
                                : QString::fromUtf8(reinterpret_cast<const char *>(item.name)));
                    }
                }
            }
            m_controls.append(control);
        }
        query = { };
        query.id = id | V4L2_CTRL_FLAG_NEXT_CTRL;
    }
    refresh();
}

void ControlListModel::refresh()
{
    if (!m_device) {
        return;
    }
    const int fd = m_device->fd();
    for (int row = 0; row < m_controls.size(); ++row) {
        Control &control = m_controls[row];
        v4l2_query_ext_ctrl query { };
        query.id = control.id;
        const bool active = retryingIoctl(fd, VIDIOC_QUERY_EXT_CTRL, &query) == 0
            ? isActive(query.flags)
            : control.active;
        qint64 value = control.value;
        if (control.type != Type::Button) {
            v4l2_control current { };
            current.id = control.id;
            if (retryingIoctl(fd, VIDIOC_G_CTRL, &current) == 0) {
                value = current.value;
            }
        }
        if (active != control.active || value != control.value) {
            control.active = active;
            control.value = value;
            Q_EMIT dataChanged(index(row), index(row));
        }
    }
}

void ControlListModel::restore()
{
    // Switches come first: a manual exposure value only sticks once automatic is off.
    const Settings settings;
    for (const bool switches : { true, false }) {
        for (const Control &control : std::as_const(m_controls)) {
            const bool isSwitch = control.type == Type::Boolean || control.type == Type::Menu;
            const QVariant saved
                = settings.value(settingsGroup() + QString::number(control.id, 16));
            if (isSwitch == switches && control.type != Type::Button && saved.isValid()) {
                write(control.id, saved.toLongLong());
            }
        }
    }
}

void ControlListModel::store(const Control &control)
{
    Settings().setValue(settingsGroup() + QString::number(control.id, 16), control.value);
}

void ControlListModel::write(quint32 id, qint64 value)
{
    const QMutexLocker lock(&m_pendingMutex);
    const auto queued = std::ranges::find(m_pending, id, &std::pair<quint32, qint64>::first);
    if (queued != m_pending.end()) {
        // The camera has not caught up with the slider yet, so skip the stale value.
        queued->second = value;
        return;
    }
    m_pending.append({ id, value });
    m_writer.start([this] { flushWrites(); });
}

void ControlListModel::flushWrites()
{
    while (true) {
        std::pair<quint32, qint64> next;
        {
            const QMutexLocker lock(&m_pendingMutex);
            if (m_pending.isEmpty()) {
                break;
            }
            next = m_pending.takeFirst();
        }
        v4l2_control control { };
        control.id = next.first;
        control.value = static_cast<qint32>(next.second);
        if (retryingIoctl(m_device->fd(), VIDIOC_S_CTRL, &control) != 0) {
            qCInfo(lcCamera) << "The camera refused control" << Qt::hex << next.first
                             << std::strerror(errno);
        }
    }
    QMetaObject::invokeMethod(this, &ControlListModel::refresh, Qt::QueuedConnection);
}

void ControlListModel::drainEvents()
{
    // Only ever triggered by other applications and by the camera's own automatics.
    v4l2_event event { };
    bool changed = false;
    while (m_device && retryingIoctl(m_device->fd(), VIDIOC_DQEVENT, &event) == 0) {
        changed = true;
    }
    if (changed) {
        refresh();
    } else {
        // The device is gone and would keep the notifier firing.
        m_notifier->setEnabled(false);
    }
}

int ControlListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant ControlListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return { };
    }
    const Control &control = m_controls.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case LabelRole:
        return control.label;
    case TypeRole:
        return QVariant::fromValue(control.type);
    case MinimumRole:
        return static_cast<double>(control.minimum);
    case MaximumRole:
        return static_cast<double>(control.maximum);
    case StepRole:
        return static_cast<double>(control.step);
    case StandardRole:
        return static_cast<double>(control.standard);
    case ValueRole:
        return static_cast<double>(control.value);
    case ActiveRole:
        return control.active;
    case OptionsRole:
        return control.optionLabels;
    case OptionIndexRole:
        return static_cast<int>(control.optionValues.indexOf(control.value));
    default:
        return { };
    }
}

QHash<int, QByteArray> ControlListModel::roleNames() const
{
    return {
        { LabelRole, "label" },
        { TypeRole, "type" },
        { MinimumRole, "minimum" },
        { MaximumRole, "maximum" },
        { StepRole, "step" },
        { StandardRole, "standard" },
        { ValueRole, "value" },
        { ActiveRole, "available" },
        { OptionsRole, "options" },
        { OptionIndexRole, "optionIndex" },
    };
}

void ControlListModel::setValue(int row, double value)
{
    if (row < 0 || row >= m_controls.size()) {
        return;
    }
    Control &control = m_controls[row];
    const qint64 wanted
        = std::clamp(static_cast<qint64>(std::llround(value)), control.minimum, control.maximum);
    if (wanted == control.value) {
        return;
    }
    control.value = wanted;
    Q_EMIT dataChanged(index(row), index(row), { ValueRole, OptionIndexRole });
    store(control);
    write(control.id, wanted);
}

void ControlListModel::selectOption(int row, int option)
{
    if (row >= 0 && row < m_controls.size() && option >= 0
        && option < m_controls.at(row).optionValues.size()) {
        setValue(row, static_cast<double>(m_controls.at(row).optionValues.at(option)));
    }
}

void ControlListModel::press(int row)
{
    if (row >= 0 && row < m_controls.size()) {
        write(m_controls.at(row).id, 1);
    }
}

void ControlListModel::resetAll()
{
    Settings().remove(QStringLiteral("devices/%1/controls").arg(m_identity));
    for (const bool switches : { true, false }) {
        for (const Control &control : std::as_const(m_controls)) {
            const bool isSwitch = control.type == Type::Boolean || control.type == Type::Menu;
            if (isSwitch == switches && control.type != Type::Button
                && control.value != control.standard) {
                write(control.id, control.standard);
            }
        }
    }
}

} // namespace benchscope
