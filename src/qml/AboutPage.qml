// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
import QtQuick
import org.kde.kirigami as Kirigami

Kirigami.AboutPage {
    getInvolvedUrl: ""
    donateUrl: ""
    aboutData: ({
            "displayName": "BenchScope",
            "productName": "benchscope",
            "componentName": "benchscope",
            "programLogo": "io.github.hydranix.benchscope",
            "shortDescription": qsTr("Low-latency viewer for USB microscopes"),
            "homepage": "https://github.com/hydranix/benchscope",
            "bugAddress": "https://github.com/hydranix/benchscope/issues",
            "version": Qt.application.version,
            "otherText": "",
            "authors": [
                {
                    "name": "Hydranix",
                    "task": "",
                    "emailAddress": "",
                    "webAddress": "https://github.com/hydranix",
                    "ocsUsername": ""
                }
            ],
            "credits": [],
            "translators": [],
            "licenses": [
                {
                    "name": "GPL-3.0-or-later",
                    "text": qsTr("BenchScope is free software: you can redistribute it and modify it under the terms of the GNU General Public License, version 3 or later, as published by the Free Software Foundation."),
                    "spdx": "GPL-3.0-or-later"
                }
            ],
            "copyrightStatement": "© 2026 Hydranix",
            "desktopFileName": "io.github.hydranix.benchscope"
        })
}
