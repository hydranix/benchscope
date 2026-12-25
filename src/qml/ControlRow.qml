// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// One setting of the camera, shown as the widget that suits its type.
ColumnLayout {
    id: root

    required property int index
    required property string label
    required property int type
    required property real minimum
    required property real maximum
    required property real step
    required property real standard
    required property real value
    required property bool available
    required property list<string> options
    required property int optionIndex

    readonly property ControlListModel controls: Workbench.controls

    enabled: root.available

    SliderRow {
        Layout.fillWidth: true
        visible: root.type === ControlListModel.Integer
        label: root.label
        from: root.minimum
        to: root.maximum
        stepSize: root.step
        standard: root.standard
        value: root.value
        onMoved: value => root.controls.setValue(root.index, value)
    }

    QQC2.Switch {
        Layout.fillWidth: true
        visible: root.type === ControlListModel.Boolean
        text: root.label
        checked: root.value !== 0
        onToggled: root.controls.setValue(root.index, checked ? 1 : 0)
    }

    QQC2.Label {
        Layout.fillWidth: true
        visible: root.type === ControlListModel.Menu
        elide: Text.ElideRight
        text: root.label
    }

    QQC2.ComboBox {
        Layout.fillWidth: true
        Layout.bottomMargin: Kirigami.Units.smallSpacing
        visible: root.type === ControlListModel.Menu
        model: root.options
        currentIndex: root.optionIndex
        Accessible.name: root.label
        onActivated: index => root.controls.selectOption(root.index, index)
    }

    QQC2.Button {
        Layout.fillWidth: true
        visible: root.type === ControlListModel.Button
        text: root.label
        onClicked: root.controls.press(root.index)
    }
}
