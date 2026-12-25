// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "capture/CaptureNaming.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>

namespace benchscope {

QString sanitizedName(const QString &text)
{
    static const QRegularExpression unsafe(QStringLiteral("[/\\\\:*?\"<>|\\x00-\\x1f]+"));
    QString name = text.simplified();
    name.replace(unsafe, QStringLiteral("-"));
    // No hidden files and no way out of the folder.
    while (name.startsWith(QLatin1Char('.'))) {
        name.remove(0, 1);
    }
    return name.left(120).trimmed();
}

QString expandNameTemplate(const QString &pattern, const NameContext &context)
{
    QString name = pattern;
    name.replace(QLatin1String("{job}"), context.job);
    name.replace(QLatin1String("{camera}"), context.camera);
    name.replace(QLatin1String("{date}"), context.time.toString(QStringLiteral("yyyy-MM-dd")));
    name.replace(QLatin1String("{time}"), context.time.toString(QStringLiteral("HHmmss")));
    name = sanitizedName(name);

    // An empty job leaves separators behind.
    static const QRegularExpression outer(QStringLiteral("^[-_ ]+|[-_ ]+$"));
    static const QRegularExpression repeated(QStringLiteral("([-_ ])[-_ ]+"));
    name.remove(outer);
    name.replace(repeated, QStringLiteral("\\1"));
    return name.isEmpty() ? context.time.toString(QStringLiteral("yyyy-MM-dd-HHmmss")) : name;
}

QString freePath(const QString &folder, const QString &name, const QString &extension)
{
    const QDir directory(folder);
    QString path = directory.filePath(name + QLatin1Char('.') + extension);
    for (int number = 2; QFileInfo::exists(path); ++number) {
        path = directory.filePath(QStringLiteral("%1-%2.%3").arg(name).arg(number).arg(extension));
    }
    return path;
}

} // namespace benchscope
