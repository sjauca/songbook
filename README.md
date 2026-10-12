# Songbook

Cross-platform (iOS + Android) songbook app built with Qt 6.12 (QML + C++). See [VISION.md](VISION.md) for scope.

## Layout

- `app/config.h` — the song library URL (the only place it is defined)
- `app/songlibrary.*` — list model, filters, sync + offline cache (exposed to QML as `SongLibrary`)
- `app/songsharer.*`, `app/songsharer_ios.mm` — the Share button: writes the song as a PDF (as currently shown: transposed, capo, chords on/off, with diagrams for the selected instrument) and opens the platform share sheet. iOS uses `UIActivityViewController`; Android sends an `ACTION_SEND` intent through the `FileProvider` that Qt's default Android manifest already declares (`<package>.qtprovider`), so no manifest changes are needed. The desktop build opens the PDF instead
- `app/qml/` — UI
- `src/chordsheet.*` — chord parsing, transposition, sheet layout
- `src/songjson.*` — song JSON parsing/validation
- `src/songsearch.*` — search text folding (case, accents, apostrophes) and lyric line matching
- `src/ukulele.*` — ukulele chord shapes (frets and fingers), drawn by `app/qml/ChordDiagram.qml`. A test checks each shape sounds its chord's notes and that every bundled guitar diagram has a ukulele counterpart
- `resources/data/songs.json` — bundled starter library (24 songs from the ISGP Song Book and 51 of your own)
- `tests/data/placeholder-songs.json` — the 5 placeholder test songs taken out of the library, kept for testing; not bundled or used by any test
- `resources/chords/` — chord diagram PNGs (from the RY Songbook)
- `tests/` — unit tests for the core (desktop builds only)

## Building

Qt Creator: open `CMakeLists.txt` and pick the Qt 6.12 kit for the target platform.

