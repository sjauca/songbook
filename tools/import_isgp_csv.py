#!/usr/bin/env python3
"""Imports songs marked in an ISGP Song Book review CSV into resources/data/songs.cho.

The CSV is the review export of the ISGP Song Book library (columns include "include",
"title", "origin", "capo", "strumming", "lyrics (with chords)", "id"). Rows with anything
in the "include" column are imported; the rest are ignored.

    tools/import_isgp_csv.py <review.csv> [--dry-run]

Each marked song whose title isn't in songs.cho yet is converted to this app's format,
checked for markup problems (see check_lyrics), and appended as ChordPro (see chordpro.py).
Songs already in songs.cho are skipped and listed, since songs.cho is where songs are edited
after import; to re-import one, remove it from songs.cho first. Songs set aside in
data/alternate-songs.cho (duplicates and alternate versions) are skipped too.
Problems are reported; the run stops without writing if any are unresolved.
"""

import argparse
import csv
import re
import sys
from pathlib import Path

import chordpro

SONGS = Path(__file__).resolve().parent.parent / "resources" / "data" / "songs.cho"
ALTERNATES = Path(__file__).resolve().parent.parent / "data" / "alternate-songs.cho"

# Corrections to the source data, keyed by the song's ISGP database id. Each is a plain
# text replacement, applied before checking, for errors that are unambiguous.
FIXES = {
    # "O Thou Lord Of The Kingdom": the Em7 chord is missing its closing bracket
    "526a04bd-07fc-4ed8-9836-666972fd04de": [("[Em7rays", "[Em7]rays")],
}

# Songs renamed here, keyed by their ISGP title, so they're still recognised as already imported
RENAMED = {
    "Youth Prayer": "O Lord! Make this youth radiant",
    "The Fashioner, The Creator": "The Fashioner",
    "In The Love": "In the Love I Bear",
    "Verily, Verily": "He will breathe into your hearts",
    "Spark of Faith": "Spark of Faith (We Pray Earnestly)",
}

# Origins that mean "not known", which this app represents by leaving origin out
UNKNOWN_ORIGINS = {"", "unknown"}

# A chord name: root, optional quality and extensions (m, maj7, sus2, add11, ...), an optional
# note in parentheses like "(2nd time)", and an optional bass note. Strict enough that section
# labels such as [Chorus] or [Bridge] are reported rather than shown as chords.
CHORD = re.compile(r"^[A-G][#b]?(m|maj|min|dim|aug|sus|add)?\d*((sus|add|maj)\d+)*(\([^)]*\))?(/[A-G][#b]?)?$")


def check_lyrics(title, lyrics):
    """Returns a list of problems that would make the song display wrongly."""
    problems = []
    for number, line in enumerate(lyrics.split("\n"), 1):
        if line.count("[") != line.count("]") or re.search(r"\[[^\]]*\[", line):
            problems.append(f"{title!r} line {number}: unbalanced [ ]: {line!r}")
            continue
        for group in re.findall(r"\[([^\]]*)\]", line):
            parts = [part.strip() for part in group.split("|")]
            # A group of only bar lines, like [ | ], is allowed: it's drawn as a bar
            if all(part == "" for part in parts):
                continue
            for part in parts:
                if part and not CHORD.match(part):
                    problems.append(f"{title!r} line {number}: [{group}] doesn't look like a chord")
    if lyrics.count("{") != lyrics.count("}"):
        problems.append(f"{title!r}: unbalanced {{ }} repeat block")
    return problems


def convert(row):
    """One CSV row to this app's song format."""
    lyrics = row["lyrics (with chords)"].replace("\r\n", "\n")
    for old, new in FIXES.get(row["id"], []):
        if old not in lyrics:
            sys.exit(f"Fix for {row['title']!r} no longer applies ({old!r} not found); review FIXES")
        lyrics = lyrics.replace(old, new)

    title = row["title"].strip()
    song = {"title": RENAMED.get(title, title)}
    origin = row["origin"].strip()
    if origin.casefold() not in UNKNOWN_ORIGINS:
        song["origin"] = origin
    capo = int(row["capo"] or 0)
    if capo:
        song["capo"] = capo
    song["song"] = lyrics
    if row["strumming"].strip():
        song["strummingpattern"] = row["strumming"].strip()
    return song


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("csv", type=Path)
    parser.add_argument("--dry-run", action="store_true", help="check and report, but don't write songs.cho")
    args = parser.parse_args()

    with args.csv.open(encoding="utf-8-sig", newline="") as f:
        rows = [row for row in csv.DictReader(f) if row["include"].strip()]
    existing = SONGS.read_text(encoding="utf-8")
    titles = {title.casefold() for title in chordpro.titles(existing)}
    if ALTERNATES.exists():
        titles |= {title.casefold() for title in chordpro.titles(ALTERNATES.read_text(encoding="utf-8"))}
    def local_title(row):
        return RENAMED.get(row["title"].strip(), row["title"].strip())

    skipped = [local_title(row) for row in rows if local_title(row).casefold() in titles]
    added = [convert(row) for row in rows if local_title(row).casefold() not in titles]

    problems = [p for song in added for p in check_lyrics(song["title"], song["song"])]
    for p in problems:
        print("problem:", p)

    print(f"{len(rows)} marked: {len(added)} new, {len(skipped)} already in songs.cho or set aside, and skipped {skipped}")
    if problems:
        sys.exit("Not written: fix the problems above (in the source, or in FIXES) and run again.")
    if args.dry_run:
        print("Dry run: songs.cho not written.")
        return
    if added:
        text = existing.rstrip("\n") + "".join(f"\n\n{chordpro.SEPARATOR}\n\n" + chordpro.song_to_chordpro(s) for s in added)
        SONGS.write_text(text + "\n", encoding="utf-8")
    print(f"Wrote {SONGS} ({len(chordpro.titles(SONGS.read_text(encoding='utf-8')))} songs).")


if __name__ == "__main__":
    main()
