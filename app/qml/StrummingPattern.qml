pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

Grid {
    id: root

    property string pattern

    columns: 8
    spacing: 8

    Repeater {
        model: root.pattern.length

        delegate: Column {
            id: beat
            required property int index
            readonly property string stroke: root.pattern.charAt(index)

            spacing: 2

            Rectangle {
                width: 35
                height: 35
                radius: 10
                color: Qt.rgba(0.5, 0.5, 0.5, 0.2)

                Label {
                    anchors.centerIn: parent
                    text: beat.stroke === "D" ? "↓" : beat.stroke === "U" ? "↑" : "–"
                    font.pixelSize: 20
                    color: Theme.accent
                }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: beat.index % 2 ? "&" : Math.floor(beat.index / 2) + 1
            }
        }
    }
}
