// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

PanelPage {
    id: root

    readonly property ControlListModel controls: Workbench.controls

    title: qsTr("Camera")

    QQC2.Label {
        Layout.fillWidth: true
        visible: root.controls.count === 0
        wrapMode: Text.WordWrap
        color: Kirigami.Theme.disabledTextColor
        text: Workbench.camera.devicePath.length > 0 ? qsTr("This camera has no settings of its own, which is common for microscopes. The Image panel works with every camera.") : qsTr("The settings built into the camera appear here once one is connected.")
    }

    Repeater {
        model: root.controls

        ControlRow {
            Layout.fillWidth: true
        }
    }

    QQC2.Button {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.largeSpacing
        Layout.bottomMargin: Kirigami.Units.largeSpacing
        visible: root.controls.count > 0
        icon.name: "edit-reset"
        text: qsTr("Reset All")
        onClicked: root.controls.resetAll()
    }
}
