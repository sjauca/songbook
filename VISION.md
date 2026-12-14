# Songbook — Project Vision and Status

Last updated: 2026-12-13. This is the master document for the project: what the app is, what's built, what's left, and what's waiting on a decision. README.md covers how to build and where things live in the code.

## Goal

A cross-platform (iOS + Android) songbook app, maintained from a single codebase, that displays songs with chords for guitar and ukulele. Heavily inspired by the **ISGP Song Book – BC** app (React Native, by Borna Noureddin, songs in a Supabase database), whose songs are used here with the developer's verbal permission. No dependency on CloudKit, Supabase, or any service of our own: the app reads a JSON file.

(Earlier notes called the starting point the "RY Songbook", a friend's SwiftUI/CloudKit app.)

## Status at a glance

- **Built and working on the macOS dev build**, with unit tests passing (57 checks) and the Android APK and iOS app both building. Checked on a phone: sharing, keyboard dismissal, no clipboard prompt, themes switching the phone's light/dark mode, and the home-screen icon.
- **Library:** 75 bundled songs, in ChordPro (`resources/data/songs.cho`): 23 chosen from the ISGP Song Book and 52 of your own (from Google Docs, pasted text and the songs*.txt files). Every song has an author and a type. The 5 placeholder test songs are kept in `tests/data/placeholder-songs.cho`. The ISGP "O Son of Man" is the same song as the library's "Thou dost wish for gold", so it wasn't imported separately.
- **Committed to git** ("functional app", 2026-10-12).

## Done

### Song list (main screen)
- Title ("Songbook") centred, in Gelasio; settings gear at the top right.
- One search box for titles and lyrics. Matching ignores case, accents, apostrophes and chord markers ("bahaullah" finds "Bahá'u'lláh", "radiant" finds `radian[C]t`). Title matches first; lyric matches show the matching line. The cut/copy/paste menu is turned off (it also triggered iOS's clipboard prompt). Tapping anywhere outside the box, scrolling, tapping a button or opening a song closes the keyboard. The ✕ clear button keeps the box focused (and focuses it if it wasn't), so a new search can be typed straight away.
- Collapsible **Filters**: Type and Author as multi-select chips (any value within a field, all fields with a selection). A **Clear** button sits next to Filters. Search applies within the filters. Song count shown on the right.
- **Random** (off by default, turned on in Settings): picks from the current results, never the same song twice in a row; a small ✕ returns to the full list.
- Rounded card layout; Pastel and Seashell themes add soft colour splashes behind the list.

### Song page
- Lyrics with chords above them; repeat sections (a ChordPro section labelled `x2`, or a chorus) in a shaded box.
- Progressions are ChordPro grids, drawn as rows of bars above the lyrics or above the section they belong to (Glory Glory, I Beg Thee to Forgive Me, Try with all your hearts have one per section): `/ C - Am - / G - C - //`, with `-` for a held beat and `//` for a double bar; a grid's label ("Verse", "Intro") is shown above it. A line of the chords used (`G Bm Em C D`) works the same way without bars. Transposed with the song, with diagrams; "Hide chords" hides them, labels included.
- **Chords** section (collapsed by default): chord diagrams with a **Guitar / Ukulele** switch (the selected one outlined, 2 points in Forest and 1.5 elsewhere, which matters in the Pastel and Forest themes), plus the strumming pattern. Both are drawn from fret/finger data (`src/guitar.cpp`, `src/ukulele.cpp`): open shapes from a table, other chords from movable barre shapes, so transposed songs get diagrams too; shapes up the neck show their starting fret ("4fr"). For guitar at the written key, a song's own `shapes` come first, drawn with plain dots. A slash chord without its own shape shows the chord before the slash, labelled with the full name and no other mark. Chords without a diagram show a "no diagram" tile; in the bundled songs that only happens for F#mb6b9 and Fmaj7sus2 when transposed (at the written key they have the song's guitar shapes, and ukulele 0 2 2 0 and 0 4 1 3).
  - How a diagram is laid out: frets are stored absolute, and the diagram starts at the nut when the shape fits in four frets, otherwise at its lowest fretted note with a starting-fret label beside the top fret ("4fr"); it grows past four frets when a shape needs it (A-shape add9).
  - Diagrams replaced the 28 guitar images inherited from the RY Songbook (2026-11-30), and the song's "How to play" table of fingerings was dropped in favour of them. Some of those images didn't show their named chord, so the table has the named chords instead (C/G 3 3 2 0 1 0, D/G 3 x 0 2 3 2, Em/G 3 2 2 0 0 0), and a few shapes changed (Em7 0 2 2 0 3 3, B x 2 4 4 4 2, Fmaj7 x x 3 2 1 0). Where songs were written for an old image's shape, they keep it as a `{define}`: Cadd9 x 3 2 0 3 3 and G 3 2 0 0 3 3 in O Thou Lord of the Kingdom and The Brighter the Flame (whose C/G became Cadd9 and Em/G Em7, which is what those shapes play), and Fmaj7 1 x 2 2 1 0 in Humble and Meek. All shapes, guitar and ukulele, have been reviewed by a player.
