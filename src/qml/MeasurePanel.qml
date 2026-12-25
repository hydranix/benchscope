// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

PanelPage {
    id: root

    readonly property Calibration calibration: Workbench.calibration
    readonly property Guides guides: Workbench.guides
    readonly property Annotations annotations: Workbench.annotations

    title: qsTr("Measure")

    QQC2.Label {
        text: qsTr("Scale")
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.ComboBox {
            Layout.fillWidth: true
            model: root.calibration.names
            currentIndex: root.calibration.currentIndex
            onActivated: index => root.calibration.currentIndex = index

            QQC2.ToolTip.visible: hovered && !down
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: qsTr("Keep one scale for every position of the zoom ring")
        }

        QQC2.ToolButton {
            display: QQC2.AbstractButton.IconOnly
            icon.name: "list-add"
            text: qsTr("Add a scale")
            onClicked: scaleDialog.open()

            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: text
        }

        QQC2.ToolButton {
            display: QQC2.AbstractButton.IconOnly
            icon.name: "list-remove"
            text: qsTr("Remove this scale")
            enabled: root.calibration.names.length > 1 || root.calibration.calibrated
            onClicked: root.calibration.removeCurrent()

            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: text
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Unit")
        }

        QQC2.ComboBox {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 6
            model: root.calibration.unitNames
            currentIndex: root.calibration.unit
            onActivated: index => root.calibration.unit = index
        }
    }

    Kirigami.Separator {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.smallSpacing
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: root.annotations.lineSelected ? Kirigami.Theme.textColor : Kirigami.Theme.disabledTextColor
        text: root.annotations.lineSelected ? qsTr("How long is the selected line in reality?") : qsTr("To set the scale, draw a distance over something of known size, such as a 2.54 mm pin header, and select it.")
    }

    RowLayout {
        Layout.fillWidth: true
        enabled: root.annotations.lineSelected
        spacing: Kirigami.Units.smallSpacing

        QQC2.TextField {
            id: lengthField

            readonly property real realLength: {
                try {
                    return Number.fromLocaleString(Qt.locale(), text);
                } catch (error) {
                    return 0;
                }
            }

            Layout.fillWidth: true
            inputMethodHints: Qt.ImhFormattedNumbersOnly
            placeholderText: root.calibration.unitNames[root.calibration.unit]
            Accessible.name: qsTr("Real length")
            onAccepted: {
                calibrateButton.click();
                root.forceActiveFocus();
            }
        }

        QQC2.Button {
            id: calibrateButton

            enabled: lengthField.realLength > 0
            text: qsTr("Set Scale")
            onClicked: Workbench.calibrate(lengthField.realLength)
        }
    }

    Kirigami.Separator {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.smallSpacing
    }

    QQC2.Switch {
        Layout.fillWidth: true
        text: qsTr("Scale bar")
        checked: root.guides.scaleBar
        onToggled: root.guides.scaleBar = checked
    }

    QQC2.Switch {
        Layout.fillWidth: true
        text: qsTr("Grid")
        checked: root.guides.grid
        onToggled: root.guides.grid = checked
    }

    QQC2.Switch {
        Layout.fillWidth: true
        text: qsTr("Crosshair")
        checked: root.guides.crosshair
        onToggled: root.guides.crosshair = checked
    }

    QQC2.Button {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.smallSpacing
        Layout.bottomMargin: Kirigami.Units.largeSpacing
        icon.name: "edit-copy"
        text: qsTr("Copy Measurements")
        enabled: root.annotations.count > 0
        onClicked: Workbench.copyMeasurements()
    }

    NameDialog {
        id: scaleDialog

        parent: root.QQC2.Overlay.overlay
        title: qsTr("Add Scale")
        subtitle: qsTr("Name it after the zoom position, for example “Ring at 4×”.")
        onNamed: name => root.calibration.add(name)
    }
}
