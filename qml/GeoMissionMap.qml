/*!
 * @file     : GeoMissionMap.qml
 * \brief Geo-referenced mission map (QtLocation/OSM): transit corridor,
 * containment buffer colored by conformance state, live aircraft marker, and
 * origin/alternate vertiport pads.
 *
 * @note Requires the QtLocation and QtPositioning Qt modules, which are not
 * enabled in this project's .pro file until they are installed locally (see
 * README/build notes). Not currently instantiated from Main.qml.
 *
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

import QtQuick
import QtQuick.Controls.Basic
import QtLocation
import QtPositioning

// Geo-referenced mission map for the GCS: OSM tiles, transit corridor, containment
// buffer, vehicle and vertiport markers. Replaces the abstract Canvas mission view.
Item {
    id: root
    implicitWidth: 900
    implicitHeight: 560

    property real vehicleLatitude: 40.7012
    property real vehicleLongitude: -74.0090
    property real vehicleHeading: 0.0
    property int conformanceState: root.stateInConformance

    readonly property int stateInConformance: 0
    readonly property int stateContingency: 1
    readonly property int stateNonConforming: 2

    property bool darkMode: true
    property real corridorHalfWidthMeters: 90

    readonly property var originVertiport: QtPositioning.coordinate(40.7012, -74.0090)   // Downtown Manhattan Heliport
    readonly property var destinationVertiport: QtPositioning.coordinate(40.7423, -73.9718) // East 34th Street Heliport
    readonly property var alternateVertiport: QtPositioning.coordinate(40.7011, -74.0066)   // Wall Street Heliport
    readonly property var cruiseWaypoints: [
        QtPositioning.coordinate(40.7128, -74.0060),
        QtPositioning.coordinate(40.7484, -73.9857)
    ]

    readonly property color colorInConformance: "#22C55E"
    readonly property color colorContingency: "#F59E0B"
    readonly property color colorNonConforming: "#EF4444"

    readonly property color corridorColor: conformanceState === root.stateNonConforming ? colorNonConforming
                                          : conformanceState === root.stateContingency ? colorContingency
                                                                                        : colorInConformance

    readonly property var corridorPath: [root.originVertiport].concat(root.cruiseWaypoints, [root.destinationVertiport])

    function bufferPolygon(points, halfWidthMeters) {
        const left = []
        const right = []
        for (let i = 0; i < points.length; ++i) {
            let bearing
            if (i === 0) {
                bearing = points[0].azimuthTo(points[1])
            } else if (i === points.length - 1) {
                bearing = points[i - 1].azimuthTo(points[i])
            } else {
                const inBearing = points[i - 1].azimuthTo(points[i])
                const outBearing = points[i].azimuthTo(points[i + 1])
                bearing = inBearing + (((outBearing - inBearing + 540) % 360) - 180) / 2
            }
            left.push(points[i].atDistanceAndAzimuth(halfWidthMeters, bearing - 90))
            right.push(points[i].atDistanceAndAzimuth(halfWidthMeters, bearing + 90))
        }
        return left.concat(right.reverse())
    }

    Plugin {
        id: osmPlugin
        name: "osm"
        PluginParameter { name: "osm.mapping.providersrepository.disabled"; value: true }
        PluginParameter {
            name: "osm.mapping.custom.host"
            value: root.darkMode ? "https://basemaps.cartocdn.com/dark_all/" : "https://tile.openstreetmap.org/"
        }
        PluginParameter { name: "osm.mapping.custom.datacopyright"; value: "© OpenStreetMap contributors © CARTO" }
        PluginParameter { name: "osm.mapping.highdpi_tiles"; value: true }

        onErrorChanged: {
            if (osmPlugin.error !== Plugin.NoError && root.darkMode)
                root.darkMode = false // fall back to standard OSM tiles if the dark style host is unreachable
        }
    }

    Map {
        id: map
        anchors.fill: parent
        plugin: osmPlugin
        center: root.originVertiport
        zoomLevel: 13
        copyrightsVisible: true

        gesture.enabled: true
        gesture.acceptedGestures: MapGestureArea.PanGesture | MapGestureArea.PinchGesture | MapGestureArea.FlickGesture

        MapPolygon {
            border.width: 2
            border.color: root.corridorColor
            color: Qt.rgba(root.corridorColor.r, root.corridorColor.g, root.corridorColor.b, 0.2)
            path: root.bufferPolygon(root.corridorPath, root.corridorHalfWidthMeters)
        }

        MapPolyline {
            line.width: 3
            line.color: root.corridorColor
            path: root.corridorPath
        }

        MapQuickItem {
            coordinate: root.originVertiport
            anchorPoint: Qt.point(pad.width / 2, pad.height / 2)
            sourceItem: PadMarker { id: pad; label: "H"; ringColor: "#00E676" }
        }

        MapQuickItem {
            coordinate: root.alternateVertiport
            anchorPoint: Qt.point(altPad.width / 2, altPad.height / 2)
            sourceItem: PadMarker { id: altPad; label: "ALT"; ringColor: "#8fa2a6" }
        }

        MapQuickItem {
            id: aircraftMarker
            coordinate: QtPositioning.coordinate(root.vehicleLatitude, root.vehicleLongitude)
            anchorPoint: Qt.point(aircraftIcon.width / 2, aircraftIcon.height / 2)
            sourceItem: Canvas {
                id: aircraftIcon
                width: 34
                height: 34
                rotation: root.vehicleHeading
                Behavior on rotation { RotationAnimation { duration: 250; direction: RotationAnimation.Shortest } }
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    ctx.translate(width / 2, height / 2)
                    ctx.fillStyle = "#F2B84B"
                    ctx.strokeStyle = "#10191d"
                    ctx.lineWidth = 1.5
                    ctx.beginPath()
                    ctx.moveTo(0, -15)
                    ctx.lineTo(9, 13)
                    ctx.lineTo(0, 7)
                    ctx.lineTo(-9, 13)
                    ctx.closePath()
                    ctx.fill()
                    ctx.stroke()
                }
            }

            Behavior on coordinate { CoordinateAnimation { duration: 400; easing.type: Easing.OutCubic } }
        }
    }

    Column {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 10
        spacing: 6

        Repeater {
            model: [
                { text: "+", action: function () { map.zoomLevel = Math.min(20, map.zoomLevel + 1) } },
                { text: "\u2212", action: function () { map.zoomLevel = Math.max(2, map.zoomLevel - 1) } }
            ]
            Button {
                required property var modelData
                width: 34
                height: 34
                text: modelData.text
                onClicked: modelData.action()
                background: Rectangle { radius: 4; color: "#151f24"; border.color: "#304047" }
                contentItem: Text { text: parent.text; color: "#eef4f1"; font.pixelSize: 16; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            }
        }
    }

    Button {
        id: centerOnAircraftButton
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 10
        text: "CENTER ON AIRCRAFT"
        onClicked: map.center = aircraftMarker.coordinate
        background: Rectangle { radius: 4; color: "#151f24"; border.color: "#304047" }
        contentItem: Text { text: parent.text; color: "#eef4f1"; font.pixelSize: 11; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }

        Behavior on opacity { NumberAnimation { duration: 150 } }
    }

    component PadMarker: Item {
        id: markerRoot
        property string label: "H"
        property color ringColor: "#00E676"
        width: 30
        height: 30

        Rectangle {
            anchors.centerIn: parent
            width: parent.width
            height: parent.height
            radius: width / 2
            color: "#10191d"
            border.color: markerRoot.ringColor
            border.width: 2
            opacity: 0.92
        }
        Text {
            anchors.centerIn: parent
            text: markerRoot.label
            color: markerRoot.ringColor
            font.pixelSize: 11
            font.weight: Font.Bold
        }
    }
}
