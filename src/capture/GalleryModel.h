// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QAbstractListModel>
#include <QFileInfo>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace benchscope {

// The newest captures of the current folder.
class GalleryModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        UrlRole = Qt::UserRole + 1,
        NameRole,
        VideoRole,
    };

    explicit GalleryModel(QObject *parent = nullptr);

    void setFolder(const QString &folder);
    void refresh();

    int rowCount(const QModelIndex &parent = { }) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return static_cast<int>(m_files.size()); }

    // Moves a file to the trash.
    Q_INVOKABLE bool remove(int row);

Q_SIGNALS:
    void countChanged();

private:
    QString m_folder;
    QList<QFileInfo> m_files;
};

} // namespace benchscope
