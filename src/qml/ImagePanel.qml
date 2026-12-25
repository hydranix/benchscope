// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

PanelPage {
    id: root

    readonly property Adjustments adjustments: Workbench.adjustments
    property bool pickingWhite: false

    signal pickWhiteToggled

    title: qsTr("Image")

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: Kirigami.Units.gridUnit * 5
        radius: Kirigami.Units.cornerRadius
        color: "#16181a"

        HistogramItem {
            anchors.fill: parent
            anchors.margins: Kirigami.Units.smallSpacing
            camera: Workbench.camera
            adjustments: root.adjustments
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        spacing: Kirigami.Units.smallSpacing

        QQC2.ComboBox {
            id: presetBox

            Layout.fillWidth: true
            model: root.adjustments.presetNames
            currentIndex: -1
            displayText: currentIndex < 0 ? qsTr("Presets") : currentText
            onActivated: index => root.adjustments.applyPreset(textAt(index))

            Connections {
                target: root.adjustments
                function onChanged(): void {
                    if (root.adjustments.neutral) {
                        presetBox.currentIndex = -1;
                    }
                }
            }
        }

        QQC2.ToolButton {
            readonly property bool removes: root.adjustments.userPresetNames.includes(presetBox.currentText) && presetBox.currentIndex >= 0

            display: QQC2.AbstractButton.IconOnly
            icon.name: removes ? "edit-delete" : "document-save"
            text: removes ? qsTr("Delete this preset") : qsTr("Save as a preset")
            enabled: removes || !root.adjustments.neutral
            onClicked: {
                if (removes) {
                    root.adjustments.removePreset(presetBox.currentText);
                    presetBox.currentIndex = -1;
                } else {
                    presetDialog.open();
                }
            }

            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: text
        }
    }

    Repeater {
        model: root.adjustments

        SliderRow {
            required property int index
            required property int minimum
            required property int maximum
            required value

            Layout.fillWidth: true
            from: minimum
            to: maximum
            onMoved: value => root.adjustments.setValue(index, Math.round(value))
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Colors")
        }

        QQC2.ComboBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 8
            model: root.adjustments.paletteNames
            currentIndex: root.adjustments.palette
            onActivated: index => root.adjustments.palette = index
        }
    }

    QQC2.Switch {
        Layout.fillWidth: true
        text: qsTr("Negative")
        checked: root.adjustments.inverted
        onToggled: root.adjustments.inverted = checked
    }

    Kirigami.Separator {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.smallSpacing
    }

    QQC2.Button {
        Layout.fillWidth: true
        icon.name: "color-picker"
        text: qsTr("Pick White Point")
        checkable: true
        checked: root.pickingWhite
        onClicked: root.pickWhiteToggled()
    }

    QQC2.Button {
        Layout.fillWidth: true
        icon.name: "view-visible"
        text: qsTr("Hold to See the Original")
        enabled: !root.adjustments.neutral
        onPressedChanged: root.adjustments.bypassed = pressed
    }

    QQC2.Button {
        Layout.fillWidth: true
        Layout.bottomMargin: Kirigami.Units.largeSpacing
        icon.name: "edit-reset"
        text: qsTr("Reset All")
        enabled: !root.adjustments.neutral
        onClicked: root.adjustments.reset()
    }

    Kirigami.PromptDialog {
        id: presetDialog

        parent: root.QQC2.Overlay.overlay
        title: qsTr("Save Preset")
        standardButtons: Kirigami.Dialog.Save | Kirigami.Dialog.Cancel
        onOpened: {
            presetName.clear();
            presetName.forceActiveFocus();
        }
        onAccepted: root.adjustments.savePreset(presetName.text)

        QQC2.TextField {
            id: presetName

            placeholderText: qsTr("Name")
            onAccepted: presetDialog.accept()
        }
    }
}
