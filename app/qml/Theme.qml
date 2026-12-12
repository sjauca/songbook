pragma Singleton

import QtQuick
import QtCore

// App colours and the title font, with the user's choices saved between launches. The Basic
// style ignores the system palette, so every colour the app uses comes from here.
QtObject {
    id: theme

    // "system" (follows the phone's light/dark setting), or one of the palettes below
    property string mode: "system"
    // A key of titleFonts below; "" is the system font
    property string titleFont: "gelasio"

    // Each palette sets every colour. dark says whether it's a dark theme, which decides the
    // colour scheme requested from the platform (keyboard, status bar text). splashes are
    // soft background blobs on the song list, for the themes that have them.
    readonly property var palettes: ({
        light: {
            label: qsTr("Light"), dark: false,
            background: "#f2f2f7", card: "#ffffff", reading: "#ffffff", raised: "#f2f2f7",
            subtleFill: "#e5e5ea", separator: "#d1d1d6", text: "#000000", secondaryText: "#6c6c70",
            selectedFill: "#000000", selectedText: "#ffffff", diagramTile: "#ffffff", splashes: [],
        },
        dark: {
            label: qsTr("Dark"), dark: true,
            background: "#1c1c1e", card: "#2c2c2e", reading: "#1c1c1e", raised: "#2c2c2e",
            subtleFill: "#3a3a3c", separator: "#48484a", text: "#ffffff", secondaryText: "#98989f",
            selectedFill: "#ffffff", selectedText: "#000000", diagramTile: "#ffffff", splashes: [],
        },
        // Light, with no white anywhere: a deeper parchment behind, lighter cream for cards and
        // song pages, and a soft brown-black instead of pure black
        cream: {
            label: qsTr("Cream"), dark: false,
            background: "#ece0c8", card: "#f7efdd", reading: "#f7efdd", raised: "#ece0c8",
            subtleFill: "#e2d3b5", separator: "#d3c09c", text: "#2e2820", secondaryText: "#7a6c58",
            selectedFill: "#2e2820", selectedText: "#f7efdd", diagramTile: "#f7efdd", splashes: [],
        },
        // Dark, in deep greens with a light sage for selected things. Text is a warm parchment
        // rather than white, so it's softer and distinct from the greens.
        forest: {
            label: qsTr("Forest"), dark: true,
            background: "#13221a", card: "#1c3025", reading: "#152619", raised: "#1c3025",
            subtleFill: "#284232", separator: "#34503f", text: "#e9dfc4", secondaryText: "#a7b298",
            selectedFill: "#c9dfbf", selectedText: "#13221a", diagramTile: "#e9dfc4", splashes: [],
        },
        // Light, with pastel red, yellow and blue: splashes behind the song list, a pale
        // yellow-cream behind songs, soft pink buttons, and pastel blue for selected things
        pastel: {
            label: qsTr("Pastel"), dark: false,
            // Cards are slightly see-through so the splashes show behind them
            background: "#fffcf6", card: "#d9ffffff", reading: "#fff7e2", raised: "#fbecee",
            subtleFill: "#f6dfe5", separator: "#ebd2d9", text: "#272632", secondaryText: "#77737f",
            selectedFill: "#b9d3f0", selectedText: "#1d2b3c", diagramTile: "#fffaf0",
            splashes: ["#f6c4bd", "#fae3a0", "#bcd5f2"],
        },
        // Pastel with blue in place of pink: blue, yellow and aqua splashes, pale blue buttons and
        // panels, and a deeper pastel blue for selected things so they still stand out
        seashell: {
            label: qsTr("Seashell"), dark: false,
            // Cards are slightly see-through so the splashes show behind them
            background: "#fffcf6", card: "#d9ffffff", reading: "#fff7e2", raised: "#eaf1fa",
            subtleFill: "#dce8f6", separator: "#c9d9ec", text: "#272632", secondaryText: "#737683",
            selectedFill: "#93b7e3", selectedText: "#172638", diagramTile: "#fffaf0",
            splashes: ["#bcd5f2", "#fae3a0", "#c4e6e8"],
        },
    })
    readonly property var paletteOrder: ["light", "dark", "cream", "forest", "pastel", "seashell"]

    readonly property string resolved: mode !== "system" ? mode
                                       : Application.styleHints.colorScheme === Qt.ColorScheme.Dark ? "dark"
                                       : "light"
    readonly property var current: palettes[resolved] ?? palettes.light

    readonly property bool dark: current.dark
    readonly property color background: current.background
    readonly property color card: current.card
    // Background for pages of song text
    readonly property color reading: current.reading
    // Panels sitting on the reading background
    readonly property color raised: current.raised
    readonly property color subtleFill: current.subtleFill
    readonly property color separator: current.separator
    readonly property color text: current.text
    readonly property color secondaryText: current.secondaryText
    // Colour for chord names, button text and icons. The main text colour for now; this is
    // where an accent colour would go.
    readonly property color accent: text
    // Selected and "on" states: checked chips, the chosen capo, the main action
    readonly property color selectedFill: current.selectedFill
    readonly property color selectedText: current.selectedText
    readonly property var splashes: current.splashes
    // Behind chord diagrams, which are drawn in black, so always a light colour
    readonly property color diagramTile: current.diagramTile
    readonly property int radius: 12

    // Bundled, so the title looks the same on iOS and Android, whose system fonts differ. All
    // are SIL Open Font License; the licences are next to the font files. weight is used with
    // the variable fonts, which hold every weight in one file.
    readonly property var titleFonts: ({
        gelasio: { label: "Gelasio", family: gelasio.name, weight: Font.Bold, note: qsTr("Georgia-like serif") },
        lora: { label: "Lora", family: lora.name, weight: Font.DemiBold, note: qsTr("Soft, calligraphic serif") },
        dmserif: { label: "DM Serif Display", family: dmserif.name, weight: Font.Normal, note: qsTr("Bold display serif") },
    })
    readonly property var titleFontOrder: ["", "gelasio", "lora", "dmserif"]
    // The title font choice is hidden from Settings for now and the title is always Gelasio. Set
    // to true to offer it again; the saved choice and the other fonts are still supported.
    readonly property bool titleFontChoiceShown: false
    readonly property var titleFontChoice: titleFonts[titleFontChoiceShown ? titleFont : "gelasio"] ?? null
    readonly property string titleFamily: titleFontChoice ? titleFontChoice.family : ""
    readonly property int titleWeight: titleFontChoice ? titleFontChoice.weight : Font.Bold

    readonly property FontLoader gelasio: FontLoader { source: "qrc:/resources/fonts/Gelasio.ttf" }
    readonly property FontLoader lora: FontLoader { source: "qrc:/resources/fonts/Lora.ttf" }
    readonly property FontLoader dmserif: FontLoader { source: "qrc:/resources/fonts/DMSerifDisplay.ttf" }

    onModeChanged: apply()

    // Overriding the platform's colour scheme, rather than only recolouring the app, also
    // switches what the platform draws: the keyboard and the status bar text.
    // The "System" choice (follow the phone's light/dark setting) is hidden from Settings for
    // now: with this many themes, flipping between just Light and Dark with the phone doesn't
    // fit well. Set to true to offer it again; everything else still supports it.
    readonly property bool systemChoiceShown: false

    function apply() {
        // While System is hidden, a saved "system" (including the default on first launch)
        // becomes whichever of Light or Dark the phone is showing, so a visible choice is
        // always selected. Setting mode calls apply() again for the new value.
        if (mode === "system" && !systemChoiceShown) {
            mode = resolved
            return
        }
        if (mode === "system")
            Application.styleHints.colorScheme = undefined
        else
            Application.styleHints.colorScheme = current.dark ? Qt.ColorScheme.Dark : Qt.ColorScheme.Light
    }

    readonly property Settings store: Settings {
        category: "appearance"
        property alias mode: theme.mode
        property alias titleFont: theme.titleFont
    }

    // Also applied on every mode change, which covers the saved mode loading after this runs
    Component.onCompleted: apply()
}
