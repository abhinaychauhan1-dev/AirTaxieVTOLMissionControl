/**
 * @file     : main.cpp
 * @brief    : Composes the mission domain object and starts the Qt Quick GUI.
 * @details  : Defines the standalone process entry point for the AirTaxi
 * eVTOL Ground Control Station. Constructs the MissionController, injects it
 * into the QML engine as the "mission" context property, loads the root
 * Main.qml scene, and owns the GUI event loop.
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "MissionController.h"

/**
 * @brief Initializes the AirTaxi console and runs the Qt GUI event loop.
 * @param[in] argc Number of process command-line arguments.
 * @param[in] argv Array of mutable argument strings supplied by the runtime.
 * @return -1 if the root QML scene fails to load; otherwise the event loop's
 * exit code once the application window is closed.
 */
int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("AirTaxi Operations"));
    QGuiApplication::setOrganizationName(QStringLiteral("AirTaxi"));

    // MissionController must outlive the QML engine; both are stack-scoped to main().
    MissionController missionController;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("mission"), &missionController);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/AirTaxi/qml/Main.qml")));

    if (engine.rootObjects().isEmpty())
        return -1;

    return application.exec();
}
