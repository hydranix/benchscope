// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/FrameSource.h"

class QImage;

namespace benchscope {

// Draws a circuit board with a moving marker, for trying the application without a camera.
class TestPatternSource : public FrameSource {
    Q_OBJECT

public:
    explicit TestPatternSource(QObject *parent = nullptr);
    ~TestPatternSource() override;

    static QImage board(QSize size);

protected:
    void run() override;
};

} // namespace benchscope
