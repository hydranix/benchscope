// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// Common frame of the side panels: a title and scrolling content.
ColumnLayout {
    id: root

    property alias title: heading.text
    default property alias content: column.data

    spacing: 0

    Kirigami.Heading {
        id: heading

        Layout.fillWidth: true
        Layout.margins: Kirigami.Units.largeSpacing
        level: 3
    }

    QQC2.ScrollView {
        id: scroll

        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth
        QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

        ColumnLayout {
            id: column

            x: Kirigami.Units.largeSpacing
            width: scroll.availableWidth - Kirigami.Units.largeSpacing * 2
            spacing: Kirigami.Units.smallSpacing
        }
    }
}
