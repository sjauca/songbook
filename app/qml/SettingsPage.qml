pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Page {
    id: page

    // Where Back returns to: "Songs" from the list, "Song" from a song page
    property string backLabel: qsTr("Songs")

    signal backRequested()

    header: ToolBar {
        background: Rectangle {
            color: Theme.background
        }

        RowLayout {
            anchors.fill: parent

            FlatToolButton {
                id: backButton
                iconName: "chevronLeft"
                text: page.backLabel
                onClicked: page.backRequested()
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Settings")
                font.pixelSize: 17
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
            }

            Item {
                implicitWidth: backButton.implicitWidth
            }
        }
    }

    component SectionTitle: Label {
        Layout.leftMargin: 16
        Layout.topMargin: 16
        font.pixelSize: 13
        font.capitalization: Font.AllUppercase
        color: Theme.secondaryText
    }

    component Card: Rectangle {
        default property alias content: cardColumn.data
        Layout.fillWidth: true
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        implicitHeight: cardColumn.implicitHeight + 28
        radius: Theme.radius
        color: Theme.card

        ColumnLayout {
            id: cardColumn
            x: 14
            y: 14
            width: parent.width - 28
            spacing: 12
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: settingsColumn.implicitHeight + 24
        clip: true

        ColumnLayout {
            id: settingsColumn
            width: parent.width
            spacing: 8

            SectionTitle {
                text: qsTr("Song list")
            }

            Card {
                RowLayout {
                    Layout.fillWidth: true

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Show Random button")
                        wrapMode: Text.WordWrap
                    }

                    Switch {
                        checked: Preferences.showRandom
                        onToggled: Preferences.showRandom = checked
                    }
                }
            }

            SectionTitle {
                text: qsTr("Default instrument")
            }

            Card {
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Repeater {
                        model: [
                            { instrument: "guitar", label: qsTr("Guitar") },
                            { instrument: "ukulele", label: qsTr("Ukulele") },
                        ]

                        delegate: PillButton {
                            required property var modelData
                            outlineWhenChecked: true
                            Layout.fillWidth: true
                            text: modelData.label
                            checked: Preferences.defaultInstrument === modelData.instrument
                            onClicked: Preferences.defaultInstrument = modelData.instrument
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Which chord diagrams a song opens with.\nYou can still switch within a song.")
                    font.pixelSize: 13
                    color: Theme.secondaryText
                    wrapMode: Text.WordWrap
                }
            }

            SectionTitle {
                text: qsTr("Library")
            }

            Card {
                Label {
                    Layout.fillWidth: true
                    text: SongLibrary.status
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    spacing: 12

                    PillButton {
                        prominent: true
                        text: SongLibrary.syncing ? qsTr("Syncing…") : qsTr("Sync now")
                        enabled: !SongLibrary.syncing
                        onClicked: SongLibrary.sync()
                    }

                    BusyIndicator {
                        implicitWidth: 28
                        implicitHeight: 28
                        visible: SongLibrary.syncing
                        running: SongLibrary.syncing
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Downloads the latest songs.\nThe last downloaded copy stays available offline.")
                font.pixelSize: 13
                color: Theme.secondaryText
                wrapMode: Text.WordWrap
            }

            SectionTitle {
                text: qsTr("Appearance")
            }

            Card {
                Label {
                    text: qsTr("Theme")
                    font.pixelSize: 13
                    color: Theme.secondaryText
                }

                // System follows the phone's light/dark setting; the rest are fixed palettes
                Flow {
                    Layout.fillWidth: true
                    spacing: 8

                    Repeater {
                        model: Theme.systemChoiceShown ? ["system"].concat(Theme.paletteOrder) : Theme.paletteOrder

                        delegate: PillButton {
                            required property string modelData
                            outlineWhenChecked: true
                            text: modelData === "system" ? qsTr("System") : Theme.palettes[modelData].label
                            checked: Theme.mode === modelData
                            onClicked: Theme.mode = modelData
                        }
                    }
                }

                Label {
                    Layout.topMargin: 8
                    visible: Theme.titleFontChoiceShown
                    text: qsTr("Title font")
                    font.pixelSize: 13
                    color: Theme.secondaryText
                }

                // Each option previews the title in its own font
                Repeater {
                    model: Theme.titleFontChoiceShown ? Theme.titleFontOrder : []

                    delegate: ItemDelegate {
                        id: fontOption
                        required property string modelData
                        readonly property var choice: Theme.titleFonts[modelData] ?? null
                        readonly property bool selected: Theme.titleFont === modelData

                        Layout.fillWidth: true
                        padding: 10
                        onClicked: Theme.titleFont = modelData

                        background: Rectangle {
                            radius: 10
                            color: fontOption.selected ? Theme.subtleFill : "transparent"
                            border.color: fontOption.selected ? Theme.text : Theme.separator
                            border.width: fontOption.selected ? 2 : 1
                        }

                        contentItem: Column {
                            spacing: 2

                            Text {
                                text: qsTr("Songbook")
                                font.family: fontOption.choice ? fontOption.choice.family : ""
                                font.weight: fontOption.choice ? fontOption.choice.weight : Font.Bold
                                font.pixelSize: 26
                                color: Theme.text
                            }

                            Text {
                                text: fontOption.choice ? fontOption.choice.label + " · " + fontOption.choice.note
                                                        : qsTr("System font")
                                font.pixelSize: 12
                                color: Theme.secondaryText
                            }
                        }
                    }
                }
            }
        }
    }
}
