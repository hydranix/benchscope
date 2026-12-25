// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import org.kde.kirigami as Kirigami

Kirigami.ApplicationWindow {
    id: root

    property bool startFullScreen: false
    readonly property bool isFullScreen: root.visibility === Window.FullScreen

    function toggleFullScreen(): void {
        root.visibility = root.isFullScreen ? Window.AutomaticVisibility : Window.FullScreen;
    }

    title: "BenchScope"
    width: Kirigami.Units.gridUnit * 72
    height: Kirigami.Units.gridUnit * 44
    minimumWidth: Kirigami.Units.gridUnit * 40
    minimumHeight: Kirigami.Units.gridUnit * 24

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.None
    pageStack.initialPage: LivePage {
        fullScreen: root.isFullScreen
        onFullScreenToggled: root.toggleFullScreen()
    }

    Component.onCompleted: {
        if (root.startFullScreen) {
            root.toggleFullScreen();
        }
    }
}
