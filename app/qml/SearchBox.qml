import QtQuick
import QtQuick.Controls.Basic

// Search field with a clear button. Named SearchBox because Qt Quick Controls 6.10+ has its
// own SearchField, which would take precedence over a component of that name.
TextField {
    id: control

    // Emitted by the clear button; the owner decides what clearing means
    signal cleared()

    leftPadding: 12
    rightPadding: clearButton.visible ? clearButton.width + 4 : 12
    // No edit menu (undo, cut, copy, paste…) or selection handles: they aren't useful for a
    // short search, and showing Paste makes iOS ask for clipboard access.
    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoEditMenu | Qt.ImhNoTextHandles

    background: Rectangle {
        implicitHeight: 40
        radius: 10
        color: Theme.subtleFill
    }

    FlatToolButton {
        id: clearButton
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        visible: control.text !== ""
        iconName: "close"
        iconSize: 16
        Accessible.name: qsTr("Clear search")
        focusPolicy: Qt.NoFocus
        onClicked: {
            control.forceActiveFocus()
            control.cleared()
        }
    }
}
