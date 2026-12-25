// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// A labelled slider that shows its value and can return to the standard value.
ColumnLayout {
    id: root

    required property string label
    property real from: 0
    property real to: 100
    property real stepSize: 1
    property real value: 0
    property real standard: 0
    property string valueText: Math.round(root.value).toString()

    signal moved(real value)

    spacing: 0

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            Layout.fillWidth: true
            elide: Text.ElideRight
            text: root.label
        }

        QQC2.ToolButton {
            implicitWidth: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing
            implicitHeight: implicitWidth
            opacity: root.enabled && root.value !== root.standard ? 1 : 0
            enabled: opacity > 0
            focusPolicy: Qt.NoFocus
            display: QQC2.AbstractButton.IconOnly
            icon.name: "edit-undo"
            icon.width: Kirigami.Units.iconSizes.small
            icon.height: Kirigami.Units.iconSizes.small
            text: qsTr("Reset %1").arg(root.label)
            onClicked: root.moved(root.standard)

            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            QQC2.ToolTip.text: text
        }

        QQC2.Label {
            Layout.minimumWidth: Kirigami.Units.gridUnit * 2
            horizontalAlignment: Text.AlignRight
            color: Kirigami.Theme.disabledTextColor
            font.features: {
                "tnum": 1
            }
            text: root.valueText
        }
    }

    QQC2.Slider {
        Layout.fillWidth: true
        from: root.from
        to: root.to
        // The desktop style draws a tick mark per step, so the steps are applied here.
        stepSize: 0
        value: root.value
        Accessible.name: root.label
        onMoved: root.moved(root.from + Math.round((value - root.from) / root.stepSize) * root.stepSize)
    }
}
