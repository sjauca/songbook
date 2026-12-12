pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

Column {
    id: sheet

    property var blocks: []
    property bool hideChords: false
    property int fontSize: 17

    spacing: 8

    FontMetrics {
        id: metrics
        font.pixelSize: sheet.fontSize
    }

    Repeater {
        model: sheet.blocks

        delegate: Rectangle {
            id: block
            required property var modelData
            readonly property int pad: modelData.boxed ? 10 : 0

            width: sheet.width
            height: lines.implicitHeight + 2 * pad
            radius: 8
            color: modelData.boxed ? Qt.rgba(0.5, 0.5, 0.5, 0.15) : "transparent"

            Column {
                id: lines
                x: block.pad
                y: block.pad
                width: block.width - 2 * block.pad
                spacing: Math.round(sheet.fontSize * 0.5)

                Repeater {
                    model: block.modelData.lines

                    delegate: Item {
                        id: line
                        required property var modelData

                        width: lines.width
                        height: modelData.words.length > 0 ? flow.implicitHeight : metrics.height
                        visible: !(sheet.hideChords && modelData.chordOnly)

                        Flow {
                            id: flow
                            width: parent.width
                            spacing: metrics.advanceWidth(" ")

                            Repeater {
                                model: line.modelData.words

                                delegate: Row {
                                    id: word
                                    required property var modelData

                                    Repeater {
                                        model: word.modelData

                                        delegate: Column {
                                            id: piece
                                            required property var modelData

                                            Label {
                                                visible: !sheet.hideChords && line.modelData.hasChords
                                                text: piece.modelData.chord !== "" ? piece.modelData.chord : " "
                                                font.pixelSize: sheet.fontSize
                                                font.bold: true
                                                color: Theme.accent
                                            }

                                            Label {
                                                text: piece.modelData.text
                                                font.pixelSize: sheet.fontSize
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Label {
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: 6
                visible: block.modelData.boxed && block.modelData.label !== ""
                text: block.modelData.label
                font.pixelSize: sheet.fontSize
                font.bold: true
            }
        }
    }
}
