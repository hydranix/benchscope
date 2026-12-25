// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

QQC2.Control {
    id: root

    readonly property CameraController camera: Workbench.camera
    readonly property bool streaming: root.camera.state === CameraController.Streaming

    padding: Kirigami.Units.smallSpacing

    background: Rectangle {
        color: Kirigami.Theme.backgroundColor

        Kirigami.Separator {
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
            }
        }
    }

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        Rectangle {
            Layout.leftMargin: Kirigami.Units.smallSpacing
            implicitWidth: Kirigami.Units.smallSpacing * 2
            implicitHeight: implicitWidth
            radius: implicitWidth / 2
            color: {
                if (root.camera.frozen) {
                    return Kirigami.Theme.neutralTextColor;
                }
                return root.streaming ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.disabledTextColor;
            }
        }

        QQC2.Label {
            text: {
                switch (root.camera.state) {
                case CameraController.Starting:
                    return qsTr("Starting…");
                case CameraController.Streaming:
                    return root.camera.frozen ? qsTr("Frozen") : qsTr("Live");
                case CameraController.Disconnected:
                    return qsTr("Disconnected");
                case CameraController.Failed:
                    return qsTr("Not available");
                default:
                    return qsTr("No camera");
                }
            }
        }

        QQC2.Label {
            visible: root.streaming
            color: Kirigami.Theme.disabledTextColor
            text: qsTr("%1 × %2").arg(root.camera.frameSize.width).arg(root.camera.frameSize.height)
        }

        QQC2.Label {
            visible: root.streaming
            color: Kirigami.Theme.disabledTextColor
            text: qsTr("%1 fps").arg(root.camera.framesPerSecond.toFixed(1))
        }

        QQC2.Label {
            id: latencyLabel

            visible: root.streaming && root.camera.latency > 0
            color: Kirigami.Theme.disabledTextColor
            text: qsTr("%1 ms").arg(root.camera.latency.toFixed(1))

            HoverHandler {
                id: latencyHover
            }

            QQC2.ToolTip.visible: latencyHover.hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: qsTr("Time from the camera's picture to the screen. Decoding takes %1 ms, %2 frames were skipped.").arg(root.camera.decodeTime.toFixed(1)).arg(root.camera.droppedFrames)
        }

        Item {
            Layout.fillWidth: true
        }

        QQC2.Label {
            visible: Workbench.capture.timelapseRunning
            text: qsTr("Time lapse: %1 pictures").arg(Workbench.capture.timelapseTaken)
        }

        Rectangle {
            visible: Workbench.capture.recording
            implicitWidth: Kirigami.Units.smallSpacing * 2
            implicitHeight: implicitWidth
            radius: implicitWidth / 2
            color: Workbench.capture.paused ? Kirigami.Theme.disabledTextColor : Kirigami.Theme.negativeTextColor
        }

        QQC2.Label {
            Layout.rightMargin: Kirigami.Units.smallSpacing
            visible: Workbench.capture.recording
            text: Workbench.capture.paused ? qsTr("Paused at %1").arg(Workbench.capture.recordingTime) : qsTr("%1, %2").arg(Workbench.capture.recordingTime).arg(Workbench.capture.recordingSize)
        }
    }
}
