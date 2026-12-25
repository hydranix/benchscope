// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QDateTime>
#include <QString>

namespace benchscope {

struct NameContext {
    QString job;
    QString camera;
    QDateTime time;
};

inline constexpr const char *kDefaultNameTemplate = "{job}-{date}-{time}";

// Makes text safe to use as one part of a path.
QString sanitizedName(const QString &text);

// Replaces {job}, {camera}, {date} and {time}. Never returns an empty name.
QString expandNameTemplate(const QString &pattern, const NameContext &context);

// A path in the folder that does not exist yet; counts up when the name is taken.
QString freePath(const QString &folder, const QString &name, const QString &extension);

} // namespace benchscope
