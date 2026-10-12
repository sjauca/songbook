#!/usr/bin/env python3
"""Converts chords-above-lyrics text to inline [Chord] markup.

    tools/chords_above.py --gdoc <doc.html> [<doc.pdf>]
                                                   a Google Doc's HTML export (File > Download >
                                                   Web page, or .../export?format=html), and
                                                   optionally its PDF export (.../export?format=pdf)
    tools/chords_above.py <song.txt> <font.ttf>    plain text laid out in one proportional font
    tools/chords_above.py --monospace <song.txt>   plain text laid out in a monospaced font

Chord positions are measured the way the source lays them out, then each chord is placed before
the lyric character at that position. Proportional text is measured with the font's advance
widths (no kerning). A Google Doc can mix fonts, sizes and bold within a line (bold chords over
regular lyrics, a Courier chord chart over Arial lyrics), so each run is measured in its own font,
which the HTML export names; the fonts are read from macOS's supplemental fonts.

Google's rendering doesn't always match the fonts' widths (Times New Roman in particular), so
given the PDF export, each line's positions are read from the PDF instead, as rendered, using
pdf_chars.swift (macOS PDFKit). The HTML still gives the line structure, including blank lines,
which the PDF doesn't have.
"""
import html
import json
import re
import struct
import subprocess
import sys
from pathlib import Path

CHORD = re.compile(r"^[A-G][#b]?(m|maj|min|dim|aug|sus|add)?\d*((sus|add|maj)\d+)*(/[A-G][#b]?)?$")
FONT_DIR = "/System/Library/Fonts/Supplemental"
VOWELS = re.compile(r"[aeiouàâäáéèêëíîïóôöúùûüAEIOUÀÂÄÁÉÈÊËÍÎÏÓÔÖÚÙÛÜ]")
# Consonant pairs that start an English syllable. Pairs starting with s are left out: they're
# often split between syllables ("dis-til")
ONSETS = {"bl", "br", "ch", "cl", "cr", "dr", "fl", "fr", "gl", "gr", "ph", "pl", "pr", "sh", "th", "tr", "wh", "wr"}


def consonant(ch):
    return ch.isalpha() and not VOWELS.match(ch)


class Font:
    def __init__(self, path):
        data = open(path, "rb").read()
        num = struct.unpack(">H", data[4:6])[0]
        tables = {}
        for i in range(num):
            tag, _, off, length = struct.unpack(">4sIII", data[12 + 16 * i:28 + 16 * i])
            tables[tag.decode()] = (off, length)
        head = tables["head"][0]
        self.units = struct.unpack(">H", data[head + 18:head + 20])[0]
        hhea = tables["hhea"][0]
        nmetrics = struct.unpack(">H", data[hhea + 34:hhea + 36])[0]
        hmtx = tables["hmtx"][0]
        self.advances = [struct.unpack(">H", data[hmtx + 4 * i:hmtx + 4 * i + 2])[0] for i in range(nmetrics)]
        self.cmap = self._cmap(data, tables["cmap"][0])

    @staticmethod
    def _cmap(data, base):
        count = struct.unpack(">H", data[base + 2:base + 4])[0]
        for i in range(count):
            pid, eid, off = struct.unpack(">HHI", data[base + 4 + 8 * i:base + 12 + 8 * i])
            sub = base + off
            if pid == 3 and eid == 1 and struct.unpack(">H", data[sub:sub + 2])[0] == 4:
                segx2 = struct.unpack(">H", data[sub + 6:sub + 8])[0]
                seg = segx2 // 2
                ends = struct.unpack(f">{seg}H", data[sub + 14:sub + 14 + segx2])
                starts_off = sub + 16 + segx2
                starts = struct.unpack(f">{seg}H", data[starts_off:starts_off + segx2])
                deltas = struct.unpack(f">{seg}h", data[starts_off + segx2:starts_off + 2 * segx2])
                ro_off = starts_off + 2 * segx2
                ranges = struct.unpack(f">{seg}H", data[ro_off:ro_off + segx2])
                cmap = {}
                for s in range(seg):
                    for c in range(starts[s], ends[s] + 1):
                        if c == 0xFFFF:
                            continue
                        if ranges[s] == 0:
                            g = (c + deltas[s]) & 0xFFFF
                        else:
                            p = ro_off + 2 * s + ranges[s] + 2 * (c - starts[s])
                            g = struct.unpack(">H", data[p:p + 2])[0]
                            if g:
                                g = (g + deltas[s]) & 0xFFFF
                        cmap[c] = g
                return cmap
        raise ValueError("no Unicode BMP cmap")

    def width(self, text, size=1.0):
        total = 0
        for ch in text:
            g = self.cmap.get(ord(ch), 0)
            total += self.advances[min(g, len(self.advances) - 1)]
        return total * size / self.units


