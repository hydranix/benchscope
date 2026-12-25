// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

PanelPage {
    id: root

    readonly property Reference reference: Workbench.reference

    title: qsTr("Compare")

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Kirigami.Theme.disabledTextColor
        text: qsTr("Lays a picture of a good board over the live view.")
    }

    QQC2.Button {
        Layout.fillWidth: true
        icon.name: "camera-photo"
        text: qsTr("Use the Current Picture")
        enabled: Workbench.camera.frameSize.width > 0
        onClicked: Workbench.keepAsReference()
    }

    QQC2.Button {
        Layout.fillWidth: true
        icon.name: "document-open"
        text: qsTr("Open a Picture…")
        onClicked: fileDialog.open()
    }

    ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        visible: root.reference.loaded
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true

            QQC2.Label {
                Layout.fillWidth: true
                text: qsTr("Show as")
            }

            QQC2.ComboBox {
                Layout.preferredWidth: Kirigami.Units.gridUnit * 9
                model: [qsTr("Overlay"), qsTr("Difference"), qsTr("Split"), qsTr("Blinking")]
                currentIndex: root.reference.mode
                onActivated: index => root.reference.mode = index
            }
        }

        SliderRow {
            Layout.fillWidth: true
            visible: root.reference.mode !== Reference.Blink
            label: {
                switch (root.reference.mode) {
                case Reference.Difference:
                    return qsTr("Amplification");
                case Reference.Split:
                    return qsTr("Position");
                default:
                    return qsTr("Opacity");
                }
            }
            standard: 50
            value: Math.round(root.reference.amount * 100)
            onMoved: value => root.reference.amount = value / 100
        }

        Kirigami.Separator {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.smallSpacing
            Layout.bottomMargin: Kirigami.Units.smallSpacing
        }

        QQC2.Button {
            Layout.fillWidth: true
            icon.name: "transform-move"
            text: root.reference.aligning ? qsTr("Aligning…") : qsTr("Align Automatically")
            enabled: !root.reference.aligning && Workbench.camera.frameSize.width > 0
            onClicked: Workbench.alignReference()
        }

        SliderRow {
            Layout.fillWidth: true
            label: qsTr("Horizontal shift")
            from: -50
            to: 50
            stepSize: 0.1
            value: root.reference.offsetX
            valueText: qsTr("%1 %").arg(value.toFixed(1))
            onMoved: value => root.reference.offsetX = value
        }

        SliderRow {
            Layout.fillWidth: true
            label: qsTr("Vertical shift")
            from: -50
            to: 50
            stepSize: 0.1
            value: root.reference.offsetY
            valueText: qsTr("%1 %").arg(value.toFixed(1))
            onMoved: value => root.reference.offsetY = value
        }

        SliderRow {
            Layout.fillWidth: true
            label: qsTr("Size")
            from: 50
            to: 200
            stepSize: 0.5
            standard: 100
            value: root.reference.zoom
            valueText: qsTr("%1 %").arg(value.toFixed(1))
            onMoved: value => root.reference.zoom = value
        }

        QQC2.Button {
            Layout.fillWidth: true
            icon.name: "edit-reset"
            text: qsTr("Reset the Alignment")
            onClicked: root.reference.resetAlignment()
        }

        QQC2.Button {
            Layout.fillWidth: true
            Layout.bottomMargin: Kirigami.Units.largeSpacing
            icon.name: "edit-delete-remove"
            text: qsTr("Remove the Reference")
            onClicked: root.reference.clear()
        }
    }

    FileDialog {
        id: fileDialog

        title: qsTr("Open a Reference Picture")
        nameFilters: [qsTr("Pictures (*.png *.jpg *.jpeg *.webp *.bmp)")]
        onAccepted: Workbench.loadReference(selectedFile)
    }
}
