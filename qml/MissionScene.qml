/*!
 * @file     : MissionScene.qml
 * \brief Plan-view situational-awareness panel: animated vehicle marker,
 * authorized corridor boundary, waypoint route, and vertiport pad.
 *
 * Route/corridor geometry is derived proportionally from the panel's own
 * height (not hardcoded pixels) so it renders correctly at any size the
 * host layout assigns to it. Driven entirely by the "mission" context property.
 *
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

import QtQuick
import QtQuick.Layouts

Rectangle {
    id: scene
    radius: 6
    color: panelColor
    border.color: borderColor
    clip: true

    property color panelColor
    property color borderColor
    property color accentColor
    property color mintColor
    property color textColor
    property color mutedColor

    readonly property real horizontalRange: Math.min(width * 0.22, 180)
    readonly property real routeCenterX: width / 2
    readonly property real routeTouchdownY: pad.y - 23
    readonly property real routeTransitionY: Math.max(height * 0.38, pad.y - height * 0.34)
    readonly property real routeCruiseY: Math.max(height * 0.26, routeTransitionY - height * 0.18)
    readonly property real routeCorridorX: routeCenterX
                                                  + (mission.operation === "Departure" ? horizontalRange : -horizontalRange)
    readonly property real aircraftRouteX: {
        if (mission.operation === "Departure") {
            if (mission.phaseIndex < 3)
                return routeCenterX
            if (mission.phaseIndex === 3)
                return interpolate(routeCenterX, routeCorridorX, mission.phaseProgress)
            return routeCorridorX
        }

        if (mission.phaseIndex < 2)
            return routeCorridorX
        if (mission.phaseIndex === 2)
            return interpolate(routeCorridorX, routeCenterX, mission.phaseProgress)
        return routeCenterX
    }
    readonly property real aircraftRouteY: {
        if (mission.operation === "Departure") {
            if (mission.phaseIndex < 2)
                return routeTouchdownY
            if (mission.phaseIndex === 2)
                return interpolate(routeTouchdownY, routeTransitionY, mission.phaseProgress)
            if (mission.phaseIndex === 3)
                return interpolate(routeTransitionY, routeCruiseY, mission.phaseProgress)
            return routeCruiseY
        }

        if (mission.phaseIndex < 2)
            return routeCruiseY
        if (mission.phaseIndex === 2)
            return interpolate(routeCruiseY, routeTransitionY, mission.phaseProgress)
        if (mission.phaseIndex === 3)
            return routeTransitionY
        if (mission.phaseIndex === 4)
            return interpolate(routeTransitionY, routeTouchdownY, mission.phaseProgress)
        return routeTouchdownY
    }

    function interpolate(start, end, progress) {
        return start + (end - start) * Math.max(0, Math.min(1, progress))
    }

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#20343b" }
        GradientStop { position: 0.62; color: "#17252b" }
        GradientStop { position: 1.0; color: "#10181c" }
    }

    Canvas {
        anchors.fill: parent
        opacity: 0.48
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.strokeStyle = "#3a5058"
            ctx.lineWidth = 1
            const horizon = height * 0.68
            for (let row = 0; row < 7; ++row) {
                const ratio = row / 6
                const y = horizon + ratio * ratio * (height - horizon)
                ctx.beginPath()
                ctx.moveTo(0, y)
                ctx.lineTo(width, y)
                ctx.stroke()
            }
            for (let column = -7; column <= 7; ++column) {
                ctx.beginPath()
                ctx.moveTo(width / 2 + column * 13, horizon)
                ctx.lineTo(width / 2 + column * width / 7, height)
                ctx.stroke()
            }
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
    }

    Repeater {
        model: 5
        Rectangle {
            required property int index
            x: 48
            y: 68 + index * Math.max(20, (scene.height - 100) / 5)
            width: scene.width - 96
            height: 1
            color: "#385059"
            opacity: 0.45
            Text {
                anchors.right: parent.right
                anchors.bottom: parent.top
                anchors.bottomMargin: 3
                text: (500 - index * 100) + " m"
                color: scene.mutedColor
                font.family: "Cascadia Mono"
                font.pixelSize: 10
            }
        }
    }

    Rectangle {
        id: corridor
        width: Math.max(130, parent.width * 0.34)
        height: parent.height * 0.58
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: pad.top
        color: "transparent"
        border.color: mission.clearanceGranted ? scene.mintColor : scene.mutedColor
        border.width: 1
        opacity: mission.clearanceGranted ? 0.48 : 0.16

        Rectangle { anchors.horizontalCenter: parent.horizontalCenter; width: 1; height: parent.height; color: corridor.border.color }
        Text {
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.topMargin: 8
            text: mission.clearanceGranted ? "AUTHORIZED VOLUME" : "VOLUME NOT AUTHORIZED"
            color: corridor.border.color
            font.family: "Bahnschrift"
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }
    }

    Canvas {
        id: routeCanvas
        anchors.fill: parent
        opacity: mission.clearanceGranted ? 0.9 : 0.28
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()

            ctx.strokeStyle = mission.clearanceGranted ? scene.mintColor : scene.mutedColor
            ctx.lineWidth = 2
            ctx.setLineDash([8, 7])
            ctx.beginPath()
            if (mission.operation === "Departure") {
                ctx.moveTo(scene.routeCenterX, scene.routeTouchdownY)
                ctx.lineTo(scene.routeCenterX, scene.routeTransitionY)
                ctx.lineTo(scene.routeCorridorX, scene.routeCruiseY)
            } else {
                ctx.moveTo(scene.routeCorridorX, scene.routeCruiseY)
                ctx.lineTo(scene.routeCenterX, scene.routeTransitionY)
                ctx.lineTo(scene.routeCenterX, scene.routeTouchdownY)
            }
            ctx.stroke()
            ctx.setLineDash([])

            const points = mission.operation === "Departure"
                     ? [[scene.routeCenterX, scene.routeTouchdownY],
                         [scene.routeCenterX, scene.routeTransitionY],
                         [scene.routeCorridorX, scene.routeCruiseY]]
                     : [[scene.routeCorridorX, scene.routeCruiseY],
                         [scene.routeCenterX, scene.routeTransitionY],
                         [scene.routeCenterX, scene.routeTouchdownY]]
            for (let index = 0; index < points.length; ++index) {
                ctx.fillStyle = index <= Math.min(2, Math.max(0, mission.phaseIndex - 2))
                    ? scene.accentColor : scene.panelColor
                ctx.strokeStyle = scene.mintColor
                ctx.lineWidth = 2
                ctx.beginPath()
                ctx.arc(points[index][0], points[index][1], 5, 0, Math.PI * 2)
                ctx.fill()
                ctx.stroke()
            }
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        Connections {
            target: mission
            function onOperationChanged() { routeCanvas.requestPaint() }
            function onPhaseChanged() { routeCanvas.requestPaint() }
            function onTelemetryChanged() { routeCanvas.requestPaint() }
            function onClearanceChanged() { routeCanvas.requestPaint() }
        }
    }

    Text {
        x: Math.min(mission.operation === "Departure" ? scene.width / 2 + scene.horizontalRange - width
                                              : scene.width / 2 - scene.horizontalRange,
                    scene.width - width - 12)
        y: Math.max(74, pad.y - scene.height * 0.34 - scene.height * 0.28)
        text: mission.operation === "Departure" ? "ECHO-2  →" : "→  WHISKEY-1"
        color: mission.clearanceGranted ? scene.mintColor : scene.mutedColor
        font.family: "Cascadia Mono"
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }

    Rectangle {
        anchors.left: parent.left
        anchors.leftMargin: 18
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 17
        width: 210
        height: 26
        radius: 3
        color: "#162126"
        border.color: scene.borderColor
        Text {
            anchors.centerIn: parent
            text: mission.phaseIndex < 2 ? "ROUTE STANDBY"
                : mission.operation === "Departure" && mission.phaseIndex === 2 ? "VERTICAL LIFT"
                : mission.operation === "Departure" ? "TRACKING ECHO-2"
                : mission.phaseIndex < 3 ? "TRACKING WHISKEY-1"
                : "FINAL VERTICAL PROFILE"
            color: mission.clearanceGranted ? scene.mintColor : scene.mutedColor
            font.family: "Bahnschrift"
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }
    }

    Item {
        id: aircraft
        width: 138
        height: 62
        x: scene.aircraftRouteX - width / 2
        y: scene.aircraftRouteY - height / 2

        Behavior on x { NumberAnimation { duration: 220; easing.type: Easing.InOutSine } }
        Behavior on y { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

        Rectangle { x: 13; y: 28; width: 112; height: 7; radius: 3; color: "#bcc8c5" }
        Rectangle {
            x: 39
            y: 23
            width: 60
            height: 17
            radius: 8
            color: "#edf2ed"
            border.color: "#829196"
            Rectangle { x: 36; y: 3; width: 14; height: 7; radius: 3; color: "#4d737f" }
            Rectangle { x: 7; y: 14; width: 46; height: 3; radius: 1; color: scene.accentColor }
        }

        Repeater {
            model: [12, 116]
            Item {
                required property real modelData
                x: modelData - 13
                y: 13
                width: 26
                height: 26
                Rectangle { anchors.centerIn: parent; width: 3; height: 22; radius: 1; color: scene.mutedColor }
                Rectangle {
                    anchors.centerIn: parent
                    width: 26
                    height: 3
                    radius: 1
                    color: scene.mintColor
                    RotationAnimation on rotation { from: 0; to: 360; duration: 240; loops: Animation.Infinite; running: mission.running }
                }
            }
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.bottom
            anchors.topMargin: 5
            width: 1
            height: mission.verticalSpeed === 0 ? 0 : Math.min(40, Math.abs(mission.verticalSpeed) * 7)
            color: mission.verticalSpeed < 0 ? scene.accentColor : scene.mintColor
            opacity: 0.8
        }
    }

    Item {
        id: pad
        width: Math.min(280, parent.width * 0.42)
        height: 76
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 34

        Rectangle { anchors.centerIn: parent; width: parent.width; height: parent.height; radius: width / 2; color: "#26343a"; border.color: scene.accentColor; border.width: 2 }
        Rectangle { anchors.centerIn: parent; width: parent.width - 24; height: parent.height - 16; radius: width / 2; color: "transparent"; border.color: "#627279"; border.width: 1 }
        Text { anchors.centerIn: parent; text: "V-04"; color: scene.textColor; font.family: "Bahnschrift"; font.pixelSize: 21; font.weight: Font.Bold }
    }

    RowLayout {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 18
        spacing: 10
        Rectangle { Layout.preferredWidth: 7; Layout.preferredHeight: 32; radius: 2; color: scene.accentColor }
        ColumnLayout {
            spacing: 0
            Text { text: mission.operation.toUpperCase() + " / " + mission.phaseName.toUpperCase(); color: scene.textColor; font.family: "Bahnschrift"; font.pixelSize: 14; font.weight: Font.Bold }
            Text { text: "VERTIPORT V-04  •  CORRIDOR " + (mission.operation === "Departure" ? "ECHO-2" : "WHISKEY-1"); color: scene.mutedColor; font.family: "Bahnschrift"; font.pixelSize: 9 }
        }
    }

    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 18
        width: 114
        height: 42
        radius: 4
        color: "#162126"
        border.color: scene.borderColor
        Column {
            anchors.centerIn: parent
            spacing: 1
            Text { text: "PHASE PROGRESS"; color: scene.mutedColor; font.pixelSize: 8 }
            Text { text: (mission.phaseProgress * 100).toFixed(0) + "%"; color: scene.textColor; font.pixelSize: 16; font.weight: Font.DemiBold }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 5
        color: "#26343a"
        Rectangle {
            height: parent.height
            width: parent.width * mission.phaseProgress
            color: scene.accentColor
            Behavior on width { NumberAnimation { duration: 120 } }
        }
    }
}