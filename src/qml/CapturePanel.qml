// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

PanelPage {
    id: root

    readonly property CaptureController capture: Workbench.capture

    title: qsTr("Capture")

    QQC2.Label {
        text: qsTr("Job")
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.TextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Ticket or board, optional")
            text: root.capture.job
            onEditingFinished: root.capture.job = text
            onAccepted: root.forceActiveFocus()

            QQC2.ToolTip.visible: hovered && !activeFocus
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: qsTr("Every job gets its own folder")
        }

        QQC2.ToolButton {
            display: QQC2.AbstractButton.IconOnly
            icon.name: "folder-open"
            text: qsTr("Open the folder")
            onClicked: root.capture.openFolder()

            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: text
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Pictures")
        }

        QQC2.ComboBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 10
            model: [qsTr("PNG"), qsTr("JPEG"), qsTr("Camera original")]
            currentIndex: root.capture.pictureFormat
            onActivated: index => root.capture.pictureFormat = index
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Video")
        }

        QQC2.ComboBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 10
            enabled: !root.capture.recording
            model: [qsTr("Camera original"), qsTr("As shown")]
            currentIndex: root.capture.recordsAsShown ? 1 : 0
            onActivated: index => root.capture.recordsAsShown = index === 1

            QQC2.ToolTip.visible: hovered && !down
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: qsTr("The original costs no quality and almost no processor time. “As shown” includes adjustments and drawings.")
        }
    }

    QQC2.Switch {
        Layout.fillWidth: true
        text: qsTr("Include drawings and guides")
        checked: root.capture.includesOverlays
        onToggled: root.capture.includesOverlays = checked
    }

    Kirigami.Separator {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.smallSpacing
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Time lapse")
        }

        QQC2.ComboBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 10
            enabled: !root.capture.timelapseRunning
            model: [qsTr("Video"), qsTr("Pictures")]
            currentIndex: root.capture.timelapseAsVideo ? 0 : 1
            Accessible.name: qsTr("Time lapse output")
            onActivated: index => root.capture.timelapseAsVideo = index === 0
        }
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: Kirigami.Units.smallSpacing
        rowSpacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("One picture every")
        }

        QQC2.SpinBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 7
            from: 1
            to: 3600
            value: root.capture.timelapseInterval
            textFromValue: value => qsTr("%1 s").arg(value)
            valueFromText: text => parseInt(text)
            onValueModified: root.capture.timelapseInterval = value
        }

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Stop after")
        }

        QQC2.SpinBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 7
            from: 0
            to: 100000
            stepSize: 10
            value: root.capture.timelapseLimit
            textFromValue: value => value === 0 ? qsTr("Never") : value.toString()
            valueFromText: text => parseInt(text) || 0
            onValueModified: root.capture.timelapseLimit = value
        }
    }

    QQC2.Button {
        Layout.fillWidth: true
        icon.name: root.capture.timelapseRunning ? "media-playback-stop" : "chronometer"
        text: root.capture.timelapseRunning ? qsTr("Stop after %1 Pictures").arg(root.capture.timelapseTaken) : qsTr("Start Time Lapse")
        enabled: root.capture.timelapseRunning || Workbench.camera.state === CameraController.Streaming
        onClicked: root.capture.toggleTimelapse()
    }

    Kirigami.Separator {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.smallSpacing
    }

    QQC2.Label {
        Layout.fillWidth: true
        visible: root.capture.gallery.count === 0
        wrapMode: Text.WordWrap
        color: Kirigami.Theme.disabledTextColor
        text: qsTr("Pictures and videos of this job appear here.")
    }

    GridLayout {
        Layout.fillWidth: true
        Layout.bottomMargin: Kirigami.Units.largeSpacing
        columns: 2
        columnSpacing: Kirigami.Units.smallSpacing
        rowSpacing: Kirigami.Units.smallSpacing
        uniformCellWidths: true

        Repeater {
            model: root.capture.gallery

            QQC2.AbstractButton {
                id: tile

                required property int index
                required property url url
                required property string name
                required property bool video

                Layout.fillWidth: true
                Layout.preferredHeight: width * 0.62
                Accessible.name: name
                onClicked: Qt.openUrlExternally(tile.url)

                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                QQC2.ToolTip.text: name

                background: Rectangle {
                    radius: Kirigami.Units.cornerRadius
                    color: "#16181a"
                    border.color: tile.hovered || tile.visualFocus ? Kirigami.Theme.highlightColor : "transparent"
                }

                contentItem: Item {
                    Image {
                        anchors.fill: parent
                        visible: !tile.video
                        source: tile.video ? "" : tile.url
                        sourceSize.width: 320
                        fillMode: Image.PreserveAspectFit
                        asynchronous: true
                    }

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: Kirigami.Units.iconSizes.medium
                        height: width
                        visible: tile.video
                        source: "video-x-generic"
                    }

                    QQC2.ToolButton {
                        anchors {
                            top: parent.top
                            right: parent.right
                        }
                        visible: tile.hovered || hovered
                        display: QQC2.AbstractButton.IconOnly
                        icon.name: "edit-delete"
                        icon.color: "white"
                        text: qsTr("Move to the trash")
                        onClicked: root.capture.gallery.remove(tile.index)

                        background: Rectangle {
                            radius: Kirigami.Units.cornerRadius
                            color: "#b0000000"
                        }

                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        QQC2.ToolTip.text: text
                    }
                }
            }
        }
    }
}
