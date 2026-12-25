// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// An icon button whose tooltip names the action and its key.
QQC2.ToolButton {
    id: root

    property string actionId
    property string keyText: Workbench.shortcuts.keyText(root.actionId)

    display: QQC2.AbstractButton.IconOnly
    focusPolicy: Qt.TabFocus

    QQC2.ToolTip.visible: root.hovered && !root.down
    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
    QQC2.ToolTip.text: root.keyText.length > 0 ? qsTr("%1 (%2)").arg(root.text).arg(root.keyText) : root.text

    Connections {
        target: Workbench.shortcuts
        function onKeysChanged(): void {
            root.keyText = Workbench.shortcuts.keyText(root.actionId);
        }
    }
}
