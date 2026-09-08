/*!
 * @file     : PrimaryFlightDisplay.qml
 * \brief Standalone eVTOL Primary Flight Display: attitude horizon/pitch
 * ladder, airspeed and altitude tapes, VSI bar, heading compass, and nacelle
 * tilt gauge. Drawn entirely with QtQuick Canvas/Item/Rectangle - no image assets.
 *
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

import QtQuick

// Standalone eVTOL Primary Flight Display: attitude, airspeed, altitude, VSI, compass, nacelle tilt.
Item {
    id: root
    implicitWidth: 900
    implicitHeight: 560

    property real pitch: 0.0             // degrees, -90 to +90, positive nose-up
    property real roll: 0.0              // degrees, -180 to +180, positive right wing down
    property real indicatedAirspeed: 0.0 // knots
    property real altitude: 0.0          // feet MSL
    property real verticalSpeed: 0.0     // feet per minute
    property real heading: 0.0           // degrees, 0 to 360
    property real nacelleAngle: 0.0      // degrees, 0 = cruise (wing-borne), 90 = hover (VTOL)

    readonly property color bgColor: "#0B0F19"
    readonly property color panelColor: "#111826"
    readonly property color hairline: "#2A3A44"
    readonly property color pfdGreen: "#00E676"
    readonly property color pfdAmber: "#F2B84B"
    readonly property color skyColor: "#1E5FA8"
    readonly property color skyColorDark: "#123761"
    readonly property color groundColor: "#5A3A22"
    readonly property color groundColorDark: "#3A2415"
    readonly property color ink: "#DCEAF0"

    function deg2rad(d) { return d * Math.PI / 180 }

    function roundedRectPath(ctx, x, y, w, h, r) {
        ctx.beginPath()
        ctx.moveTo(x + r, y)
        ctx.arcTo(x + w, y, x + w, y + h, r)
        ctx.arcTo(x + w, y + h, x, y + h, r)
        ctx.arcTo(x, y + h, x, y, r)
        ctx.arcTo(x, y, x + w, y, r)
        ctx.closePath()
    }

    onPitchChanged: horizonCanvas.requestPaint()
    onRollChanged: horizonCanvas.requestPaint()
    onIndicatedAirspeedChanged: airspeedCanvas.requestPaint()
    onAltitudeChanged: altitudeCanvas.requestPaint()
    onVerticalSpeedChanged: vsiCanvas.requestPaint()
    onHeadingChanged: compassCanvas.requestPaint()
    onNacelleAngleChanged: nacelleCanvas.requestPaint()

    Rectangle { anchors.fill: parent; color: root.bgColor }

    // --- Top compass arc -------------------------------------------------
    Rectangle {
        id: compassPanel
        height: 46
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 4
        color: root.panelColor
        border.color: root.hairline
        radius: 4

        Canvas {
            id: compassCanvas
            anchors.fill: parent
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const w = width, h = height, cx = w / 2
                const pxPerDeg = 4.2

                ctx.save()
                root.roundedRectPath(ctx, 0, 0, w, h, 4)
                ctx.clip()
                ctx.fillStyle = root.panelColor
                ctx.fillRect(0, 0, w, h)

                const heading = ((root.heading % 360) + 360) % 360
                const cardinals = { 0: "N", 90: "E", 180: "S", 270: "W" }
                for (let deg = -180; deg <= 180; deg += 10) {
                    let mark = Math.round((heading + deg) / 10) * 10
                    mark = ((mark % 360) + 360) % 360
                    const x = cx + deg * pxPerDeg
                    if (x < -20 || x > w + 20) continue
                    const isCardinal = cardinals[mark] !== undefined
                    const isMajor = mark % 30 === 0
                    ctx.strokeStyle = isCardinal ? root.pfdAmber : root.ink
                    ctx.lineWidth = isMajor ? 2 : 1
                    ctx.beginPath()
                    ctx.moveTo(x, h - (isMajor ? 16 : 10))
                    ctx.lineTo(x, h - 4)
                    ctx.stroke()
                    if (isMajor) {
                        ctx.fillStyle = isCardinal ? root.pfdAmber : root.ink
                        ctx.font = isCardinal ? "bold 14px sans-serif" : "11px sans-serif"
                        ctx.textAlign = "center"
                        const label = isCardinal ? cardinals[mark] : (mark / 10).toString().padStart(2, "0")
                        ctx.fillText(label, x, h - 20)
                    }
                }
                ctx.restore()

                // Fixed heading pointer.
                ctx.fillStyle = root.pfdGreen
                ctx.beginPath()
                ctx.moveTo(cx - 7, 4)
                ctx.lineTo(cx + 7, 4)
                ctx.lineTo(cx, 14)
                ctx.closePath()
                ctx.fill()
            }
        }

        Rectangle {
            id: headingReadout
            width: 54
            height: 20
            radius: 3
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 2
            color: "#081018"
            border.color: root.pfdGreen
            Text {
                anchors.centerIn: parent
                text: (((root.heading % 360) + 360) % 360).toFixed(0).padStart(3, "0") + "°"
                color: root.pfdGreen
                font.family: "Consolas"
                font.pixelSize: 13
                font.bold: true
            }
        }
    }

    Item {
        id: mainArea
        anchors.top: compassPanel.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 4
        anchors.topMargin: 6

        // --- Left tape: airspeed ------------------------------------------------
        Rectangle {
            id: airspeedPanel
            width: 96
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            color: root.panelColor
            border.color: root.hairline
            radius: 4
            clip: true

            Canvas {
                id: airspeedCanvas
                anchors.fill: parent
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    const w = width, h = height, cy = h / 2
                    const pxPerKnot = 3.2
                    const ias = Math.max(0, root.indicatedAirspeed)

                    let start = Math.floor((ias - 60) / 10) * 10
                    for (let v = start; v <= ias + 60; v += 10) {
                        if (v < 0) continue
                        const y = cy - (v - ias) * pxPerKnot
                        if (y < -10 || y > h + 10) continue
                        ctx.strokeStyle = root.ink
                        ctx.lineWidth = 1.5
                        ctx.beginPath()
                        ctx.moveTo(w - 18, y)
                        ctx.lineTo(w - 4, y)
                        ctx.stroke()
                        ctx.fillStyle = root.ink
                        ctx.font = "12px sans-serif"
                        ctx.textAlign = "right"
                        ctx.fillText(v.toString(), w - 24, y + 4)
                    }
                }
            }

            Text {
                text: "IAS"
                color: root.pfdAmber
                font.pixelSize: 10
                font.bold: true
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 4
            }

            Rectangle {
                width: parent.width
                height: 28
                anchors.verticalCenter: parent.verticalCenter
                color: "#081018"
                border.color: root.pfdGreen
                border.width: 2
                Text {
                    anchors.centerIn: parent
                    text: Math.max(0, root.indicatedAirspeed).toFixed(0)
                    color: root.pfdGreen
                    font.family: "Consolas"
                    font.pixelSize: 18
                    font.bold: true
                }
            }

            Text {
                text: "KT"
                color: root.ink
                font.pixelSize: 9
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottomMargin: 4
            }
        }

        // --- Center: artificial horizon -----------------------------------------
        Rectangle {
            id: horizonPanel
            anchors.left: airspeedPanel.right
            anchors.right: vsiPanel.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.leftMargin: 6
            anchors.rightMargin: 6
            radius: 10
            color: "black"
            border.color: root.hairline
            clip: true

            Canvas {
                id: horizonCanvas
                anchors.fill: parent
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    const w = width, h = height, cx = w / 2, cy = h / 2
                    const pxPerDeg = h / 50

                    ctx.save()
                    root.roundedRectPath(ctx, 0, 0, w, h, 10)
                    ctx.clip()

                    ctx.translate(cx, cy)
                    ctx.rotate(-root.deg2rad(root.roll))

                    const horizonY = root.pitch * pxPerDeg
                    const skyGrad = ctx.createLinearGradient(0, -3000, 0, horizonY)
                    skyGrad.addColorStop(0, root.skyColorDark)
                    skyGrad.addColorStop(1, root.skyColor)
                    ctx.fillStyle = skyGrad
                    ctx.fillRect(-3000, -3000, 6000, 3000 + horizonY)

                    const groundGrad = ctx.createLinearGradient(0, horizonY, 0, 3000)
                    groundGrad.addColorStop(0, root.groundColor)
                    groundGrad.addColorStop(1, root.groundColorDark)
                    ctx.fillStyle = groundGrad
                    ctx.fillRect(-3000, horizonY, 6000, 3000)

                    ctx.strokeStyle = root.ink
                    ctx.lineWidth = 2
                    ctx.beginPath()
                    ctx.moveTo(-3000, horizonY)
                    ctx.lineTo(3000, horizonY)
                    ctx.stroke()

                    // Pitch ladder, every 10 degrees excluding the horizon itself.
                    for (let angle = -90; angle <= 90; angle += 10) {
                        if (angle === 0) continue
                        const y = (root.pitch - angle) * pxPerDeg
                        if (Math.abs(y) > h / 2 + 30) continue
                        const major = angle % 20 === 0
                        const lineHalf = major ? 44 : 24
                        ctx.strokeStyle = root.ink
                        ctx.lineWidth = 1.5
                        ctx.beginPath()
                        ctx.moveTo(-lineHalf, y)
                        ctx.lineTo(lineHalf, y)
                        ctx.stroke()
                        if (major) {
                            ctx.fillStyle = root.ink
                            ctx.font = "11px sans-serif"
                            ctx.textAlign = "right"
                            ctx.fillText(Math.abs(angle).toString(), -lineHalf - 6, y + 4)
                            ctx.textAlign = "left"
                            ctx.fillText(Math.abs(angle).toString(), lineHalf + 6, y + 4)
                        }
                    }
                    ctx.restore()

                    // Fixed roll scale arc at top of the viewport.
                    ctx.save()
                    ctx.translate(cx, cy)
                    const rollRadius = Math.min(w, h) * 0.42
                    ctx.strokeStyle = root.ink
                    ctx.lineWidth = 1.5
                    for (const mark of [-60, -30, -20, -10, 0, 10, 20, 30, 60]) {
                        const a = root.deg2rad(mark - 90)
                        const outer = rollRadius
                        const inner = rollRadius - (mark % 30 === 0 ? 10 : 6)
                        ctx.beginPath()
                        ctx.moveTo(Math.cos(a) * inner, Math.sin(a) * inner)
                        ctx.lineTo(Math.cos(a) * outer, Math.sin(a) * outer)
                        ctx.stroke()
                    }
                    // Roll index triangle, rotates with roll.
                    const idxAngle = root.deg2rad(root.roll - 90)
                    ctx.fillStyle = root.pfdAmber
                    ctx.beginPath()
                    ctx.moveTo(Math.cos(idxAngle) * (rollRadius - 12), Math.sin(idxAngle) * (rollRadius - 12))
                    ctx.lineTo(Math.cos(idxAngle - 0.05) * (rollRadius + 4), Math.sin(idxAngle - 0.05) * (rollRadius + 4))
                    ctx.lineTo(Math.cos(idxAngle + 0.05) * (rollRadius + 4), Math.sin(idxAngle + 0.05) * (rollRadius + 4))
                    ctx.closePath()
                    ctx.fill()
                    ctx.restore()

                    // Fixed aircraft reference symbol.
                    ctx.strokeStyle = root.pfdAmber
                    ctx.lineWidth = 3
                    ctx.beginPath()
                    ctx.moveTo(cx - 46, cy)
                    ctx.lineTo(cx - 14, cy)
                    ctx.moveTo(cx + 14, cy)
                    ctx.lineTo(cx + 46, cy)
                    ctx.stroke()
                    ctx.beginPath()
                    ctx.arc(cx, cy, 3, 0, Math.PI * 2)
                    ctx.fillStyle = root.pfdAmber
                    ctx.fill()
                }
            }

            // Nacelle tilt gauge, lower-left corner of the horizon viewport.
            Rectangle {
                id: nacellePanel
                width: 116
                height: 96
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.margins: 8
                radius: 6
                color: Qt.rgba(0.02, 0.04, 0.08, 0.78)
                border.color: root.hairline

                Text {
                    text: "NACELLE"
                    color: root.pfdAmber
                    font.pixelSize: 9
                    font.bold: true
                    anchors.top: parent.top
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.topMargin: 3
                }

                Canvas {
                    id: nacelleCanvas
                    anchors.fill: parent
                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.reset()
                        const w = width, h = height
                        const pivotX = 16, pivotY = h - 10
                        const radius = Math.min(w, h) - 30

                        ctx.strokeStyle = root.hairline
                        ctx.lineWidth = 6
                        ctx.beginPath()
                        ctx.arc(pivotX, pivotY, radius, -Math.PI / 2, 0)
                        ctx.stroke()

                        ctx.strokeStyle = root.ink
                        ctx.lineWidth = 1
                        ctx.font = "8px sans-serif"
                        ctx.fillStyle = root.ink
                        for (const deg of [0, 30, 60, 90]) {
                            const a = -root.deg2rad(deg)
                            const ox = pivotX + Math.cos(a) * (radius + 4)
                            const oy = pivotY + Math.sin(a) * (radius + 4)
                            const ix = pivotX + Math.cos(a) * (radius - 8)
                            const iy = pivotY + Math.sin(a) * (radius - 8)
                            ctx.beginPath()
                            ctx.moveTo(ix, iy)
                            ctx.lineTo(ox, oy)
                            ctx.stroke()
                        }

                        const needleAngle = -root.deg2rad(root.nacelleAngle)
                        ctx.strokeStyle = root.pfdGreen
                        ctx.lineWidth = 3
                        ctx.beginPath()
                        ctx.moveTo(pivotX, pivotY)
                        ctx.lineTo(pivotX + Math.cos(needleAngle) * (radius - 6), pivotY + Math.sin(needleAngle) * (radius - 6))
                        ctx.stroke()

                        ctx.fillStyle = root.pfdGreen
                        ctx.beginPath()
                        ctx.arc(pivotX, pivotY, 3, 0, Math.PI * 2)
                        ctx.fill()
                    }
                }

                Text {
                    text: root.nacelleAngle.toFixed(0) + "°"
                    color: root.pfdGreen
                    font.family: "Consolas"
                    font.pixelSize: 12
                    font.bold: true
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 4
                }
            }
        }

        // --- Vertical speed indicator -------------------------------------------
        Rectangle {
            id: vsiPanel
            width: 32
            anchors.right: altitudePanel.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            color: root.panelColor
            border.color: root.hairline

            Canvas {
                id: vsiCanvas
                anchors.fill: parent
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    const w = width, h = height, cy = h / 2
                    const scaleMax = 2000
                    const halfHeight = h / 2 - 10

                    ctx.strokeStyle = root.hairline
                    ctx.lineWidth = 1
                    for (const v of [-2000, -1000, 0, 1000, 2000]) {
                        const y = cy - (v / scaleMax) * halfHeight
                        ctx.beginPath()
                        ctx.moveTo(0, y)
                        ctx.lineTo(8, y)
                        ctx.stroke()
                    }

                    const clamped = Math.max(-scaleMax, Math.min(scaleMax, root.verticalSpeed))
                    const barY = cy - (clamped / scaleMax) * halfHeight
                    const isCaution = Math.abs(root.verticalSpeed) > scaleMax
                    ctx.fillStyle = isCaution ? root.pfdAmber : root.pfdGreen
                    ctx.fillRect(w / 2 - 5, Math.min(cy, barY), 10, Math.abs(barY - cy))

                    ctx.strokeStyle = root.ink
                    ctx.lineWidth = 1.5
                    ctx.beginPath()
                    ctx.moveTo(0, cy)
                    ctx.lineTo(w, cy)
                    ctx.stroke()
                }
            }
        }

        // --- Right tape: altitude -----------------------------------------------
        Rectangle {
            id: altitudePanel
            width: 104
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            color: root.panelColor
            border.color: root.hairline
            radius: 4
            clip: true

            Canvas {
                id: altitudeCanvas
                anchors.fill: parent
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    const w = width, h = height, cy = h / 2
                    const pxPerFoot = 0.22
                    const alt = root.altitude

                    let start = Math.floor((alt - 500) / 100) * 100
                    for (let v = start; v <= alt + 500; v += 100) {
                        const y = cy - (v - alt) * pxPerFoot
                        if (y < -10 || y > h + 10) continue
                        ctx.strokeStyle = root.ink
                        ctx.lineWidth = 1.5
                        ctx.beginPath()
                        ctx.moveTo(4, y)
                        ctx.lineTo(18, y)
                        ctx.stroke()
                        ctx.fillStyle = root.ink
                        ctx.font = "12px sans-serif"
                        ctx.textAlign = "left"
                        ctx.fillText(v.toString(), 22, y + 4)
                    }
                }
            }

            Text {
                text: "ALT"
                color: root.pfdAmber
                font.pixelSize: 10
                font.bold: true
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 4
            }

            Rectangle {
                width: parent.width
                height: 28
                anchors.verticalCenter: parent.verticalCenter
                color: "#081018"
                border.color: root.pfdGreen
                border.width: 2
                Text {
                    anchors.centerIn: parent
                    text: root.altitude.toFixed(0)
                    color: root.pfdGreen
                    font.family: "Consolas"
                    font.pixelSize: 18
                    font.bold: true
                }
            }

            Text {
                text: "FT MSL"
                color: root.ink
                font.pixelSize: 9
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottomMargin: 4
            }
        }
    }

    Component.onCompleted: {
        horizonCanvas.requestPaint()
        airspeedCanvas.requestPaint()
        altitudeCanvas.requestPaint()
        vsiCanvas.requestPaint()
        compassCanvas.requestPaint()
        nacelleCanvas.requestPaint()
    }
}