Command line (Qt's bundled CMake/Ninja):

```sh
export PATH="$HOME/Qt/Tools/CMake/CMake.app/Contents/bin:$HOME/Qt/Tools/Ninja:$PATH"
```

### macOS (development + tests)

```sh
~/Qt/6.12.0/macos/bin/qt-cmake -S . -B build/macos -G Ninja
cmake --build build/macos
ctest --test-dir build/macos
open build/macos/app/Songbook.app
```

### Android (arm64 phone)

```sh
export JAVA_HOME=$(/usr/libexec/java_home -v 17)
~/Qt/6.12.0/android_arm64_v8a/bin/qt-cmake -S . -B build/android-arm64 -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DANDROID_SDK_ROOT=$HOME/Library/Android/sdk \
  -DANDROID_NDK_ROOT=$HOME/Library/Android/sdk/ndk/27.2.12479018 \
  -DQT_HOST_PATH=$HOME/Qt/6.12.0/macos
cmake --build build/android-arm64 --target apk
adb install -r build/android-arm64/app/android-build/build/outputs/apk/debug/android-build-debug.apk
```

### iOS (physical device)

```sh
~/Qt/6.12.0/ios_device/bin/qt-cmake -S . -B build/ios -G Xcode -DSONGBOOK_BUNDLE_ID=<your.unique.bundle.id> \
  -DQT_HOST_PATH=$HOME/Qt/6.12.0/macos
open build/ios/Songbook.xcodeproj
```

In Xcode: select the `appSongbook` target → Signing & Capabilities → Team = your personal Apple ID, then run on the connected iPhone. With a free Apple ID the install expires after 7 days.

## Controls style

The app uses the Qt Quick Controls **Basic** style on every platform (`import QtQuick.Controls.Basic`), so it looks the same on iOS, Android and the macOS dev build, and only that style is bundled. Do not import plain `QtQuick.Controls` or another style, or every style gets bundled again.

Basic ignores the system palette, so colours are defined in `app/qml/Theme.qml` (a QML singleton) and applied to the palette in `app/qml/Main.qml`. Each theme (Light, Dark, Cream, Forest, Pastel, Seashell) is one palette entry there. A "System" choice (Light or Dark following the phone) exists but is hidden in Settings for now (`Theme.systemChoiceShown`). Choosing a fixed theme also overrides the platform colour scheme (light or dark), so the keyboard and status bar match. Pastel's and Seashell's background splashes are drawn by `app/qml/SplashBackground.qml`.

The song list title can use a bundled font, chosen in Settings: Gelasio, Lora or DM Serif Display (`resources/fonts/`, all SIL Open Font License, with each licence next to its font). Once one is settled on, the other two can be deleted.

## Importing songs

`tools/import_isgp_csv.py <review.csv>` imports the songs marked in an ISGP Song Book review CSV into `resources/data/songs.json`: it converts them to this app's format, checks the chord markup (unbalanced brackets, section labels written as chords), applies the known source fixes listed in the script, and appends the songs not already in `songs.json` (matched by title). Songs already there are skipped, since `songs.json` is where they're edited after import; to re-import one, remove it from `songs.json` first. `--dry-run` reports without writing.

`tools/chords_above.py` converts songs written with chords on their own line above the lyrics into inline `[Chord]` markup, placing each chord on the syllable under it. For a Google Doc, give it the doc's HTML and PDF exports (`.../export?format=html` and `?format=pdf`): `tools/chords_above.py --gdoc doc.html doc.pdf`. The HTML gives the lines; the PDF gives where each chord and letter is actually drawn, read with `tools/pdf_chars.swift` (macOS PDFKit, so this needs a Mac). Plain text works too: `--monospace song.txt`, or `song.txt font.ttf` for text laid out in a proportional font. It prints the converted song; titles, authors and adding to `songs.json` are done by hand.

## App icon

The icon is `design/icon-mockups/24-outline-7-50deg.svg` (drawn to the proportions of `guitar-shape.png`, the reference line drawing in that folder, with its body shape traced from it). Its settings are repeated as `APP_ICON` in `generate.py` for the Android layers, so change both together. The platform files are exported from it, and committed:

- `app/ios/Assets.xcassets` — iOS: one opaque 1024 px icon; Xcode generates the other sizes
- `app/android/res` — Android adaptive icon: background, foreground (inside the launcher's safe zone) and a monochrome layer for themed icons, at each density. `app/android` is set as `QT_ANDROID_PACKAGE_SOURCE_DIR`; it only adds resources, so Qt's default manifest is kept
- `app/macos/AppIcon.icns` — the macOS development build

To change it: edit `design/icon-mockups/generate.py` and run it (writes the SVGs, including the Android layers in `app-icon/`), build the renderer in `design/icon-tools/`, then run `design/icon-tools/export-app-icons.sh <path to iconrender>`. Other mockups, a contact sheet, and rejected designs are also in `design/icon-mockups/`. The traced mockups (19, 20), and 21–23's body shape, come from `traced-guitar.json`, which `trace_reference.py` makes from `guitar-shape.png` (see its header for the Python packages it needs).

Other saved preferences live in `app/qml/Preferences.qml`. Shared rounded controls live in `app/qml/`: `PillButton`, `FlatToolButton`, `FilterChips`, `SearchBox`, and `Icon` (single-colour vector icons drawn from SVG path data with Qt Quick Shapes, so no image files or Qt SVG module are needed).

Colours are deliberately monochrome for now: text, chord names and icons use the main text colour, and selected states are inverted. `Theme.accent`, `Theme.selectedFill` and `Theme.selectedText` are the places to change if an accent palette is chosen.

The search box sets `Qt.ImhNoEditMenu | Qt.ImhNoTextHandles`, which turns off the mobile cut/copy/paste menu and selection handles. Showing Paste in that menu is also what makes iOS ask for clipboard access. Don't name a component `SearchField`: Qt Quick Controls 6.10+ has its own `SearchField`, which takes precedence.

## Song data

The app loads songs from, in order of preference:

1. The cached copy from the last successful sync
2. The bundled `resources/data/songs.json`

Tapping **Sync now** in Settings downloads the JSON from `Config::songSourceUrl`. A download that fails or contains no valid songs leaves the current library untouched. Invalid individual entries are skipped and counted in the status line.
