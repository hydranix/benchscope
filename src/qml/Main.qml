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
    width: Workbench.windowSize.width > 0 ? Workbench.windowSize.width : Kirigami.Units.gridUnit * 72
    height: Workbench.windowSize.height > 0 ? Workbench.windowSize.height : Kirigami.Units.gridUnit * 44
    minimumWidth: Kirigami.Units.gridUnit * 40
    minimumHeight: Kirigami.Units.gridUnit * 24

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.None
    pageStack.initialPage: LivePage {
        fullScreen: root.isFullScreen
        onFullScreenToggled: root.toggleFullScreen()
    }

    onClosing: {
        if (root.visibility === Window.Windowed) {
            Workbench.windowSize = Qt.size(root.width, root.height);
        }
    }

    Component.onCompleted: {
        if (root.startFullScreen) {
            root.toggleFullScreen();
        }
    }
}
