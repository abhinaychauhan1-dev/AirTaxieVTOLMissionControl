# -----------------------------------------------------------------------------
# @file       : AeroTransitionEvtol.pro
# @brief      : qmake build configuration for the AirTaxi eVTOL GCS prototype.
# @target     : AeroTransitionEvtol
# @qt         : 6.7 or newer (Quick, Qml, Network modules)
# @cpp        : C++17
# @details    : Builds the AeroTransitionEvtol executable: the MissionController
#               domain model, TelemetryReceiver (UDP worker-thread telemetry),
#               FlightDataRecorder (async record/replay engine), and the Qt
#               Quick UI packaged from qml.qrc.
# @author     : Abhinay Chauhan (email: chauhan089306@gmail.com)
# @version    : 1.0.0
#
# Copyright (c) 2026
# All rights reserved.
# -----------------------------------------------------------------------------

# Qt module dependencies: Quick/Qml for the UI, Network for QUdpSocket.
QT += quick qml network

# C++17 required; app_bundle disabled to produce a plain executable on macOS.
CONFIG += c++17
CONFIG -= app_bundle

# NOTE: QtLocation/QtPositioning are intentionally NOT enabled here — they are
# not installed in every Qt kit. See qml/GeoMissionMap.qml's header comment.
SOURCES += \
    src/main.cpp \
    src/MissionController.cpp \
    src/TelemetryReceiver.cpp \
    src/FlightDataRecorder.cpp

HEADERS += \
    src/MissionController.h \
    src/TelemetryReceiver.h \
    src/FlightDataRecorder.h

# Qt Quick UI, packaged into the qrc:/qt/qml/AirTaxi/ prefix (see qml.qrc).
RESOURCES += qml.qrc

TARGET = AeroTransitionEvtol
