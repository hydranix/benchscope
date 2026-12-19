// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.ApplicationWindow {
    id: root

    title: Qt.application.displayName
    width: Kirigami.Units.gridUnit * 64
    height: Kirigami.Units.gridUnit * 40
    minimumWidth: Kirigami.Units.gridUnit * 30
    minimumHeight: Kirigami.Units.gridUnit * 20

    pageStack.initialPage: Kirigami.Page {
        title: qsTr("Live View")
        padding: 0

        Rectangle {
            anchors.fill: parent
            color: "black"

            Kirigami.PlaceholderMessage {
                anchors.centerIn: parent
                width: parent.width - Kirigami.Units.gridUnit * 4
                icon.name: "camera-web"
                text: qsTr("No microscope connected")
                explanation: qsTr("Plug in a USB microscope to begin.")
            }
        }
    }
}
