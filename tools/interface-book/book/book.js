// The book: pages around the stage. What is shown is all in the address, so a link opens exactly the same thing:
//   #/library   #/part/<id>?w=300   #/foundations   #/screens   #/screen/<id>   #/checks
//   and for each of them faction, display, zoom, still, marks; for a screen also state, one of those it can be opened in.
// What is clicked inside a screen afterwards isn't in the address, only the screen that it led to.
const $ = s => document.querySelector(s), frame = $('#stage');
const escape = s => String(s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]);
const FACTIONS = { uef: 'UEF', cybran: 'Cybran', aeon: 'Aeon', seraphim: 'Seraphim' };
const STATES = ['Not in the game yet', 'In the game', 'Partly in the game', 'In review for the FAF client'];
// What people play on. `px` is how many real pixels one of the interface's pixels takes there, `far` that people sit away from it.
const DISPLAYS = [
  ['1080p', 'Full HD monitor', 1920, 1080], ['1440p', '1440p monitor', 2560, 1440], ['4k', '4K monitor', 3840, 2160], ['4k150', '4K monitor, Windows at 150 %', 2560, 1440, 0, 1.5],
  ['900p', '900p monitor', 1600, 900], ['768p', 'Small laptop', 1366, 768], ['720p', 'Smallest window', 1280, 720],
  ['1200p', '16:10 monitor', 1920, 1200], ['1600p', '16:10 laptop', 2560, 1600], ['macbook', 'MacBook Pro 14', 1512, 982, 0, 2], ['5x4', 'Old 5:4 monitor', 1280, 1024],
  ['ultrawide', 'Ultrawide monitor', 2560, 1080], ['ultrawide1440', 'Ultrawide 1440p', 3440, 1440], ['superwide', 'Super ultrawide', 5120, 1440],
  ['tv', 'Television', 1920, 1080, 0, 1, 1], ['deck', 'Steam Deck', 1280, 800, 1], ['tablet', 'Tablet', 1280, 800, 1, 2], ['phone', 'Phone', 1067, 480, 1, 2.25],
].map(([id, name, w, h, touch = 0, px = 1, far = 0]) => ({ id, name, w, h, touch, px, far }));
const ZOOMS = [['fit', 'Fit'], ['50', '50 %'], ['100', '100 %'], ['200', '200 %']];
const FIRST = { faction: 'uef', display: '1080p', zoom: 'fit', still: '', marks: '' };

let Stage, parts = [], groups = [], at = { page: 'library', id: '', set: { ...FIRST } };

