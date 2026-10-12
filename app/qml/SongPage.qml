pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtCore

Page {
    id: page

    required property var song

    signal backRequested()
    signal settingsRequested()

    // The capo the song was composed with (0 for none)
    readonly property int baseCapo: song.capo
    // The capo the player chooses. Changing it keeps the song sounding the same and changes the
    // chord shapes: moving the capo down a fret means shapes a semitone higher.
    property int capoKey: baseCapo
    // Changes the key the song sounds in, in semitones, for example to suit a singer's range.
    property int transpose: 0
    readonly property int capoShift: baseCapo - capoKey
    // Total shift applied to every chord on the page: the capo's shape change plus the key change.
    readonly property int semitones: capoShift + transpose
    property int textSize: 17
    property bool hideChords: false
    property bool showDetails: false
    // "guitar" or "ukulele": which chord diagrams to show. Starts from the Settings default and
    // can be switched for this song without changing that default.
    property string instrument: Preferences.defaultInstrument
    property bool showCapoPicker: false
    // Whether the bottom panel (transpose, capo, hide chords) is open. When closed, only a small
    // button in the bottom-right corner remains, leaving the page to the song.
    property bool controlsOpen: false
    readonly property string progression: SongLibrary.progressionLine(page.song.progression)
    readonly property string chordSource: page.progression + "\n" + page.song.lyrics
    readonly property bool hasChords: SongLibrary.chordsUsed(page.chordSource, 0).length > 0
    readonly property bool hasDetails: page.song.strummingPattern !== "" || hasChords
    // The song's first chord before and after transposing, to show what the key change does
    // without having to know the song's key. Simplified to a key-like name (root, plus "m" if
    // minor): C/G shows as C, C#m7 as C#m.
    readonly property string firstChord: hasChords ? SongLibrary.simplifiedChord(SongLibrary.chordsUsed(page.chordSource, capoShift)[0]) : ""
    readonly property string firstChordTransposed: hasChords ? SongLibrary.simplifiedChord(SongLibrary.chordsUsed(page.chordSource, semitones)[0]) : ""
    readonly property string details: [page.song.type, page.song.author].filter(part => part !== "").join(" · ")

    background: Rectangle {
        color: Theme.reading
    }

    // Reading preferences carry over between songs and launches. Capo and transpose don't:
    // they belong to one song. The bottom panel starts closed on every song.
    Settings {
        category: "reading"
        property alias textSize: page.textSize
        property alias hideChords: page.hideChords
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ToolBar {
            Layout.fillWidth: true

            background: Rectangle {
                color: Theme.reading
            }

            RowLayout {
                anchors.fill: parent

                FlatToolButton {
                    iconName: "chevronLeft"
                    text: qsTr("Songs")
                    onClicked: page.backRequested()
                }

                Item {
                    Layout.fillWidth: true
                }

                // Shares the song as a PDF, exactly as currently shown
                FlatToolButton {
                    iconName: "share"
                    iconSize: 20
                    Accessible.name: qsTr("Share as PDF")
                    onClicked: SongSharer.share(page.song, page.semitones, page.capoKey, page.hideChords, page.instrument)
                }

                FlatToolButton {
                    text: "A−"
                    enabled: page.textSize > 10
                    opacity: enabled ? 1 : 0.4
                    Accessible.name: qsTr("Smaller text")
                    onClicked: page.textSize -= 1
                }

                FlatToolButton {
                    text: "A+"
                    enabled: page.textSize < 32
                    opacity: enabled ? 1 : 0.4
                    Accessible.name: qsTr("Larger text")
                    onClicked: page.textSize += 1
                }

                FlatToolButton {
                    iconName: "gear"
                    Accessible.name: qsTr("Settings")
                    onClicked: page.settingsRequested()
                }
            }
        }

        Flickable {
            id: flick
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            // With the panel closed, extra room at the end lets the last lines scroll clear of
            // the corner button
            contentHeight: content.implicitHeight + 32 + (page.controlsOpen ? 0 : 56)
            clip: true

            ColumnLayout {
                id: content
                x: 12
                y: 12
                width: flick.width - 24
                spacing: 8

                Label {
                    Layout.fillWidth: true
                    text: page.song.title
                    font.pixelSize: 30
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                Label {
                    Layout.fillWidth: true
                    visible: page.details !== ""
                    text: page.details
                    font.pixelSize: 15
                    color: Theme.secondaryText
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    spacing: 12

                    // No capo line at all for songs written without one
                    Label {
                        visible: page.song.capo !== 0
                        text: qsTr("Capo %1").arg(page.song.capo)
                        font.pixelSize: 15
                        color: Theme.secondaryText
                    }

                    PillButton {
                        visible: page.hasDetails
                        text: qsTr("Chords")
                        trailingIcon: page.showDetails ? "chevronUp" : "chevronDown"
                        checked: page.showDetails
                        onClicked: page.showDetails = !page.showDetails
                    }
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    visible: page.showDetails && page.hasChords
                    spacing: 8

                    Repeater {
                        model: [
                            { instrument: "guitar", label: qsTr("Guitar") },
                            { instrument: "ukulele", label: qsTr("Ukulele") },
                        ]

                        delegate: PillButton {
                            required property var modelData
                            text: modelData.label
                            checked: page.instrument === modelData.instrument
                            outlineWhenChecked: true
                            onClicked: page.instrument = modelData.instrument
                        }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    visible: page.showDetails
                    columns: 4
                    columnSpacing: 8
                    rowSpacing: 8

                    Repeater {
                        model: page.showDetails ? SongLibrary.chordsUsed(page.chordSource, page.semitones) : []

                        // Guitar diagrams are bundled images; ukulele diagrams are drawn from
                        // fret data. Either way, a chord without one gets a "no diagram" tile.
                        delegate: Item {
                            id: diagram
                            required property string modelData
                            readonly property bool ukulele: page.instrument === "ukulele"
                            readonly property url source: ukulele ? "" : SongLibrary.diagramSource(modelData)
                            readonly property var shape: ukulele ? SongLibrary.ukuleleShape(modelData) : ({})
                            readonly property bool available: ukulele ? shape.frets !== undefined
                                                                      : source.toString() !== ""

                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.preferredHeight: !available ? width
                                                    : ukulele ? width * 255 / 200
                                                    : image.implicitWidth > 0 ? width * image.implicitHeight / image.implicitWidth
                                                    : width

                            Rectangle {
                                anchors.fill: parent
                                visible: diagram.available
                                radius: 6
                                color: Theme.diagramTile
                            }

                            Image {
                                id: image
                                anchors.fill: parent
                                anchors.margins: 4
                                visible: diagram.available && !diagram.ukulele
                                source: diagram.source
                                sourceSize.width: 320
                                fillMode: Image.PreserveAspectFit
                                asynchronous: true
                            }

                            ChordDiagram {
                                anchors.fill: parent
                                anchors.margins: 4
                                visible: diagram.available && diagram.ukulele
                                name: diagram.modelData
                                frets: diagram.shape.frets ?? []
                                fingers: diagram.shape.fingers ?? []
                            }

                            Rectangle {
                                anchors.fill: parent
                                visible: !diagram.available
                                radius: 8
                                color: Qt.rgba(0.5, 0.5, 0.5, 0.15)

                                Column {
                                    anchors.centerIn: parent
                                    spacing: 4

                                    Label {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: diagram.modelData
                                        font.bold: true
                                    }

                                    Label {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: qsTr("no diagram")
                                        font.pixelSize: 11
                                        opacity: 0.7
                                    }
                                }
                            }
                        }
                    }
                }

                Label {
                    visible: page.showDetails && page.song.strummingPattern !== ""
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Strumming:")
                    font.bold: true
                }

                StrummingPattern {
                    visible: page.showDetails && page.song.strummingPattern !== ""
                    Layout.alignment: Qt.AlignHCenter
                    pattern: page.song.strummingPattern
                }

                Label {
                    visible: page.showDetails && page.song.shapes !== ""
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    text: qsTr("How to play:")
                    font.bold: true
                }

                // The fingerings are for the song as written, so they're replaced by a note once
                // the capo or key changes
                Label {
                    visible: page.showDetails && page.song.shapes !== "" && page.semitones === 0
                    Layout.alignment: Qt.AlignHCenter
                    text: page.song.shapes
                    font.family: SongLibrary.monospaceFamily()
                    font.pixelSize: 15
                }

                Label {
                    visible: page.showDetails && page.song.shapes !== "" && page.semitones !== 0
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Shown for the original key and capo")
                    font.pixelSize: 14
                    color: Theme.secondaryText
                }

                ChordSheet {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    visible: page.progression !== "" && !page.hideChords
                    blocks: visible ? SongLibrary.sheet(page.progression, page.semitones) : []
                    fontSize: page.textSize
                }

                ChordSheet {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    blocks: SongLibrary.sheet(page.song.lyrics, page.semitones)
                    hideChords: page.hideChords
                    fontSize: page.textSize
                }
            }

            ScrollIndicator.vertical: ScrollIndicator {}
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.margins: 8
            visible: page.controlsOpen
            implicitHeight: controls.implicitHeight + 16
            radius: Theme.radius
            color: Theme.raised

            ColumnLayout {
                id: controls
                x: 8
                y: 8
                width: parent.width - 16
                spacing: 8

                TabBar {
                    Layout.fillWidth: true
                    visible: page.showCapoPicker
                    spacing: 4
                    currentIndex: page.capoKey
                    onCurrentIndexChanged: page.capoKey = currentIndex

                    background: Item {}

                    Repeater {
                        model: 12

                        TabButton {
                            id: capoButton
                            required property int index
                            text: index

                            background: Rectangle {
                                implicitHeight: 36
                                radius: 8
                                color: capoButton.checked ? Theme.selectedFill : Theme.subtleFill

                                // Marks the capo the song is written for, so getting back to it
                                // is one tap (this replaced a separate Reset button)
                                Rectangle {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 4
                                    visible: capoButton.index === page.baseCapo
                                    width: 4
                                    height: 4
                                    radius: 2
                                    color: capoButton.checked ? Theme.selectedText : Theme.text
                                }
                            }

                            contentItem: Text {
                                text: capoButton.text
                                font: capoButton.font
                                color: capoButton.checked ? capoButton.palette.highlightedText : capoButton.palette.buttonText
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                }

                // Slightly tighter than the other rows, so the value fits at full size on narrow
                // (375 point) phones
                RowLayout {
                    Layout.fillWidth: true
                    visible: page.hasChords
                    spacing: 6

                    Label {
                        text: qsTr("Transpose")
                        font.pixelSize: 14
                    }

                    PillButton {
                        text: "−"
                        leftPadding: 11
                        rightPadding: 11
                        enabled: page.transpose > -11
                        onClicked: page.transpose -= 1
                    }

                    // e.g. "+2: F#m→G#m". A fixed size, so it fits the same on every device, and
                    // shrinks (rather than being cut off) for a rare long chord name like F#maj7.
                    Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: page.transpose === 0
                              ? qsTr("Original")
                              : (page.transpose > 0 ? "+" : "−") + Math.abs(page.transpose)
                                + ": " + page.firstChord + "→" + page.firstChordTransposed
                        font.pixelSize: 15
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 10
                    }

                    PillButton {
                        text: "+"
                        leftPadding: 11
                        rightPadding: 11
                        enabled: page.transpose < 11
                        onClicked: page.transpose += 1
                    }

                    // Always takes its space, and is only shown when there's a transpose to
                    // undo, so that − and + never move while being tapped
                    Item {
                        implicitWidth: transposeReset.implicitWidth
                        implicitHeight: transposeReset.implicitHeight

                        PillButton {
                            id: transposeReset
                            visible: page.transpose !== 0
                            text: qsTr("Reset")
                            onClicked: page.transpose = 0
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    PillButton {
                        text: page.capoKey === 0 ? qsTr("No capo") : qsTr("Play at capo %1").arg(page.capoKey)
                        trailingIcon: page.showCapoPicker ? "chevronDown" : "chevronUp"
                        checked: page.showCapoPicker
                        onClicked: page.showCapoPicker = !page.showCapoPicker
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    PillButton {
                        visible: page.hasChords
                        text: page.hideChords ? qsTr("Show chords") : qsTr("Hide chords")
                        onClicked: page.hideChords = !page.hideChords
                    }

                    // Closes the panel. Sits exactly where the corner button that opens it
                    // does, so opening and closing is the same tap in the same place.
                    PillButton {
                        leftPadding: 9
                        rightPadding: 9
                        trailingIcon: "chevronDown"
                        Accessible.name: qsTr("Hide controls")
                        onClicked: page.controlsOpen = false
                    }
                }
            }
        }
    }

    // A ring in the page colour around the corner button, so it stands out from whatever lyrics
    // or repeat boxes scroll underneath it
    Rectangle {
        anchors.centerIn: openControls
        visible: openControls.visible
        width: openControls.width + 8
        height: openControls.height + 8
        radius: height / 2
        color: Theme.reading
    }

    // Opens the bottom panel. Floats over the song in the corner, 16 from the edges, which is
    // where the panel's close button ends up (the panel's 8 margin plus its 8 padding).
    PillButton {
        id: openControls
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 16
        visible: !page.controlsOpen
        leftPadding: 9
        rightPadding: 9
        trailingIcon: "chevronUp"
        Accessible.name: qsTr("Show controls")
        onClicked: page.controlsOpen = true
    }
}
