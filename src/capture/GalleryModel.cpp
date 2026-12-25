// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "capture/GalleryModel.h"

#include <QDir>
#include <QFile>
#include <QUrl>

namespace benchscope {

GalleryModel::GalleryModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void GalleryModel::setFolder(const QString &folder)
{
    m_folder = folder;
    refresh();
}

void GalleryModel::refresh()
{
    constexpr qsizetype maximum = 60;
    const QStringList patterns { QStringLiteral("*.png"), QStringLiteral("*.jpg"),
        QStringLiteral("*.mkv") };
    QList<QFileInfo> files = QDir(m_folder).entryInfoList(patterns, QDir::Files, QDir::Time);
    files.resize(std::min(files.size(), maximum));
    if (files == m_files) {
        return;
    }
    beginResetModel();
    m_files = files;
    endResetModel();
    Q_EMIT countChanged();
}

int GalleryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant GalleryModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return { };
    }
    const QFileInfo &file = m_files.at(index.row());
    switch (role) {
    case UrlRole:
        return QUrl::fromLocalFile(file.absoluteFilePath());
    case Qt::DisplayRole:
    case NameRole:
        return file.fileName();
    case VideoRole:
        return file.suffix() == QLatin1String("mkv");
    default:
        return { };
    }
}

QHash<int, QByteArray> GalleryModel::roleNames() const
{
    return {
        { UrlRole, "url" },
        { NameRole, "name" },
        { VideoRole, "video" },
    };
}

bool GalleryModel::remove(int row)
{
    if (row < 0 || row >= m_files.size()
        || !QFile::moveToTrash(m_files.at(row).absoluteFilePath())) {
        return false;
    }
    beginRemoveRows({ }, row, row);
    m_files.removeAt(row);
    endRemoveRows();
    Q_EMIT countChanged();
    return true;
}

} // namespace benchscope