// ---- the address ----
function read() {
  const [path, query] = location.hash.replace(/^#\/?/, '').split('?'), [page, id] = path.split('/');
  const set = { ...FIRST, ...Object.fromEntries(new URLSearchParams(query)) };
  if (!Object.hasOwn(FACTIONS, set.faction)) set.faction = FIRST.faction;
  if (!ZOOMS.some(([z]) => z === set.zoom)) set.zoom = FIRST.zoom;
  if (!DISPLAYS.some(d => d.id === set.display)) set.display = FIRST.display;
  return { page: page || 'library', id: id || '', set };
}
// Of the settings only those that differ from the first ones, so an address stays short. A part's own go with the part.
function address(page, id = '', set = {}) {
  const all = { ...Object.fromEntries(Object.entries(at.set).filter(([k]) => k in FIRST)), ...set }, query = new URLSearchParams(Object.entries(all).filter(([k, v]) => String(v) !== FIRST[k])).toString();
  return `#/${page}${id ? '/' + id : ''}${query ? '?' + query : ''}`;
}
const own = () => Object.fromEntries(Object.entries(at.set).filter(([k]) => !(k in FIRST)));
const change = set => { history.replaceState(null, '', address(at.page, at.id, { ...own(), ...set })); show(); };
const display = () => DISPLAYS.find(d => d.id === at.set.display);
const screenOf = id => groups.flatMap(g => g.screens).find(s => s.id === id), nameOf = id => screenOf(id)?.name;
const state = () => screenOf(at.id)?.states.find(([words]) => words === at.set.state)?.[0] || '';

// ---- the bar and the list of pages ----
function bar() {
  const d = display(), screen = at.page === 'screen', pick = (key, items) => `<div class="choice" role="group">${items.map(([v, t]) => `<button data-set="${key}" data-to="${v}" aria-pressed="${at.set[key] === v}">${t}</button>`).join('')}</div>`;
  $('#bar').innerHTML = `<b>Interface book</b>` + pick('faction', Object.entries(FACTIONS).map(([k, t]) => [k, `<i style="background:${{ uef: '#8ed3de', cybran: '#ff2a1c', aeon: '#86e62a', seraphim: '#eebf3a' }[k]}"></i>${t}`])) +
    `<div class="tools">` + (screen && screenOf(at.id).states.length ? `<label class="field">State <select data-set="state"><option value="">As it opens</option>${screenOf(at.id).states.map(([words, name]) => `<option value="${words}" ${words === state() ? 'selected' : ''}>${escape(name)}</option>`).join('')}</select></label>` : '') + (screen || at.page === 'checks' ? `<label class="field">Display <select data-set="display">${DISPLAYS.map(q => `<option value="${q.id}" ${q === d ? 'selected' : ''}>${q.name}, ${q.w} x ${q.h}</option>`).join('')}</select></label>` : '') +
    (screen ? pick('zoom', ZOOMS) + `<button class="plain" data-do="marks" aria-pressed="${!!at.set.marks}">${at.set.marks ? 'Hide checks' : 'Check'}</button><button class="plain" data-do="full">Full screen</button>` : '') +
    `<button class="plain" data-do="still">${at.set.still ? 'Play motion' : 'Stop motion'}</button></div>`;
}
let sought = '';
function side() {
  const hit = (...words) => !sought || words.some(w => w && w.toLowerCase().includes(sought.toLowerCase()));
  const link = (page, id, name, extra = '') => `<a href="${address(page, id)}" ${at.page === page && at.id === id ? 'aria-current="page"' : ''}>${escape(name)}${extra}</a>`;
  const pages = [['library', 'Library'], ['foundations', 'Foundations'], ['screens', 'Screen map'], ['checks', 'Checks']].filter(([, n]) => hit(n));
  const of = [...new Set(parts.map(p => p.group))].map(g => [g, parts.filter(p => p.group === g && hit(p.name, g, p.about))]).filter(([, l]) => l.length);
  const shown = groups.map(g => [g.name, g.screens.filter(s => hit(s.name, g.name, s.id))]).filter(([, l]) => l.length);
  const list = pages.map(([p, n]) => link(p, '', n)).join('') + shown.map(([g, l]) => `<h2>Screens: ${escape(g)}</h2>` + l.map(s => link('screen', s.id, s.name, ['<small>planned</small>', '', '<small>partly</small>', '<small>in review</small>'][s.state])).join('')).join('') +
    of.map(([g, l]) => `<h2>Parts: ${escape(g)}</h2>` + l.map(p => link('part', p.id, p.name)).join('')).join('');
  if (!$('#side input')) { $('#side').innerHTML = '<input type="search" placeholder="Find a part or screen" aria-label="Find a part or screen"><div></div>'; $('#side input').oninput = e => { sought = e.target.value.trim(); side(); }; }
  $('#side div').innerHTML = list || `<p>Nothing is called “${escape(sought)}”.</p>`;
  $('#side [aria-current]')?.scrollIntoView({ block: 'nearest' });
}

// ---- a part, drawn ----
function drawn(part, given, faction = at.set.faction) {
  const { view, svg } = Stage.part(part.id, given, faction);
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="${view.join(' ')}" width="${view[2]}" height="${view[3]}" role="img" aria-label="${escape(part.name)}">${svg}</svg>`;
}
const given = part => Object.fromEntries((part.props || []).filter(p => at.set[p.id] !== undefined).map(p => [p.id, p.to ? +at.set[p.id] : typeof p.is === 'boolean' ? at.set[p.id] === 'true' : at.set[p.id]]));

// A copy is opened without the book, so it takes the design's styles and fonts with it.
const alone = svg => svg.replace('><defs>', () => `><style>${[...document.styleSheets].filter(s => !s.href || /design\/(fonts|design)\.css/.test(s.href)).flatMap(s => [...s.cssRules]).map(r => r.cssText).filter(r => !/^@font-face/.test(r)).join('\n').replace(/&/g, '&amp;').replace(/</g, '&lt;')}</style><defs>`);

function library() {
  const of = [...new Set(parts.map(p => p.group))];
  return `<h1>Library</h1><p>Every part of the interface, drawn by the code that the screens use. A part’s page has its switches and all of its states.</p>` +
    of.map(g => `<h2>${g}</h2><div class="parts">${parts.filter(p => p.group === g).map(p => `<a class="card" href="${address('part', p.id)}"><div class="drawn">${drawn(p, {})}</div><span>${escape(p.name)}</span></a>`).join('')}</div>`).join('');
}
function control(p, value) {
  if (p.of) return `<label>${p.name}<select data-prop="${p.id}">${p.of.map(v => `<option ${v === value ? 'selected' : ''}>${v}</option>`).join('')}</select></label>`;
  if (p.to) return `<label><span>${p.name}<output>${value}</output></span><input type="range" data-prop="${p.id}" min="${p.to[0]}" max="${p.to[1]}" step="${p.to[2]}" value="${value}"></label>`;
  if (typeof p.is === 'boolean') return `<label class="tick"><input type="checkbox" data-prop="${p.id}" ${value ? 'checked' : ''}>${p.name}</label>`;
  return `<label>${p.name}<input type="text" data-prop="${p.id}" value="${escape(value)}" maxlength="80"></label>`;
}
function partStates(part, now) {
  const figure = (caption, inner, hold = '') => `<figure><div class="drawn ${hold}">${inner}</div><figcaption>${escape(caption)}</figcaption></figure>`, value = p => now[p.id] ?? p.is;
  const states = part.press === false ? [] : [['Resting', ''], ['Under the pointer', 'as-hover'], ['Pressed', 'as-press']].map(([t, hold]) => figure(t, drawn(part, now), hold));
  // What a switch or a short choice changes, one picture for each; a long choice is easier to go through with its control.
  const other = (part.props || []).flatMap(p => p.of && p.of.length <= 8 ? p.of.filter(v => v !== value(p)).map(v => figure(`${p.name}: ${v}`, drawn(part, { ...now, [p.id]: v })))
    : typeof p.is === 'boolean' ? [figure(value(p) ? `Without “${p.name}”` : p.name, drawn(part, { ...now, [p.id]: !value(p) }))] : []);
  return (states.length || other.length ? `<h2>States</h2><div class="states">${states.join('')}${other.join('')}</div>` : '') +
    `<h2>In each faction’s light</h2><div class="states">${Object.entries(FACTIONS).map(([f, t]) => figure(t, drawn(part, now, f))).join('')}</div>`;
}
function partPage(part) {
  const now = given(part);
  return `<h1>${escape(part.name)}</h1><p>${escape(part.about)}</p><div class="part"><div class="show drawn">${drawn(part, now)}</div>` +
    `<div class="controls">${(part.props || []).map(p => control(p, now[p.id] ?? p.is)).join('') || '<span>This part has no switches: it shows what its screen shows.</span>'}<button class="plain" data-do="first">As it comes</button><button class="plain" data-do="copy">Copy as SVG</button></div></div>` +
    `<div id="states">${partStates(part, now)}</div><h2>In code</h2><p><code>${escape(part.code)}</code></p>`;
}

function foundations() {
  const v = Stage.values(), f = v.factions[at.set.faction], said = { core: 'the core of a light', glow: 'the light and its halo', dim: 'rims at rest', tint: 'glass, above', tint2: 'glass, below', text: 'words', soft: 'quiet words', arrow: 'signs', btn: 'a metal key’s rim' };
  const swatch = (name, colour, note = '') => `<div><i style="background:${colour}"></i><span>${escape(name)}<br><code>${colour}</code>${note ? `<br>${note}` : ''}</span></div>`;
  return `<h1>Foundations</h1><p>One dark metal and glass for everyone. Only the light’s colour belongs to the faction.</p>` +
    `<h2>The light of ${FACTIONS[at.set.faction]}</h2><div class="swatches">${Object.entries(f).filter(([, c]) => /^#/.test(c)).map(([k, c]) => swatch(k, c, said[k])).join('')}</div>` +
    `<h2>The same for every faction</h2><div class="swatches">${Object.entries(v.meaning).map(([k, c]) => swatch(k, c)).join('')}${v.metal.map((c, i) => swatch(`Metal ${i + 1}`, c)).join('')}</div>` +
    `<h2>Type</h2><p>Labels are in Exo 2. Window titles and tabs are in the game’s own Zeroes when the book is given it, and in Exo 2 otherwise.</p><div class="type">${v.type.map(([name, size, weight, title]) => `<div><span>${name}, ${size} px</span><svg height="${size * 1.5}" width="100%"><text class="${title ? 'ttl' : 'tx'}" y="${size * 1.1}" font-size="${size}" font-weight="${weight}" fill="#eef8fa">Seton’s Clutch 1490 +81</text></svg></div>`).join('')}</div>` +
    `<h2>Glass</h2><p>The battle shows through every window. A player sets how solid it is, from clear (0) over the designed 70 to solid (100).</p>` +
    `<h2>Motion</h2><p>How a thing comes and goes, in milliseconds. <a href="${address('screen', 'effects')}">See each of them play</a>.</p>${v.motion.map(m => `<h2>${m.name}: opens in ${m.open}, closes in ${m.close}</h2><div class="time">${m.parts.map(([p, , end, gone]) => `<span>${p}</span><div><i style="width:${end / 9.35}%"></i></div><em>${end} / ${gone}</em>`).join('')}</div>`).join('')}` +
    v.signs.map(([name, list]) => `<h2>Signs: ${name}</h2><div class="signs">${list.map(s => `<div><svg viewBox="${s.view}">${s.svg}</svg><span>${escape(s.name)}</span></div>`).join('')}</div>`).join('');
}
function map() {
  const all = groups.flatMap(g => g.screens), count = s => all.filter(x => x.state === s).length;
  const missing = Stage.missing(), source = file => `https://github.com/Draiget/scfa-re/blob/master/${file}`;
  return `<h1>Screen map</h1><p>Every screen of the design and how far the game has it. Click one to open it: its buttons work, and lead on as they do in the game. A screen that is in the game can have other rows and words there by now; its page links the game’s file.</p>` +
    `<div class="sum">${STATES.map((t, i) => count(i) ? `<span><b>${count(i)}</b><span class="state" data-state="${i}">${t}</span></span>` : '').join('')}<span><b>${missing.length}</b><span class="state">In the game, not drawn here</span></span></div>` +
    groups.map(g => `<h2>${escape(g.name)}</h2><div class="screens">${g.screens.map(s => `<a href="${address('screen', s.id)}"><span>${escape(s.name)}</span><span class="state" data-state="${s.state}">${STATES[s.state]}</span></a>`).join('')}</div>`).join('') +
    `<h2>In the game, and not drawn here yet</h2><div class="screens">${missing.map(m => `<a href="${source(m.file)}"><span>${escape(m.name)}</span><span class="state">${m.file.split('/').pop()}</span></a>`).join('')}</div>`;
}

// ---- a screen on its display ----
function place() {
  if (at.page !== 'screen') return;
  const d = display(), floor = $('#floor'), full = document.body.classList.contains('full'), pad = full ? 0 : 24, W = floor.clientWidth - 2 * pad, H = floor.clientHeight - 2 * pad - (full ? 0 : $('#note')?.offsetHeight ?? 46);
  const scale = at.set.zoom === 'fit' || full ? Math.min(W / d.w, H / d.h) : at.set.zoom / 100;
  for (const el of [frame, $('#marks')]) if (el) Object.assign(el.style, { width: d.w + 'px', height: d.h + 'px', transform: `scale(${scale})`, left: Math.max(pad, pad + (W - d.w * scale) / 2) + 'px', top: Math.max(pad, pad + (H - d.h * scale) / 2) + 'px' });
}
// After the next picture. A page in the background gets none, so it doesn't wait for one longer than a moment.
const settled = () => new Promise(done => { setTimeout(done, 150); requestAnimationFrame(() => requestAnimationFrame(done)); });
// The stage again from its start, so that nothing of what was clicked before is left in it.
let loads = 0;
const fresh = (id, faction, words = '') => new Promise(done => {
  frame.addEventListener('load', () => { Stage = frame.contentWindow.Stage; done(); }, { once: true });
  frame.contentWindow.location.replace(new URL(`stage.html?${++loads}#${[id, faction, ...words.split('/')].filter(Boolean).join('/')}`, location.href));
});
let stands = '', lit = '', turn = 0; // the screen in the stage, and its faction and display
async function screenPage() {
  const d = display(), words = state(), want = [at.id, words].join(), light = [at.set.faction, d.id].join(), mine = ++turn;
  place();
  if (stands !== want) {
    frame.classList.add('coming'); await fresh(at.id, at.set.faction, words); if (mine !== turn) return;
    await settled(); if (mine !== turn) return;
    Stage.still(!!at.set.still); Stage.display(d.w, d.h, d.touch); Stage.show(at.id, at.set.faction, words); stands = want; frame.classList.remove('coming');
  } else if (lit !== light) { Stage.display(d.w, d.h, d.touch); Stage.faction(at.set.faction); }
  lit = light; place();
  const note = screenOf(at.id);
  $('#note')?.remove(); $('#marks')?.remove();
  let found = [];
  if (at.set.marks) { Stage.still(true); await settled(); if (mine !== turn) return; $('#note')?.remove(); $('#marks')?.remove(); found = Checks.run(frame, d); Stage.still(!!at.set.still); $('#floor').insertAdjacentHTML('beforeend', `<div id="marks">${found.map(f => `<i style="left:${f.box[0]}px;top:${f.box[1]}px;width:${f.box[2]}px;height:${f.box[3]}px"></i>`).join('')}</div>`); place(); }
  $('#floor').insertAdjacentHTML('beforeend', `<div id="note"><b>${escape(note.name)}</b> ${escape(note.note)}${note.file ? ` <a href="https://github.com/Draiget/scfa-re/blob/master/${note.file}">In the game: ${note.file.split('/').pop()}</a>` : ''}${at.set.marks ? `<br>${fontSaid()}<b>${found.length ? `${found.length} found` : 'The checks found nothing'}</b> ${found.map(f => escape(`${Checks.names[f.kind]}: ${f.what}`)).join('. ')}` : ''}</div>`);
  place(); // once more, now that the note has its height
}

// ---- the checks over every screen ----
// Without its font the words have other widths, and what is measured isn't what people see.
const hasFont = () => [...frame.contentDocument.fonts].some(f => /Exo 2/.test(f.family) && f.status === 'loaded');
const fontSaid = () => hasFont() ? '' : '<b>The font Exo 2 could not be loaded, so the widths of words are not the real ones.</b> ';
let results = null;
async function checkAll() {
  const d = display(), list = groups.flatMap(g => g.screens).flatMap(s => [['', ''], ...s.states].map(([words, name]) => ({ id: s.id, words, name: s.name + (name && `: ${name}`) }))), faction = at.set.faction, mine = ++turn;
  results = { display: d.id, faction, rows: [] };
  document.body.classList.add('screen', 'waiting'); // the stage has to have its size while it is measured
  Object.assign(frame.style, { width: d.w + 'px', height: d.h + 'px', transform: 'none' });
  for (const s of list) {
    await fresh(s.id, faction, s.words); if (mine !== turn) break;
    Stage.still(true); Stage.display(d.w, d.h, d.touch); Stage.show(s.id, faction, s.words); await settled(); if (mine !== turn) break;
    results.rows.push({ ...s, found: Checks.run(frame, d) }); results.font = hasFont();
    $('#page').innerHTML = `<h1>Checks</h1><p>${results.rows.length} of ${list.length} screens and states</p>`;
  }
  stands = '';
  document.body.classList.remove('waiting'); document.body.classList.toggle('screen', at.page === 'screen');
  if (mine !== turn) { results = null; return show(); } // someone went on meanwhile
  $('#page').innerHTML = checksPage();
  return results;
}
function checksPage() {
  const d = display(), r = results && results.display === d.id && results.faction === at.set.faction ? results : null;
  return `<h1>Checks</h1><p>Opens every screen, and each state it can be opened in, on the chosen display and in the chosen light, and measures it: words that are cut, lie over other words, leave the screen or are too small to read, and buttons that are too small to hit or that something covers.</p>` +
    `<p>On ${escape(d.name)}, ${d.w} x ${d.h}. Only the game room and the patch notes have layouts of their own for small displays and touch. The other screens are drawn for 1920 x 1080 and scaled, so what is too small there is a layout that is still to be made.</p>` +
    (r && !r.font ? `<p>${fontSaid() || '<b>The font Exo 2 came too late for the first screens: check again.</b>'}</p>` : '') +
    `<button class="plain" data-do="check">${r ? 'Check again' : 'Check every screen'}</button>` +
    (r ? `<h2>${r.rows.reduce((n, s) => n + s.found.length, 0)} found on ${r.rows.filter(s => s.found.length).length} of ${r.rows.length} screens and states</h2><table><tr><th>Screen</th>${Object.values(Checks.names).map(t => `<th>${t}</th>`).join('')}</tr>` +
      r.rows.map(s => `<tr><td><a href="${address('screen', s.id, { marks: 1, ...(s.words && { state: s.words }) })}">${escape(s.name)}</a></td>${Object.keys(Checks.names).map(k => { const f = s.found.filter(x => x.kind === k); return `<td class="number" title="${escape(f.map(x => x.what).slice(0, 12).join('\n'))}">${f.length || ''}</td>`; }).join('')}</tr>`).join('') + '</table>' : '');
}

// ---- showing it ----
function show() {
  const before = at; at = read(); turn++;
  const part = parts.find(p => p.id === at.id), moved = before.page !== at.page || before.id !== at.id;
  if ((at.page === 'part' && !part) || (at.page === 'screen' && !nameOf(at.id)) || !['library', 'part', 'foundations', 'screens', 'screen', 'checks'].includes(at.page)) { location.replace('#/library'); return; }
  document.documentElement.dataset.faction = at.set.faction; document.documentElement.classList.toggle('still', !!at.set.still);
  document.body.classList.toggle('screen', at.page === 'screen');
  if (at.page !== 'screen' && stands) { stands = ''; $('#page').scrollTop = 0; fresh('launcher', at.set.faction).then(() => { if (at.page !== 'screen') show(); }); return; } // parts are drawn from a stage nobody clicked in
  document.title = `${at.page === 'part' ? part.name : at.page === 'screen' ? nameOf(at.id) : { library: 'Library', foundations: 'Foundations', screens: 'Screen map', checks: 'Checks' }[at.page]} - Interface book`;
  Stage.still(!!at.set.still);
  bar(); side();
  if (at.page === 'screen') return screenPage();
  $('#page').innerHTML = { library, part: () => partPage(part), foundations, screens: map, checks: checksPage }[at.page]();
  if (moved) $('#page').scrollTop = 0;
}

document.addEventListener('click', e => {
  const set = e.target.closest('button[data-set]'); if (set) return change({ [set.dataset.set]: set.dataset.to });
  const act = e.target.closest('[data-do]')?.dataset.do;
  if (act === 'still' || act === 'marks') change({ [act]: at.set[act] ? '' : '1' });
  else if (act === 'full') { document.body.classList.add('full'); document.documentElement.requestFullscreen?.().catch(() => 0); place(); }
  else if (act === 'check') checkAll();
  else if (act === 'first') { history.replaceState(null, '', address('part', at.id)); show(); }
  else if (act === 'copy') navigator.clipboard?.writeText(alone($('.show').innerHTML)).then(() => { const b = $('[data-do=copy]'); b.textContent = 'Copied'; setTimeout(() => { b.textContent = 'Copy as SVG'; }, 1400); });
});
document.addEventListener('change', e => { if (e.target.dataset.set) change({ [e.target.dataset.set]: e.target.value }); });
// While a control is used only the pictures are drawn again, so that it keeps the focus and the slider its grip.
document.addEventListener('input', e => {
  const id = e.target.dataset.prop; if (!id) return;
  const part = parts.find(p => p.id === at.id), p = part.props.find(q => q.id === id), value = e.target.type === 'checkbox' ? e.target.checked : e.target.value, set = own();
  if (String(value) === String(p.is)) delete set[id]; else set[id] = value;
  history.replaceState(null, '', address('part', at.id, set)); at = read();
  if (p.to) e.target.closest('label').querySelector('output').textContent = value;
  $('.show').innerHTML = drawn(part, given(part)); $('#states').innerHTML = partStates(part, given(part));
});
document.addEventListener('fullscreenchange', () => { if (!document.fullscreenElement) document.body.classList.remove('full'); place(); });
addEventListener('resize', place);
addEventListener('hashchange', show);
// A button inside the stage led to another screen: the address and the list follow.
addEventListener('message', e => {
  if (e.source !== frame.contentWindow || e.data?.stage !== 'screen' || at.page !== 'screen' || document.body.classList.contains('waiting') || !nameOf(e.data.screen) || e.data.screen === at.id) return;
  history.replaceState(null, '', address('screen', e.data.screen)); at = read(); stands = [at.id, ''].join(); show();
});

function begin() {
  try { Stage = frame.contentWindow.Stage; } catch { /* a page opened from a folder may not look into another */ }
  if (!Stage) { $('#page').innerHTML = '<h1>The book needs its server</h1><p>Run <code>node tools/interface-book/serve.js</code> and open the address it prints. A browser doesn’t let pages opened from a folder work together.</p>'; return; }
  for (const style of frame.contentDocument.querySelectorAll('style:not([data-page])')) document.head.append(document.importNode(style, true)); // what the drawing code adds
  parts = Stage.parts(); groups = Stage.screens(); show();
}
frame.contentDocument?.readyState === 'complete' && frame.contentWindow.Stage ? begin() : frame.addEventListener('load', begin, { once: true });
