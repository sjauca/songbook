pragma Singleton

import QtQuick
import QtCore

// App preferences that aren't about appearance (see Theme.qml for those), saved between launches.
QtObject {
    id: preferences

    // Off by default: the Random button is optional, for those who want it.
    property bool showRandom: false

    // "guitar" or "ukulele": the chord diagrams a song page opens with
    property string defaultInstrument: "guitar"

    // Hiding the button mid-pick would leave the list stuck on one song with no "Show all".
    onShowRandomChanged: {
        if (!showRandom)
            SongLibrary.clearRandom()
    }

    readonly property Settings store: Settings {
        category: "preferences"
        property alias showRandom: preferences.showRandom
        property alias defaultInstrument: preferences.defaultInstrument
    }
}
