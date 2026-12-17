// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "version.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("benchscope"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("BenchScope"));
    QGuiApplication::setApplicationVersion(QString::fromLatin1(benchscope::kVersion));
    QGuiApplication::setOrganizationDomain(QStringLiteral("hydranix.github.io"));
    QGuiApplication::setDesktopFileName(QString::fromLatin1(benchscope::kAppId));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Low-latency USB microscope viewer"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule("io.github.hydranix.benchscope", "Main");

    return QGuiApplication::exec();
}
