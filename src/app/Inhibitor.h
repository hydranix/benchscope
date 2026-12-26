// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QObject>
#include <optional>

namespace benchscope {

// Keeps the desktop from turning off the screen or going to sleep: nobody touches the mouse while
// soldering.
class Inhibitor : public QObject {
    Q_OBJECT

public:
    enum class Target {
        ScreenOff,
        Sleep,
    };

    explicit Inhibitor(Target target, QObject *parent = nullptr);
    ~Inhibitor() override;

    void setActive(bool active);

private:
    void inhibit();
    void release();

    Target m_target;
    bool m_active = false;
    std::optional<uint> m_cookie;
};

} // namespace benchscope
