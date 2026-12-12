"""Writes songs in this app's ChordPro format, and reads song titles back from a ChordPro library.

A song is given as a dict with the fields of the older JSON format (title, author, type, origin,
capo, strummingpattern, shapes, progression, song), with lyrics in the app's own markup:
`{...}xN` repeat boxes, `[A | B]` two chords on one spot, and `/ C Am / G C /` progression rows.
They're written as standard ChordPro:

- metadata as {title}, {lyricist}, {capo}, {meta: type ...}, {meta: origin ...},
  {meta: strumming ...}, and shapes as {define: NAME base-fret 1 frets ...}
- repeat boxes as {start_of_verse label="x2"} ... {end_of_verse}
- [A | B] as [A][*|][B] (an annotation "|" between two chords)
- progressions (the progression field, and rows in the lyrics) as grids, `| C . Am . |`, with
  "." for a held beat; labels such as "Verse" as the grid's label
- chord lists ("G, Bm, Em") as a chord-only line, [G] [Bm] [Em]
"""

import re

CHORD = re.compile(r"^[A-G][#b]?(m|M|maj|min|dim|aug|sus|add)?\d*((sus|add|maj|b|#)\d+)*(\([^)]*\))?(/[A-G][#b]?)?$")
SEPARATOR = "{new_song}"


def is_bar_token(token):
    return token in ("/", "//")


def is_progression_line(line):
    tokens = line.split()
    return (any(is_bar_token(t) for t in tokens)
            and any(not is_bar_token(t) and t != "-" for t in tokens)
            and all(is_bar_token(t) or t == "-" or CHORD.match(t) for t in tokens))


def grid_line(line):
    """A progression line ("C Am / G C", "/ G - - - //") as a ChordPro grid line."""
    tokens = line.split()
    if not is_bar_token(tokens[0]):
        tokens.insert(0, "/")
    if not is_bar_token(tokens[-1]):
        tokens.append("/")
    return " ".join({"/": "|", "//": "||", "-": "."}.get(t, t) for t in tokens)


def grid(lines, label=""):
    start = f'{{start_of_grid label="{label}"}}' if label else "{start_of_grid}"
    return [start, *(grid_line(l) for l in lines), "{end_of_grid}"]


def chord_group(group):
    """[A | B] as [A][*|][B]; [D | D G] as [D][*|][D][G]; anything else unchanged."""
    if "|" not in group:
        return f"[{group}]"
    parts = []
    for i, side in enumerate(group.split("|")):
        if i:
            parts.append("[*|]")
        parts.extend(f"[{c}]" for c in side.split())
    return "".join(parts)


def lyric_line(line):
    assert "[ | ]" not in line and "[-]" not in line, line
    return re.sub(r"\[([^\]]*)\]", lambda m: chord_group(m.group(1)), line)


def body_lines(lyrics, labels=None):
    """Lyrics in the app's markup as ChordPro lines. labels maps a progression row's index among
    the rows to a label for its grid."""
    labels = labels or {}
    out = []
    rows = []
    row_count = 0

    def flush_rows():
        nonlocal rows
        if rows:
            out.extend(grid(rows, labels.get(row_count - len(rows), "")))
            rows = []

    pos = 0
    for box in list(re.finditer(r"\{(.*?)\}([^\n]*)", lyrics, re.S)) + [None]:
        before = lyrics[pos:box.start()] if box else lyrics[pos:]
        if pos and before.startswith("\n"):
            before = before[1:]
        for line in before.split("\n") if before else []:
            if is_progression_line(line):
                rows.append(line)
                row_count += 1
                continue
            flush_rows()
            out.append(lyric_line(line))
        if box is None:
            break
        flush_rows()
        label = box.group(2).strip()
        assert re.fullmatch(r"x\d+", label), label
        out.append(f'{{start_of_verse label="{label}"}}')
        for line in box.group(1).split("\n"):
            assert not is_progression_line(line), line
            out.append(lyric_line(line))
        out.append("{end_of_verse}")
        pos = box.end()
    flush_rows()
    return out


def progression_lines(progression):
    out = []
    rows = []
    label = ""

    def flush():
        nonlocal rows, label
        if rows:
            out.extend(grid(rows, label))
        rows, label = [], ""

    for line in progression.split("\n"):
        line = " ".join(line.split())
        if not line:
            flush()
            out.append("")
        elif "," in line and "/" not in line:
            flush()
            out.append(" ".join(f"[{c.strip()}]" for c in line.split(",") if c.strip()))
        elif all(is_bar_token(t) or t == "-" or CHORD.match(t) for t in line.split()):
            rows.append(line)
        else:
            flush()
            label = line.rstrip(":")
    flush()
    return out


def song_to_chordpro(song, comments=(), row_labels=None):
    """One song as ChordPro text. comments are {comment} lines placed before the lyrics."""
    out = [f"{{title: {song['title']}}}"]
    if song.get("author"):
        out.append(f"{{lyricist: {song['author']}}}")
    if song.get("type"):
        out.append(f"{{meta: type {song['type']}}}")
    if song.get("origin"):
        out.append(f"{{meta: origin {song['origin']}}}")
    if song.get("capo"):
        out.append(f"{{capo: {song['capo']}}}")
    if song.get("strummingpattern"):
        out.append(f"{{meta: strumming {song['strummingpattern']}}}")
    notes = list(comments)
    for name, frets in (song.get("shapes") or {}).items():
        values = frets.split()
        # ChordPro has no "either fret": the first one is used and the choice noted in a comment
        for string, value in zip(("low E", "A", "D", "G", "B", "high e"), values):
            if "/" in value:
                notes.append(f"{name}: the {string} string can be fret {' or '.join(value.split('/'))}")
        out.append(f"{{define: {name} base-fret 1 frets {' '.join(v.split('/')[0] for v in values)}}}")
    out.append("")
    out.extend(f"{{comment: {n}}}" for n in notes)
    if song.get("progression"):
        out.extend(progression_lines(song["progression"]))
        out.append("")
    out.extend(body_lines(song.get("song", ""), row_labels))
    while out and out[-1] == "":
        out.pop()
    return "\n".join(out)


def library(songs, header=""):
    parts = [song_to_chordpro(s) if isinstance(s, dict) else s for s in songs]
    text = f"\n\n{SEPARATOR}\n\n".join(parts) + "\n"
    return header + text


def titles(text):
    return [m.group(1).strip() for m in re.finditer(r"^\s*\{\s*(?:title|t)\s*:\s*(.*?)\s*\}\s*$", text, re.M)]
