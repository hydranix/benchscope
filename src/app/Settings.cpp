// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/Settings.h"

namespace benchscope {

Settings::Settings()
    : QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("benchscope"),
          QStringLiteral("benchscope"))
{
}

} // namespace benchscope
