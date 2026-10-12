import QtQuick
import QtQuick.Shapes

// Single-colour vector icon, drawn from SVG path data on a 24×24 grid. Using Shapes rather
// than image files keeps icons sharp at any size and lets them follow the theme colour.
Item {
    id: root

    // One of the keys of paths below
    property string name
    property color color: Theme.accent

    // Outline icons are drawn as 2-unit lines; solid ones are filled. The gear's centre hole
    // is a second subpath, cut out by the odd-even fill rule.
    readonly property var paths: ({
        gear: { solid: true, d: "M19.45 9.69 L22.35 10.22 L22.35 13.78 L19.45 14.31 L18.90 15.64 L20.57 18.06 L18.06 20.57 L15.64 18.90 L14.31 19.45 L13.78 22.35 L10.22 22.35 L9.69 19.45 L8.36 18.90 L5.94 20.57 L3.43 18.06 L5.10 15.64 L4.55 14.31 L1.65 13.78 L1.65 10.22 L4.55 9.69 L5.10 8.36 L3.43 5.94 L5.94 3.43 L8.36 5.10 L9.69 4.55 L10.22 1.65 L13.78 1.65 L14.31 4.55 L15.64 5.10 L18.06 3.43 L20.57 5.94 L18.90 8.36 Z M15.40 12 A3.4 3.4 0 1 0 8.60 12 A3.4 3.4 0 1 0 15.40 12 Z" },
        chevronDown: { solid: false, d: "M6 9 L12 15 L18 9" },
        chevronUp: { solid: false, d: "M6 15 L12 9 L18 15" },
        chevronLeft: { solid: false, d: "M15 5 L8 12 L15 19" },
        close: { solid: false, d: "M6 6 L18 18 M18 6 L6 18" },
        // A box open at the top with an arrow rising out of it: the iOS-style share symbol
        share: { solid: false, d: "M12 3 L12 14 M8 7 L12 3 L16 7 M9 10 L6 10 L6 21 L18 21 L18 10 L15 10" },
    })
    readonly property var icon: paths[name] ?? { solid: true, d: "" }

    implicitWidth: 24
    implicitHeight: 24

    Shape {
        width: 24
        height: 24
        anchors.centerIn: parent
        scale: Math.min(root.width, root.height) / 24
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: root.icon.solid ? root.color : "transparent"
            fillRule: ShapePath.OddEvenFill
            strokeColor: root.icon.solid ? "transparent" : root.color
            strokeWidth: root.icon.solid ? 0 : 2
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: root.icon.d
            }
        }
    }
}
