// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "app/RemoteControl.h"
#include "app/Workbench.h"
#include "camera/DeviceListing.h"
#include "camera/DeviceMonitor.h"
#include "version.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

void setupApplication()
{
    QCoreApplication::setApplicationName(QStringLiteral("benchscope"));
    QCoreApplication::setApplicationVersion(QString::fromLatin1(benchscope::kVersion));
    QCoreApplication::setOrganizationDomain(QStringLiteral("hydranix.github.io"));
}

void processArguments(QCommandLineParser &parser, const QCoreApplication &app)
{
    parser.setApplicationDescription(
        QCoreApplication::translate("BenchScope", "Low-latency USB microscope viewer"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({ QStringLiteral("list-devices"),
        QCoreApplication::translate(
            "BenchScope", "List the connected capture devices with their formats and exit.") });
    parser.addOption({ { QStringLiteral("d"), QStringLiteral("device") },
        QCoreApplication::translate("BenchScope", "Open the camera at <path>, e.g. /dev/video2."),
        QCoreApplication::translate("BenchScope", "path") });
    parser.addOption({ QStringLiteral("test-pattern"),
        QCoreApplication::translate(
            "BenchScope", "Show a generated picture instead of a camera.") });
    parser.addOption({ { QStringLiteral("f"), QStringLiteral("fullscreen") },
        QCoreApplication::translate("BenchScope", "Start in full screen.") });
    parser.addOption({ QStringLiteral("trigger"),
        QCoreApplication::translate("BenchScope",
            "Run <action> in the BenchScope that is already open: picture, record, freeze, "
            "timelapse, addToStack, …"),
        QCoreApplication::translate("BenchScope", "action") });
    parser.process(app);
}

bool requestsConsoleOnly(int argc, char *argv[])
{
    constexpr const char *consoleOptions[]
        = { "--list-devices", "--help", "-h", "--help-all", "--version", "-v", "--trigger" };
    for (int i = 1; i < argc; ++i) {
        for (const char *option : consoleOptions) {
            const size_t length = std::strlen(option);
            if (std::strncmp(argv[i], option, length) == 0
                && (argv[i][length] == '\0' || argv[i][length] == '=')) {
                return true;
            }
        }
    }
    return false;
}

int runConsole(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    setupApplication();
    QCommandLineParser parser;
    processArguments(parser, app);
    if (parser.isSet(QStringLiteral("trigger"))) {
        if (benchscope::RemoteControl::send(parser.value(QStringLiteral("trigger")))) {
            return EXIT_SUCCESS;
        }
        std::fputs(
            qPrintable(QCoreApplication::translate("BenchScope", "BenchScope is not running.")
                + QLatin1Char('\n')),
            stderr);
        return EXIT_FAILURE;
    }
    if (!parser.isSet(QStringLiteral("list-devices"))) {
        parser.showHelp(EXIT_FAILURE);
    }

    benchscope::DeviceMonitor monitor;
    if (!monitor.enumerate()) {
        std::fputs(qPrintable(QCoreApplication::translate("BenchScope", "Cannot enumerate devices.")
                       + QLatin1Char('\n')),
            stderr);
        return EXIT_FAILURE;
    }
    const QString listing = benchscope::formatDeviceListing(monitor.devices());
    std::fputs(qPrintable(listing), stdout);
    return EXIT_SUCCESS;
}

int runViewer(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    setupApplication();
    QGuiApplication::setApplicationDisplayName(QStringLiteral("BenchScope"));
    QGuiApplication::setDesktopFileName(QString::fromLatin1(benchscope::kAppId));

    QCommandLineParser parser;
    processArguments(parser, app);

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    benchscope::Workbench workbench(nullptr);
    QQmlApplicationEngine engine;
    engine.setInitialProperties(
        { { QStringLiteral("startFullScreen"), parser.isSet(QStringLiteral("fullscreen")) } });
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("io.github.hydranix.benchscope", "Main");
    workbench.start(
        { parser.value(QStringLiteral("device")), parser.isSet(QStringLiteral("test-pattern")) });

    return QGuiApplication::exec();
}

} // namespace

int main(int argc, char *argv[])
{
    return requestsConsoleOnly(argc, argv) ? runConsole(argc, argv) : runViewer(argc, argv);
}
