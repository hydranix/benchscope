// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Rectangle {
    id: root

    readonly property CameraController camera: Workbench.camera
    readonly property ViewTransform view: Workbench.view
    readonly property bool streaming: root.camera.state === CameraController.Streaming

    property bool pickingWhite: false

    signal whitePicked(point position)

    // Neutral and dark in every color scheme, so colors on the board are judged fairly.
    color: "#121314"
    clip: true

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Complementary

    VideoItem {
        id: video

        anchors.fill: parent
        camera: root.camera
        view: root.view
        adjustments: Workbench.adjustments
        opacity: root.streaming || root.camera.frozen ? 1 : 0.25

        Behavior on opacity {
            NumberAnimation {
                duration: Kirigami.Units.shortDuration
            }
        }
    }

    HoverHandler {
        cursorShape: {
            if (root.pickingWhite) {
                return Qt.CrossCursor;
            }
            if (!root.view.pannable) {
                return Qt.ArrowCursor;
            }
            return panHandler.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor;
        }
    }

    WheelHandler {
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => root.view.zoomBy(Math.pow(1.0015, event.angleDelta.y), Qt.point(event.x, event.y))
    }

    DragHandler {
        id: panHandler

        target: null
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        xAxis.onActiveValueChanged: delta => root.view.panBy(delta, 0)
        yAxis.onActiveValueChanged: delta => root.view.panBy(0, delta)
    }

    PinchHandler {
        id: pinchHandler

        target: null
        onScaleChanged: delta => root.view.zoomBy(delta, pinchHandler.centroid.position)
    }

    TapHandler {
        enabled: root.pickingWhite
        gesturePolicy: TapHandler.ReleaseWithinBounds
        onTapped: eventPoint => root.whitePicked(eventPoint.position)
    }

    TapHandler {
        enabled: !root.pickingWhite
        onDoubleTapped: {
            if (root.view.fitted) {
                root.view.showActualSize();
            } else {
                root.view.fit();
            }
        }
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: Math.min(parent.width - Kirigami.Units.gridUnit * 4, Kirigami.Units.gridUnit * 26)
        visible: !root.streaming && root.camera.state !== CameraController.Starting
        icon.name: root.camera.state === CameraController.Failed ? "dialog-warning" : "camera-web"
        text: {
            switch (root.camera.state) {
            case CameraController.Failed:
                return qsTr("Cannot show the camera");
            case CameraController.Disconnected:
                return qsTr("Camera disconnected");
            default:
                return qsTr("No microscope connected");
            }
        }
        explanation: {
            switch (root.camera.state) {
            case CameraController.Failed:
                return root.camera.errorText;
            case CameraController.Disconnected:
                return qsTr("The picture returns as soon as %1 is plugged in again.").arg(root.camera.deviceName);
            default:
                return qsTr("Plug in a USB microscope and it opens by itself, or choose a camera from the toolbar.");
            }
        }
        helpfulAction: root.camera.state === CameraController.Failed ? retryAction : patternAction
    }

    Kirigami.Action {
        id: retryAction

        icon.name: "view-refresh"
        text: qsTr("Try Again")
        onTriggered: root.camera.retry()
    }

    Kirigami.Action {
        id: patternAction

        icon.name: "view-preview"
        text: qsTr("Show Test Pattern")
        onTriggered: root.camera.selectTestPattern()
    }

    QQC2.BusyIndicator {
        anchors.centerIn: parent
        visible: root.camera.state === CameraController.Starting
        running: visible
    }

    QQC2.Label {
        anchors {
            top: parent.top
            horizontalCenter: parent.horizontalCenter
            topMargin: Kirigami.Units.largeSpacing
        }
        visible: text.length > 0
        padding: Kirigami.Units.smallSpacing
        leftPadding: Kirigami.Units.largeSpacing
        rightPadding: Kirigami.Units.largeSpacing
        text: {
            if (root.pickingWhite) {
                return qsTr("Click something that should be white or grey");
            }
            return root.camera.frozen ? qsTr("Frozen") : "";
        }
        background: Rectangle {
            color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.8)
            radius: height / 2
        }
    }
}
