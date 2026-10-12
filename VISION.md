# Songbook — Project Vision and Status

Last updated: 2026-10-07. This is the master document for the project: what the app is, what's built, what's left, and what's waiting on a decision. README.md covers how to build and where things live in the code.

## Goal

A cross-platform (iOS + Android) songbook app, maintained from a single codebase, that displays songs with chords for guitar and ukulele. Heavily inspired by the **ISGP Song Book – BC** app (React Native, by Borna Noureddin, songs in a Supabase database), whose songs are used here with the developer's verbal permission. No dependency on CloudKit, Supabase, or any service of our own: the app reads a JSON file.

(Earlier notes called the starting point the "RY Songbook", a friend's SwiftUI/CloudKit app. The bundled guitar chord images came from that app's `Chords.bundle`. See "Waiting on decisions".)

## Status at a glance

- **Built and working on the macOS dev build**, with unit tests passing (47 checks) and the Android APK and iOS app both building. Most features have only been checked in desktop screenshots and simulated taps, **not yet on a phone** (see "Not yet done").
- **Library:** 75 bundled songs: 24 chosen from the ISGP Song Book and 51 of your own (from Google Docs, pasted text and the songs*.txt files). Every song has an author and a type. The 5 placeholder test songs are kept in `tests/data/placeholder-songs.json`.
- **Code is not committed:** the whole Qt project is untracked in git, and the original Swift template's deletion is uncommitted.

## Done

### Song list (main screen)
- Title ("Songbook") centred, in the font chosen in Settings; settings gear at the top right.
- One search box for titles and lyrics. Matching ignores case, accents, apostrophes and chord markers ("bahaullah" finds "Bahá'u'lláh", "radiant" finds `radian[C]t`). Title matches first; lyric matches show the matching line. The cut/copy/paste menu is turned off (it also triggered iOS's clipboard prompt). Tapping anywhere outside the box, scrolling, tapping a button or opening a song closes the keyboard.
- Collapsible **Filters**: Type and Author as multi-select chips (any value within a field, all fields with a selection). A **Clear** button sits next to Filters. Search applies within the filters. Song count shown on the right.
- **Random** (off by default, turned on in Settings): picks from the current results, never the same song twice in a row; a small ✕ returns to the full list.
- Rounded card layout; Pastel and Seashell themes add soft colour splashes behind the list.

### Song page
- Lyrics with chords above them; repeat sections (`{…}x2`) in a shaded box.
- Chord progression above the lyrics, for songs that list chords at the top instead of (or as well as) inline: one or more rows of bars, always with a bar at each end (`/ C Am / G C /`), `-` holding a chord for a beat, `//` kept as written; a comma list of the chords used (`G, Bm, Em, C, D`); and labels such as "Verse" or "Chorus" as plain text. Transposed with the song, its chords get diagrams, and "Hide chords" hides it.
- **How to play** table (in the Chords section and the PDF): a small monospaced table of guitar fingerings for chords played an unusual way, from the song's `shapes`. Shown only at the written key and capo, since the fingerings don't apply once shifted; otherwise a note says so. Inline bar lines (`[ | ]`) in lyrics also draw as `/`, which "Glory Glory" uses for a progression row above each stanza (see "Waiting on decisions").
- **Chords** section (collapsed by default): chord diagrams with a **Guitar / Ukulele** switch (the selected one outlined, which matters in the Pastel and Forest themes), plus the strumming pattern. Guitar diagrams are the bundled images; ukulele diagrams are drawn from fret/finger data (GCEA tuning). Chords without a diagram show a "no diagram" tile.
- Capo line under the title, shown only when the song has a capo.
- Top bar: back, **Share**, A− / A+ text size, settings gear (opens Settings with "‹ Song" to come back). Icons are centred in their pressed highlight.
- **Collapsible bottom panel**, opened and closed by a corner button that stays in the same place:
  - **Transpose** − / + (±11 semitones), shown as e.g. "+2: C→D", using the song's first chord simplified to a key-like name (root, plus "m" if minor: C/G → C, C#m7 → C#m). The − / + buttons never move while tapping. Reset appears when transposed.
  - **Capo**: "Play at capo N" / "No capo" opens a 0–11 picker; the song's written capo is marked with a dot.
  - **Hide chords / Show chords.**
- Remembered between songs and launches: text size, hide chords. Capo and transpose reset per song, and the bottom panel starts closed.

### Share as PDF
- Uses the phone's share sheet (iOS `UIActivityViewController`; Android `ACTION_SEND` via Qt's built-in FileProvider). The macOS build opens the PDF instead.
- The PDF has the title and author centred, the capo (only if not 0), chord diagrams for the selected instrument (six per row, tight spacing so songs tend to fit one page), and the lyrics with chords, matching the song as currently set up. No transpose note, no footer. Letter or A4 by region.

