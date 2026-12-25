// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// Asks for a name.
Kirigami.PromptDialog {
    id: root

    signal named(string name)

    standardButtons: Kirigami.Dialog.Save | Kirigami.Dialog.Cancel
    onOpened: {
        nameField.clear();
        nameField.forceActiveFocus();
    }
    onAccepted: root.named(nameField.text)

    QQC2.TextField {
        id: nameField

        placeholderText: qsTr("Name")
        onAccepted: root.accept()
    }
}
