// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/ShortcutModel.h"

#include "app/Settings.h"

#include <algorithm>

namespace benchscope {

namespace {

QString settingsKey(const QString &action) { return QStringLiteral("shortcuts/") + action; }

} // namespace

ShortcutModel::ShortcutModel(QObject *parent)
    : QAbstractListModel(parent)
{
    add(QStringLiteral("picture"), tr("Take a picture"), Qt::Key_Space);
    add(QStringLiteral("record"), tr("Start or stop recording"), Qt::Key_R);
    add(QStringLiteral("copyPicture"), tr("Copy the picture"), Qt::CTRL | Qt::Key_C);
    add(QStringLiteral("timelapse"), tr("Start or stop the time lapse"), Qt::Key_T);
    add(QStringLiteral("freeze"), tr("Freeze the picture"), Qt::Key_F);
    add(QStringLiteral("fullScreen"), tr("Full screen"), Qt::Key_F11);
    add(QStringLiteral("zoomIn"), tr("Zoom in"), Qt::Key_Plus);
    add(QStringLiteral("zoomOut"), tr("Zoom out"), Qt::Key_Minus);
    add(QStringLiteral("zoomFit"), tr("Fit to window"), Qt::Key_0);
    add(QStringLiteral("zoomActual"), tr("Actual pixels"), Qt::Key_1);
    add(QStringLiteral("rotateRight"), tr("Rotate right"), Qt::Key_BracketRight);
    add(QStringLiteral("rotateLeft"), tr("Rotate left"), Qt::Key_BracketLeft);
    add(QStringLiteral("mirror"), tr("Mirror horizontally"), Qt::Key_H);
    add(QStringLiteral("flip"), tr("Mirror vertically"), Qt::Key_V);
    add(QStringLiteral("resetImage"), tr("Reset the image adjustments"), Qt::CTRL | Qt::Key_0);
    add(QStringLiteral("annotate"), tr("Show or hide the drawing tools"), Qt::Key_D);
    add(QStringLiteral("measure"), tr("Measure a distance"), Qt::Key_M);
    add(QStringLiteral("undo"), tr("Undo"), Qt::CTRL | Qt::Key_Z);
    add(QStringLiteral("redo"), tr("Redo"), Qt::CTRL | Qt::SHIFT | Qt::Key_Z);
    add(QStringLiteral("removeSelected"), tr("Delete the selected drawing"), Qt::Key_Delete);
    add(QStringLiteral("crosshair"), tr("Show or hide the crosshair"), Qt::Key_C);
    add(QStringLiteral("grid"), tr("Show or hide the grid"), Qt::Key_G);
    add(QStringLiteral("scaleBar"), tr("Show or hide the scale bar"), Qt::Key_B);
    add(QStringLiteral("peaking"), tr("Focus peaking"), Qt::Key_P);
    add(QStringLiteral("focusMeter"), tr("Focus meter"), Qt::Key_N);
    add(QStringLiteral("addToStack"), tr("Add the picture to the focus stack"), Qt::Key_S);
    add(QStringLiteral("sidePanel"), tr("Show or hide the side panel"), Qt::Key_F9);
}

void ShortcutModel::add(const QString &action, const QString &label, const QKeySequence &standard)
{
    const QVariant stored = Settings().value(settingsKey(action));
    const QKeySequence current = stored.isValid()
        ? QKeySequence::fromString(stored.toString(), QKeySequence::PortableText)
        : standard;
    m_entries.append({ action, label, standard, current });
}

int ShortcutModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant ShortcutModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return { };
    }
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case ActionRole:
        return entry.action;
    case Qt::DisplayRole:
    case LabelRole:
        return entry.label;
    case SequenceRole:
        return entry.current.toString(QKeySequence::PortableText);
    case KeyTextRole:
        return entry.current.toString(QKeySequence::NativeText);
    case CustomizedRole:
        return entry.current != entry.standard;
    default:
        return { };
    }
}

QHash<int, QByteArray> ShortcutModel::roleNames() const
{
    return {
        { ActionRole, "actionId" },
        { LabelRole, "label" },
        { SequenceRole, "keys" },
        { KeyTextRole, "keyText" },
        { CustomizedRole, "customized" },
    };
}

QString ShortcutModel::keyText(const QString &action) const
{
    const auto entry = std::ranges::find(m_entries, action, &Entry::action);
    return entry == m_entries.end() ? QString() : entry->current.toString(QKeySequence::NativeText);
}

void ShortcutModel::setSequence(int row, const QKeySequence &sequence)
{
    Entry &entry = m_entries[row];
    if (entry.current == sequence) {
        return;
    }
    entry.current = sequence;
    Settings settings;
    if (sequence == entry.standard) {
        settings.remove(settingsKey(entry.action));
    } else {
        settings.setValue(settingsKey(entry.action), sequence.toString(QKeySequence::PortableText));
    }
    Q_EMIT dataChanged(index(row), index(row));
}

void ShortcutModel::assign(int row, int key, int modifiers)
{
    if (row < 0 || row >= m_entries.size()) {
        return;
    }
    const QKeySequence sequence(QKeyCombination(
        Qt::KeyboardModifiers(modifiers) & ~Qt::KeypadModifier, static_cast<Qt::Key>(key)));
    for (int other = 0; other < m_entries.size(); ++other) {
        if (other != row && m_entries.at(other).current == sequence) {
            setSequence(other, { });
        }
    }
    setSequence(row, sequence);
    Q_EMIT keysChanged();
}

void ShortcutModel::clear(int row)
{
    if (row >= 0 && row < m_entries.size()) {
        setSequence(row, { });
        Q_EMIT keysChanged();
    }
}

void ShortcutModel::reset(int row)
{
    if (row >= 0 && row < m_entries.size()) {
        const QKeyCombination standard = m_entries.at(row).standard[0];
        assign(row, standard.key(), standard.keyboardModifiers().toInt());
    }
}

void ShortcutModel::resetAll()
{
    for (int row = 0; row < m_entries.size(); ++row) {
        setSequence(row, m_entries.at(row).standard);
    }
    Q_EMIT keysChanged();
}

} // namespace benchscope
