import QtQuick
import QtQuick.Layouts

Rectangle {
    id: tile
    Layout.fillWidth: true
    Layout.preferredHeight: 86
    radius: 4
    color: "#1b282e"
    border.color: "#304047"

    property string label
    property string value
    property string unit
    property color accent: "#eef4f1"

    Rectangle { width: 3; height: parent.height - 16; anchors.left: parent.left; anchors.leftMargin: 7; anchors.verticalCenter: parent.verticalCenter; radius: 1; color: tile.accent }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 17
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        Text { width: parent.width; text: tile.label; color: "#8fa2a6"; font.family: "Bahnschrift"; font.pixelSize: 8; elide: Text.ElideRight }
        Text { width: parent.width; text: tile.value; color: tile.accent; font.family: "Bahnschrift"; font.pixelSize: 21; font.weight: Font.DemiBold; elide: Text.ElideRight }
        Text { text: tile.unit; color: "#8fa2a6"; font.family: "Bahnschrift"; font.pixelSize: 8 }
    }
}