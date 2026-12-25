// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include <QObject>
#include <optional>

namespace benchscope {

// Keeps the screen from turning off: nobody touches the mouse while soldering.
class ScreenKeeper : public QObject {
    Q_OBJECT

public:
    explicit ScreenKeeper(QObject *parent = nullptr);
    ~ScreenKeeper() override;

    void setActive(bool active);

private:
    void inhibit();
    void release();

    bool m_active = false;
    std::optional<uint> m_cookie;
};

} // namespace benchscope
