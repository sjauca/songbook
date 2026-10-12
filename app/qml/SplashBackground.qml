pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The page background, plus soft blobs of colour for themes that have splashes (Pastel). Each
// blob is a circle filled with a radial gradient that fades to transparent, so the edges are
// soft without a blur effect. Positions are fractions of the page, so they scale with it.
Rectangle {
    id: root

    color: Theme.background

    readonly property var spots: [
        { x: 0.92, y: 0.05, r: 0.60 },
        { x: 0.05, y: 0.40, r: 0.65 },
        { x: 0.90, y: 0.70, r: 0.60 },
        { x: 0.15, y: 0.95, r: 0.55 },
        { x: 0.10, y: 0.05, r: 0.35 },
    ]

    // One blob per spot, cycling through the theme's splash colours
    Repeater {
        model: Theme.splashes.length > 0 ? root.spots.length : 0

        delegate: Shape {
            id: blob
            required property int index
            readonly property var spot: root.spots[index]
            readonly property real radius: root.width * spot.r
            readonly property color tint: Theme.splashes[index % Theme.splashes.length]

            x: root.width * spot.x - radius
            y: root.height * spot.y - radius
            width: radius * 2
            height: radius * 2
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: "transparent"
                fillGradient: RadialGradient {
                    centerX: blob.radius
                    centerY: blob.radius
                    centerRadius: blob.radius
                    focalX: blob.radius
                    focalY: blob.radius
                    GradientStop { position: 0.0; color: Qt.alpha(blob.tint, 0.95) }
                    GradientStop { position: 0.55; color: Qt.alpha(blob.tint, 0.55) }
                    GradientStop { position: 1.0; color: Qt.alpha(blob.tint, 0) }
                }

                PathAngleArc {
                    centerX: blob.radius
                    centerY: blob.radius
                    radiusX: blob.radius
                    radiusY: blob.radius
                    startAngle: 0
                    sweepAngle: 360
                }
            }
        }
    }
}
