// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// Shows a key and records a new one after a click. Foot pedals send keys as well.
QQC2.Button {
    id: root

    required property int row
    required property string keyText
    property bool recording: false

    text: {
        if (root.recording) {
            return qsTr("Press a key…");
        }
        return root.keyText.length > 0 ? root.keyText : qsTr("None");
    }
    checked: root.recording
    onClicked: {
        root.recording = true;
        root.forceActiveFocus();
    }
    onActiveFocusChanged: {
        if (!activeFocus) {
            root.recording = false;
        }
    }

    Keys.priority: Keys.BeforeItem
    Keys.onShortcutOverride: event => event.accepted = root.recording
    Keys.onPressed: event => {
        if (!root.recording) {
            return;
        }
        event.accepted = true;
        const modifiers = [Qt.Key_Shift, Qt.Key_Control, Qt.Key_Alt, Qt.Key_Meta, Qt.Key_AltGr];
        if (modifiers.includes(event.key)) {
            return;
        }
        root.recording = false;
        if (event.key === Qt.Key_Escape) {
            return;
        }
        if (event.key === Qt.Key_Backspace) {
            Workbench.shortcuts.clear(root.row);
        } else {
            Workbench.shortcuts.assign(root.row, event.key, event.modifiers);
        }
    }

    QQC2.ToolTip.visible: hovered && !root.recording
    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
    QQC2.ToolTip.text: qsTr("Click, then press a key or the foot pedal. Backspace removes the key.")
}
