pragma ComponentBehavior: Bound

import QtQuick

// A chord diagram drawn from fret and finger data: name on top, open-string circles and
// crosses, a nut (or the starting fret, for a shape up the neck), the frets, and numbered
// finger dots. Fingers that hold several strings at the same fret are drawn as one barre;
// without finger numbers, every fretted string gets a plain dot.
// Drawn on a fixed 200×255 grid and scaled to fit. The grid lines are drawn unscaled, on whole
// device pixels, so they all come out the same thickness. app/songsharer.cpp draws the same
// for PDFs.
Item {
    id: root

    property string name
    // SongLibrary.guitarShape() or ukuleleShape(): { frets, fingers, baseFret, fretCount }.
    // Frets are absolute (0 open, -1 not played); fingers may be empty.
    property var shape: ({})

    readonly property var frets: shape.frets ?? []
    readonly property var fingers: shape.fingers ?? []
    readonly property int baseFret: shape.baseFret ?? 1
    readonly property int stringCount: frets.length
    readonly property int fretCount: shape.fretCount ?? 4
    readonly property real gridLeft: 40
    readonly property real gridRight: 160
    readonly property real gridTop: 92
    readonly property real gridBottom: 240
    readonly property real stringGap: stringCount > 1 ? (gridRight - gridLeft) / (stringCount - 1) : 0
    readonly property real fretGap: (gridBottom - gridTop) / fretCount
    // Smaller than the string spacing (24 on a guitar), so dots on neighbouring strings don't touch
    readonly property real dotSize: Math.min(26, stringGap - 3)

    // The grid's scale, and where its 200×255 area sits in this item
    readonly property real gridScale: Math.min(width / 200, height / 255)
    readonly property real originX: (width - 200 * gridScale) / 2
    readonly property real originY: (height - 255 * gridScale) / 2
    readonly property real pixelRatio: Screen.devicePixelRatio
    // Line thickness: 2 grid units, rounded to whole device pixels (at least one)
    readonly property real lineWidth: Math.max(1, Math.round(2 * gridScale * pixelRatio)) / pixelRatio

    // Where a line centred on a grid position starts, in this item's coordinates, on a whole
    // device pixel
    function lineX(gridX) {
        return Math.round((originX + gridX * gridScale - lineWidth / 2) * pixelRatio) / pixelRatio
    }
    function lineY(gridY) {
        return Math.round((originY + gridY * gridScale - lineWidth / 2) * pixelRatio) / pixelRatio
    }

    // Barres: one entry per (finger, fret) held on two or more strings, spanning the outermost
    // of those strings
    readonly property var barres: {
        const found = {}
        for (let i = 0; i < stringCount; ++i) {
            if (finger(i) <= 0 || frets[i] <= 0)
                continue
            const key = finger(i) + ":" + frets[i]
            if (found[key])
                found[key].last = i
            else
                found[key] = { finger: finger(i), fret: frets[i], first: i, last: i }
        }
        return Object.values(found).filter(b => b.last > b.first)
    }

    function finger(string) {
        return fingers[string] ?? 0
    }

    function inBarre(string) {
        return barres.some(b => b.finger === finger(string) && b.fret === frets[string])
    }

    // Vertical centre of a fret's space on the grid
    function fretY(fret) {
        return gridTop + (fret - baseFret + 0.5) * fretGap
    }

    implicitWidth: 200
    implicitHeight: 255

    // Strings, frets, and the nut (or a plain top line, for a shape up the neck)
    Item {
        id: grid
        anchors.fill: parent

        readonly property real leftEdge: root.lineX(root.gridLeft)
        readonly property real rightEdge: root.lineX(root.gridRight) + root.lineWidth
        readonly property real topEdge: root.lineY(root.gridTop)
        readonly property real bottomEdge: root.lineY(root.gridBottom) + root.lineWidth

        // Top line; for the nut, thicker upwards
        Rectangle {
            readonly property real thickness: root.baseFret === 1
                ? Math.max(1, Math.round(7 * root.gridScale * root.pixelRatio)) / root.pixelRatio
                : root.lineWidth
            x: grid.leftEdge
            y: grid.topEdge + root.lineWidth - thickness
            width: grid.rightEdge - grid.leftEdge
            height: thickness
            color: "black"
        }

        Repeater {
            model: root.stringCount

            delegate: Rectangle {
                required property int index
                x: root.lineX(root.gridLeft + index * root.stringGap)
                y: grid.topEdge
                width: root.lineWidth
                height: grid.bottomEdge - grid.topEdge
                color: "black"
            }
        }

        Repeater {
            model: root.fretCount

            delegate: Rectangle {
                required property int index
                x: grid.leftEdge
                y: root.lineY(root.gridTop + (index + 1) * root.fretGap)
                width: grid.rightEdge - grid.leftEdge
                height: root.lineWidth
                color: "black"
            }
        }
    }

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

        Text {
            visible: root.baseFret > 1
            // Clear of a dot or barre end on the last string
            x: root.gridRight + root.dotSize / 2 + 3
            y: root.gridTop
            height: root.fretGap
            verticalAlignment: Text.AlignVCenter
            text: root.baseFret + "fr"
            font.pixelSize: 13
            color: "black"
        }

        Repeater {
            model: root.barres

            delegate: Rectangle {
                id: barre
                required property var modelData
                x: root.gridLeft + modelData.first * root.stringGap - root.dotSize / 2
                y: root.fretY(modelData.fret) - root.dotSize / 2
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
                y: root.fretY(root.frets[index]) - root.dotSize / 2
                width: root.dotSize
                height: root.dotSize
                radius: root.dotSize / 2
                color: "black"

                Text {
                    anchors.centerIn: parent
                    visible: root.finger(dot.index) > 0
                    text: root.finger(dot.index)
                    font.pixelSize: 15
                    color: "white"
                }
            }
        }
    }
}
