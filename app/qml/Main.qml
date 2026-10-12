pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: window
    width: 420
    height: 860
    visible: true
    title: qsTr("Songbook")
    color: Theme.background

    palette.window: Theme.background
    palette.windowText: Theme.text
    palette.base: Theme.card
    palette.alternateBase: Theme.subtleFill
    palette.text: Theme.text
    palette.button: Theme.subtleFill
    palette.buttonText: Theme.text
    palette.highlight: Theme.selectedFill
    palette.highlightedText: Theme.selectedText
    palette.placeholderText: "#8e8e93"
    palette.light: Theme.dark ? "#48484a" : "#ffffff"
    palette.midlight: Theme.dark ? "#3a3a3c" : "#d1d1d6"
    palette.mid: Theme.dark ? "#636366" : "#c7c7cc"
    palette.dark: "#8e8e93"
    palette.shadow: "#000000"
    palette.brightText: "#ffffff"
    palette.link: Theme.accent
    palette.toolTipBase: Theme.subtleFill
    palette.toolTipText: Theme.text

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: SongListPage {
            onSongSelected: song => stack.push(songPageComponent, { song: song })
            onSettingsRequested: stack.push(settingsPageComponent)
        }
    }

    Component {
        id: songPageComponent
        SongPage {
            onBackRequested: stack.pop()
            onSettingsRequested: stack.push(settingsPageComponent, { backLabel: qsTr("Song") })
        }
    }

    Component {
        id: settingsPageComponent
        SettingsPage {
            onBackRequested: stack.pop()
        }
    }

    onClosing: close => {
        if (stack.depth > 1) {
            close.accepted = false
            stack.pop()
        }
    }
}
