// Port of the app's core library (src/chordpro.cpp, src/chordsheet.cpp, src/songsearch.cpp).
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

  return {
    transposeChord, transposeChordGroup, layout, chordsUsed, gridLine, expandProgressionRows,
    simplifiedChord, parseChordPro, fold, plainLyrics, matchingLine,
  };
})();

if (typeof module !== 'undefined') module.exports = Core;
