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

    property bool annotating: false
    property bool pickingWhite: false
    readonly property bool drawing: root.annotations.tool !== Annotations.NoTool && !root.pickingWhite
    readonly property Annotations annotations: Workbench.annotations

    signal whitePicked(point position)

    // Closes the text entry. Returns false when it was not open.
    function cancelText(): bool {
        const wasOpen = textEntry.visible;
        if (wasOpen) {
            root.forceActiveFocus();
        }
        return wasOpen;
    }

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
        focusAids: Workbench.focusAids
        reference: Workbench.reference
        opacity: root.streaming || root.camera.frozen ? 1 : 0.25

        Behavior on opacity {
            NumberAnimation {
                duration: Kirigami.Units.shortDuration
            }
        }
    }

    OverlayItem {
        id: overlay

        anchors.fill: parent
        view: root.view
        annotations: root.annotations
        calibration: Workbench.calibration
        guides: Workbench.guides
    }

    HoverHandler {
        enabled: !root.drawing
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
        acceptedButtons: root.drawing ? Qt.MiddleButton : Qt.LeftButton | Qt.MiddleButton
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
        enabled: !root.pickingWhite && !root.drawing
        onDoubleTapped: {
            if (root.view.fitted) {
                root.view.showActualSize();
            } else {
                root.view.fit();
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.drawing
        visible: enabled
        hoverEnabled: true
        preventStealing: true
        cursorShape: root.annotations.tool === Annotations.SelectTool ? Qt.ArrowCursor : Qt.CrossCursor
        onPressed: mouse => {
            // Leaves any text field, so the keys work as shortcuts again.
            root.forceActiveFocus();
            overlay.press(Qt.point(mouse.x, mouse.y));
        }
        onPositionChanged: mouse => {
            const position = Qt.point(mouse.x, mouse.y);
            if (pressed) {
                overlay.drag(position, (mouse.modifiers & Qt.ShiftModifier) !== 0);
            } else {
                overlay.hover(position);
            }
        }
        onReleased: overlay.release()
        onDoubleClicked: root.annotations.finish()
    }

    FocusMeter {
        anchors {
            bottom: parent.bottom
            horizontalCenter: parent.horizontalCenter
            bottomMargin: Kirigami.Units.gridUnit
        }
        visible: Workbench.focusAids.metering && root.streaming
    }

    // A short flash confirms a picture.
    Rectangle {
        id: flash

        anchors.fill: parent
        color: "white"
        opacity: 0

        NumberAnimation on opacity {
            id: flashAnimation

            running: false
            from: 0.5
            to: 0
            duration: Kirigami.Units.longDuration
        }

        Connections {
            target: Workbench.capture
            function onPictureTaken(): void {
                flashAnimation.restart();
            }
        }
    }

    ToolPalette {
        anchors {
            left: parent.left
            verticalCenter: parent.verticalCenter
            leftMargin: Kirigami.Units.largeSpacing
        }
        visible: root.annotating
    }

    Connections {
        target: root.annotations
        function onTextRequested(point: point): void {
            textEntry.imagePoint = point;
            const position = root.view.toView(point);
            textEntry.x = Math.min(position.x, root.width - textEntry.width);
            textEntry.y = Math.min(position.y, root.height - textEntry.height);
            textEntry.clear();
            textEntry.visible = true;
            textEntry.forceActiveFocus();
        }
    }

    QQC2.TextField {
        id: textEntry

        property point imagePoint

        width: Kirigami.Units.gridUnit * 14
        visible: false
        placeholderText: qsTr("Text")
        onAccepted: {
            root.annotations.addText(textEntry.imagePoint, textEntry.text);
            root.forceActiveFocus();
        }
        onActiveFocusChanged: {
            if (!activeFocus) {
                visible = false;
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