### Settings
- **Song list:** Show Random button.
- **Default instrument:** Guitar or Ukulele (a song opens with this; can be switched within the song).
- **Library:** sync status and **Sync now**.
- **Appearance:** theme (Light, Dark, Cream, Forest, Pastel, Seashell) and title font (System, Gelasio, Lora, DM Serif Display). Selected options get a thin outline: the selected text colour, or in dark themes the normal text colour, so it shows against the background. A fixed theme also sets the phone's light/dark mode for the keyboard and status bar.

### Data and tools
- Song JSON format (below), with `origin`, `capo` and `progression` optional; the RY app's `capo: -1` is read as 0.
- Sync from a URL with an offline cache; the bundled copy is used until the first sync.
- `tools/import_isgp_csv.py`: imports the songs marked in a review CSV of the ISGP library, converts and checks them (bad brackets, section labels written as chords), applies a short list of known source fixes, and adds only songs not already in `songs.json` (edits made there are never overwritten). Songs renamed here are listed in its `RENAMED` table so they're still recognised.
- `tools/chords_above.py`: converts chords-above-lyrics songs to inline `[Chord]` markup. For Google Docs it takes the HTML export (line structure) and the PDF export (where each chord and letter is actually drawn, read with `tools/pdf_chars.swift`, macOS PDFKit); Google's rendering doesn't match the fonts' own widths, and docs mix fonts, sizes and bold within a line. Plain text works too (monospaced, or one proportional font). Chords are then nudged to a likely syllable start (one-syllable words take the chord at the start; "def|iled" becomes "de|filed", "ref|lect" "re|flect", "bea|uty" "beauty"); quick changes over one word keep their order. Downloading docs, titles, authors and adding songs are still done by hand.
- Song data cleanup: repeat boxes all have an `xN` count; whole-song repeats, unlabelled boxes, `*Repeat*` notes and `|: :|` notation were removed; titles use lowercase "and", "of", "the".
- Authors for the ISGP songs come from the Bahá’í Reference Library (bahai.org/library): lines of each song were searched against the library's index and traced to the original work (not to a compilation or a later letter quoting it). Types follow a rough rule: Prayer for prayers, Quote for Universal House of Justice messages, Writing for the rest.

### App icon
- Current icon: `24-outline-7-50deg`, a pastel background with an acoustic guitar drawn to the proportions of the reference `design/icon-mockups/guitar-shape.png`: its body shape traced from that drawing with a thin brown outline, a headstock like the reference's with tuning pegs, tilted 50° from horizontal. Exported for iOS (asset catalog), Android (adaptive icon with a themed-icon silhouette) and the macOS dev build. Generator and export scripts are in `design/`; further refinements just replace it.

### Tests
- Unit tests for the core library: transposition, sheet layout, chord progressions, JSON parsing, search folding, ukulele shapes (each checked to play its chord's notes), chord simplification, and validity of the bundled songs.

## Not yet done (in scope, just not done)

- **Test on real phones.** Especially: the share sheet (iOS and Android), keyboard dismissal, the clipboard prompt being gone, themes switching the phone's light/dark mode, icons on the home screen (iOS, and Android's launcher shapes and themed icons), and general feel.
- **Your own songs:** keep converting them. Formats seen so far:
  - Chords at the top (bars, multi-line charts with `-` holds, `| A | A |` charts rewritten as `/`, comma lists, Verse/Chorus labels), plain lyrics below: the `progression` field.
  - Chords above the lyrics, in Google Docs or pasted text: `tools/chords_above.py`, checked against the doc's PDF.
  - Lyrics only, no chords: as is ("Try with all your hearts").
  - If many more Google Docs come, wrap the steps into `tools/import_gdoc.py` (doc links in; download, convert, dry run, add new songs only).
- **Review author and type of the imported songs** and flag any that look off. The closest calls: Bear and Endure (Fire Tablet) and Remember My Days (Tablet of Aḥmad) are Prayer because they're in the prayer book's "Special Tablets"; Glorious, Love and Unity and Love Gives Life are talks (Paris Talks), filed as Writing; Create Relationships and Remember At All Times weren't found in the library (authors from you, type Writing).
- **Host the live song JSON** and set `Config::songSourceUrl` (still `https://example.com/songbook/songs.json`, so Sync currently fails).
- **App identity:** bundle ID / package name (still `com.example.songbook`), version numbers, signing team.
- **Commit the project to git.**

