// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// The floating drawing tools.
Rectangle {
    id: root

    readonly property Annotations annotations: Workbench.annotations
    readonly property list<string> colors: ["#ff5252", "#ffb300", "#ffee58", "#66e07a", "#4fc3f7", "#e07bff", "#ffffff", "#1b1d1f"]

    component PaletteButton: QQC2.ToolButton {
        property string hint: text

        display: QQC2.AbstractButton.IconOnly
        focusPolicy: Qt.NoFocus
        icon.width: Kirigami.Units.iconSizes.smallMedium
        icon.height: Kirigami.Units.iconSizes.smallMedium

        QQC2.ToolTip.visible: hovered && !down
        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        QQC2.ToolTip.text: hint
        Accessible.name: hint
    }

    component ToolChoice: PaletteButton {
        required property int tool

        checkable: true
        checked: root.annotations.tool === tool
        onClicked: {
            root.annotations.tool = tool;
            checked = Qt.binding(() => root.annotations.tool === tool);
        }
    }

    implicitWidth: grid.implicitWidth + Kirigami.Units.smallSpacing * 2
    implicitHeight: grid.implicitHeight + Kirigami.Units.smallSpacing * 2
    radius: Kirigami.Units.cornerRadius * 1.5
    color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.94)
    border.color: Qt.alpha(Kirigami.Theme.textColor, 0.15)

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window

    // Clicks between the buttons must not draw.
    MouseArea {
        anchors.fill: parent
    }

    GridLayout {
        id: grid

        anchors.centerIn: parent
        columns: 2
        rowSpacing: 0
        columnSpacing: 0

        ToolChoice {
            tool: Annotations.SelectTool
            icon.name: "edit-select"
            text: qsTr("Select and move")
        }

        ToolChoice {
            tool: Annotations.PenTool
            icon.name: "draw-freehand"
            text: qsTr("Freehand")
        }

        ToolChoice {
            tool: Annotations.ArrowTool
            icon.name: "draw-arrow"
            text: qsTr("Arrow")
        }

        ToolChoice {
            tool: Annotations.LineTool
            icon.name: "draw-line"
            text: qsTr("Line")
        }

        ToolChoice {
            tool: Annotations.RectangleTool
            icon.name: "draw-rectangle"
            text: qsTr("Rectangle")
        }

        ToolChoice {
            tool: Annotations.EllipseTool
            icon.name: "draw-ellipse"
            text: qsTr("Ellipse")
        }

        ToolChoice {
            tool: Annotations.TextTool
            icon.name: "draw-text"
            text: qsTr("Text")
        }

        ToolChoice {
            tool: Annotations.MarkerTool
            icon.name: "draw-number"
            text: qsTr("Numbered marker")
        }

        Kirigami.Separator {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
        }

        ToolChoice {
            tool: Annotations.DistanceTool
            icon.name: "measure"
            text: qsTr("Distance")
        }

        ToolChoice {
            tool: Annotations.CircleTool
            Layout.fillHeight: true
            Layout.fillWidth: true
            display: QQC2.AbstractButton.TextOnly
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.4
            text: "⌀"
            hint: qsTr("Diameter: drag from rim to rim")
        }

        ToolChoice {
            tool: Annotations.AngleTool
            Layout.fillHeight: true
            Layout.fillWidth: true
            display: QQC2.AbstractButton.TextOnly
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.4
            text: "∠"
            hint: qsTr("Angle: click three points")
        }

        ToolChoice {
            tool: Annotations.AreaTool
            icon.name: "draw-polygon"
            text: qsTr("Area: click the corners, double-click to finish")
        }

        Kirigami.Separator {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
        }

        Repeater {
            model: root.colors

            QQC2.AbstractButton {
                id: swatch

                required property string modelData
                readonly property bool current: Qt.colorEqual(root.annotations.color, modelData)

                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: Kirigami.Units.smallSpacing / 2
                Layout.bottomMargin: Kirigami.Units.smallSpacing / 2
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: implicitWidth
                focusPolicy: Qt.NoFocus
                Accessible.name: qsTr("Color %1").arg(modelData)
                onClicked: root.annotations.color = modelData

                contentItem: Rectangle {
                    radius: width / 2
                    color: swatch.modelData
                    border.width: swatch.current ? 3 : 1
                    border.color: swatch.current ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.4)
                }
            }
        }

        QQC2.Slider {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            from: 1
            to: 8
            value: root.annotations.lineWidth
            focusPolicy: Qt.NoFocus
            Accessible.name: qsTr("Line width")
            onMoved: root.annotations.lineWidth = Math.round(value)

            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: qsTr("Line width")
        }

        Kirigami.Separator {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
        }

        PaletteButton {
            icon.name: "edit-undo"
            text: qsTr("Undo")
            enabled: root.annotations.canUndo
            onClicked: root.annotations.undo()
        }

        PaletteButton {
            icon.name: "edit-redo"
            text: qsTr("Redo")
            enabled: root.annotations.canRedo
            onClicked: root.annotations.redo()
        }

        PaletteButton {
            icon.name: root.annotations.shown ? "view-visible" : "view-hidden"
            text: root.annotations.shown ? qsTr("Hide the drawings") : qsTr("Show the drawings")
            onClicked: root.annotations.shown = !root.annotations.shown
        }

        PaletteButton {
            icon.name: "edit-delete"
            text: root.annotations.hasSelection ? qsTr("Delete the selected drawing") : qsTr("Delete all drawings")
            enabled: root.annotations.count > 0
            onClicked: {
                if (root.annotations.hasSelection) {
                    root.annotations.removeSelected();
                } else {
                    root.annotations.clear();
                }
            }
        }
    }
}