class Monospace:
    def width(self, text, size=1.0):
        return len(text) * size


_fonts = {}


def system_font(family, bold):
    key = (family, bold)
    if key not in _fonts:
        path = Path(f"{FONT_DIR}/{family}{' Bold' if bold else ''}.ttf")
        if not path.exists():
            # Only matters without the PDF, which gives the real positions
            print(f"warning: {path.name} not found, measuring {family} as Arial", file=sys.stderr)
            path = Path(f"{FONT_DIR}/Arial{' Bold' if bold else ''}.ttf")
        _fonts[key] = Font(str(path))
    return _fonts[key]


class Line:
    """One line of text made of runs, each in its own font and size."""

    def __init__(self, runs):
        self.runs = [(text, font, size) for text, font, size in runs if text]
        self.text = "".join(text for text, _, _ in self.runs)
        # Rendered positions, one per character plus the end, when known
        self.positions = None

    def use_rendered(self, text, xs):
        """Takes positions from a rendering of the same line, matched character for character
        ignoring spaces (the rendering may draw runs of spaces as gaps)."""
        visible = [x for ch, x in zip(text, xs) if not ch.isspace()]
        positions, k = [], 0
        for ch in self.text:
            positions.append(None if ch.isspace() else visible[k])
            k += 0 if ch.isspace() else 1
        positions.append(xs[-1])
        # A space starts where the next visible character does
        for j in range(len(positions) - 2, -1, -1):
            if positions[j] is None:
                positions[j] = positions[j + 1]
        self.positions = positions

    def x(self, index):
        """The horizontal position where character index starts."""
        if self.positions is not None:
            return self.positions[min(index, len(self.positions) - 1)]
        total, seen = 0.0, 0
        for text, font, size in self.runs:
            if index <= seen + len(text):
                return total + font.width(text[:index - seen], size)
            total += font.width(text, size)
            seen += len(text)
        return total

    def space(self):
        _, font, size = self.runs[-1] if self.runs else (None, Monospace(), 1.0)
        return font.width(" ", size)

    def visible(self):
        return re.sub(r"\s+", "", self.text)


def is_chord_line(line):
    tokens = line.text.split()
    return bool(tokens) and all(CHORD.match(t) for t in tokens)


def syllable_start(lyric, j):
    """Moves a chord that lands inside a word to a likely syllable start. Sources place chords
    roughly, so: in a word with one vowel group (one syllable), at the word's start; splitting a
    vowel pair ("bea|uty"), back to that syllable's start; just after a syllable's first consonant
    or consonant pair ("def|iled", "ref|lect", "oth|ers"), before it; before two consonants that
    can't start a syllable together ("co|nvey"), between them; after only consonants ("s|hould"),
    at the word's start. Otherwise a chord inside a word stays, as a deliberate later syllable."""
    start = j
    while start > 0 and not lyric[start - 1].isspace():
        start -= 1
    end = j
    while end < len(lyric) and not lyric[end].isspace():
        end += 1
    if j == start or j >= end:
        return j
    # A final silent e isn't a syllable: "come", "time"
    word = re.sub(r"(?<=[^aeiouAEIOU\W])e(\W*)$", r"\1", lyric[start:end])
    if len(re.findall(VOWELS.pattern + "+", word)) <= 1:
        return start
    if VOWELS.match(lyric[j - 1]) and VOWELS.match(lyric[j]):
        while j > start and VOWELS.match(lyric[j - 1]):
            j -= 1
        while j > start and lyric[j - 1].isalpha() and not VOWELS.match(lyric[j - 1]):
            j -= 1
    elif j - 1 > start and consonant(lyric[j - 1]) and VOWELS.match(lyric[j]):
        # A syllable starts with the consonant before its vowel: "def|iled" is "de|filed", and
        # with a pair that can start one: "oth|ers" is "o|thers"
        j -= 1
        if j - 1 > start and consonant(lyric[j - 1]) and lyric[j - 1:j + 1].lower() in ONSETS:
            j -= 1
    elif j - 1 > start and consonant(lyric[j - 1]) and consonant(lyric[j]) and lyric[j - 1:j + 1].lower() in ONSETS:
        # ...or with a pair of consonants that can start one: "ref|lect" is "re|flect"
        j -= 1
    elif (VOWELS.match(lyric[j - 1]) and j + 1 < end and consonant(lyric[j]) and consonant(lyric[j + 1])
          and lyric[j + 1] not in "yY"  # "ty" in "opportunity" is a syllable
          and lyric[j:j + 2].lower() not in ONSETS):
        # Two consonants that can't start a syllable together are split: "co|nvey" is "con|vey"
        j += 1
    if not VOWELS.search(lyric[start:j]):
        return start
    return j


