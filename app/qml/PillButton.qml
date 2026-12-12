import QtQuick
import QtQuick.Controls.Basic

// Rounded button used throughout the app. Shown filled when checked, so it doubles as a
// toggle chip.
Button {
    id: control

    // Shown filled even when not checked, for a screen's main action
    property bool prominent: false
    readonly property bool filled: prominent || checked
    // Outline the button when checked, so the selected option stands out even where the
    // selected fill is close to the unselected one (as in the Pastel themes). The outline is the
    // selected text colour, except in dark themes, where that's dark and would vanish against
    // the background, so it's the normal text colour instead.
    property bool outlineWhenChecked: false
    // Optional Icon shown after the text, such as a chevron
    property string trailingIcon
    readonly property color foreground: filled ? Theme.selectedText : Theme.accent

    // Taking focus when tapped means tapping any button moves focus off the search box, which
    // closes the keyboard. (Buttons don't take focus on tap by default on every platform.)
    focusPolicy: Qt.ClickFocus

    leftPadding: 14
    rightPadding: 14
    topPadding: 8
    bottomPadding: 8
    font.pixelSize: 15

    // Sized from the text's natural width; the text only elides if the layout squeezes the
    // button narrower than that. (Binding the text's width to the row's would be circular.)
    contentItem: Item {
        id: contentBox
        readonly property real iconSpace: icon.visible ? icon.width + (label.text !== "" ? content.spacing : 0) : 0
        implicitWidth: label.implicitWidth + iconSpace
        implicitHeight: Math.max(label.implicitHeight, icon.visible ? icon.height : 0)

        Row {
            id: content
            anchors.centerIn: parent
            spacing: 4

            Text {
                id: label
                anchors.verticalCenter: parent.verticalCenter
                visible: text !== ""
                width: Math.min(implicitWidth, contentBox.width - contentBox.iconSpace)
                text: control.text
                font: control.font
                color: control.foreground
                elide: Text.ElideRight
            }

            Icon {
                id: icon
                anchors.verticalCenter: parent.verticalCenter
                visible: control.trailingIcon !== ""
                name: control.trailingIcon
                color: control.foreground
                width: 18
                height: 18
            }
        }
    }

    background: Rectangle {
        implicitHeight: 36
        radius: height / 2
        color: control.filled ? Theme.selectedFill : Theme.subtleFill
        border.color: Theme.dark ? Theme.accent : control.foreground
        border.width: control.outlineWhenChecked && control.checked ? (Theme.mode === "forest" ? 2 : 1.5) : 0
    }

    opacity: !enabled ? 0.4 : down ? 0.7 : 1
}
