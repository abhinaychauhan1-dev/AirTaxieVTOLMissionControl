import QtQuick

ListView {
    id: rail
    spacing: 0
    clip: true
    interactive: contentHeight > height

    property color accent
    property color ink
    property color muted
    property color line

    delegate: Item {
        id: phaseItem
        required property var modelData
        required property int index
        width: ListView.view.width
        height: 72

        Rectangle { x: 12; y: 0; width: 2; height: parent.height; color: phaseItem.modelData.state === "complete" ? rail.accent : rail.line; visible: phaseItem.index > 0 }
        Rectangle {
            x: 5
            y: 19
            width: 16
            height: 16
            radius: 8
            color: phaseItem.modelData.state === "active" ? rail.accent : phaseItem.modelData.state === "complete" ? "#18352c" : "#1b282e"
            border.color: phaseItem.modelData.state === "pending" ? rail.line : rail.accent
            border.width: 2
            Text { anchors.centerIn: parent; text: phaseItem.modelData.state === "complete" ? "✓" : ""; color: rail.accent; font.pixelSize: 9; font.weight: Font.Bold }
        }

        Column {
            anchors.left: parent.left
            anchors.leftMargin: 34
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 3
            Text {
                width: parent.width
                text: (phaseItem.index + 1).toString().padStart(2, "0") + "  " + phaseItem.modelData.name.toUpperCase()
                color: phaseItem.modelData.state === "active" ? rail.accent : phaseItem.modelData.state === "complete" ? rail.ink : rail.muted
                font.family: "Bahnschrift"
                font.pixelSize: 11
                font.weight: phaseItem.modelData.state === "active" ? Font.Bold : Font.Normal
                elide: Text.ElideRight
            }
            Text { width: parent.width; text: phaseItem.modelData.objective; color: rail.muted; font.family: "Bahnschrift"; font.pixelSize: 9; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight }
        }
    }
}