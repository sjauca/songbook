import QtQuick
import QtQuick.Controls.Basic

// Toolbar button with no background except while pressed. Shows an icon, text, or both.
ToolButton {
    id: control

    // An Icon name, or empty for a text-only button
    property string iconName
    property real iconSize: text === "" ? 24 : 18

    // Like PillButton: taking focus when tapped closes the search keyboard
    focusPolicy: Qt.ClickFocus

    // The background's minimum size can make the button wider than its content, so the content
    // is centred rather than left at the start of the content area
    contentItem: Item {
        implicitWidth: row.implicitWidth
        implicitHeight: row.implicitHeight

        Row {
            id: row
            anchors.centerIn: parent
            spacing: 2

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: control.iconName !== ""
                name: control.iconName
                width: control.iconSize
                height: width
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: control.text !== ""
                text: control.text
                font: control.font
                color: Theme.accent
            }
        }
    }

    background: Rectangle {
        implicitWidth: 40
        implicitHeight: 40
        radius: 10
        color: control.down ? Theme.subtleFill : "transparent"
    }
}