- Capo line under the title, shown only when the song has a capo.
- Top bar: back, **Share**, A− / A+ text size, settings gear (opens Settings with "‹ Song" to come back). Icons are centred in their pressed highlight.
- **Collapsible bottom panel**, opened and closed by a corner button that stays in the same place:
  - **Transpose** − / + (±11 semitones), shown as e.g. "+2: C→D", using the song's first chord simplified to a key-like name (root, plus "m" if minor: C/G → C, C#m7 → C#m). The − / + buttons never move while tapping. Reset appears when transposed. Transposed chords use the names guitarists use most (C#, Eb, F#, Ab, Bb) whatever the key; a slash chord's bass is spelled as a chord tone (E/G#, B/D#, Bb/D). Untransposed chords keep the song's own spelling.
  - **Capo**: "Play at capo N" / "No capo" opens a 0–11 picker; the song's written capo is marked with a dot.
  - **Hide chords / Show chords.**
- Remembered between songs and launches: text size, hide chords. Capo and transpose reset per song, and the bottom panel starts closed.

### Share as PDF
- Uses the phone's share sheet (iOS `UIActivityViewController`; Android `ACTION_SEND` via Qt's built-in FileProvider). The macOS build opens the PDF instead.
- The PDF has the title and author centred, the capo (only if not 0), chord diagrams for the instrument shown on the page, only if the song's Chords section is open (six per row, tight spacing so songs tend to fit one page), and the lyrics with chords, matching the song as currently set up. No transpose note, no footer. Letter or A4 by region.

### Settings
- **Song list:** Show Random button.
- **Default instrument:** Guitar or Ukulele (a song opens with this; can be switched within the song).
- **Library:** sync status and **Sync now**.
- **Appearance:** theme (Light, Dark, Cream, Forest, Pastel, Seashell; all of them ship, and more may be added). The title font is Gelasio; the font choice (System, Gelasio, Lora, DM Serif Display) is hidden from Settings with `Theme.titleFontChoiceShown`, with the plumbing and font files kept. Selected options get a thin outline: the selected text colour, or in dark themes the normal text colour, so it shows against the background. A fixed theme also sets the phone's light/dark mode for the keyboard and status bar.

### Data and tools
- Songs are a ChordPro library (format below), read by `src/chordpro.cpp` into the same lyric markup the app used before, so the display, PDF and search didn't change. The older JSON format is still read. Converted on 2026-10-13 with `tools/chordpro.py`; every song was checked to display the same as before, at the written key and transposed, apart from the intended changes (chord lists without commas, labels as grid labels, one comment).
- Sync from a URL with an offline cache; the bundled copy is used until the first sync. The URL is the `songs.cho` published with the web version on GitHub Pages (see README.md), so pushing an edit to `resources/data/songs.cho` updates both; each sync replaces the whole library. (Until 2026-12-12 it was a Google Drive file; builds from before then still sync from Drive.)
- `tools/import_isgp_csv.py`: imports the songs marked in a review CSV of the ISGP library, converts and checks them (bad brackets, section labels written as chords), applies a short list of known source fixes, and adds only songs not already in `songs.cho` (edits made there are never overwritten), written as ChordPro. Songs renamed here are listed in its `RENAMED` table so they're still recognised.
- `tools/chords_above.py`: converts chords-above-lyrics songs to inline `[Chord]` markup. For Google Docs it takes the HTML export (line structure) and the PDF export (where each chord and letter is actually drawn, read with `tools/pdf_chars.swift`, macOS PDFKit); Google's rendering doesn't match the fonts' own widths, and docs mix fonts, sizes and bold within a line. Plain text works too (monospaced, or one proportional font). Chords are then nudged to a likely syllable start (one-syllable words take the chord at the start; "def|iled" becomes "de|filed", "ref|lect" "re|flect", "bea|uty" "beauty"); quick changes over one word keep their order. Downloading docs, titles, authors and adding songs are still done by hand.
- Song data cleanup: repeat boxes all have an `xN` count; whole-song repeats, unlabelled boxes, `*Repeat*` notes and `|: :|` notation were removed; titles use lowercase "and", "of", "the".
- Authors for the ISGP songs come from the Bahá’í Reference Library (bahai.org/library): lines of each song were searched against the library's index and traced to the original work (not to a compilation or a later letter quoting it). Types follow a rough rule: Prayer for prayers, Guidance for Universal House of Justice messages, Writing for the rest.

