// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QSettings>

namespace benchscope {

// The application's settings file, ~/.config/benchscope/benchscope.ini.
class Settings : public QSettings {
public:
    Settings();
};

} // namespace benchscope
