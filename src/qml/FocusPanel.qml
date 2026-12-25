// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

PanelPage {
    id: root

    readonly property FocusController focusAids: Workbench.focusAids

    title: qsTr("Focus")

    QQC2.Switch {
        Layout.fillWidth: true
        text: qsTr("Highlight sharp edges")
        checked: root.focusAids.peaking
        onToggled: root.focusAids.peaking = checked
    }

    RowLayout {
        Layout.fillWidth: true
        enabled: root.focusAids.peaking
        opacity: enabled ? 1 : 0.4
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Color")
        }

        Repeater {
            model: ["#ff3b30", "#ffd60a", "#32d7ff", "#ffffff"]

            QQC2.AbstractButton {
                id: swatch

                required property string modelData
                readonly property bool current: Qt.colorEqual(root.focusAids.peakingColor, modelData)

                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: implicitWidth
                Accessible.name: qsTr("Color %1").arg(modelData)
                onClicked: root.focusAids.peakingColor = modelData

                contentItem: Rectangle {
                    radius: width / 2
                    color: swatch.modelData
                    border.width: swatch.current ? 3 : 1
                    border.color: swatch.current || swatch.visualFocus ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.4)
                }
            }
        }
    }

    SliderRow {
        Layout.fillWidth: true
        enabled: root.focusAids.peaking
        label: qsTr("Sensitivity")
        from: 5
        standard: 60
        value: Math.round(root.focusAids.sensitivity * 100)
        onMoved: value => root.focusAids.sensitivity = value / 100
    }

    Kirigami.Separator {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.smallSpacing
    }

    QQC2.Switch {
        Layout.fillWidth: true
        text: qsTr("Focus meter")
        checked: root.focusAids.metering
        onToggled: root.focusAids.metering = checked
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Kirigami.Theme.disabledTextColor
        text: qsTr("Turn the ring past the sharpest point, then back until the bar is full.")
    }

    Kirigami.Separator {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.smallSpacing
    }

    QQC2.Label {
        text: qsTr("Focus stack")
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Kirigami.Theme.disabledTextColor
        text: qsTr("For parts taller than the sharp zone: focus on the lowest point, add a picture, turn the ring a little, add the next. Merging keeps the sharp parts of each.")
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Button {
            Layout.fillWidth: true
            icon.name: "list-add"
            text: root.focusAids.stackCount === 0 ? qsTr("Add Picture") : qsTr("Add Picture (%1)").arg(root.focusAids.stackCount)
            enabled: !root.focusAids.merging && Workbench.camera.frameSize.width > 0 && root.focusAids.stackCount < 30
            onClicked: root.focusAids.addToStack()
        }

        QQC2.ToolButton {
            display: QQC2.AbstractButton.IconOnly
            icon.name: "edit-clear-all"
            text: qsTr("Remove all pictures from the stack")
            enabled: root.focusAids.stackCount > 0 && !root.focusAids.merging
            onClicked: root.focusAids.clearStack()

            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: text
        }
    }

    QQC2.Button {
        Layout.fillWidth: true
        visible: !root.focusAids.merging
        icon.name: "merge"
        text: qsTr("Merge and Save")
        enabled: root.focusAids.stackCount > 1
        onClicked: root.focusAids.mergeStack()
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.bottomMargin: Kirigami.Units.largeSpacing
        visible: root.focusAids.merging

        QQC2.ProgressBar {
            Layout.fillWidth: true
            value: root.focusAids.progress
        }

        QQC2.Button {
            text: qsTr("Cancel")
            onClicked: root.focusAids.cancelMerge()
        }
    }
}
