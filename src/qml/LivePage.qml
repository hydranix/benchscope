// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQml.Models
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Page {
    id: root

    required property bool fullScreen
    // The next click on the picture picks a neutral spot.
    property bool pickingWhite: false
    property string lastPanel: "image"

    signal fullScreenToggled

    // Runs an action of the shortcut list.
    function trigger(action: string): void {
        const view = Workbench.view;
        switch (action) {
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
        fullScreen: root.fullScreen
        onTriggered: action => root.trigger(action)
    }

    footer: StatusStrip {
        visible: !root.fullScreen
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        LiveView {
            Layout.fillWidth: true
            Layout.fillHeight: true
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
        enabled: root.fullScreen || root.pickingWhite
        sequence: "Escape"
        onActivated: {
            if (root.pickingWhite) {
                root.pickingWhite = false;
            } else {
                root.fullScreenToggled();
            }
        }
    }
}