def merge(chord_line, lyric_line):
    lyric = lyric_line.text.rstrip()
    edges = [lyric_line.x(j) for j in range(len(lyric) + 1)]
    placed, trailing = [], []
    for m in re.finditer(r"\S+", chord_line.text):
        x = chord_line.x(m.start())
        if x > edges[-1] + lyric_line.space():
            trailing.append(m.group())
            continue
        j = min(range(len(edges)), key=lambda k: abs(edges[k] - x))
        # A chord on a space belongs on the next word
        while j < len(lyric) and lyric[j] == " ":
            j += 1
        snapped = syllable_start(lyric, j)
        # Chords stay in order, each after the one before: where snapping would move a chord
        # onto or before the previous one (quick changes over one word), it keeps its exact spot
        if placed and snapped <= placed[-1][0]:
            snapped = j if j > placed[-1][0] else min(placed[-1][0] + 1, len(lyric))
        j = snapped
        placed.append((j, m.group()))
    out, last = [], 0
    for j, chord in placed:
        out.append(lyric[last:j] + f"[{chord}]")
        last = j
    out.append(lyric[last:])
    text = "".join(out)
    if trailing:
        text += " " + " ".join(f"[{c}]" for c in trailing)
    return text


def convert(lines):
    out, i = [], 0
    while i < len(lines):
        line = lines[i]
        if is_chord_line(line):
            nxt = lines[i + 1] if i + 1 < len(lines) else Line([])
            if nxt.text.strip() and not is_chord_line(nxt):
                out.append(merge(line, nxt))
                i += 2
                continue
            out.append(" ".join(f"[{c}]" for c in line.text.split()))
        else:
            out.append(line.text.rstrip())
        i += 1
    return out


def text_lines(path, font):
    text = open(path, encoding="utf-8-sig").read().replace("\r\n", "\n").replace("\xa0", " ")
    return [Line([(line, font, 1.0)]) for line in text.split("\n")]


def gdoc_lines(path):
    page = open(path, encoding="utf-8").read()
    styles = dict(re.findall(r"\.(c\d+)\{([^}]*)\}", page))
    lines = []
    # A line break within a paragraph starts a new line, as a new paragraph does
    page = re.sub(r"<br\s*/?>", "</span></p><p><span>", page)
    for paragraph in re.finditer(r"<p\b[^>]*>(.*?)</p>", page, re.S):
        runs = []
        for attributes, content in re.findall(r"<span\b([^>]*)>(.*?)</span>", paragraph.group(1), re.S):
            classes = (re.findall(r'class="([^"]*)"', attributes) or [""])[0]
            style = ";".join(styles.get(c, "") for c in classes.split())
            family = (re.findall(r'font-family:"([^"]+)"', style) or ["Arial"])[-1]
            size = float((re.findall(r"font-size:([\d.]+)pt", style) or ["11"])[-1])
            bold = int((re.findall(r"font-weight:(\d+)", style) or ["400"])[-1]) >= 600
            text = html.unescape(re.sub(r"<[^>]+>", "", content)).replace("\xa0", " ")
            runs.append((text, system_font(family, bold), size))
        lines.append(Line(runs))
    return lines


def apply_pdf(lines, pdf):
    """Gives each line the positions of the same line in the PDF, matched in order."""
    helper = Path(__file__).resolve().parent / "pdf_chars.swift"
    output = subprocess.run(["swift", str(helper), pdf], check=True, capture_output=True, text=True).stdout
    rendered = [json.loads(row) for row in output.splitlines() if row.strip()]
    # Top to bottom: PDF y grows upwards
    rendered.sort(key=lambda row: (row["page"], -row["y"]))
    k = 0
    for line in lines:
        if not line.visible():
            continue
        for j in range(k, len(rendered)):
            if re.sub(r"\s+", "", rendered[j]["text"]) == line.visible():
                line.use_rendered(rendered[j]["text"], rendered[j]["x"])
                k = j + 1
                break
        else:
            print(f"warning: not found in the PDF, measured from fonts instead: {line.text.strip()!r}", file=sys.stderr)


def main():
    args = sys.argv[1:]
    if len(args) in (2, 3) and args[0] == "--gdoc":
        lines = gdoc_lines(args[1])
        if len(args) == 3:
            apply_pdf(lines, args[2])
    elif len(args) == 2 and args[0] == "--monospace":
        lines = text_lines(args[1], Monospace())
    elif len(args) == 2:
        lines = text_lines(args[0], Font(args[1]))
    else:
        sys.exit(__doc__)
    print("\n".join(convert(lines)))


if __name__ == "__main__":
    main()
