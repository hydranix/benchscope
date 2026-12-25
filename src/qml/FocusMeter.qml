// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// Shows how close the picture is to the sharpest one seen. Click it to start over.
QQC2.AbstractButton {
    id: root

    readonly property real level: Workbench.focusAids.level
    readonly property bool inFocus: root.level > 0.95

    padding: Kirigami.Units.largeSpacing
    focusPolicy: Qt.NoFocus
    Accessible.name: qsTr("Focus meter")
    onClicked: Workbench.focusAids.resetMeter()

    QQC2.ToolTip.visible: hovered
    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
    QQC2.ToolTip.text: qsTr("Turn the focus ring past the sharpest point, then back until the bar is full. Click to start over.")

    background: Rectangle {
        radius: Kirigami.Units.cornerRadius
        color: Qt.alpha("#101214", 0.85)
    }

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        QQC2.Label {
            color: "white"
            text: qsTr("Focus")
        }

        Rectangle {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 14
            Layout.preferredHeight: Kirigami.Units.gridUnit * 0.6
            radius: height / 2
            color: Qt.alpha("white", 0.18)

            Rectangle {
                width: Math.max(height, parent.width * Math.min(1, root.level))
                height: parent.height
                radius: height / 2
                color: root.inFocus ? "#4cd07d" : "#f0b13c"
            }
        }

        QQC2.Label {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 2.5
            horizontalAlignment: Text.AlignRight
            color: "white"
            text: qsTr("%1 %").arg(Math.round(root.level * 100))
        }
    }
}
