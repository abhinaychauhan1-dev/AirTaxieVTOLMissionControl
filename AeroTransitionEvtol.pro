QT += quick qml

CONFIG += c++17
CONFIG -= app_bundle

SOURCES += \
    src/main.cpp \
    src/MissionController.cpp

HEADERS += \
    src/MissionController.h

RESOURCES += qml.qrc

TARGET = AeroTransitionEvtol
