// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
#include "version.h"

#include <QTest>
#include <QVersionNumber>

class SmokeTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void versionIsSemver()
    {
        const auto v = QVersionNumber::fromString(QString::fromLatin1(benchscope::kVersion));
        QCOMPARE(v.segmentCount(), 3);
    }
};

QTEST_GUILESS_MAIN(SmokeTest)
#include "tst_smoke.moc"
