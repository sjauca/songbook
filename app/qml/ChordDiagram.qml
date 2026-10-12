pragma ComponentBehavior: Bound

import QtQuick

// A chord diagram drawn from fret and finger data, styled to match the bundled guitar
// diagram images: name on top, open-string circles, a nut, four frets, and numbered finger
// dots. Fingers that hold several strings at the same fret are drawn as one barre.
// Drawn on a fixed 200×255 grid (the guitar images' size) and scaled to fit.
Item {
    id: root

    property string name
    property var frets: []
    property var fingers: []

    // Both lists must cover a string before it's drawn: when a new shape is set, frets and
    // fingers are assigned one at a time, so for a moment one can be longer than the other
    readonly property int stringCount: Math.min(frets.length, fingers.length)
    readonly property int fretCount: 4
    readonly property real gridLeft: 40
    readonly property real gridRight: 160
    readonly property real gridTop: 92
    readonly property real gridBottom: 240
    readonly property real stringGap: stringCount > 1 ? (gridRight - gridLeft) / (stringCount - 1) : 0
    readonly property real fretGap: (gridBottom - gridTop) / fretCount
    readonly property real dotSize: 26

    // Barres: one entry per (finger, fret) held on two or more strings, spanning the outermost
    // of those strings
    readonly property var barres: {
        const found = {}
        for (let i = 0; i < stringCount; ++i) {
            if (fingers[i] <= 0 || frets[i] <= 0)
                continue
            const key = fingers[i] + ":" + frets[i]
            if (found[key])
                found[key].last = i
            else
                found[key] = { finger: fingers[i], fret: frets[i], first: i, last: i }
        }
        return Object.values(found).filter(b => b.last > b.first)
    }

    function inBarre(string) {
        return barres.some(b => b.finger === fingers[string] && b.fret === frets[string])
    }

    implicitWidth: 200
    implicitHeight: 255

    Item {
        width: 200
        height: 255
        anchors.centerIn: parent
        scale: Math.min(root.width / 200, root.height / 255)

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 8
            text: root.name
            font.pixelSize: 26
            color: "black"
        }

        // Open strings get a circle above the nut; strings not played get a cross
        Repeater {
            model: root.stringCount

            delegate: Item {
                id: marker
                required property int index
                x: root.gridLeft + index * root.stringGap - 9
                y: 56
                width: 18
                height: 18

                Rectangle {
                    anchors.fill: parent
                    visible: root.frets[marker.index] === 0
                    radius: width / 2
                    color: "transparent"
                    border.color: "black"
                    border.width: 2
                }

                Text {
                    anchors.centerIn: parent
                    visible: root.frets[marker.index] < 0
                    text: "✕"
                    font.pixelSize: 18
                    color: "black"
                }
            }
        }

        // Nut
        Rectangle {
            x: root.gridLeft - 1
            y: root.gridTop - 6
            width: root.gridRight - root.gridLeft + 2
            height: 7
            color: "black"
        }

        Repeater {
            model: root.stringCount

            delegate: Rectangle {
                required property int index
                x: root.gridLeft + index * root.stringGap - 1
                y: root.gridTop
                width: 2
                height: root.gridBottom - root.gridTop
                color: "black"
            }
        }

        Repeater {
            model: root.fretCount

            delegate: Rectangle {
                required property int index
                x: root.gridLeft
                y: root.gridTop + (index + 1) * root.fretGap - 1
                width: root.gridRight - root.gridLeft
                height: 2
                color: "black"
            }
        }

        Repeater {
            model: root.barres

            delegate: Rectangle {
                id: barre
                required property var modelData
                x: root.gridLeft + modelData.first * root.stringGap - root.dotSize / 2
                y: root.gridTop + (modelData.fret - 0.5) * root.fretGap - root.dotSize / 2
                width: (modelData.last - modelData.first) * root.stringGap + root.dotSize
                height: root.dotSize
                radius: height / 2
                color: "black"

                Text {
                    anchors.centerIn: parent
                    text: barre.modelData.finger
                    font.pixelSize: 15
                    color: "white"
                }
            }
        }

        Repeater {
            model: root.stringCount

            delegate: Rectangle {
                id: dot
                required property int index
                visible: root.frets[index] > 0 && !root.inBarre(index)
                x: root.gridLeft + index * root.stringGap - root.dotSize / 2
                y: root.gridTop + (root.frets[index] - 0.5) * root.fretGap - root.dotSize / 2
                width: root.dotSize
                height: root.dotSize
                radius: root.dotSize / 2
                color: "black"

                Text {
                    anchors.centerIn: parent
                    visible: root.fingers[dot.index] > 0
                    text: root.fingers[dot.index]
                    font.pixelSize: 15
                    color: "white"
                }
            }
        }
    }
}
