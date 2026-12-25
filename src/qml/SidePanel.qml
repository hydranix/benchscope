// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// The rail of panel buttons with the open panel next to it.
Rectangle {
    id: root

    property bool pickingWhite: false
    readonly property var pages: ({
            "image": imagePage,
            "camera": cameraPage,
            "measure": measurePage,
            "focus": focusPage,
            "compare": comparePage,
            "capture": capturePage
        })

    signal pickWhiteToggled

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window
    color: Kirigami.Theme.backgroundColor
    implicitWidth: row.implicitWidth

    RowLayout {
        id: row

        anchors.fill: parent
        spacing: 0

        Loader {
            Layout.fillHeight: true
            Layout.preferredWidth: Kirigami.Units.gridUnit * 17
            active: Workbench.panel.length > 0
            visible: active
            sourceComponent: root.pages[Workbench.panel] ?? imagePage
        }

        Kirigami.Separator {
            Layout.fillHeight: true
            visible: Workbench.panel.length > 0
        }

        ColumnLayout {
            Layout.fillHeight: true
            spacing: 0

            RailButton {
                panel: "image"
                icon.name: "color-management"
                text: qsTr("Image")
            }

            RailButton {
                panel: "camera"
                icon.name: "configure"
                text: qsTr("Camera")
            }

            RailButton {
                panel: "measure"
                icon.name: "measure"
                text: qsTr("Measure")
            }

            RailButton {
                panel: "focus"
                icon.name: "zoom-select"
                text: qsTr("Focus")
            }

            RailButton {
                panel: "compare"
                icon.name: "view-split-left-right"
                text: qsTr("Compare")
            }

            RailButton {
                panel: "capture"
                icon.name: "folder-pictures"
                text: qsTr("Capture")
            }

            Item {
                Layout.fillHeight: true
            }
        }
    }

    Kirigami.Separator {
        anchors {
            left: parent.left
            top: parent.top
            bottom: parent.bottom
        }
    }

    Component {
        id: imagePage

        ImagePanel {
            pickingWhite: root.pickingWhite
            onPickWhiteToggled: root.pickWhiteToggled()
        }
    }

    Component {
        id: cameraPage

        CameraPanel {}
    }

    Component {
        id: measurePage

        MeasurePanel {}
    }

    Component {
        id: focusPage

        FocusPanel {}
    }

    Component {
        id: comparePage

        ComparePanel {}
    }

    Component {
        id: capturePage

        CapturePanel {}
    }
}