## Deferred on purpose

- **"System" theme** (follow the phone's light/dark): hidden while there are this many themes. Re-enable with `Theme.systemChoiceShown`.
- **A `key` field per song:** not needed for now; the transpose label uses the simplified first chord.
- **Origin (location) filter:** supported by the model, not shown. The imported origins are also inconsistent ("BC" vs "ISGP BC", "Unknown").
- **Accent colours:** the UI is deliberately monochrome; `Theme.accent`, `selectedFill`, `selectedText` are where a palette would go.
- **Choosing the app icon in Settings:** possible on iOS (clean API, but iOS shows an alert each time), a workaround on Android (launcher-dependent). Revisit after the main icon is settled.
- **Chord spelling:** transposition always uses sharps (A#, not Bb), which reads oddly in flat keys (and gives "C#/F" where "C#/E#" is correct). Key-aware spelling is a contained follow-up.
- **Diagram coverage:** diagrams exist only for the 28 bundled chords (ukulele: same set except G6/4). Transposed songs and chords like Fadd9 show "no diagram" tiles. Songs now using chords without one: C7 and E7 (O Thou Kind Lord! Thou Hast Manifested Souls; E7 also in Unite the hearts of Thy servants), Bbm7 (Humble and Meek), Bb (Knowledge is as wings), D7 (We have observed the Fast), F#m (Deliver Us From This World), Fm, Fmaj7sus2 and Fsus2 (Try with all your hearts; the last two have fingerings in its How to play table). F#mb6b9 (I Beg Thee to Forgive Me; its fingering isn't in the source doc). Ukulele shapes are data and easy to add; guitar diagrams are images, so new ones would need drawing (or drawing all guitar diagrams from data, as the ukulele ones are).
- **Share failure message:** if sharing fails, nothing visible happens.
- **Testability refactor:** the filter/search ordering/random logic lives in the app's `SongLibrary`, so the unit tests can't reach it. Moving it into the core library would allow testing it.
- **Out of the MVP** (possible later): importing/exporting song files; in-app song editing and "submit a song"; private/personal libraries; nearby sharing (QR, Bluetooth, local Wi-Fi); multiple song sources; image export of a song; scheduled background sync, and a `manifest.json` so sync can skip unchanged data.

## Waiting on decisions from Stefan

1. **Title font:** pick one of Gelasio, Lora or DM Serif Display (or System); the other font files then get deleted.
2. **Themes:** feedback on Cream, Forest, Pastel and Seashell; which ship, and which is the default for new installs (currently the phone's light/dark at first launch, i.e. Light or Dark).
3. **Strumming patterns:** keep or drop (only 8 of the 24 imported songs have one).
4. **"Take Flight" `[G(2nd time)]`:** keep as written (shows as a chord with its own "no diagram" tile) or rewrite as `[G]` plus "(2nd time)" in the lyrics.
5. **Where the live JSON is hosted:** a public GitHub repo or Google Drive file, or reading the ISGP Supabase database directly (needs the other developer's agreement).
6. **Provenance of the guitar chord images:** they came from the RY Songbook's `Chords.bundle`; confirm they're OK to ship (or redraw them, as the ukulele diagrams are).
7. **Transpose Reset as an icon** (would give the transpose row more room): offered, not yet answered.
8. **App icon:** 24-outline-7-50deg is exported; the angle is still open to change (60°, 55°, 50° or 45°; mockups 17–24 and their comparison sheets cover the alternatives).
9. **Apple Developer Program enrollment** (US$99/yr): needed before TestFlight or the App Store; enrollment can take days to weeks.
10. **Inline bar lines:** `[ | ]` in lyrics draws as `/`. "Glory Glory" now uses them for a progression row above each stanza (its sections have different progressions), where `/` matches the top-of-song progressions; "As You Press Ahead" no longer does. Keep `/`, or switch inline bars to `|` and give per-stanza progressions their own markup?
11. **Title capitalisation:** a few titles don't match the style so far: "My Hope Is In Thee" ("In"), "Remember At All Times" ("At"), "The Steed of This Valley is Patience" ("This" vs "is"), "Protect me O My Lord" ("me"), "O Lord my God Assist Thy Loved Ones" ("my God"), "Deliver Us From This World" ("From"), "Je Suis Un Oiseau" (French titles usually capitalise only the first word). Sentence case: "O Lord! Make this youth radiant", "He will breathe into your hearts", "Sanctify your souls", "While a man is happy", "No greater joy", "Try with all your hearts", "We have observed the Fast". "O thou Kind Lord!…" was changed to "O Thou Kind Lord!…" on import.
12. **Small display tweaks offered:** wider spacing in the progression row (currently single spaces); a thicker selected-option outline in Forest (1.5 → 2 points).
13. **A `source` field** (e.g. "The Call of the Divine Beloved", "Riḍván 2008") to record the book or message a song's words come from: offered, not yet answered. A `composer` field would fit alongside it: "I Beg Thee to Forgive Me" credits Eric Farr in its source doc, which isn't stored anywhere yet.
14. **songs3.txt import (flags):** "Ablaze" was marked ‘Abdu’l-Bahá, but the library has these words as Bahá’u’lláh's (Additional Tablets: "Ye must all be so ablaze in this day…"), so it's set to Bahá’u’lláh. "Finely Tempered Sword" had "hidden (x)" with no count; set to x4 to match "concealed (x4)". Renamed to avoid clashing titles: the new "O Son of Man" (Be thou content) is "O Son of Man! Be thou content"; "Thou dost with for gold" is "Thou dost wish for gold" (same words as the ISGP "O Son of Man", different arrangement). Fixed "though the light" → "through" in Unite and Bind and "Bbmin7" → "Bbm7" in Humble and Meek. "Burst Thy Cage Asunder" was replaced with the songs3 version (same chords, shorter lines).

## Song data format

JSON array of songs:

| Field | Type | Required | Notes |
|---|---|---|---|
| `title` | string | yes | |
| `origin` | string | no | Location: `City` or `City-Subgroup`; missing or `null` if unknown. Not shown as a filter |
| `author` | string | no | Who wrote the words. Spelled identically across songs, since the Author filter groups by exact text |
| `type` | string | no | One per song: `Prayer`, `Writing`, `Quote` or `Inspired`. The filter's options come from the data, so keep the spelling consistent |
| `song` | string | no | Lyrics with inline `[Chord]` markers and `\n` line breaks. `{…}x2` marks a repeated section; `[A \| B]` puts two chords on one spot; `[ \| ]` is a bar line |
| `capo` | int | no | 0–11: the capo the song was composed with. Missing means 0. Players can always move the capo and transpose, so there's no "variable" value; `-1` is read as 0 |
| `strummingpattern` | string | no | One symbol per beat: `D` down, `U` up, anything else a rest (e.g. `D-D-DUDU`) |
| `progression` | string | no | Chords listed at the top of the song, shown above the lyrics, transposed with them, with diagrams. Lines separated by `\n`, each one of: bars (chords separated by spaces, `/` between bars, e.g. `/ C Am / G C /`; missing end bars are added when shown; `-` holds a chord for a beat; `//` is kept as written); a comma list of the chords used, in no particular order (`G, Bm, Em, C, D`); a label such as `Verse` or `Chorus`; or a blank line |
| `shapes` | object | no | Guitar fingerings for chords played an unusual way: chord name → six frets from low E to high e, separated by spaces (`"Cmaj7": "x 3 2 0 0 0"`; `x` muted, `0/3` either fret). Shown as the How to play table, in the order the chords are played |

Invalid entries are skipped and counted in the sync status rather than failing the whole library.

## Technical direction

- **Qt 6.12 (QML UI + C++ logic), CMake.** One project builds for iOS, Android and a macOS dev build; only signing, store packaging, and small platform glue differ.
- C++ owns: song model, chord parsing, transposition, search/filter, sync/cache, PDF export. QML owns the UI. Pure logic lives in the core library (`src/`), which is unit-tested; the app (`app/`) holds the QML and platform code.
- Qt Quick Controls Basic style everywhere, with all colours from `Theme.qml`.
- Qt 6 is LGPL; dynamic linking (the default) keeps it free for this use. Bundled fonts are SIL OFL.
- Testing on physical devices (iPhone via Xcode, Android via USB).

## Accounts and distribution

- Must be tied to Stefan's **personal** Apple account, not the Grin Technologies developer team.
- **Free Apple ID (no paid enrollment) is enough for:** building and running on your own iPhone/iPad via Xcode. Limits: installs expire after 7 days, few devices.
- **Paid Apple Developer Program (individual, US$99/yr) is required for:** TestFlight and the App Store. The seller name shown is your legal name. Enrollment involves identity verification and can take from a day to a couple of weeks.
- **Android:** installing test builds directly needs no account. Google Play Console is US$25 one-time; new personal accounts must run a closed test (12+ testers for 14 days) before publishing to production.
