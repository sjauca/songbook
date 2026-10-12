pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Page {
    id: page

    signal songSelected(var song)
    signal settingsRequested()

    property bool filtersOpen: false
    // 0 when the filters panel is closed, 1 when open; animated so the panel slides rather than jumps
    property real filtersReveal: filtersOpen ? 1 : 0

    Behavior on filtersReveal {
        NumberAnimation {
            duration: 180
            easing.type: Easing.OutCubic
        }
    }

    // Takes focus away from the search box, and Qt closes the keyboard when the box loses focus.
    // Tapping outside a text field doesn't move focus by itself in Qt Quick, so every way of
    // leaving the box calls this: tapping empty space, scrolling the list, and opening a song.
    // (Clearing the box's own focus, rather than giving focus to the page: the page is a focus
    // scope, which would hand active focus straight back to the box.)
    function dismissSearch() {
        search.focus = false
    }

    background: SplashBackground {}

    header: ColumnLayout {
        spacing: 10

        // Taps on the header's empty space. Buttons take focus themselves when tapped (see
        // PillButton), which also takes it from the search box. (Not on the page background: the
        // page accepts presses itself, ahead of its background, so a handler there never sees them.)
        TapHandler {
            onTapped: page.dismissSearch()
        }

        // The title is centred on the page, not in the space left of the settings button
        Item {
            Layout.fillWidth: true
            Layout.topMargin: 12
            implicitHeight: Math.max(title.implicitHeight, settingsButton.implicitHeight)

            Label {
                id: title
                anchors.centerIn: parent
                text: qsTr("Songbook")
                font.family: Theme.titleFamily
                font.weight: Theme.titleWeight
                font.pixelSize: 32
            }

            FlatToolButton {
                id: settingsButton
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                iconName: "gear"
                Accessible.name: qsTr("Settings")
                onClicked: page.settingsRequested()
            }
        }

        SearchBox {
            id: search
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            placeholderText: qsTr("Search titles and lyrics")
            text: SongLibrary.searchText
            onTextEdited: SongLibrary.searchText = text
            onCleared: SongLibrary.searchText = ""
        }

        RowLayout {
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 8

            PillButton {
                text: SongLibrary.activeFilterCount > 0 ? qsTr("Filters · %1").arg(SongLibrary.activeFilterCount)
                                                        : qsTr("Filters")
                trailingIcon: page.filtersOpen ? "chevronUp" : "chevronDown"
                checked: SongLibrary.activeFilterCount > 0
                onClicked: page.filtersOpen = !page.filtersOpen
            }

            // Next to Filters rather than inside the panel, so filters can be cleared in one
            // tap with the panel closed
            PillButton {
                visible: SongLibrary.activeFilterCount > 0
                text: qsTr("Clear")
                onClicked: SongLibrary.clearFilters()
            }

            PillButton {
                visible: Preferences.showRandom
                text: qsTr("Random")
                enabled: SongLibrary.count > 0
                onClicked: SongLibrary.pickRandom()
            }

            // Icon-only, so Filters, Clear, Random and this still fit across a phone
            PillButton {
                visible: Preferences.showRandom && SongLibrary.randomActive
                leftPadding: 9
                rightPadding: 9
                trailingIcon: "close"
                Accessible.name: qsTr("Show all songs")
                onClicked: SongLibrary.clearRandom()
            }

            Item {
                Layout.fillWidth: true
            }

            // Hidden during a random pick, where it would only ever say "1 song"
            Label {
                visible: !SongLibrary.randomActive
                text: SongLibrary.count === 1 ? qsTr("1 song") : qsTr("%1 songs").arg(SongLibrary.count)
                font.pixelSize: 13
                color: Theme.secondaryText
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            Layout.preferredHeight: (filterContent.implicitHeight + 24) * page.filtersReveal
            visible: page.filtersReveal > 0
            clip: true
            radius: Theme.radius
            color: Theme.card

            ColumnLayout {
                id: filterContent
                x: 12
                y: 12
                width: parent.width - 24
                spacing: 8

                FilterChips {
                    title: qsTr("Type")
                    options: SongLibrary.typeOptions
                    selected: SongLibrary.typeFilters
                    onToggled: value => SongLibrary.toggleType(value)
                }

                FilterChips {
                    title: qsTr("Author")
                    options: SongLibrary.authorOptions
                    selected: SongLibrary.authorFilters
                    onToggled: value => SongLibrary.toggleAuthor(value)
                }
            }
        }

        Item {
            implicitHeight: 2
        }
    }

    ListView {
        id: list
        onMovementStarted: page.dismissSearch()

        // Taps on the list's empty space, below the last song
        TapHandler {
            onTapped: page.dismissSearch()
        }
        anchors.fill: parent
        topMargin: 8
        bottomMargin: 16
        spacing: 8
        leftMargin: 16
        rightMargin: 16
        clip: true
        model: SongLibrary

        delegate: ItemDelegate {
            id: row
            required property int index
            required property string title
            required property string author
            required property string type
            required property string snippet
            readonly property string details: [type, author].filter(part => part !== "").join(" · ")

            width: ListView.view.width - ListView.view.leftMargin - ListView.view.rightMargin
            padding: 14
            onClicked: {
                page.dismissSearch()
                page.songSelected(SongLibrary.song(index))
            }

            background: Rectangle {
                radius: Theme.radius
                color: row.down ? Theme.subtleFill : Theme.card
            }

            contentItem: Column {
                spacing: 3

                Label {
                    width: parent.width
                    text: row.title
                    font.pixelSize: 18
                    font.bold: true
                    elide: Text.ElideRight
                }

                Label {
                    width: parent.width
                    visible: row.details !== ""
                    text: row.details
                    font.pixelSize: 13
                    color: Theme.secondaryText
                    elide: Text.ElideRight
                }

                Label {
                    width: parent.width
                    visible: row.snippet !== ""
                    text: "“" + row.snippet + "”"
                    font.pixelSize: 13
                    font.italic: true
                    color: Theme.secondaryText
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }
        }

        ScrollIndicator.vertical: ScrollIndicator {}
    }

    Column {
        anchors.centerIn: parent
        visible: SongLibrary.count === 0
        spacing: 12

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("No songs match")
            color: Theme.secondaryText
        }

        PillButton {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: SongLibrary.searchText !== "" || SongLibrary.activeFilterCount > 0
            text: qsTr("Clear search and filters")
            onClicked: {
                SongLibrary.searchText = ""
                SongLibrary.clearFilters()
            }
        }
    }
}
