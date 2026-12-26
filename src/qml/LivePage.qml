// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQml.Models
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Page {
    id: root

    required property bool fullScreen
    // The next click on the picture picks a neutral spot.
    property bool pickingWhite: false
    property string lastPanel: "image"
    // Shows the drawing tools.
    property bool annotating: false

    onAnnotatingChanged: Workbench.annotations.tool = root.annotating ? Annotations.SelectTool : Annotations.NoTool

    signal fullScreenToggled

    readonly property Kirigami.ApplicationWindow window: root.QQC2.ApplicationWindow.window as Kirigami.ApplicationWindow

    function openPage(component: Component, title: string): void {
        root.window.pageStack.pushDialogLayer(component, {}, {
            "title": title,
            "width": Kirigami.Units.gridUnit * 34,
            "height": Kirigami.Units.gridUnit * 36
        });
    }

    function notify(message: string): void {
        root.window.showPassiveNotification(message);
    }

    // Runs an action of the shortcut list.
    function trigger(action: string): void {
        const view = Workbench.view;
        switch (action) {
        case "picture":
            Workbench.capture.takePicture();
            break;
        case "copyPicture":
            Workbench.capture.copyPicture();
            break;
        case "record":
            Workbench.capture.toggleRecording();
            break;
        case "timelapse":
            Workbench.capture.toggleTimelapse();
            break;
        case "freeze":
            Workbench.camera.frozen = !Workbench.camera.frozen;
            break;
        case "fullScreen":
            root.fullScreenToggled();
            break;
        case "zoomIn":
            view.zoomBy(1.25);
            break;
        case "zoomOut":
            view.zoomBy(0.8);
            break;
        case "zoomFit":
            view.fit();
            break;
        case "zoomActual":
            view.showActualSize();
            break;
        case "rotateRight":
            view.rotateRight();
            break;
        case "rotateLeft":
            view.rotateLeft();
            break;
        case "mirror":
            view.mirrored = !view.mirrored;
            break;
        case "flip":
            view.flipped = !view.flipped;
            break;
        case "resetImage":
            Workbench.adjustments.reset();
            break;
        case "annotate":
            root.annotating = !root.annotating;
            break;
        case "measure":
            root.annotating = true;
            Workbench.annotations.tool = Annotations.DistanceTool;
            break;
        case "undo":
            Workbench.annotations.undo();
            break;
        case "redo":
            Workbench.annotations.redo();
            break;
        case "removeSelected":
            Workbench.annotations.removeSelected();
            break;
        case "crosshair":
            Workbench.guides.crosshair = !Workbench.guides.crosshair;
            break;
        case "grid":
            Workbench.guides.grid = !Workbench.guides.grid;
            break;
        case "scaleBar":
            Workbench.guides.scaleBar = !Workbench.guides.scaleBar;
            break;
        case "peaking":
            Workbench.focusAids.peaking = !Workbench.focusAids.peaking;
            break;
        case "focusMeter":
            Workbench.focusAids.metering = !Workbench.focusAids.metering;
            break;
        case "addToStack":
            Workbench.focusAids.addToStack();
            break;
        case "sidePanel":
            if (Workbench.panel.length > 0) {
                root.lastPanel = Workbench.panel;
                Workbench.panel = "";
            } else {
                Workbench.panel = root.lastPanel;
            }
            break;
        }
    }

    padding: 0
    title: Workbench.camera.deviceName

    header: MainToolBar {
        visible: !root.fullScreen
        annotating: root.annotating
        onTriggered: action => root.trigger(action)
        onSettingsRequested: root.openPage(settingsPage, qsTr("Settings"))
        onAboutRequested: root.openPage(aboutPage, qsTr("About BenchScope"))
    }

    Component {
        id: settingsPage

        SettingsPage {}
    }

    Component {
        id: aboutPage

        AboutPage {}
    }

    footer: StatusStrip {
        visible: !root.fullScreen
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        LiveView {
            id: liveView

            Layout.fillWidth: true
            Layout.fillHeight: true
            annotating: root.annotating
            pickingWhite: root.pickingWhite
            onWhitePicked: point => {
                Workbench.balanceWhite(point);
                root.pickingWhite = false;
            }
        }

        SidePanel {
            Layout.fillHeight: true
            visible: !root.fullScreen
            pickingWhite: root.pickingWhite
            onPickWhiteToggled: root.pickingWhite = !root.pickingWhite
        }
    }

    Connections {
        target: Workbench
        function onActionRequested(action: string): void {
            root.trigger(action);
        }

        function onFailed(message: string): void {
            root.notify(message);
        }
    }

    Connections {
        target: Workbench.capture

        function onSaved(fileName: string): void {
            root.notify(qsTr("Saved %1").arg(fileName));
        }

        function onCopied(): void {
            root.notify(qsTr("Copied the picture"));
        }

        function onFailed(message: string): void {
            root.notify(message);
        }
    }

    Connections {
        target: Workbench.focusAids
        function onFailed(message: string): void {
            root.notify(message);
        }
    }

    Connections {
        target: Workbench.reference
        function onFailed(message: string): void {
            root.notify(message);
        }
    }

    Instantiator {
        model: Workbench.shortcuts
        delegate: Shortcut {
            required property string actionId
            required property string keys

            enabled: root.isCurrentPage
            sequence: keys
            onActivated: root.trigger(actionId)
        }
    }

    Shortcut {
        sequence: "Escape"
        enabled: root.isCurrentPage
        onActivated: {
            if (root.pickingWhite) {
                root.pickingWhite = false;
            } else if (liveView.cancelText() || Workbench.annotations.cancel()) {
                return;
            } else if (root.annotating) {
                root.annotating = false;
            } else if (root.fullScreen) {
                root.fullScreenToggled();
            }
        }
    }

    Shortcut {
        sequences: ["Return", "Enter"]
        // Only while drawing: text fields need the key as well.
        enabled: Workbench.annotations.drafting
        onActivated: Workbench.annotations.finish()
    }
}
