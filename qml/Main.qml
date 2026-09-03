import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 1440
    height: 900
    minimumWidth: 1080
    minimumHeight: 700
    visible: true
    color: "#0d1418"
    title: "AirTaxi Operations"
    font.family: "Bahnschrift"

    readonly property color panel: "#151f24"
    readonly property color panelRaised: "#1b282e"
    readonly property color line: "#304047"
    readonly property color ink: "#eef4f1"
    readonly property color muted: "#8fa2a6"
    readonly property color mint: "#58d6a5"
    readonly property color amber: "#f2b84b"
    readonly property color danger: "#ed6a5a"

    component CommandButton: Button {
        id: command
        implicitHeight: 42
        leftPadding: 17
        rightPadding: 17
        font.family: root.font.family
        font.pixelSize: 13
        font.weight: Font.DemiBold

        contentItem: Text {
            text: command.text
            color: command.enabled ? command.foreground : "#607075"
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

        property color fill: root.panelRaised
        property color foreground: root.ink
        property color outline: root.line
    }

    header: Rectangle {
        height: 72
        color: "#10191d"

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: root.line
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 24
            anchors.rightMargin: 24
            spacing: 20

            Rectangle {
                Layout.preferredWidth: 38
                Layout.preferredHeight: 38
                radius: 4
                color: root.amber

                Text {
                    anchors.centerIn: parent
                    text: "A"
                    color: "#10191d"
                    font.pixelSize: 22
                    font.weight: Font.Black
                }
            }

            ColumnLayout {
                spacing: -2
                Text { text: "AIR TAXI"; color: root.ink; font.pixelSize: 18; font.weight: Font.Bold }
                Text { text: "VERTIPORT OPERATIONS CONSOLE"; color: root.muted; font.pixelSize: 10 }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                Layout.preferredWidth: 218
                Layout.preferredHeight: 38
                radius: 4
                color: mission.riskLevel === "NOMINAL" ? "#18352c"
                     : mission.riskLevel === "HOLD" ? "#402428" : "#3a3020"
                border.color: mission.riskLevel === "NOMINAL" ? root.mint
                            : mission.riskLevel === "HOLD" ? root.danger : root.amber

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 9
                    Rectangle {
                        Layout.preferredWidth: 8
                        Layout.preferredHeight: 8
                        radius: 4
                        color: mission.riskLevel === "NOMINAL" ? root.mint
                             : mission.riskLevel === "HOLD" ? root.danger : root.amber
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "SAFETY  " + mission.riskLevel
                        color: root.ink
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }
            }

            ColumnLayout {
                Layout.preferredWidth: 144
                spacing: 1
                Text {
                    text: mission.utmConnected ? "UTM LINK ONLINE" : "UTM LINK OFFLINE"
                    color: mission.utmConnected ? root.mint : root.danger
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }
                Text {
                    text: mission.clearanceGranted ? mission.clearanceId : "NO CLEARANCE"
                    color: root.muted
                    font.pixelSize: 10
                }
            }
        }
    }

    footer: Rectangle {
        height: 74
        color: "#10191d"
        Rectangle { width: parent.width; height: 1; color: root.line }

        RowLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 10

            CommandButton {
                text: mission.running && !mission.paused ? "PAUSE"
                    : mission.paused ? "RESUME"
                    : mission.routeProgress >= 100 ? "MISSION COMPLETE" : "START MISSION"
                enabled: mission.running || (mission.clearanceGranted && mission.routeProgress < 100)
                fill: enabled ? root.amber : root.panelRaised
                foreground: enabled ? "#161b1b" : root.muted
                outline: fill
                onClicked: mission.running ? mission.togglePause() : mission.startMission()
            }
            CommandButton {
                text: "SAFETY HOLD"
                enabled: mission.running
                foreground: root.danger
                outline: root.danger
                onClicked: mission.initiateSafetyHold()
            }
            CommandButton { text: "RESET"; onClicked: mission.resetMission() }

            Item { Layout.fillWidth: true }

            ColumnLayout {
                Layout.maximumWidth: 470
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: mission.phaseName.toUpperCase()
                    horizontalAlignment: Text.AlignRight
                    color: root.ink
                    font.pixelSize: 12
                    font.weight: Font.Bold
                }
                Text {
                    Layout.fillWidth: true
                    text: mission.advisory
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideRight
                    color: root.muted
                    font.pixelSize: 11
                }
            }

            Rectangle {
                Layout.preferredWidth: 128
                Layout.preferredHeight: 42
                radius: 4
                color: root.panelRaised
                border.color: root.line
                Column {
                    anchors.centerIn: parent
                    spacing: 1
                    Text { text: "ROUTE"; color: root.muted; font.pixelSize: 9 }
                    Text { text: mission.routeProgress.toFixed(0) + "%"; color: root.ink; font.pixelSize: 17; font.weight: Font.DemiBold }
                }
            }
        }
    }

    GridLayout {
        anchors.fill: parent
        anchors.margins: 14
        columns: 3
        columnSpacing: 12
        rowSpacing: 12

        Rectangle {
            Layout.preferredWidth: 256
            Layout.fillHeight: true
            radius: 6
            color: root.panel
            border.color: root.line

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12
                Text { text: "OPERATION"; color: root.muted; font.pixelSize: 10; font.weight: Font.DemiBold }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: ["Departure", "Arrival"]
                        Button {
                            id: modeButton
                            required property string modelData
                            Layout.fillWidth: true
                            Layout.preferredHeight: 38
                            enabled: !mission.running
                            onClicked: mission.selectOperation(modelData)
                            contentItem: Text {
                                text: modeButton.modelData
                                color: mission.operation === modeButton.modelData ? "#121a1d" : root.muted
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 4
                                color: mission.operation === modeButton.modelData ? root.mint : root.panelRaised
                                border.color: mission.operation === modeButton.modelData ? root.mint : root.line
                            }
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.line }
                Text { text: "MISSION SEQUENCE"; color: root.muted; font.pixelSize: 10; font.weight: Font.DemiBold }

                PhaseRail {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: mission.phases
                    accent: root.mint
                    ink: root.ink
                    muted: root.muted
                    line: root.line
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumWidth: 470
            spacing: 12

            MissionScene {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 380
                panelColor: root.panel
                borderColor: root.line
                accentColor: root.amber
                mintColor: root.mint
                textColor: root.ink
                mutedColor: root.muted
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 126
                radius: 6
                color: root.panel
                border.color: root.line

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 13
                    spacing: 7
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "EVENT RECORD"; color: root.muted; font.pixelSize: 10; font.weight: Font.DemiBold }
                        Item { Layout.fillWidth: true }
                        Text { text: "UTC"; color: root.muted; font.pixelSize: 9 }
                    }
                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: mission.eventLog
                        spacing: 3
                        clip: true
                        delegate: Text {
                            required property string modelData
                            required property int index
                            width: ListView.view.width
                            text: modelData
                            color: index === 0 ? root.ink : root.muted
                            font.family: "Cascadia Mono"
                            font.pixelSize: 10
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: 294
            Layout.fillHeight: true
            radius: 6
            color: root.panel
            border.color: root.line

            Flickable {
                anchors.fill: parent
                anchors.margins: 14
                contentHeight: sideColumn.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ColumnLayout {
                    id: sideColumn
                    width: parent.width
                    spacing: 11

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "FLIGHT DATA"; color: root.muted; font.pixelSize: 10; font.weight: Font.DemiBold }
                        Item { Layout.fillWidth: true }
                        Rectangle {
                            Layout.preferredWidth: 54
                            Layout.preferredHeight: 20
                            radius: 3
                            color: mission.running ? "#18352c" : root.panelRaised
                            Text { anchors.centerIn: parent; text: mission.running ? "LIVE" : "STBY"; color: mission.running ? root.mint : root.muted; font.pixelSize: 9; font.weight: Font.Bold }
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: 7
                        columnSpacing: 7
                        MetricTile { label: "ALTITUDE"; value: mission.altitude.toFixed(0); unit: "m AGL"; accent: root.amber }
                        MetricTile { label: "GROUND SPEED"; value: mission.groundSpeed.toFixed(0); unit: "km/h"; accent: root.mint }
                        MetricTile { label: "VERT SPEED"; value: mission.verticalSpeed.toFixed(1); unit: "m/s"; accent: mission.verticalSpeed < 0 ? root.amber : root.mint }
                        MetricTile { label: "HEADING"; value: mission.heading.toFixed(0) + "°"; unit: "TRUE"; accent: root.ink }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 72
                        radius: 4
                        color: root.panelRaised
                        border.color: root.line
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 11
                            spacing: 6
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "ENERGY RESERVE"; color: root.muted; font.pixelSize: 9 }
                                Item { Layout.fillWidth: true }
                                Text { text: mission.battery.toFixed(1) + "%"; color: mission.battery >= 30 ? root.ink : root.danger; font.pixelSize: 13; font.weight: Font.Bold }
                            }
                            ProgressBar {
                                Layout.fillWidth: true
                                value: mission.battery / 100
                                background: Rectangle { implicitHeight: 7; radius: 2; color: "#26343a" }
                                contentItem: Item {
                                    implicitHeight: 7
                                    Rectangle { width: parent.width * mission.battery / 100; height: parent.height; radius: 2; color: mission.battery >= 30 ? root.mint : root.danger }
                                }
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: root.line }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "DISPATCH GATES"; color: root.muted; font.pixelSize: 10; font.weight: Font.DemiBold }
                        Item { Layout.fillWidth: true }
                        Text { text: mission.clearanceGranted ? "READY" : "PENDING"; color: mission.clearanceGranted ? root.mint : root.amber; font.pixelSize: 9; font.weight: Font.Bold }
                    }

                    Repeater {
                        model: mission.checklist
                        delegate: RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 8
                            Rectangle {
                                Layout.preferredWidth: 18
                                Layout.preferredHeight: 18
                                radius: 3
                                color: modelData.complete ? "#18352c" : "#342c20"
                                border.color: modelData.complete ? root.mint : root.amber
                                Text { anchors.centerIn: parent; text: modelData.complete ? "✓" : "·"; color: modelData.complete ? root.mint : root.amber; font.pixelSize: 12; font.weight: Font.Bold }
                            }
                            Text { Layout.fillWidth: true; text: modelData.label; color: modelData.complete ? root.ink : root.muted; font.pixelSize: 10; wrapMode: Text.WordWrap }
                        }
                    }

                    CommandButton {
                        Layout.fillWidth: true
                        text: mission.clearanceGranted ? "CLEARANCE ACTIVE" : "REQUEST UTM CLEARANCE"
                        enabled: !mission.clearanceGranted && !mission.running && mission.utmConnected
                        fill: mission.clearanceGranted ? "#18352c" : root.panelRaised
                        foreground: mission.clearanceGranted ? root.mint : root.ink
                        outline: mission.clearanceGranted ? root.mint : root.line
                        onClicked: mission.requestClearance()
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "UTM SIMULATION LINK"; color: root.muted; font.pixelSize: 9 }
                        Item { Layout.fillWidth: true }
                        Switch { checked: mission.utmConnected; enabled: !mission.running; onToggled: mission.setUtmConnected(checked) }
                    }
                }
            }
        }
    }
}