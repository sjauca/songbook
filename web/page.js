// Songbook web: a song list with search, and a song page with transpose, capo and hide chords.
// The page state lives in the URL hash: #s=<song>&t=<transpose>&c=<capo>. t is left out at 0,
// c when it's the song's own capo.
(() => {
  'use strict';

  // The same file the app syncs from, copied next to this page when the site is deployed. The
  // second path serves it straight from the repo when testing locally from the repo root.
  const LIBRARY_URLS = ['songs.cho', '../resources/data/songs.cho'];

  const $ = id => document.getElementById(id);
  const el = (tag, className, text) => {
    const node = document.createElement(tag);
    if (className) node.className = className;
    if (text !== undefined) node.textContent = text;
    return node;
  };

  let songs = [];
  let bySlug = new Map();
  let searchKeys = [];
  let listScroll = 0;
  let openedFromList = false;

  // Per-song state, from the hash
  let song = null;
  let transpose = 0;
  let capo = 0;

  // Reading preferences, kept between visits like the app's
  const prefs = {
    textSize: Number(localStorage.getItem('textSize')) || 17,
    hideChords: localStorage.getItem('hideChords') === '1',
  };

  // ---- Library ----

  function slugify(title) {
    return Core.fold(title).replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '') || 'song';
  }

  async function loadLibrary() {
    for (const url of LIBRARY_URLS) {
      try {
        const response = await fetch(url, { cache: 'no-cache' });
        if (response.ok) return await response.text();
      } catch (e) {
        // try the next location
      }
    }
    throw new Error('Could not load the song library.');
  }

  function setSongs(list) {
    songs = list.slice().sort((a, b) => a.title.localeCompare(b.title, undefined, { sensitivity: 'base' }));
    bySlug = new Map();
    for (const s of songs) {
      let slug = slugify(s.title);
      for (let n = 2; bySlug.has(slug); ++n) slug = slugify(s.title) + '-' + n;
      s.slug = slug;
      bySlug.set(slug, s);
    }
    // Folded once, so searching doesn't refold every song on every keystroke
    for (const field of ['type', 'author']) {
      const values = new Set(songs.map(s => s[field]));
      for (const value of filters[field]) if (!values.has(value)) filters[field].delete(value);
    }
    searchKeys = songs.map(s => ({ title: Core.fold(s.title), lyrics: Core.fold(Core.plainLyrics(s.lyrics)) }));
  }

  // ---- Song list ----

  // ---- Filters (Type and Author, as in the app) ----

  // A song passes when, in every field with a selection, its value is one of those selected
  const filters = { type: new Set(), author: new Set() };
  const activeFilterCount = () => filters.type.size + filters.author.size;
  const passesFilters = s =>
    (!filters.type.size || filters.type.has(s.type)) && (!filters.author.size || filters.author.has(s.author));

  const distinctSorted = field =>
    [...new Set(songs.map(s => s[field]).filter(Boolean))].sort((a, b) => a.localeCompare(b, undefined, { sensitivity: 'base' }));

  function renderFilters() {
    for (const field of ['type', 'author']) {
      const options = distinctSorted(field);
      // A library with no values for a field has nothing to filter on
      $(field + '-chips').parentElement.hidden = options.length === 0;
      $(field + '-chips').replaceChildren(
        ...options.map(value => {
          const chip = el('button', filters[field].has(value) ? 'pill checked' : 'pill', value);
          chip.setAttribute('aria-pressed', String(filters[field].has(value)));
          chip.addEventListener('click', () => {
            if (!filters[field].delete(value)) filters[field].add(value);
            renderFilters();
            renderList();
          });
          return chip;
        })
      );
    }
    const count = activeFilterCount();
    $('filters-text').textContent = count ? 'Filters \u00b7 ' + count : 'Filters';
    $('filters-toggle').classList.toggle('checked', count > 0);
    $('filters-clear').hidden = count === 0;
  }

  function setFiltersOpen(open) {
    $('filters').hidden = !open;
    $('filters-toggle').setAttribute('aria-expanded', String(open));
    $('filters-chevron').style.transform = open ? 'rotate(180deg)' : '';
  }

  function clearFilters() {
    filters.type.clear();
    filters.author.clear();
    renderFilters();
    renderList();
  }

  function renderList() {
    const query = $('search').value;
    const needle = Core.fold(query);
    const titleMatches = [];
    const lyricMatches = [];
    songs.forEach((s, i) => {
      if (!passesFilters(s)) return;
      if (!needle || searchKeys[i].title.includes(needle)) titleMatches.push({ song: s });
      else if (searchKeys[i].lyrics.includes(needle)) lyricMatches.push({ song: s, snippet: Core.matchingLine(s.lyrics, query) });
    });
    const results = titleMatches.concat(lyricMatches);

    const list = $('songs');
    list.replaceChildren(
      ...results.map(({ song: s, snippet }) => {
        const link = el('a');
        link.href = '#s=' + encodeURIComponent(s.slug);
        link.append(el('div', 'title', s.title));
        const sub = snippet !== undefined ? snippet : [s.type, s.author].filter(Boolean).join(' · ');
        if (sub) link.append(el('div', 'sub', sub));
        const item = el('li');
        item.append(link);
        return item;
      })
    );
    $('count').textContent = results.length === 1 ? '1 song' : results.length + ' songs';
    $('no-match').hidden = results.length > 0;
    $('clear-all').hidden = !query && activeFilterCount() === 0;
  }

  // ---- Song page ----

  function renderSheet() {
    const sheet = $('sheet');
    sheet.classList.toggle('hide-chords', prefs.hideChords);
    sheet.style.setProperty('--sheet-size', prefs.textSize + 'px');
    const blocks = Core.layout(song.lyrics, capoShift() + transpose);
    sheet.replaceChildren(
      ...blocks.map(block => {
        const blockEl = el('div', block.boxed ? 'block boxed' : 'block');
        for (const line of block.lines) {
          const lineEl = el('div', line.chordOnly ? 'line chord-only' : 'line');
          for (const word of line.words) {
            const wordEl = el('span', 'word');
            for (const piece of word) {
              const pieceEl = el('span', 'piece');
              // An empty chord keeps the chord row's height but takes no width
              if (line.hasChords) pieceEl.append(piece.chord ? el('span', 'chord', piece.chord) : el('span', 'chord empty', '\u200b'));
              pieceEl.append(el('span', 'text', piece.text));
              wordEl.append(pieceEl);
            }
            lineEl.append(wordEl);
          }
          blockEl.append(lineEl);
        }
        if (block.boxed && block.label) blockEl.append(el('span', 'block-label', block.label));
        return blockEl;
      })
    );
  }

  // ---- Chords section: diagrams and strumming ----

  let showDetails = false;
  let instrument = localStorage.getItem('instrument') === 'ukulele' ? 'ukulele' : 'guitar';

  const SVG_NS = 'http://www.w3.org/2000/svg';
  function svgEl(tag, attributes, text) {
    const node = document.createElementNS(SVG_NS, tag);
    for (const [name, value] of Object.entries(attributes)) node.setAttribute(name, value);
    if (text !== undefined) node.textContent = text;
    return node;
  }

  // A chord diagram, drawn like app/qml/ChordDiagram.qml on its 200 x 255 grid: name on top,
  // open-string circles and crosses, the nut (or the starting fret, up the neck), the frets,
  // and numbered finger dots. A finger holding several strings at one fret is a barre; without
  // finger numbers (a song's own shapes) every fretted string gets a plain dot.
  function diagramSvg(name, shape) {
    const { frets, fingers, baseFret, fretCount } = shape;
    const strings = frets.length;
    const left = 40, right = 160, top = 92, bottom = 240;
    const stringGap = strings > 1 ? (right - left) / (strings - 1) : 0;
    const fretGap = (bottom - top) / fretCount;
    // Smaller than the string spacing, so dots on neighbouring strings don't touch
    const dot = Math.min(26, stringGap - 3);
    const finger = i => fingers[i] || 0;
    const stringX = i => left + i * stringGap;
    const fretY = fret => top + (fret - baseFret + 0.5) * fretGap;
    const svg = svgEl('svg', { viewBox: '0 0 200 255', role: 'img', 'aria-label': name });
    const line = (x1, y1, x2, y2) => svg.append(svgEl('line', { x1, y1, x2, y2, stroke: '#000', 'stroke-width': 2 }));
    const label = (x, y, text, size, attributes = {}) =>
      svg.append(svgEl('text', { x, y, 'font-size': size, 'dominant-baseline': 'central', 'text-anchor': 'middle', ...attributes }, text));

    label(100, 23, name, 26, { fill: '#000' });
    // The nut is thicker, upwards; up the neck the top is a plain fret line
    if (baseFret === 1) svg.append(svgEl('rect', { x: left - 1, y: top + 1 - 7, width: right - left + 2, height: 7, fill: '#000' }));
    else line(left - 1, top, right + 1, top);
    for (let i = 0; i < strings; ++i) line(stringX(i), top, stringX(i), bottom);
    for (let k = 1; k <= fretCount; ++k) line(left - 1, top + k * fretGap, right + 1, top + k * fretGap);

    frets.forEach((fret, i) => {
      if (fret === 0) svg.append(svgEl('circle', { cx: stringX(i), cy: 65, r: 8, fill: 'none', stroke: '#000', 'stroke-width': 2 }));
      else if (fret < 0) {
        line(stringX(i) - 6, 59, stringX(i) + 6, 71);
        line(stringX(i) + 6, 59, stringX(i) - 6, 71);
      }
    });
    if (baseFret > 1) label(right + dot / 2 + 3, top + fretGap / 2, baseFret + 'fr', 13, { 'text-anchor': 'start', fill: '#000' });

    // Barres: one per (finger, fret) held on two or more strings, spanning the outermost
    const barres = new Map();
    frets.forEach((fret, i) => {
      if (finger(i) <= 0 || fret <= 0) return;
      const key = finger(i) + ':' + fret;
      if (barres.has(key)) barres.get(key).last = i;
      else barres.set(key, { finger: finger(i), fret, first: i, last: i });
    });
    const spans = [...barres.values()].filter(b => b.last > b.first);
    for (const b of spans) {
      svg.append(svgEl('rect', {
        x: stringX(b.first) - dot / 2, y: fretY(b.fret) - dot / 2,
        width: (b.last - b.first) * stringGap + dot, height: dot, rx: dot / 2, fill: '#000',
      }));
      label((stringX(b.first) + stringX(b.last)) / 2, fretY(b.fret), b.finger, 15, { fill: '#fff' });
    }
    frets.forEach((fret, i) => {
      if (fret <= 0 || spans.some(b => b.finger === finger(i) && b.fret === fret)) return;
      svg.append(svgEl('circle', { cx: stringX(i), cy: fretY(fret), r: dot / 2, fill: '#000' }));
      if (finger(i) > 0) label(stringX(i), fretY(fret), finger(i), 15, { fill: '#fff' });
    });
    return svg;
  }

  function renderDetails() {
    const hasChords = Core.chordsUsed(song.lyrics, 0).length > 0;
    const hasDetails = hasChords || song.strummingPattern !== '';
    $('chords-toggle').hidden = !hasDetails;
    $('chords-toggle').setAttribute('aria-expanded', String(showDetails));
    $('details').hidden = !(showDetails && hasDetails);
    if ($('details').hidden) return;

    $('instruments').hidden = !hasChords;
    for (const button of $('instruments').children) button.classList.toggle('checked', button.dataset.instrument === instrument);

    // For guitar, the song's own shapes come first while it's played as written. A chord
    // without a shape gets a "no diagram" tile.
    const semitones = capoShift() + transpose;
    $('diagrams').replaceChildren(
      ...Core.chordsUsed(song.lyrics, semitones).map(chord => {
        const shape = instrument === 'ukulele' ? Core.ukuleleShape(chord) : Core.guitarShape(chord, semitones === 0 ? song.shapes : []);
        if (!shape) {
          const tile = el('div', 'no-diagram');
          tile.append(el('span', 'name', chord), el('span', 'note', 'no diagram'));
          return tile;
        }
        const tile = el('div', 'diagram');
        tile.append(diagramSvg(chord, shape));
        return tile;
      })
    );

    $('strumming-section').hidden = song.strummingPattern === '';
    $('strumming').replaceChildren(
      ...[...song.strummingPattern].map((stroke, i) => {
        const beat = el('div', 'beat');
        beat.append(
          el('span', 'stroke', stroke === 'D' ? '↓' : stroke === 'U' ? '↑' : '–'),
          el('span', 'count', i % 2 ? '&' : String(Math.floor(i / 2) + 1))
        );
        return beat;
      })
    );
  }

  // Moving the capo down a fret means shapes a semitone higher; the song sounds the same
  const capoShift = () => song.capo - capo;

  function renderControls() {
    const hasChords = Core.chordsUsed(song.lyrics, 0).length > 0;
    let label = 'Original';
    if (transpose !== 0) {
      label = (transpose > 0 ? '+' : '−') + Math.abs(transpose);
      if (hasChords) {
        const from = Core.simplifiedChord(Core.chordsUsed(song.lyrics, capoShift())[0]);
        const to = Core.simplifiedChord(Core.chordsUsed(song.lyrics, capoShift() + transpose)[0]);
        label += ': ' + from + '→' + to;
      }
    }
    $('transpose-label').textContent = label;
    $('down').disabled = transpose <= -11;
    $('up').disabled = transpose >= 11;
    $('reset').style.visibility = transpose !== 0 ? 'visible' : 'hidden';
    $('capo').value = String(capo);
    $('hide-chords').textContent = prefs.hideChords ? 'Show chords' : 'Hide chords';
  }

  function renderSong() {
    setControlsOpen(false);
    showDetails = false;
    $('song-title').textContent = song.title;
    $('song-details').textContent = [song.type, song.author].filter(Boolean).join(' · ');
    $('song-author').textContent = song.author;
    $('song-capo').textContent = song.capo ? 'Capo ' + song.capo : '';
    const options = [];
    for (let n = 0; n <= 11; ++n) {
      const text = (n === 0 ? 'No capo' : 'Capo ' + n) + (n === song.capo ? ' •' : '');
      const option = el('option', '', text);
      option.value = String(n);
      options.push(option);
    }
    $('capo').replaceChildren(...options);
    renderSheet();
    renderControls();
    renderDetails();
  }

  // ---- URL state ----

  function readHash() {
    const params = new URLSearchParams(location.hash.slice(1));
    const clamp = (value, low, high, fallback) => {
      const n = parseInt(value, 10);
      return Number.isNaN(n) ? fallback : Math.min(high, Math.max(low, n));
    };
    const s = bySlug.get(params.get('s') || '');
    return s ? { song: s, transpose: clamp(params.get('t'), -11, 11, 0), capo: clamp(params.get('c'), 0, 11, s.capo) } : null;
  }

  function writeHash() {
    let hash = '#s=' + encodeURIComponent(song.slug);
    if (transpose !== 0) hash += '&t=' + transpose;
    if (capo !== song.capo) hash += '&c=' + capo;
    // Transpose and capo changes don't add history entries; back still returns to the list
    history.replaceState(null, '', hash);
  }

  function route() {
    const state = readHash();
    const showSong = state !== null;
    if (showSong) {
      const sameSong = song === state.song;
      song = state.song;
      transpose = state.transpose;
      capo = state.capo;
      if (!$('song-page').hidden && sameSong) {
        renderSheet();
        renderControls();
        renderDetails();
        return;
      }
      if (!$('list-page').hidden) listScroll = window.scrollY;
      renderSong();
      $('list-page').hidden = true;
      $('song-page').hidden = false;
      document.body.className = 'on-song';
      document.title = song.title + ' – Songbook';
      window.scrollTo(0, 0);
    } else {
      song = null;
      $('song-page').hidden = true;
      $('list-page').hidden = false;
      document.body.className = 'on-list';
      applyTheme();
      document.title = 'Songbook';
      window.scrollTo(0, listScroll);
    }
  }

  function update(change) {
    change();
    writeHash();
    renderSheet();
    renderControls();
    renderDetails();
  }

  // ---- Events ----

  $('chords-toggle').addEventListener('click', () => {
    showDetails = !showDetails;
    renderDetails();
  });
  for (const button of $('instruments').children) {
    button.addEventListener('click', () => {
      instrument = button.dataset.instrument;
      localStorage.setItem('instrument', instrument);
      renderDetails();
    });
  }

  // Printing (and "Save as PDF") uses the print styles in style.css: the song as it's set up
  // now. The PDF's default file name comes from the page title, so it's just the song's.
  $('print').addEventListener('click', () => window.print());
  window.addEventListener('beforeprint', () => {
    if (song) document.title = song.title;
  });
  window.addEventListener('afterprint', () => {
    if (song) document.title = song.title + ' \u2013 Songbook';
  });

  $('search').addEventListener('input', renderList);
  $('filters-toggle').addEventListener('click', () => setFiltersOpen($('filters').hidden));
  $('filters-clear').addEventListener('click', clearFilters);
  $('clear-all').addEventListener('click', () => {
    $('search').value = '';
    clearFilters();
  });
  $('songs').addEventListener('click', event => {
    if (event.target.closest('a')) openedFromList = true;
  });

  $('back').addEventListener('click', () => {
    if (openedFromList) history.back();
    else location.hash = '';
  });

  $('smaller').addEventListener('click', () => {
    prefs.textSize = Math.max(12, prefs.textSize - 1);
    localStorage.setItem('textSize', prefs.textSize);
    renderSheet();
  });
  $('larger').addEventListener('click', () => {
    prefs.textSize = Math.min(32, prefs.textSize + 1);
    localStorage.setItem('textSize', prefs.textSize);
    renderSheet();
  });

  // The theme is set on <html> by index.html before the page draws; this keeps the choice and
  // the splashes in step
  // The palette at the top of the song list and of each song page
  const THEMES = [['light', 'Light'], ['dark', 'Dark'], ['cream', 'Cream'], ['forest', 'Forest'], ['pastel', 'Pastel'], ['seashell', 'Seashell']];
  const themeSelects = document.querySelectorAll('.theme-select');

  function applyTheme() {
    const theme = document.documentElement.dataset.theme;
    for (const select of themeSelects) select.value = theme;
    document.documentElement.classList.toggle('splashes', theme === 'pastel' || theme === 'seashell');
  }
  for (const select of themeSelects) {
    select.replaceChildren(...THEMES.map(([value, label]) => {
      const option = el('option', '', label);
      option.value = value;
      return option;
    }));
    select.addEventListener('change', event => {
      document.documentElement.dataset.theme = event.target.value;
      localStorage.setItem('theme', event.target.value);
      applyTheme();
    });
  }
  applyTheme();


  // The open panel has its own close arrow, so the corner button hides while it's open
  function setControlsOpen(open) {
    $('controls').hidden = !open;
    $('toggle-controls').hidden = open;
  }
  $('toggle-controls').addEventListener('click', () => setControlsOpen(true));
  $('close-controls').addEventListener('click', () => setControlsOpen(false));
  $('down').addEventListener('click', () => update(() => { transpose = Math.max(-11, transpose - 1); }));
  $('up').addEventListener('click', () => update(() => { transpose = Math.min(11, transpose + 1); }));
  $('reset').addEventListener('click', () => update(() => { transpose = 0; }));
  $('capo').addEventListener('change', event => update(() => { capo = Number(event.target.value); }));
  $('hide-chords').addEventListener('click', () => update(() => {
    prefs.hideChords = !prefs.hideChords;
    localStorage.setItem('hideChords', prefs.hideChords ? '1' : '0');
  }));

  window.addEventListener('hashchange', () => {
    if (!location.hash) openedFromList = false;
    route();
  });

  // ---- Start ----

  function showLibrary(text) {
    const result = Core.parseChordPro(text);
    if (result.error) throw new Error(result.error);
    setSongs(result.songs);
    renderFilters();
    renderList();
    route();
  }

  // Opened straight from disk (file://), the browser won't let the page fetch songs.cho, so the
  // file is chosen (or dropped on the page) once and kept in localStorage for later visits.
  const fromDisk = location.protocol === 'file:';

  function useLocalFile(file) {
    file.text().then(text => {
      try {
        showLibrary(text);
        localStorage.setItem('library', text);
        $('status').textContent = 'Loaded ' + file.name;
      } catch (error) {
        $('status').textContent = file.name + ': ' + error.message;
      }
    });
  }

  if (fromDisk) {
    $('local-library').hidden = false;
    $('library-file').addEventListener('change', event => {
      if (event.target.files[0]) useLocalFile(event.target.files[0]);
      event.target.value = '';
    });
    document.addEventListener('dragover', event => event.preventDefault());
    document.addEventListener('drop', event => {
      event.preventDefault();
      if (event.dataTransfer.files[0]) useLocalFile(event.dataTransfer.files[0]);
    });
  }

  const saved = fromDisk ? localStorage.getItem('library') : null;
  (saved !== null ? Promise.resolve(saved) : loadLibrary())
    .then(showLibrary)
    .catch(error => {
      $('status').textContent = fromDisk
        ? 'Opened from disk: choose songs.cho (resources/data in the repo), or drop it on the page.'
        : error.message;
    });
})();
