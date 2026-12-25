// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: root

    readonly property CaptureController capture: Workbench.capture

    title: qsTr("Settings")

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.FormLayout {
            Layout.fillWidth: true

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: qsTr("Files")
            }

            RowLayout {
                Kirigami.FormData.label: qsTr("Folder:")
                spacing: Kirigami.Units.smallSpacing

                QQC2.TextField {
                    Layout.fillWidth: true
                    Layout.minimumWidth: Kirigami.Units.gridUnit * 14
                    text: root.capture.folder
                    onEditingFinished: root.capture.folder = text
                }

                QQC2.Button {
                    display: QQC2.AbstractButton.IconOnly
                    icon.name: "folder-open"
                    text: qsTr("Choose a folder")
                    onClicked: folderDialog.open()
                }

                QQC2.Button {
                    display: QQC2.AbstractButton.IconOnly
                    icon.name: "edit-reset"
                    text: qsTr("Use the standard folder")
                    onClicked: root.capture.resetFolder()

                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    QQC2.ToolTip.text: text
                }
            }

            QQC2.TextField {
                Kirigami.FormData.label: qsTr("File names:")
                Layout.fillWidth: true
                text: root.capture.nameTemplate
                onEditingFinished: root.capture.nameTemplate = text
            }

            QQC2.Label {
                Layout.fillWidth: true
                Layout.maximumWidth: Kirigami.Units.gridUnit * 18
                wrapMode: Text.WordWrap
                color: Kirigami.Theme.disabledTextColor
                font: Kirigami.Theme.smallFont
                text: qsTr("{job}, {date}, {time} and {camera} are filled in. Example: %1").arg(root.capture.nameExample)
            }

            RowLayout {
                Kirigami.FormData.label: qsTr("JPEG quality:")

                QQC2.Slider {
                    id: qualitySlider

                    Layout.fillWidth: true
                    from: 50
                    to: 100
                    value: root.capture.jpegQuality
                    Accessible.name: qsTr("JPEG quality")
                    onMoved: root.capture.jpegQuality = Math.round(value)
                }

                QQC2.Label {
                    text: Math.round(qualitySlider.value)
                }
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: qsTr("Behavior")
            }

            QQC2.CheckBox {
                text: qsTr("Keep the screen on while the camera runs")
                checked: Workbench.keepsScreenOn
                onToggled: Workbench.keepsScreenOn = checked
            }

            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: qsTr("Keys and foot pedals")
            }
        }

        Repeater {
            model: Workbench.shortcuts

            RowLayout {
                id: shortcutRow

                required property int index
                required property string label
                required property string keyText
                required property bool customized

                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.gridUnit
                Layout.rightMargin: Kirigami.Units.gridUnit
                spacing: Kirigami.Units.smallSpacing

                QQC2.Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: shortcutRow.label
                }

                QQC2.ToolButton {
                    opacity: shortcutRow.customized ? 1 : 0
                    enabled: shortcutRow.customized
                    display: QQC2.AbstractButton.IconOnly
                    icon.name: "edit-undo"
                    text: qsTr("Use the standard key")
                    onClicked: Workbench.shortcuts.reset(shortcutRow.index)

                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    QQC2.ToolTip.text: text
                }

                ShortcutField {
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 9
                    row: shortcutRow.index
                    keyText: shortcutRow.keyText
                    Accessible.name: shortcutRow.label
                }
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.gridUnit
            wrapMode: Text.WordWrap
            color: Kirigami.Theme.disabledTextColor
            font: Kirigami.Theme.smallFont
            text: qsTr("These keys work while BenchScope has the focus. For keys that always work, add “benchscope --trigger picture” to the shortcuts of your desktop.")
        }
    }

    FolderDialog {
        id: folderDialog

        title: qsTr("Choose a Folder")
        onAccepted: root.capture.setFolderUrl(selectedFolder)
    }
}