### App icon
- Current icon: `24-outline-7-50deg`, a pastel background with an acoustic guitar drawn to the proportions of the reference `design/icon-mockups/guitar-shape.png`: its body shape traced from that drawing with a thin brown outline, a headstock like the reference's with tuning pegs, tilted 50° from horizontal. Exported for iOS (asset catalog), Android (adaptive icon with a themed-icon silhouette) and the macOS dev build. Generator and export scripts are in `design/`; further refinements just replace it.

### Tests
- Unit tests for the core library: transposition, sheet layout, chord progressions, JSON parsing, search folding, guitar and ukulele shapes and templates (each checked to play its chord's notes, guitar with the right bass note), diagram coverage of every song chord at every transposition, chord simplification, and validity of the bundled songs.

## Not yet done (in scope, just not done)

- **Sharing refinements:** sharing works on the phone; you have refinements in mind.
- **Your own songs:** keep converting them. Formats seen so far:
  - Chords at the top (bars, multi-line charts with holds, Verse/Chorus labels): a grid at the top; a list of the chords used: a chord-only line.
  - Chords above the lyrics, in Google Docs or pasted text: `tools/chords_above.py`, checked against the doc's PDF.
  - A progression per section: a grid above each one (Glory Glory, I Beg Thee to Forgive Me, Try with all your hearts).
  - If many more Google Docs come, wrap the steps into `tools/import_gdoc.py` (doc links in; download, convert, dry run, add new songs only).
- **App identity:** bundle ID / package name (still `com.example.songbook`), version numbers, signing team.

## Deferred on purpose

- **"System" theme** (follow the phone's light/dark): hidden while there are this many themes. Re-enable with `Theme.systemChoiceShown`.
- **A `key` field per song:** not needed for now; the transpose label uses the simplified first chord.
- **Origin, source and composer (low priority, hypothetical):** none of these is shown anywhere in the app for now, so gaps and inconsistencies in the data are fine. `origin` is in the model but not shown, and the imported values are inconsistent ("BC" vs "ISGP BC", "Unknown"). A `source` field (the book or message the words come from, e.g. "The Call of the Divine Beloved", "Riḍván 2008") and a `composer` field ("I Beg Thee to Forgive Me" credits Eric Farr in its source doc) could be added later.
- **Accent colours:** the UI is deliberately monochrome; `Theme.accent`, `selectedFill`, `selectedText` are where a palette would go.
- **Choosing the app icon in Settings:** possible on iOS (clean API, but iOS shows an alert each time), a workaround on Android (launcher-dependent). Revisit after the main icon is settled.
- **Share failure message:** if sharing fails, nothing visible happens.
- **Testability refactor:** the filter/search ordering/random logic lives in the app's `SongLibrary`, so the unit tests can't reach it. Moving it into the core library would allow testing it.
- **Out of the MVP** (possible later): importing/exporting song files; in-app song editing and "submit a song"; private/personal libraries; nearby sharing (QR, Bluetooth, local Wi-Fi); multiple song sources; image export of a song; scheduled background sync, and a `manifest.json` so sync can skip unchanged data.

## Song sources: design under discussion

The first pass is done: one source (the library published on GitHub Pages; a Google Drive file before 2026-12-12), and Sync replaces the whole library.

**Current direction (2026-10-12):**
- **ChordPro throughout.** Done for the first part (2026-10-13): Stefan's library is ChordPro, and the app reads ChordPro libraries (one file, songs separated by `{new_song}`). Only the title is required; author, type, capo and the rest are optional (`{lyricist}`/`{artist}`, `{capo}`, `{meta: type Prayer}`…). The app supports a defined subset: what Stefan's songs use, and no more. Other curators aren't expected to use other features; anything outside the subset is ignored or shown as plain text, and never breaks a song.
- **One library at a time,** replaced whole, and **only by a deliberate user action** (Sync now, choosing a library, restoring one). No automatic sync.
- **Library sources:** Stefan's public file by default, so his edits reach every user who taps Sync now, with no new app build. Or the user's own: a link, or a file opened on the phone (emailed, AirDropped, downloaded), which the app copies in. Anyone can "fork" Stefan's file, probably with a language model's help.
- **Restore points:** every library the app has loaded is kept (each sync makes a new one), so the user can switch back to any of them without downloading again, which makes a mangled download harmless. The user can delete old ones. Each is small (Stefan's is about 40 KB).
- **Links:** pasted share links are converted to direct downloads: Google Drive `drive.google.com/file/d/<id>/view…` becomes `drive.google.com/uc?export=download&id=<id>` (`?dl=1` is Dropbox's form, not Drive's), and GitHub links work as they are. A web page instead of a library (file not shared publicly) gets a clear message. A Google Doc holding the ChordPro text could work too, through its plain-text export link.
- **Needs:** Settings for choosing and managing libraries; error reports naming each skipped song and why; a download size cap; registering the app to open ChordPro (and JSON) files; a curator guide (sample file, the format, a language-model prompt, hosting steps).

Earlier ideas for multiple sources, from Stefan (2026-10-12):

1. **Merge with review:** the user adds sources by pasting a URL. Sync compares the remote songs with the local ones and lists updated songs (same song, slightly different content), new songs, and name collisions (same title, different song). The user picks which to import and can rename collisions.
2. **Single-source replace:** what the app does now. Only works with one source.
3. **Collections:** each song records the source it came from; the song list can be filtered by source (e.g. Stefan, Zayn, Amelia); syncing a source replaces only the songs that came from it.

Notes so far:
- Telling "updated" from "new" by content similarity is guesswork (a fixed typo and a different arrangement can look alike). A stable `id` per song in the JSON would make it exact: same id = update, unknown id = new, same title with another id = collision.
- The app is read-only, so there are no local edits that a replace could overwrite. That makes 3 simple and safe; a "review changes" step (new / changed / removed, by id) could sit on top of it later, which covers most of what 1 offers.
- A song in two sources would appear twice under 3; the source filter or a duplicate notice would handle that.

## Waiting on decisions from Stefan

1. **Apple Developer Program enrollment** (US$99/yr): needed before TestFlight or the App Store; enrollment can take days to weeks.

## Song data format

A library is one ChordPro file (`resources/data/songs.cho`), songs separated by `{new_song}`. The app reads the subset of ChordPro its songs use; other directives and `#` comment lines are ignored, never breaking a song. Only the title is required.

```
{title: Deliver Us From This World}
{lyricist: ‘Abdu’l-Bahá}
{meta: type Prayer}
{capo: 2}
{define: Fsus2 base-fret 1 frets 1 3 3 0 1 1}

{start_of_grid label="Verse"}
| A . D A | E F#m D A ||
{end_of_grid}

Deliver us from this [G]world of vain illusions,
{start_of_verse label="x2"}
of the [C]Kingdom[Em][*|][C]
{end_of_verse}
```

| ChordPro | Meaning in this app |
|---|---|
| `{title: …}` (or `{t: …}`) | Title. Required |
| `{lyricist: …}` (or `{artist: …}`) | Author: who wrote the words. Spelled identically across songs, since the Author filter groups by exact text. The library uses `{lyricist}`; `{artist}` is read too, for files from other ChordPro apps, and `{lyricist}` wins if a song has both |
| `{meta: type …}` | One per song: `Prayer`, `Writing`, `Guidance` or `Inspired`. The filter's options come from the data, so keep the spelling consistent |
| `{meta: origin …}` | Location: `City` or `City-Subgroup`. Not shown in the app |
| `{capo: N}` | 0–11: the capo the song was composed with. Players can always move the capo and transpose |
| `{meta: strumming …}` | Strumming pattern, one symbol per beat: `D` down, `U` up, anything else a rest (`D-D-DUDU`) |
| `{define: NAME base-fret 1 frets x 3 2 0 0 0}` | A guitar fingering for a chord played an unusual way (six strings, low E to high e, `x` muted), drawn as that chord's guitar diagram (plain dots, no finger numbers) at the written key and capo |
| `[Chord]` in a lyric line | A chord placed before the syllable after it |
| `[A][*\|][B]` | Two chords on one spot, shown "A \| B" (each side can hold several: `[D][*\|][D][G]`) |
| `[*text]` | An annotation: text shown with the chords, never transposed. A line of only chords or annotations is hidden with Hide chords |
| `[G] [Bm] [Em]` on a line of its own | The chords used in the song (a list, not a progression) |
| `{start_of_grid label="…"}` … `{end_of_grid}` | A progression: bars of beats, `\| C . Am . \| G . C . \|\|`. `.` holds the chord for a beat (shown as `-`), `\|\|` is a double bar (shown as `//`). The label is shown above it. Shown as rows like the lyrics' chords, transposed, with diagrams |
| `{start_of_verse label="x2"}` … `{end_of_verse}` | A repeated section, in a shaded box labelled x2. A chorus (`{start_of_chorus}`, `{soc}`) is boxed too, and `{chorus}` repeats it. Other sections are plain stanzas |
| `{comment: …}` (or `{c: …}`) | A note line in the lyrics |

Invalid songs are skipped and counted in the sync status rather than failing the whole library. The older JSON format (an array of songs with `title`, `author`, `type`, `origin`, `capo`, `strummingpattern`, `progression`, `shapes` and `song` fields) is still read, so older libraries and caches keep working.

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
