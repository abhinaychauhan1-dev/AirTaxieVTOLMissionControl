/*!
 * @file     : Main.qml
 * \brief Root Ground Control Station window: HUD header, PFD/corridor center
 * stage, mission/safety-gate left panel, and crew-control/telemetry right panel.
 *
 * Binds directly to the "mission" context property (MissionController) set up
 * in main.cpp. Not a reusable component; this is the application's single
 * top-level window.
 *
 * @author   : Abhinay Chauhan (email: chauhan089306@gmail.com)
 * @version  : 1.0.0
 *
 * Copyright (c) 2026
 * All rights reserved.
 */

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 1680
    height: 1060
    minimumWidth: 1320
    minimumHeight: 920
    visible: true
    color: bg
    title: "AirTaxi Operations"
    font.family: "Bahnschrift"

    // Aerospace dark palette.
    readonly property color bg: "#0B0F19"
    readonly property color surface: "#1E293B"
    readonly property color surfaceRaised: "#243449"
    readonly property color border: "#334155"
    readonly property color ink: "#E2E8F0"
    readonly property color muted: "#8CA0B3"
    readonly property color nominal: "#00E676"
    readonly property color riskNominal: "#10B981"
    readonly property color caution: "#F59E0B"
    readonly property color danger: "#EF4444"

    readonly property string callSign: "VTOL-X1 ALPHA"
    readonly property real mandatoryReserveSocPercent: 20.0

    // --- Mission elapsed timer (running/paused tracked via mission.runningChanged) -------
    property bool timerActive: false
    property real missionStartEpoch: 0
    property real missionElapsedFrozenMs: 0
    property real missionTimerTick: 0
    property string utcClockText: "00:00:00 UTC"
    readonly property real liveElapsedMs: timerActive ? (missionTimerTick - missionStartEpoch) : missionElapsedFrozenMs

    function formatDuration(ms) {
        const totalSeconds = Math.max(0, Math.floor(ms / 1000))
        const hh = Math.floor(totalSeconds / 3600)
        const mm = Math.floor((totalSeconds % 3600) / 60)
        const ss = totalSeconds % 60
        const pad = n => (n < 10 ? "0" : "") + n
        return pad(hh) + ":" + pad(mm) + ":" + pad(ss)
    }

    function formatUtcClock() {
        const d = new Date()
        const pad = n => (n < 10 ? "0" : "") + n
        return pad(d.getUTCHours()) + ":" + pad(d.getUTCMinutes()) + ":" + pad(d.getUTCSeconds()) + " UTC"
    }

    function phaseCategory(name) {
        if (["Preflight", "UTM clearance"].indexOf(name) !== -1) return "ground"
        if (["Vertical lift", "Wing transition", "Hover transition", "Vertical descent"].indexOf(name) !== -1) return "lift"
        if (name === "Landing secured") return "landing"
        return "cruise"
    }

    function phaseCategoryColor(category) {
        switch (category) {
        case "ground": return "#64748B"
        case "lift": return root.caution
        case "landing": return root.danger
        default: return root.nominal
        }
    }

    function riskColor(level) {
        if (level === "HOLD") return root.danger
        if (level === "CAUTION") return root.caution
        return root.riskNominal
    }

    Connections {
        target: mission
        function onRunningChanged() {
            if (mission.running && !mission.paused) {
                if (!root.timerActive) {
                    root.missionStartEpoch = Date.now() - root.missionElapsedFrozenMs
                    root.timerActive = true
                }
            } else if (mission.running && mission.paused) {
                if (root.timerActive) {
                    root.missionElapsedFrozenMs = Date.now() - root.missionStartEpoch
                    root.timerActive = false
                }
            } else {
                root.missionElapsedFrozenMs = 0
                root.timerActive = false
            }
        }
    }

    Timer { interval: 1000; running: true; repeat: true; triggeredOnStart: true; onTriggered: root.utcClockText = root.formatUtcClock() }
    Timer { interval: 500; running: root.timerActive; repeat: true; onTriggered: root.missionTimerTick = Date.now() }

    component CommandButton: Button {
        id: command
        implicitHeight: 48
        leftPadding: 19
        rightPadding: 19
        font.family: root.font.family
        font.pixelSize: 16
        font.weight: Font.DemiBold

        property color fill: root.surfaceRaised
        property color foreground: root.ink
        property color outline: root.border

        contentItem: Text {
            text: command.text
            color: command.enabled ? command.foreground : "#5B6B7A"
            font: command.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 4
            color: command.down ? Qt.darker(command.fill, 1.15)
                                : command.hovered ? Qt.lighter(command.fill, 1.08) : command.fill
            border.color: command.outline
            border.width: 1
        }
    }

    component LedIndicator: Rectangle {
        id: led
        property color onColor: root.nominal
        width: 12
        height: 12
        radius: 6
        color: led.onColor
        border.color: Qt.darker(led.onColor, 1.4)
        border.width: 1

        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: width / 2
            color: "transparent"
            border.color: led.onColor
            border.width: 1
            opacity: 0.35
        }
    }

    // --------------------------------------------------------------------------------
    // Top bar / HUD header
    // --------------------------------------------------------------------------------
    header: Rectangle {
        height: 72
        color: "#0D1420"
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.border }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 22
            anchors.rightMargin: 22
            spacing: 22

            ColumnLayout {
                spacing: -2
                Text { text: root.callSign; color: root.ink; font.pixelSize: 22; font.weight: Font.Bold }
                Text { text: "eVTOL GROUND CONTROL STATION"; color: root.muted; font.pixelSize: 12; font.weight: Font.DemiBold }
            }

            Rectangle {
                Layout.preferredWidth: phaseLabel.implicitWidth + 24
                Layout.preferredHeight: 34
                radius: 15
                color: Qt.darker(root.phaseCategoryColor(root.phaseCategory(mission.phaseName)), 3.2)
                border.color: root.phaseCategoryColor(root.phaseCategory(mission.phaseName))
                Text {
                    id: phaseLabel
                    anchors.centerIn: parent
                    text: mission.phaseName.toUpperCase()
                    color: root.phaseCategoryColor(root.phaseCategory(mission.phaseName))
                    font.pixelSize: 13
                    font.weight: Font.Bold
                }
            }

            Item { Layout.fillWidth: true }

            ColumnLayout {
                spacing: -2
                Text { text: root.utcClockText; color: root.ink; font.family: "Cascadia Mono"; font.pixelSize: 16; font.weight: Font.DemiBold; Layout.alignment: Qt.AlignRight }
                Text { text: "MET " + root.formatDuration(root.liveElapsedMs); color: root.muted; font.family: "Cascadia Mono"; font.pixelSize: 13; Layout.alignment: Qt.AlignRight }
            }

            Rectangle {
                Layout.preferredWidth: 144
                Layout.preferredHeight: 44
                radius: 4
                color: Qt.darker(root.riskColor(mission.riskLevel), 3.4)
                border.color: root.riskColor(mission.riskLevel)
                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 0
                    Text { text: "SAFETY RISK"; color: root.muted; font.pixelSize: 10; font.weight: Font.DemiBold; Layout.alignment: Qt.AlignHCenter }
                    Text { text: mission.riskLevel; color: root.riskColor(mission.riskLevel); font.pixelSize: 16; font.weight: Font.Bold; Layout.alignment: Qt.AlignHCenter }
                }
            }

            Rectangle {
                Layout.preferredWidth: 236
                Layout.preferredHeight: 44
                radius: 4
                color: root.surface
                border.color: root.border
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8
                    Rectangle {
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: mission.utmConnected ? root.nominal : root.danger
                        SequentialAnimation on opacity {
                            running: mission.utmConnected
                            loops: Animation.Infinite
                            NumberAnimation { from: 1.0; to: 0.25; duration: 700; easing.type: Easing.InOutQuad }
                            NumberAnimation { from: 0.25; to: 1.0; duration: 700; easing.type: Easing.InOutQuad }
                        }
                    }
                    ColumnLayout {
                        spacing: -1
                        Text {
                            text: mission.utmConnected ? "UTM LINK ONLINE" : "UTM LINK OFFLINE"
                            color: mission.utmConnected ? root.nominal : root.danger
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: mission.clearanceGranted ? mission.clearanceId : "NO CLEARANCE"
                            color: root.muted
                            font.pixelSize: 11
                        }
                    }
                }
            }
        }
    }

    // --------------------------------------------------------------------------------
    // Main body: left mission/safety panel | center synthetic vision stage | right telemetry
    // --------------------------------------------------------------------------------
    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        // ---------------- Left panel: mission & safety gates ----------------
        Rectangle {
            Layout.preferredWidth: 300
            Layout.minimumWidth: 300
            Layout.fillHeight: true
            radius: 6
            color: root.surface
            border.color: root.border
            clip: false

            Flickable {
                anchors.fill: parent
                anchors.margins: 14
                contentWidth: width
                contentHeight: leftColumn.implicitHeight + 12
                clip: false
                boundsBehavior: Flickable.StopAtBounds
                ScrollIndicator.vertical: ScrollIndicator {}

                ColumnLayout {
                    id: leftColumn
                    width: parent.width
                    spacing: 12

                    Text { text: "MISSION SEQUENCE"; color: root.muted; font.pixelSize: 12; font.weight: Font.DemiBold }
                    PhaseRail {
                        Layout.fillWidth: true
                        Layout.preferredHeight: mission.phaseCount * rowHeight
                        compact: true
                        model: mission.phases
                        accent: root.nominal
                        ink: root.ink
                        muted: root.muted
                        line: root.border
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.border }

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "SAFETY GATES"; color: root.muted; font.pixelSize: 12; font.weight: Font.DemiBold }
                        Item { Layout.fillWidth: true }
                        Text { text: mission.clearanceGranted ? "READY" : "PENDING"; color: mission.clearanceGranted ? root.nominal : root.caution; font.pixelSize: 12; font.weight: Font.Bold }
                    }

                    Repeater {
                        model: mission.checklist
                        delegate: RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 9
                            LedIndicator {
                                onColor: modelData.complete ? root.nominal : (mission.utmConnected ? root.caution : root.danger)
                            }
                            Text { Layout.fillWidth: true; text: modelData.label; color: modelData.complete ? root.ink : root.muted; font.pixelSize: 13; wrapMode: Text.WordWrap }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.border }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 78
                        radius: 4
                        color: root.surfaceRaised
                        border.color: mission.divertRecommended ? root.danger : root.border
                        clip: true
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 4
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "DIVERT MARGIN"; color: root.muted; font.pixelSize: 11; font.weight: Font.DemiBold }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: (mission.battery - root.mandatoryReserveSocPercent).toFixed(1) + "%"
                                    color: mission.divertRecommended ? root.danger : root.nominal
                                    font.pixelSize: 16
                                    font.weight: Font.Bold
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: mission.divertRecommended ? mission.divertReason : "Primary vertiport reachable with mandatory reserve"
                                color: mission.divertRecommended ? root.danger : root.muted
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }

        // ---------------- Center stage: synthetic vision + corridor SA ----------------
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 520
            spacing: 12

            PrimaryFlightDisplay {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 340

                heading: mission.heading
                // Not modeled by MissionController: bank angle held level.
                roll: 0.0
                pitch: Math.max(-15, Math.min(15, mission.verticalSpeed * 2.5))
                indicatedAirspeed: mission.groundSpeed * 0.539957
                altitude: mission.altitude * 3.28084
                verticalSpeed: mission.verticalSpeed * 196.850
                nacelleAngle: Math.max(0, Math.min(90, 90 - mission.groundSpeed * 0.7))
            }

            MissionScene {
                Layout.fillWidth: true
                Layout.preferredHeight: 260
                Layout.minimumHeight: 220
                panelColor: root.surface
                borderColor: root.border
                accentColor: root.caution
                mintColor: root.nominal
                textColor: root.ink
                mutedColor: root.muted
            }
        }

        // ---------------- Right panel: controls, powertrain & environmental telemetry ----------------
        Rectangle {
            Layout.preferredWidth: 300
            Layout.minimumWidth: 300
            Layout.fillHeight: true
            radius: 6
            color: root.surface
            border.color: root.border
            clip: true

            Flickable {
                anchors.fill: parent
                anchors.margins: 14
                contentWidth: width
                contentHeight: rightColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollIndicator.vertical: ScrollIndicator {}

                ColumnLayout {
                    id: rightColumn
                    width: parent.width
                    spacing: 8

                    Text { text: "OPERATION MODE"; color: root.muted; font.pixelSize: 12; font.weight: Font.DemiBold }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Repeater {
                            model: ["Departure", "Arrival"]
                            Button {
                                id: modeButton
                                required property string modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 36
                                enabled: !mission.running
                                onClicked: mission.selectOperation(modelData)
                                contentItem: Text {
                                    text: modeButton.modelData
                                    color: mission.operation === modeButton.modelData ? "#0B0F19" : root.muted
                                    font.pixelSize: 14
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 4
                                    color: mission.operation === modeButton.modelData ? root.nominal : root.surfaceRaised
                                    border.color: mission.operation === modeButton.modelData ? root.nominal : root.border
                                }
                            }
                        }
                    }

                    Text { text: "CREW CONTROLS"; color: root.muted; font.pixelSize: 12; font.weight: Font.DemiBold }

                    CommandButton {
                        Layout.fillWidth: true
                        implicitHeight: 38
                        text: mission.running && !mission.paused ? "PAUSE"
                            : mission.paused ? "RESUME"
                            : mission.routeProgress >= 100 ? "MISSION COMPLETE" : "START MISSION"
                        enabled: mission.running || (mission.clearanceGranted && mission.routeProgress < 100)
                        fill: enabled ? root.nominal : root.surfaceRaised
                        foreground: enabled ? "#0B0F19" : root.muted
                        outline: fill
                        onClicked: mission.running ? mission.togglePause() : mission.startMission()
                    }
                    CommandButton {
                        Layout.fillWidth: true
                        implicitHeight: 38
                        text: "SAFETY HOLD"
                        enabled: mission.running
                        foreground: root.danger
                        outline: root.danger
                        onClicked: mission.initiateSafetyHold()
                    }
                    CommandButton {
                        Layout.fillWidth: true
                        implicitHeight: 38
                        text: "ABORT / RETURN TO BASE"
                        foreground: root.caution
                        outline: root.caution
                        onClicked: mission.resetMission()
                    }
                    CommandButton {
                        Layout.fillWidth: true
                        implicitHeight: 38
                        text: mission.clearanceGranted ? "CLEARANCE ACTIVE" : "REQUEST UTM CLEARANCE"
                        enabled: !mission.clearanceGranted && !mission.running && mission.utmConnected
                        fill: mission.clearanceGranted ? "#123526" : root.surfaceRaised
                        foreground: mission.clearanceGranted ? root.nominal : root.ink
                        outline: mission.clearanceGranted ? root.nominal : root.border
                        onClicked: mission.requestClearance()
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.border }

                    Text { text: "POWERTRAIN & ENERGY"; color: root.muted; font.pixelSize: 12; font.weight: Font.DemiBold }

                    Rectangle {
                        id: batteryGauge
                        Layout.fillWidth: true
                        Layout.preferredHeight: 90
                        Layout.minimumHeight: 82
                        Layout.fillHeight: true
                        radius: 4
                        color: root.surfaceRaised
                        border.color: root.border
                        clip: true
                        readonly property color socColor: mission.battery < 30 ? root.danger : mission.battery < 50 ? root.caution : root.nominal

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 11
                            spacing: 6
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "BATTERY SOC"; color: root.muted; font.pixelSize: 11 }
                                Item { Layout.fillWidth: true }
                                Text { text: mission.battery.toFixed(1) + "%"; color: batteryGauge.socColor; font.pixelSize: 18; font.weight: Font.Bold }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 10
                                radius: 3
                                color: "#101A24"
                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(100, mission.battery)) / 100
                                    height: parent.height
                                    radius: 3
                                    color: batteryGauge.socColor
                                }
                            }
                            Text {
                                text: "THRESHOLDS: <30% RED \u00b7 30\u201350% AMBER \u00b7 >50% GREEN"
                                color: root.muted
                                font.pixelSize: 10
                            }
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: 7
                        columnSpacing: 7
                        MetricTile { label: "BUS VOLTAGE"; value: mission.busVoltage.toFixed(1); unit: "V"; accent: root.ink }
                        MetricTile { label: "CURRENT DRAW"; value: mission.currentDraw.toFixed(1); unit: "A"; accent: root.caution }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.border }

                    Text { text: "VERTICAL SPEED INDICATOR"; color: root.muted; font.pixelSize: 10; font.weight: Font.DemiBold }
                    Rectangle {
                        id: vsiGauge
                        Layout.fillWidth: true
                        Layout.preferredHeight: 88
                        Layout.minimumHeight: 72
                        Layout.fillHeight: true
                        radius: 4
                        color: root.surfaceRaised
                        border.color: root.border
                        clip: true

                        readonly property real scaleMax: 10.0
                        readonly property real clamped: Math.max(-scaleMax, Math.min(scaleMax, mission.verticalSpeed))
                        readonly property real usableHalfHeight: height / 2 - 8

                        Rectangle { anchors.horizontalCenter: parent.horizontalCenter; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 20; height: 1; color: root.border }
                        Rectangle {
                            width: vsiGauge.width - 40
                            anchors.horizontalCenter: vsiGauge.horizontalCenter
                            y: vsiGauge.clamped >= 0 ? vsiGauge.height / 2 - (vsiGauge.clamped / vsiGauge.scaleMax) * vsiGauge.usableHalfHeight : vsiGauge.height / 2
                            height: Math.abs((vsiGauge.clamped / vsiGauge.scaleMax) * vsiGauge.usableHalfHeight)
                            radius: 2
                            color: Math.abs(mission.verticalSpeed) > 5.0 ? root.caution : root.nominal
                        }
                        Text {
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 6
                            text: mission.verticalSpeed.toFixed(1) + " m/s"
                            color: root.ink
                            font.family: "Cascadia Mono"
                            font.pixelSize: 13
                        }
                    }
                }
            }
        }
    }
}