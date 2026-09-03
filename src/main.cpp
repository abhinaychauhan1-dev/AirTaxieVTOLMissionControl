#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "MissionController.h"

int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("AirTaxi Operations"));
    QGuiApplication::setOrganizationName(QStringLiteral("AirTaxi"));

    MissionController missionController;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("mission"), &missionController);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/AirTaxi/qml/Main.qml")));

    if (engine.rootObjects().isEmpty())
        return -1;

    return application.exec();
}
