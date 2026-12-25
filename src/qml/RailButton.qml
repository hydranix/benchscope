// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// One entry of the panel rail. Clicking the open panel closes it.
QQC2.AbstractButton {
    id: root

    required property string panel

    checkable: true
    checked: Workbench.panel === root.panel
    focusPolicy: Qt.TabFocus
    implicitWidth: Kirigami.Units.gridUnit * 4
    implicitHeight: column.implicitHeight + Kirigami.Units.largeSpacing * 2
    onClicked: {
        Workbench.panel = Workbench.panel === root.panel ? "" : root.panel;
        root.checked = Qt.binding(() => Workbench.panel === root.panel);
    }

    background: Rectangle {
        color: {
            if (root.checked) {
                return Qt.alpha(Kirigami.Theme.highlightColor, 0.18);
            }
            return root.hovered ? Qt.alpha(Kirigami.Theme.textColor, 0.06) : "transparent";
        }

        Rectangle {
            anchors {
                top: parent.top
                bottom: parent.bottom
                right: parent.right
            }
            width: Math.round(Kirigami.Units.smallSpacing * 0.75)
            visible: root.checked
            color: Kirigami.Theme.highlightColor
        }

        Rectangle {
            anchors.fill: parent
            visible: root.visualFocus
            color: "transparent"
            border.color: Kirigami.Theme.focusColor
        }
    }

    contentItem: Item {
        Column {
            id: column

            anchors.centerIn: parent
            spacing: Kirigami.Units.smallSpacing

            Kirigami.Icon {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Kirigami.Units.iconSizes.smallMedium
                height: width
                source: root.icon.name
            }

            QQC2.Label {
                anchors.horizontalCenter: parent.horizontalCenter
                font: Kirigami.Theme.smallFont
                text: root.text
            }
        }
    }
}
