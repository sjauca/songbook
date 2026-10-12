pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// One multi-select filter: a heading and a chip per option. Tapping a chip emits toggled()
// rather than changing anything itself, so the selection stays owned by SongLibrary.
ColumnLayout {
    id: root

    property string title
    property var options: []
    property var selected: []

    signal toggled(string value)

    Layout.fillWidth: true
    spacing: 6
    // A library with no values for this field has nothing to filter on
    visible: options.length > 0

    Label {
        text: root.title
        font.pixelSize: 13
        font.capitalization: Font.AllUppercase
        color: Theme.secondaryText
    }

    Flow {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            model: root.options

            delegate: PillButton {
                required property string modelData
                text: modelData
                checked: root.selected.indexOf(modelData) >= 0
                onClicked: root.toggled(modelData)
            }
        }
    }
}
