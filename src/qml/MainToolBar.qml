// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQml.Models
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

QQC2.ToolBar {
    id: root

    required property bool annotating
    readonly property bool hasPicture: Workbench.camera.frameSize.width > 0

    signal triggered(string action)
    signal settingsRequested
    signal aboutRequested

    contentItem: RowLayout {
        spacing: Kirigami.Units.smallSpacing

        QQC2.ToolButton {
            id: deviceButton

            Layout.maximumWidth: Kirigami.Units.gridUnit * 16
            icon.name: "camera-web"
            text: Workbench.camera.deviceName.length > 0 ? Workbench.camera.deviceName : qsTr("Choose a camera")
            down: deviceMenu.visible || pressed
            onClicked: deviceMenu.popup(deviceButton, 0, deviceButton.height)

            QQC2.Menu {
                id: deviceMenu

                Instantiator {
                    model: Workbench.devices
                    delegate: QQC2.MenuItem {
                        required property string name
                        required property string path

                        text: qsTr("%1 (%2)").arg(name).arg(path)
                        checkable: true
                        checked: Workbench.camera.devicePath === path
                        onTriggered: Workbench.camera.selectDevice(path)
                    }
                    onObjectAdded: (index, object) => deviceMenu.insertItem(index, object as QQC2.MenuItem)
                    onObjectRemoved: (index, object) => deviceMenu.removeItem(object as QQC2.MenuItem)
                }

                QQC2.MenuSeparator {}

                QQC2.MenuItem {
                    text: qsTr("Test pattern")
                    checkable: true
                    checked: Workbench.camera.testPattern
                    onTriggered: Workbench.camera.selectTestPattern()
                }
            }
        }

        QQC2.ComboBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 13
            visible: count > 0
            focusPolicy: Qt.TabFocus
            model: Workbench.camera.modeLabels
            currentIndex: Workbench.camera.modeIndex
            onActivated: index => Workbench.camera.selectMode(index)

            QQC2.ToolTip.visible: hovered && !down
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: qsTr("Picture size, frame rate and format")
        }

        Item {
            Layout.fillWidth: true
        }

        ToolBarButton {
            actionId: "annotate"
            icon.name: "draw-freehand"
            text: qsTr("Draw and measure")
            checkable: true
            checked: root.annotating
            enabled: root.hasPicture
            onClicked: root.triggered(actionId)
        }

        QQC2.ToolSeparator {}

        ToolBarButton {
            actionId: "zoomOut"
            icon.name: "zoom-out"
            text: qsTr("Zoom out")
            enabled: root.hasPicture
            onClicked: root.triggered(actionId)
        }

        ToolBarButton {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 3
            actionId: "zoomFit"
            display: QQC2.AbstractButton.TextOnly
            text: qsTr("%1 %").arg(Math.round(Workbench.view.zoom * 100))
            enabled: root.hasPicture
            QQC2.ToolTip.text: qsTr("Fit to window (%1)").arg(keyText)
            onClicked: root.triggered(actionId)
        }

        ToolBarButton {
            actionId: "zoomIn"
            icon.name: "zoom-in"
            text: qsTr("Zoom in")
            enabled: root.hasPicture
            onClicked: root.triggered(actionId)
        }

        QQC2.ToolSeparator {}

        ToolBarButton {
            actionId: "rotateRight"
            icon.name: "object-rotate-right"
            text: qsTr("Rotate right")
            onClicked: root.triggered(actionId)
        }

        ToolBarButton {
            actionId: "mirror"
            icon.name: "object-flip-horizontal"
            text: qsTr("Mirror horizontally")
            checkable: true
            checked: Workbench.view.mirrored
            onClicked: root.triggered(actionId)
        }

        ToolBarButton {
            actionId: "flip"
            icon.name: "object-flip-vertical"
            text: qsTr("Mirror vertically")
            checkable: true
            checked: Workbench.view.flipped
            onClicked: root.triggered(actionId)
        }

        QQC2.ToolSeparator {}

        ToolBarButton {
            actionId: "freeze"
            icon.name: "media-playback-pause"
            text: qsTr("Freeze the picture")
            checkable: true
            checked: Workbench.camera.frozen
            enabled: root.hasPicture
            onClicked: root.triggered(actionId)
        }

        ToolBarButton {
            actionId: "fullScreen"
            icon.name: "view-fullscreen"
            text: qsTr("Full screen")
            onClicked: root.triggered(actionId)
        }

        QQC2.ToolSeparator {}

        ToolBarButton {
            actionId: "picture"
            icon.name: "camera-photo"
            text: qsTr("Take a picture")
            enabled: root.hasPicture
            onClicked: root.triggered(actionId)
        }

        ToolBarButton {
            readonly property bool active: Workbench.capture.recording

            actionId: "record"
            display: active ? QQC2.AbstractButton.TextBesideIcon : QQC2.AbstractButton.IconOnly
            icon.name: active ? "media-playback-stop" : "media-record"
            icon.color: active ? Kirigami.Theme.textColor : Kirigami.Theme.negativeTextColor
            text: active ? Workbench.capture.recordingTime : qsTr("Record a video")
            enabled: active || Workbench.camera.state === CameraController.Streaming
            QQC2.ToolTip.text: active ? qsTr("Stop recording (%1)").arg(keyText) : qsTr("Record a video (%1)").arg(keyText)
            onClicked: root.triggered(actionId)
        }

        ToolBarButton {
            visible: Workbench.capture.recording
            icon.name: Workbench.capture.paused ? "media-playback-start" : "media-playback-pause"
            text: Workbench.capture.paused ? qsTr("Continue recording") : qsTr("Pause recording")
            onClicked: Workbench.capture.paused = !Workbench.capture.paused
        }

        QQC2.ToolSeparator {}

        ToolBarButton {
            id: menuButton

            icon.name: "application-menu"
            text: qsTr("Menu")
            down: applicationMenu.visible || pressed
            onClicked: applicationMenu.popup(menuButton, menuButton.width - applicationMenu.width, menuButton.height)

            QQC2.Menu {
                id: applicationMenu

                QQC2.MenuItem {
                    icon.name: "folder-open"
                    text: qsTr("Open the Capture Folder")
                    onTriggered: Workbench.capture.openFolder()
                }

                QQC2.MenuSeparator {}

                QQC2.MenuItem {
                    icon.name: "configure"
                    text: qsTr("Settings…")
                    onTriggered: root.settingsRequested()
                }

                QQC2.MenuItem {
                    icon.name: "help-about"
                    text: qsTr("About BenchScope")
                    onTriggered: root.aboutRequested()
                }
            }
        }
    }
}
