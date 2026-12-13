// Port of the app's core library (src/chordpro.cpp, src/chordsheet.cpp, src/songsearch.cpp,
// src/chordshape.cpp, src/guitar.cpp, src/ukulele.cpp).
// Keep the two in step: a change to the parsing or chord rules there needs the same change here.
const Core = (() => {
  'use strict';

  // ---- Chord sheet (src/chordsheet.cpp) ----

  const KEYS = ['C', 'C#', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'Ab', 'A', 'Bb', 'B'];

  const simplified = s => s.trim().split(/\s+/).filter(Boolean).join(' ');
  const tokensOf = s => s.split(/\s+/).filter(Boolean);

  function noteLength(s, pos) {
    if (pos >= s.length || s[pos] < 'A' || s[pos] > 'G') return 0;
    if (pos + 1 < s.length && (s[pos + 1] === '#' || s[pos + 1] === 'b')) return 2;
    return 1;
  }

  function shiftedIndex(note, semitones) {
    const base = [9, 11, 0, 2, 4, 5, 7];
    let index = base[note.charCodeAt(0) - 65];
    if (note.length > 1) index += note[1] === '#' ? 1 : -1;
    return (((index + semitones) % 12) + 12) % 12;
  }

  // A slash chord's bass is spelled as a note of the chord (E/G#, not E/Ab; Bb/D), by taking the
  // sharp or flat name whose letter is an even number of letters above the root's
  function shiftBass(bass, root, semitones) {
    const index = shiftedIndex(bass, semitones);
    if (KEYS[index].length === 1) return KEYS[index];
    const sharp = KEYS[index - 1] + '#';
    const flat = KEYS[(index + 1) % 12] + 'b';
    const letters = 'CDEFGAB';
    const distance = (letters.indexOf(sharp[0]) - letters.indexOf(root[0]) + 7) % 7;
    return distance % 2 === 0 ? sharp : flat;
  }

  function transposeChord(chord, semitones) {
    if (semitones % 12 === 0) return chord;
    const c = chord.trim();
    const rootLen = noteLength(c, 0);
    if (rootLen === 0) return chord;

    const root = KEYS[shiftedIndex(c.slice(0, rootLen), semitones)];
    const slash = c.indexOf('/', rootLen);
    if (slash < 0) return root + c.slice(rootLen);

    const result = root + c.slice(rootLen, slash + 1);
    const bassLen = noteLength(c, slash + 1);
    if (bassLen === 0) return result + c.slice(slash + 1);
    return result + shiftBass(c.substr(slash + 1, bassLen), root, semitones) + c.slice(slash + 1 + bassLen);
  }

  function transposeChordGroup(group, semitones) {
    // An annotation ("*Coda"): text shown with the chords, never transposed
    if (group.startsWith('*')) return group.slice(1);
    if (group.includes(',')) {
      return group.split(',').map(part => transposeChord(part.trim(), semitones)).join(', ');
    }
    if (!group.includes('|')) {
      const chords = group.split(' ').filter(Boolean).map(chord => transposeChord(chord, semitones));
      return chords.length === 0 ? transposeChord(group, semitones) : chords.join(' ');
    }
    const parts = group.split('|');
    if (parts.every(part => part.trim() === '')) return '/';
    return parts
      .map(part => part.split(' ').filter(Boolean).map(chord => transposeChord(chord, semitones)).join(' '))
      .join(' | ');
  }

  const isBar = token => token === '/' || token === '//';

  const CHORD_NAME = /^[A-G][#b]?(m|M|maj|min|dim|aug|sus|add)?\d*((sus|add|maj|b|#)\d+)*(\([^)]*\))?(\/[A-G][#b]?)?$/;
  const isProgressionToken = token => isBar(token) || token === '-' || CHORD_NAME.test(token);

  function barRow(tokens) {
    tokens = tokens.slice();
    if (!isBar(tokens[0])) tokens.unshift('/');
    if (!isBar(tokens[tokens.length - 1])) tokens.push('/');
    return tokens.map(token => (token === '/' ? '[ | ]' : '[' + token + ']')).join(' ');
  }

  function splitPieces(line, semitones) {
    const pieces = [];
    let text = '';
    let chord = '';
    let pos = 0;
    while (pos < line.length) {
      const open = line.indexOf('[', pos);
      const close = open < 0 ? -1 : line.indexOf(']', open + 1);
      if (open < 0 || close < 0) {
        text += line.slice(pos);
        break;
      }
      text += line.slice(pos, open);
      if (chord !== '' || text !== '') pieces.push({ chord, text });
      chord = transposeChordGroup(line.slice(open + 1, close), semitones);
      text = '';
      pos = close + 1;
    }
    if (chord !== '' || text !== '') pieces.push({ chord, text });
    return pieces;
  }

  function layoutLine(line, semitones) {
    const words = [];
    let word = [];
    let hasChords = false;
    let hasText = false;
    for (const piece of splitPieces(line, semitones)) {
      hasChords = hasChords || piece.chord !== '';
      hasText = hasText || piece.text.trim() !== '';
      const segments = piece.text.split(' ');
      segments.forEach((segment, i) => {
        if (i > 0 && word.length > 0) {
          words.push(word);
          word = [];
        }
        const chord = i === 0 ? piece.chord : '';
        if (segment !== '' || chord !== '') word.push({ chord, text: segment });
      });
    }
    if (word.length > 0) words.push(word);
    return { hasChords, chordOnly: hasChords && !hasText, words };
  }

  function trimBlankEnds(lines) {
    lines = lines.slice();
    while (lines.length && lines[0].trim() === '') lines.shift();
    while (lines.length && lines[lines.length - 1].trim() === '') lines.pop();
    return lines;
  }

  function layoutBlock(text, boxed, label, semitones) {
    return { boxed, label, lines: trimBlankEnds(text.split('\n')).map(line => layoutLine(line, semitones)) };
  }

  // Blocks: { boxed, label, lines: [ { hasChords, chordOnly, words: [ [ { chord, text } ] ] } ] }
  function layout(lyrics, semitones) {
    const blocks = [];
    const parts = lyrics.split('{');
    parts.forEach((part, i) => {
      const close = i > 0 ? part.indexOf('}') : -1;
      if (close < 0) {
        const block = layoutBlock(part, false, '', semitones);
        if (block.lines.length) blocks.push(block);
        return;
      }
      const after = part.slice(close + 1);
      const newline = after.indexOf('\n');
      const label = (newline < 0 ? after : after.slice(0, newline)).trim();
      blocks.push(layoutBlock(part.slice(0, close), true, label, semitones));
      if (newline >= 0) {
        const rest = layoutBlock(after.slice(newline + 1), false, '', semitones);
        if (rest.lines.length) blocks.push(rest);
      }
    });
    return blocks;
  }

  function chordsUsed(lyrics, semitones) {
    const chords = [];
    for (const match of lyrics.matchAll(/\[([^\]\n]*)\]/g)) {
      const group = match[1];
      if (group.startsWith('*')) continue;
      for (const part of group.split(/[|,\s]/)) {
        // Only chord names, not holds ("-") or bar marks ("//")
        const chord = transposeChord(part.trim(), semitones);
        if (noteLength(chord, 0) > 0 && !chords.includes(chord)) chords.push(chord);
      }
    }
    return chords;
  }

  function gridLine(line) {
    const barSymbol = /^(\|\|?[.:]?|:\|\|?:?|\|:|\|\d+>?)$/;
    const isGridBar = token => barSymbol.test(token);
    let tokens = tokensOf(line);
    if (!tokens.length) return '';

    // Text before the first bar is a label, and text after the last bar a comment
    let margin = '';
    let comment = '';
    const first = tokens.findIndex(isGridBar);
    if (first >= 0) {
      let last = tokens.length;
      while (!isGridBar(tokens[last - 1])) --last;
      margin = tokens.slice(0, first).join(' ');
      comment = tokens.slice(last).join(' ');
      tokens = tokens.slice(first, last);
    }

    const cells = [];
    for (const token of tokens) {
      if (isGridBar(token)) cells.push(token === '|' ? '/' : '//');
      else if (token === '.' || token === '/') cells.push('-');
      else cells.push(...token.split('~').filter(Boolean));
    }

    const rows = [];
    if (margin) rows.push('[*' + margin + ']');
    rows.push(barRow(cells));
    if (comment) rows.push(comment);
    return rows.join('\n');
  }

  function expandProgressionRows(lyrics) {
    return lyrics
      .split('\n')
      .map(line => {
        const tokens = tokensOf(line);
        if (tokens.some(isBar) && tokens.some(t => !isBar(t) && t !== '-') && tokens.every(isProgressionToken))
          return barRow(tokens);
        return line;
      })
      .join('\n');
  }

  function simplifiedChord(chord) {
    // The bass note after a slash doesn't change what the chord is
    const name = chord.split('/')[0].trim();
    const rootLength = noteLength(name, 0);
    if (rootLength === 0) return chord;
    // Minor is "m" or "min", but not "maj", which also starts with an m
    const quality = name.slice(rootLength);
    const minor = (quality.startsWith('m') && !quality.startsWith('maj')) || quality.startsWith('min');
    return name.slice(0, rootLength) + (minor ? 'm' : '');
  }

  // ---- ChordPro reader (src/chordpro.cpp) ----

  const ALIASES = {
    t: 'title', c: 'comment', ci: 'comment', cb: 'comment', comment_italic: 'comment',
    comment_box: 'comment', highlight: 'comment', ns: 'new_song',
    soc: 'start_of_chorus', eoc: 'end_of_chorus', sov: 'start_of_verse', eov: 'end_of_verse',
    sob: 'start_of_bridge', eob: 'end_of_bridge', sog: 'start_of_grid', eog: 'end_of_grid',
    sot: 'start_of_tab', eot: 'end_of_tab',
  };

  function directive(line) {
    const match = /^\s*\{\s*([A-Za-z_][\w-]*)\s*(.*?)\s*\}\s*$/.exec(line);
    if (!match) return null;
    let rest = match[2];
    if (rest.startsWith(':')) rest = rest.slice(1).trim();
    const label = /\blabel\s*=\s*("([^"]*)"|'([^']*)')/.exec(rest);
    return label
      ? { name: match[1].toLowerCase(), value: '', label: (label[2] || '') + (label[3] || '') }
      : { name: match[1].toLowerCase(), value: rest, label: '' };
  }

  // "Cmaj7 base-fret 1 frets x 3 2 0 0 0" as ["Cmaj7", "x 3 2 0 0 0"]; six-string shapes only
  function defineShape(value) {
    const tokens = tokensOf(value);
    if (tokens.length < 2) return null;
    let baseFret = 1;
    const frets = [];
    for (let i = 1; i < tokens.length; ++i) {
      if (tokens[i] === 'base-fret' && i + 1 < tokens.length) {
        const fret = tokens[++i];
        baseFret = /^[+-]?\d+$/.test(fret) ? parseInt(fret, 10) : 0;
      } else if (tokens[i] === 'frets') {
        while (i + 1 < tokens.length && frets.length < 6) {
          const fret = tokens[i + 1];
          const number = /^[+-]?\d+$/.test(fret);
          const value = number ? parseInt(fret, 10) : 0;
          if (fret.toLowerCase() === 'x' || fret === 'N' || (number && value === -1)) frets.push('x');
          else if (number && value >= 0) frets.push(String(value === 0 ? 0 : value + baseFret - 1));
          else break;
          ++i;
        }
      }
    }
    if (frets.length !== 6 || baseFret < 1) return null;
    return [tokens[0], frets.join(' ')];
  }

  // Chords written next to each other ("[Em][*|][C]") are one group ("[Em | C]")
  function joinAdjacentChords(line) {
    return line.replace(/(\[[^[\]]*\]){2,}/g, run => {
      const parts = [];
      let joinable = true;
      for (const g of run.matchAll(/\[([^[\]]*)\]/g)) {
        const part = g[1].trim();
        if (part === '*|') parts.push('|');
        else if (part === '' || part.startsWith('*')) joinable = false;
        else parts.push(part);
      }
      return joinable ? '[' + parts.join(' ') + ']' : run;
    });
  }

  // Braces mark repeat boxes in the app's own markup, so any left in lyrics become parentheses
  const lyricLine = line => joinAdjacentChords(line).replace(/\{/g, '(').replace(/\}/g, ')');
  const trimmedLines = lines => trimBlankEnds(lines).join('\n');

  const newSong = () => ({ title: '', origin: '', author: '', type: '', lyrics: '', capo: 0, strummingPattern: '', shapes: [] });

  function parseChordPro(content) {
    if (content.startsWith('﻿')) content = content.slice(1);
    const result = { songs: [], skipped: 0, error: '' };
    const start = content.slice(0, 200).trim().toLowerCase();
    if (start.startsWith('<!doctype') || start.startsWith('<html')) {
      result.error = 'Got a web page instead of a song library';
      return result;
    }

    let song = newSong();
    let body = [];
    let section = '';
    let sectionLabel = '';
    let sectionLines = [];
    let lastChorus = '';

    const target = () => (section === '' ? body : sectionLines);

    function endSection() {
      if (section === '') return;
      const name = section;
      const label = sectionLabel.trim();
      const text = trimmedLines(sectionLines);
      section = '';
      sectionLabel = '';
      sectionLines = [];

      if (name === 'grid') {
        if (label) body.push('[*' + label + ']');
        body.push(text);
      } else if (name === 'chorus' || /^x\d+$/i.test(label)) {
        // Repeats and choruses are drawn as a shaded box with their label
        if (text === '') return;
        const box = '{' + text + '}' + (label === '' && name === 'chorus' ? 'Chorus' : label);
        body.push(box);
        if (name === 'chorus') lastChorus = box;
      } else {
        if (label) body.push(label);
        body.push(text);
      }
    }

    function finish() {
      endSection();
      const lyrics = trimmedLines(body);
      if (song.title !== '') {
        song.lyrics = expandProgressionRows(lyrics);
        result.songs.push(song);
      } else if (lyrics !== '') {
        ++result.skipped;
      }
      song = newSong();
      body = [];
      lastChorus = '';
    }

    function handle(d) {
      const name = ALIASES[d.name] || d.name;
      if (name === 'new_song') {
        finish();
      } else if (name === 'title') {
        // Files that leave out {new_song} still start each song with its title
        if (song.title !== '' && trimmedLines(body) !== '') finish();
        song.title = d.value.trim();
      } else if (name === 'artist' || name === 'lyricist') {
        if (song.author === '' || name === 'lyricist') song.author = d.value.trim();
      } else if (name === 'capo') {
        const capo = /^\s*[+-]?\d+\s*$/.test(d.value) ? parseInt(d.value, 10) : NaN;
        if (capo >= 0 && capo <= 11) song.capo = capo;
      } else if (name === 'meta') {
        const space = d.value.indexOf(' ');
        const key = (space < 0 ? d.value : d.value.slice(0, space)).toLowerCase();
        const value = space < 0 ? '' : d.value.slice(space + 1).trim();
        if (key === 'type') song.type = value;
        else if (key === 'origin') song.origin = value;
        else if (key === 'strumming') song.strummingPattern = value;
        else if (key === 'artist' || key === 'lyricist' || key === 'capo') handle({ name: key, value, label: '' });
      } else if (name === 'define' || name === 'chord') {
        const shape = defineShape(d.value);
        if (shape) song.shapes.push(shape);
      } else if (name === 'comment') {
        target().push(lyricLine(d.value));
      } else if (name === 'chorus') {
        if (lastChorus !== '') body.push(lastChorus);
      } else if (name.startsWith('start_of_')) {
        endSection();
        section = name.slice(9);
        sectionLabel = d.label === '' && section !== 'grid' ? d.value : d.label;
      } else if (name.startsWith('end_of_')) {
        endSection();
      }
    }

    for (const line of content.replace(/\r\n/g, '\n').split('\n')) {
      if (line.startsWith('#')) continue;
      const d = directive(line);
      if (d) handle(d);
      else if (section === 'grid') sectionLines.push(gridLine(line));
      else target().push(lyricLine(line));
    }
    finish();

    if (!result.songs.length) result.error = 'No valid songs found';
    return result;
  }

  // ---- Search (src/songsearch.cpp) ----

  // Lowercases, strips accents and apostrophes, and collapses whitespace
  function fold(text) {
    return text
      .normalize('NFD')
      .replace(/\p{Mn}/gu, '')
      .replace(/['‘’ʼ`]/g, '')
      .trim()
      .replace(/\s+/g, ' ')
      .toLowerCase();
  }

  const plainLyrics = lyrics => lyrics.replace(/\[[^\]\n]*\]/g, '').replace(/[{}]/g, '');

  function matchingLine(lyrics, query) {
    const needle = fold(query);
    if (!needle) return '';
    for (const line of plainLyrics(lyrics).split('\n')) {
      if (fold(line).includes(needle)) return simplified(line);
    }
    return '';
  }

  // ---- Chord shapes (src/chordshape.cpp, src/guitar.cpp, src/ukulele.cpp) ----

  // Pitch class of a note name ("C", "F#", "Bb") at the start of text, and its length
  function note(text) {
    if (!text || text[0] < 'A' || text[0] > 'G') return null;
    let pitch = [9, 11, 0, 2, 4, 5, 7][text.charCodeAt(0) - 65];
    let length = 1;
    if (text.length > 1 && (text[1] === '#' || text[1] === 'b')) {
      pitch += text[1] === '#' ? 1 : -1;
      length = 2;
    }
    return { pitch: (pitch + 12) % 12, length };
  }

  function normalisedQuality(quality) {
    // Text in brackets: kept only when it's an extension, as in C(add9) or C7(b9)
    let kept = '';
    for (const match of quality.matchAll(/\(([^)]*)\)/g)) {
      const inner = match[1].trim();
      if (/^((add|sus|maj|b|#)?\d+)+$/.test(inner)) kept += inner;
    }
    quality = quality.replace(/\(([^)]*)\)/g, '').trim() + kept;

    if (quality.startsWith('min')) quality = 'm' + quality.slice(3);
    else if (quality.startsWith('Maj') || quality.startsWith('maj')) quality = 'maj' + quality.slice(3);
    else if (quality.startsWith('M')) quality = 'maj' + quality.slice(1);
    if (quality === 'maj') quality = '';
    if (quality.endsWith('sus')) quality += '4';
    if (quality === 'm7-5' || quality === '\u00f8' || quality === '\u00f87') quality = 'm7b5';
    if (quality === '\u00b0') quality = 'dim';
    return quality;
  }

  // A chord name as pitch classes and a normalised quality: "Bbm7/F" is {10, "m7", 5}; bass is
  // -1 when there's no slash note. Null for text that doesn't start with a note name.
  function parseChordName(chord) {
    const text = chord.trim();
    const root = note(text);
    if (!root) return null;
    const name = { root: root.pitch, quality: '', bass: -1 };
    let rest = text.slice(root.length);
    // A slash followed by a note is a bass note; anything else after a slash (G6/4) is quality
    const slash = rest.lastIndexOf('/');
    if (slash >= 0) {
      const after = rest.slice(slash + 1);
      const bass = note(after);
      if (bass && bass.length === after.length) {
        name.bass = bass.pitch;
        rest = rest.slice(0, slash);
      }
    }
    name.quality = normalisedQuality(rest);
    if (name.bass === name.root) name.bass = -1;
    return name;
  }

  const shapeKey = (root, quality, bass) => root + ':' + quality + ':' + bass;

  // Places a movable template at fret f (0-11). At 0 it's an open chord: the barre is the nut,
  // so those strings are open and every other finger moves down one.
  function place(template, fret) {
    const frets = [];
    const fingers = [];
    template.offsets.forEach((offset, i) => {
      frets.push(offset < 0 ? -1 : offset + fret);
      const finger = i < template.fingers.length ? template.fingers[i] : 0;
      fingers.push(fret > 0 || offset <= 0 ? (fret > 0 ? finger : 0) : finger - 1);
    });
    return { frets, fingers };
  }

  // Looks a chord up: the table entry for the exact chord (slash note included), then the chord
  // before the slash in the table, then the template placed lowest on the neck
  function makeLibrary(table, templates) {
    const byKey = new Map();
    for (const [chord, frets, fingers] of table) {
      const name = parseChordName(chord);
      byKey.set(shapeKey(name.root, name.quality, name.bass), { frets, fingers });
    }
    const templateList = templates.map(([quality, rootAtZero, offsets, fingers]) => ({ quality, rootAtZero, offsets, fingers }));

    function plainShape(root, quality) {
      const fixed = byKey.get(shapeKey(root, quality, -1));
      if (fixed) return fixed;
      let best = null;
      let bestFret = 0;
      for (const template of templateList) {
        if (template.quality !== quality) continue;
        const fret = (((root - template.rootAtZero) % 12) + 12) % 12;
        if (!best || fret < bestFret) {
          best = template;
          bestFret = fret;
        }
      }
      return best ? place(best, bestFret) : null;
    }

    return name => {
      if (name.bass >= 0) {
        const fixed = byKey.get(shapeKey(name.root, name.quality, name.bass));
        if (fixed) return fixed;
      }
      return plainShape(name.root, name.quality);
    };
  }

  // "x 3 2 0 0 0" (a song's own shapes: x not played, "0/3" either fret, the first is used) as
  // a shape without fingers
  function parseFrets(text, strings) {
    const values = tokensOf(text);
    if (values.length !== strings) return null;
    const frets = [];
    for (const value of values) {
      if (value.toLowerCase() === 'x') {
        frets.push(-1);
        continue;
      }
      const first = value.split('/')[0];
      if (!/^[+-]?\d+$/.test(first)) return null;
      const fret = parseInt(first, 10);
      if (fret < 0 || fret > 24) return null;
      frets.push(fret);
    }
    return { frets, fingers: [] };
  }

  // The part of the neck a diagram shows: from the nut when every fretted note is within the
  // first four frets, otherwise from the lowest fretted note, tall enough for the highest
  function diagramWindow(shape) {
    let lowest = 0;
    let highest = 0;
    for (const fret of shape.frets) {
      if (fret <= 0) continue;
      lowest = lowest === 0 ? fret : Math.min(lowest, fret);
      highest = Math.max(highest, fret);
    }
    if (highest <= 4) return { baseFret: 1, fretCount: 4 };
    return { baseFret: lowest, fretCount: Math.max(4, highest - lowest + 1) };
  }

  const withWindow = shape => (shape ? { frets: shape.frets, fingers: shape.fingers, ...diagramWindow(shape) } : null);

  const x = -1;

  // Guitar, standard EADGBE tuning, strings from low E to high e: [chord, frets, fingers]
  const guitarLibrary = makeLibrary([
    ['A', [x, 0, 2, 2, 2, 0], [0, 0, 1, 2, 3, 0]],
    ['A7', [x, 0, 2, 0, 2, 0], [0, 0, 2, 0, 3, 0]],
    ['Am', [x, 0, 2, 2, 1, 0], [0, 0, 2, 3, 1, 0]],
    ['Am7', [x, 0, 2, 0, 1, 0], [0, 0, 2, 0, 1, 0]],
    ['Asus2', [x, 0, 2, 2, 0, 0], [0, 0, 2, 3, 0, 0]],
    ['Asus4', [x, 0, 2, 2, 3, 0], [0, 0, 1, 2, 3, 0]],
    ['B', [x, 2, 4, 4, 4, 2], [0, 1, 3, 3, 3, 1]],
    ['B7', [x, 2, 1, 2, 0, 2], [0, 2, 1, 3, 0, 4]],
    ['Bm', [x, 2, 4, 4, 3, 2], [0, 1, 3, 4, 2, 1]],
    ['C', [x, 3, 2, 0, 1, 0], [0, 3, 2, 0, 1, 0]],
    ['C/G', [3, 3, 2, 0, 1, 0], [3, 4, 2, 0, 1, 0]],
    ['C7', [x, 3, 2, 3, 1, 0], [0, 3, 2, 4, 1, 0]],
    ['Cadd9', [x, 3, 2, 0, 3, 0], [0, 2, 1, 0, 3, 0]],
    ['Cmaj7', [x, 3, 2, 0, 0, 0], [0, 3, 2, 0, 0, 0]],
    ['Csus4', [x, 3, 3, 0, 1, 1], [0, 3, 4, 0, 1, 1]],
    ['D', [x, x, 0, 2, 3, 2], [0, 0, 0, 1, 3, 2]],
    ['D/F#', [2, x, 0, 2, 3, 2], [1, 0, 0, 2, 4, 3]],
    ['D/G', [3, x, 0, 2, 3, 2], [2, 0, 0, 1, 4, 3]],
    ['D7', [x, x, 0, 2, 1, 2], [0, 0, 0, 2, 1, 3]],
    ['Dadd11/F#', [2, 0, 0, 2, 3, 3], [1, 0, 0, 2, 3, 4]],
    ['Dm', [x, x, 0, 2, 3, 1], [0, 0, 0, 2, 3, 1]],
    ['Dm7', [x, x, 0, 2, 1, 1], [0, 0, 0, 2, 1, 1]],
    ['Dsus2', [x, x, 0, 2, 3, 0], [0, 0, 0, 1, 3, 0]],
    ['Dsus4', [x, x, 0, 2, 3, 3], [0, 0, 0, 1, 2, 3]],
    ['E', [0, 2, 2, 1, 0, 0], [0, 2, 3, 1, 0, 0]],
    ['E7', [0, 2, 0, 1, 0, 0], [0, 2, 0, 1, 0, 0]],
    ['Em', [0, 2, 2, 0, 0, 0], [0, 2, 3, 0, 0, 0]],
    ['Em/G', [3, 2, 2, 0, 0, 0], [3, 1, 2, 0, 0, 0]],
    ['Em7', [0, 2, 2, 0, 3, 3], [0, 1, 2, 0, 3, 4]],
    ['Esus4', [0, 2, 2, 2, 0, 0], [0, 2, 3, 4, 0, 0]],
    ['F', [1, 3, 3, 2, 1, 1], [1, 3, 4, 2, 1, 1]],
    ['Fmaj7', [x, x, 3, 2, 1, 0], [0, 0, 3, 2, 1, 0]],
    ['G', [3, 2, 0, 0, 0, 3], [2, 1, 0, 0, 0, 3]],
    ['G6/4', [3, 2, 0, 0, 1, 0], [3, 2, 0, 0, 1, 0]],
    ['G7', [3, 2, 0, 0, 0, 1], [3, 2, 0, 0, 0, 1]],
    ['Gsus4', [3, 3, 0, 0, 1, 3], [2, 3, 0, 0, 1, 4]],
  ], (() => {
    // Barre shapes: root on the low E string (E) or the A string (A); the lower one wins
    const E = 4, A = 9;
    return [
      ['', E, [0, 2, 2, 1, 0, 0], [1, 3, 4, 2, 1, 1]],
      ['', A, [x, 0, 2, 2, 2, 0], [0, 1, 3, 3, 3, 1]],
      ['m', E, [0, 2, 2, 0, 0, 0], [1, 3, 4, 1, 1, 1]],
      ['m', A, [x, 0, 2, 2, 1, 0], [0, 1, 3, 4, 2, 1]],
      ['7', E, [0, 2, 0, 1, 0, 0], [1, 3, 1, 2, 1, 1]],
      ['7', A, [x, 0, 2, 0, 2, 0], [0, 1, 3, 1, 4, 1]],
      ['m7', E, [0, 2, 0, 0, 0, 0], [1, 3, 1, 1, 1, 1]],
      ['m7', A, [x, 0, 2, 0, 1, 0], [0, 1, 3, 1, 2, 1]],
      ['maj7', E, [0, x, 1, 1, 0, x], [1, 0, 3, 4, 2, 0]],
      ['maj7', A, [x, 0, 2, 1, 2, 0], [0, 1, 3, 2, 4, 1]],
      ['6', A, [x, 0, 2, 2, 2, 2], [0, 1, 3, 3, 3, 3]],
      ['sus2', A, [x, 0, 2, 2, 0, 0], [0, 1, 3, 4, 1, 1]],
      ['sus4', E, [0, 2, 2, 2, 0, 0], [1, 2, 3, 4, 1, 1]],
      ['sus4', A, [x, 0, 2, 2, 3, 0], [0, 1, 2, 3, 4, 1]],
      ['7sus4', E, [0, 2, 0, 2, 0, 0], [1, 3, 1, 4, 1, 1]],
      ['7sus4', A, [x, 0, 2, 0, 3, 0], [0, 1, 3, 1, 4, 1]],
      ['add9', A, [x, 0, 2, 4, 2, 0], [0, 1, 2, 4, 3, 1]],
      ['add11', E, [0, 0, 2, 1, 0, 0], [1, 1, 3, 2, 1, 1]],
      ['dim', A, [x, 0, 1, 2, 1, x], [0, 1, 2, 4, 3, 0]],
      ['m7b5', A, [x, 0, 1, 0, 1, x], [0, 1, 3, 2, 4, 0]],
    ];
  })());

  // Ukulele, standard GCEA tuning, strings G, C, E, A. A ukulele can't put a chosen note in
  // the bass, so slash chords use the chord before the slash unless the table has them.
  const ukuleleLibrary = makeLibrary([
    ['A', [2, 1, 0, 0], [2, 1, 0, 0]],
    ['A7', [0, 1, 0, 0], [0, 1, 0, 0]],
    ['Am', [2, 0, 0, 0], [2, 0, 0, 0]],
    ['Am7', [0, 0, 0, 0], [0, 0, 0, 0]],
    ['Asus2', [2, 4, 0, 2], [1, 3, 0, 2]],
    ['B', [4, 3, 2, 2], [3, 2, 1, 1]],
    ['B7', [2, 3, 2, 2], [1, 2, 1, 1]],
    ['Bm', [4, 2, 2, 2], [3, 1, 1, 1]],
    ['C', [0, 0, 0, 3], [0, 0, 0, 3]],
    ['C/G', [0, 0, 0, 3], [0, 0, 0, 3]],
    ['C#m', [1, 1, 0, 4], [1, 1, 0, 4]],
    ['Cmaj7', [0, 0, 0, 2], [0, 0, 0, 2]],
    ['D', [2, 2, 2, 0], [1, 2, 3, 0]],
    ['D/F#', [2, 2, 2, 0], [1, 2, 3, 0]],
    ['D/G', [0, 2, 2, 0], [0, 1, 2, 0]],
    ['Dadd11/F#', [0, 2, 2, 0], [0, 1, 2, 0]],
    ['Dm', [2, 2, 1, 0], [2, 3, 1, 0]],
    ['Dm7', [2, 2, 1, 3], [2, 3, 1, 4]],
    ['E', [4, 4, 4, 2], [2, 3, 4, 1]],
    ['Em', [0, 4, 3, 2], [0, 3, 2, 1]],
    ['Em/G', [0, 4, 3, 2], [0, 3, 2, 1]],
    ['Em7', [0, 2, 0, 2], [0, 1, 0, 2]],
    ['F', [2, 0, 1, 0], [2, 0, 1, 0]],
    ['F#mb6b9', [0, 2, 2, 0], [0, 1, 2, 0]], // without the fifth, as the song's guitar shape
    ['Fmaj7', [2, 4, 1, 3], [2, 4, 1, 3]],
    ['Fmaj7sus2', [0, 4, 1, 3], [0, 4, 1, 3]], // Fmaj7 with the G string open
    ['G', [0, 2, 3, 2], [0, 1, 3, 2]],
    ['G7', [0, 2, 1, 2], [0, 2, 1, 3]],
  ], (() => {
    // Movable shapes, named after the open chord each one moves up from (at f = 0)
    const C = 0, Cs = 1, D = 2, E = 4, F = 5, G = 7, A = 9, As = 10, B = 11;
    return [
      ['', A, [2, 1, 0, 0], [3, 2, 1, 1]],
      ['', C, [0, 0, 0, 3], [1, 1, 1, 4]],
      ['', D, [2, 2, 2, 0], [2, 3, 4, 1]],
      ['', F, [2, 0, 1, 0], [3, 1, 2, 1]],
      ['', G, [0, 2, 3, 2], [1, 2, 4, 3]],
      ['m', A, [2, 0, 0, 0], [3, 1, 1, 1]],
      ['m', C, [0, 3, 3, 3], [1, 3, 3, 3]],
      ['m', D, [2, 2, 1, 0], [3, 4, 2, 1]],
      ['m', G, [0, 2, 3, 1], [1, 3, 4, 2]],
      ['7', A, [0, 1, 0, 0], [1, 2, 1, 1]],
      ['7', C, [0, 0, 0, 1], [1, 1, 1, 2]],
      ['7', E, [1, 2, 0, 2], [2, 3, 1, 4]],
      ['7', G, [0, 2, 1, 2], [1, 3, 2, 4]],
      ['m7', A, [0, 0, 0, 0], [1, 1, 1, 1]],
      ['m7', Cs, [1, 1, 0, 2], [2, 3, 1, 4]],
      ['m7', E, [0, 2, 0, 2], [1, 2, 1, 3]],
      ['m7', G, [0, 2, 1, 1], [1, 3, 2, 2]],
      ['maj7', A, [1, 1, 0, 0], [2, 3, 1, 1]],
      ['maj7', C, [0, 0, 0, 2], [1, 1, 1, 3]],
      ['maj7', E, [1, 3, 0, 2], [2, 4, 1, 3]],
      ['maj7', G, [0, 2, 2, 2], [1, 3, 3, 3]],
      ['6', C, [0, 0, 0, 0], [1, 1, 1, 1]],
      ['6', G, [0, 2, 0, 2], [1, 2, 1, 3]],
      ['sus2', C, [0, 2, 3, 3], [1, 2, 3, 4]],
      ['sus2', D, [2, 2, 0, 0], [2, 3, 1, 1]],
      ['sus2', G, [0, 2, 3, 0], [1, 2, 3, 1]],
      ['sus4', A, [2, 2, 0, 0], [2, 3, 1, 1]],
      ['sus4', C, [0, 0, 1, 3], [1, 1, 2, 4]],
      ['sus4', D, [0, 2, 3, 0], [1, 2, 3, 1]],
      ['sus4', G, [0, 2, 3, 3], [1, 2, 3, 4]],
      ['7sus4', A, [0, 2, 0, 0], [1, 2, 1, 1]],
      ['7sus4', G, [0, 2, 1, 3], [1, 3, 2, 4]],
      ['add9', C, [0, 2, 0, 3], [1, 2, 1, 4]],
      ['add9', F, [0, 0, 1, 0], [1, 1, 2, 1]],
      ['add11', D, [0, 2, 2, 0], [1, 3, 4, 1]],
      ['dim', As, [3, 1, 0, 1], [4, 2, 1, 3]],
      ['m7b5', G, [0, 1, 1, 1], [1, 2, 3, 4]],
      ['m7b5', B, [4, 2, 1, 0], [4, 3, 2, 1]],
    ];
  })());

  // A guitar diagram for a chord: { frets, fingers, baseFret, fretCount }, or null. A song's
  // own shapes ([chord, "x 3 2 0 0 0"] pairs) come first; pass them only for the song as
  // written. As in the app, they're looked through by chord name in sorted order, the last
  // definition of a name winning.
  function guitarShape(chord, songShapes = []) {
    const name = parseChordName(chord);
    if (!name) return null;
    const byName = new Map(songShapes);
    for (const songChord of [...byName.keys()].sort()) {
      const songName = parseChordName(songChord);
      if (songName && songName.root === name.root && songName.quality === name.quality && songName.bass === name.bass) {
        const parsed = parseFrets(byName.get(songChord), 6);
        if (parsed) return withWindow(parsed);
      }
    }
    return withWindow(guitarLibrary(name));
  }

  function ukuleleShape(chord) {
    const name = parseChordName(chord);
    return name ? withWindow(ukuleleLibrary(name)) : null;
  }

  return {
    transposeChord, transposeChordGroup, layout, chordsUsed, gridLine, expandProgressionRows,
    simplifiedChord, parseChordPro, fold, plainLyrics, matchingLine, guitarShape, ukuleleShape,
  };
})();

if (typeof module !== 'undefined') module.exports = Core;
