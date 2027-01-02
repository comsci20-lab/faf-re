// ---- The library: every part of the interface, drawn alone, with what can be changed about it. ----
// A part is drawn by the same function that the screens call, so a change to it shows here and on every screen.
//   props: what the book gives a control for. `is` is the first value; `of` lists the choices, `to` a number's range.
//   press: false for a part that nobody clicks, so the book offers it no pointer states.
//   box:   the space it takes, for a part that also dims the whole screen behind it.
const PARTS = (() => {
  const on = (is = true, name = 'On') => ({ id: 'on', name, is }), words = (is, name = 'Words') => ({ id: 'words', name, is });
  const number = (id, name, is, from, to, step = 1) => ({ id, name, is, to: [from, to, step] }), choice = (id, name, is, of) => ({ id, name, is, of });
  // A button that remembers itself as chosen asks S.sel: the part says it for as long as it draws.
  const chosen = (id, yes, draw) => { const had = S.sel.has(id); yes ? S.sel.add(id) : S.sel.delete(id); try { return draw(); } finally { had ? S.sel.add(id) : S.sel.delete(id); } };
  const held = (object, values, draw) => { const was = {}; for (const k in values) { was[k] = object[k]; object[k] = values[k]; } try { return draw(); } finally { Object.assign(object, was); } };
  const row = (items, gap, draw) => items.map((item, i) => `<g transform="translate(${i * gap} 0)">${draw(item, i)}</g>`).join('');
  const group = (name, parts) => parts.map(p => ({ group: name, ...p }));

  return [
    ...group('Surfaces', [
      { id: 'window', name: 'Window', about: 'Glass in a notched outline of light. A window that fills the screen has no brackets beside it.', press: false,
        props: [words('Save Game', 'Title'), number('w', 'Width', 620, 420, 1100, 10), number('h', 'Height', 300, 160, 620, 10), { id: 'full', name: 'Fills the screen', is: false }], pad: 34,
        draw: p => holoWin(0, 0, p.w, p.h, Math.min(190, p.w * .24), p.full) + holoTitle(p.w / 2, 47, p.w - 170, p.words, 26) },
      { id: 'panel', name: 'Battle panel', about: 'The glass under everything that lies over the battle: one tube of light and the bracket at its end.', press: false,
        props: [number('w', 'Width', 394, 120, 800, 2), number('h', 'Height', 74, 40, 300, 2), { id: 'bracket', name: 'Bracket', is: true }], pad: 26,
        draw: p => panel(0, 0, p.w, p.h, 10) + (p.bracket ? bracket(p.w - 8, 0, p.h) : '') },
      { id: 'list', name: 'List and its rows', about: 'The dark field that holds a list. The chosen row carries the light.', draw: () =>
        wList(0, 0, 460, 148) + ['Setons north, before the push', 'Black Day, phase 2', 'Ditch comeback'].map((t, i) => wRow('part_row' + i, 6, 8 + i * 45, 448, 40, i === 0, txt(20, 33 + i * 45, t, { s: 16, w: 600, f: '#eef4f5' }) + txt(440, 33 + i * 45, ['2026-12-24', '2026-12-23', '2026-12-18'][i], { s: 14, a: 'end', f: T.soft }))).join('') },
      { id: 'tooltip', name: 'Tooltip', about: 'A dark body with a dim rim. The title is on a faint band, and can be left out.', press: false, props: [words('Land Factory (L)', 'Title')],
        draw: p => tipBox(0, 0, 300, p.words, ['Builds land units. Upgrades to tier 2', 'and tier 3 for stronger units.']) },
      { id: 'notice', name: 'Notice', about: 'What the game announces, under the top menu for a few seconds.', press: false, pad: 24,
        props: [words('The recall vote passed.', 'Title'), { id: 'body', name: 'Second line', is: 'Your team leaves the battle together.' }], draw: p => notice(400, 0, p.words, p.body) },
      { id: 'result', name: 'Your result', about: 'The banner in the middle of the screen when your battle ends, with the way to the score.', pad: 30,
        props: [{ id: 'won', name: 'Won', is: true }], draw: p => resultBanner(340, 0, p.won) },
      { id: 'popup', name: 'Popup', about: 'What opens over a page of the launcher: a menu, a card with more about a game.', press: false, pad: 24,
        props: [number('w', 'Width', 300, 160, 600, 10), number('h', 'Height', 130, 60, 400, 10)], draw: p => LN.K.pop(0, 0, p.w, p.h) + LN.K.head(18, 30, 'Sort by') + ['Rating', 'Players', 'Newest'].map((t, i) => txt(18, 58 + i * 26, t, { s: 15, f: i ? TXT : T.glow })).join('') },
    ]),
    ...group('Light', [
      { id: 'tube', name: 'Light tube', about: 'The line everything is drawn with: a hot core in its own halo.', press: false, pad: 24,
        props: [number('w', 'Thickness', 1.5, .8, 5, .1), number('k', 'Strength', 1, .2, 1, .05)], draw: p => tube('M0 0H300', p.w, p.k) },
      { id: 'bracket', name: 'Bracket', about: 'The short curve of light beside a panel or window.', press: false, pad: 24, props: [number('h', 'Height', 90, 30, 300, 2)], draw: p => bracket(0, 0, p.h, -1, 12) + bracket(60, 0, p.h, 1, 12) },
      { id: 'title', name: 'Window title', about: 'The title stands between two marks that run to the window’s edge.', press: false, props: [words('Options'), number('w', 'Width', 520, 260, 900, 10)], draw: p => holoTitle(p.w / 2, 30, p.w, p.words, 26) },
      { id: 'section', name: 'Section heading', about: 'A heading inside a window and the thin line after it.', press: false, props: [words('Message colours')], draw: p => secHead(0, 380, 14, p.words) },
      { id: 'timer', name: 'Time left', about: 'A light that shrinks to the middle while a vote runs.', press: false, pad: 20, props: [number('left', 'Left', .62, 0, 1, .01)], draw: p => voteTimer(0, 376, 0, p.left) },
    ]),
    ...group('Buttons', [
      { id: 'button', name: 'Button', about: 'A ring of light around a dark face, brightest at its ends. Red is for what can’t be taken back.', pad: 20,
        props: [words('Start Game'), number('w', 'Width', 220, 90, 420, 2), number('h', 'Height', 48, 30, 72), number('s', 'Text size', 18, 12, 26), { id: 'red', name: 'Can’t be undone', is: false }, { id: 'glass', name: 'Over the battle', is: false }],
        draw: p => hbtn('part', 0, 0, p.w, p.h, p.words, { s: p.s, in: 6, c: 9, f: p.red ? '#ffb0a6' : '#eef8fa', glass: p.glass, ...(p.red ? { rim: '#ff5a4a' } : {}) }) },
      { id: 'launcher-button', name: 'Launcher button', about: 'The quiet button beside a main one. Without a game to join, it is dimmed.', props: [words('Create game'), number('w', 'Width', 180, 90, 360, 2), { id: 'off', name: 'Not possible now', is: false }],
        draw: p => LN.K.but('part', 0, 0, p.w, 40, p.words, p.off) },
      { id: 'main-button', name: 'Launcher main button', about: 'The one thing to do on a page.', pad: 20, props: [words('Join game'), number('w', 'Width', 260, 120, 420, 2), { id: 'off', name: 'Not possible now', is: false }], draw: p => LN.K.go('part', 0, 0, p.w, 52, p.words, p.off) },
      { id: 'metal-button', name: 'Metal key', about: 'The pressed-metal face under an order or a map button, with its hotkey in the corner.', props: [choice('sign', 'Sign', 'move', Object.keys(I).filter(k => typeof I[k] === 'string')), words('M', 'Hotkey'), { id: 'round', name: 'Round', is: false }, on(false, 'Chosen')],
        draw: p => chosen('part', p.on, () => btn('part', '', face(0, 0, 58, 58, { round: p.round }) + at(11, 11, 36, glowIc(I[p.sign], T.arrow)) + (p.words ? key(56, 56, p.words) : ''))) },
      { id: 'chip', name: 'Chip', about: 'One choice of several that stand side by side: a page, a filter.', props: [words('Statistics'), on()], draw: p => chip('part', 0, 0, Math.max(70, p.words.length * 8 + 26), p.words, p.on) },
      { id: 'filter-chip', name: 'Filter chip', about: 'The launcher’s chip, which can carry a sign and a cross to take it away.', props: [words('Rating 800 to 1400'), on(), { id: 'x', name: 'Can be removed', is: true }, choice('sign', 'Sign', 'none', ['none', ...Object.keys(LCI)])], draw: p => LN.K.chip('part', 0, 0, p.words, p.on, { x: p.x, ic: p.sign === 'none' ? undefined : p.sign })[0] },
      { id: 'square-button', name: 'Small square button', about: 'In the rows of the diplomacy window: what you can do with that player.', props: [choice('sign', 'Sign', 'units', Object.keys(socIc)), on(false), { id: 'red', name: 'Breaks something', is: false }], draw: p => sqBtn('part', 0, 0, '', socIc[p.sign], { on: p.on, red: p.red }) },
      { id: 'collapse', name: 'Collapse button', about: 'At the screen’s edge beside a panel: folds it away.', pad: 16, props: [number('h', 'Panel height', 92, 60, 260, 2)], draw: p => clamp(0, p.h, 0) },
    ]),
    ...group('Input', [
      { id: 'switch', name: 'Switch', about: 'On or off, with its words. The words are part of what you click.', props: [words('Show camera links'), on()], draw: p => wSw('part', 0, 12, p.words, p.on) },
      { id: 'checkbox', name: 'Checkbox', about: 'In dialogs that stop the game.', props: [words('Don’t show this again'), on()], draw: p => chosen('part', p.on, () => chk('part', 0, 10, p.words)) },
      { id: 'launcher-switch', name: 'Launcher switch', about: 'The same switch in a row of the launcher’s settings, without words of its own.', props: [on()], draw: p => lnToggle('part', 0, 0, p.on) },
      { id: 'slider', name: 'Slider', about: 'The light runs from the start to the value.', pad: 20, props: [number('v', 'Value', 60, 0, 100), number('w', 'Width', 260, 120, 500, 10)], draw: p => wSlider('part', 0, 14, p.w, p.v, 0, 100, ' %') },
      { id: 'segments', name: 'Segments', about: 'One of a few short words.', props: [choice('cur', 'Chosen', '0', ['0', '1', '2'])], draw: p => lnSeg('part', 0, 0, ['Public', 'Friends', 'Private'], +p.cur)[0] },
      { id: 'tab', name: 'Tabs', about: 'The pages of a window. A tube of light under the open one, no cone.', pad: 16, props: [choice('cur', 'Open', '0', ['0', '1', '2'])], draw: p => ['Map', 'Options', 'Mods'].map((t, i) => wTab('part' + i, i * 130, 0, 126, t, i === +p.cur)).join('') },
      { id: 'field', name: 'Text field', about: 'Lit while you type in it.', pad: 16, props: [words('Seton’s Clutch, all welcome'), { id: 'focus', name: 'Being typed in', is: true }], draw: p => lnField(0, 0, 340, p.words, { focus: p.focus }) },
      { id: 'dropdown', name: 'Dropdown', about: 'In the game room’s rows. What you may not change has no arrow.', props: [words('Team 1'), on(false, 'Open'), { id: 'ro', name: 'Read only', is: false }], draw: p => lbDrop('part', 0, 0, 120, 30, txt(12, 20, p.words, { s: 14.5, w: 600 }), '', p.on, p.ro) },
      { id: 'target-chip', name: 'Target chip', about: 'One of the presets for what units shoot at first.', props: [words('ACU'), on()], draw: p => prioChip('part', 0, 0, 100, 26, p.words, p.on) },
    ]),
    ...group('Showing a value', [
      { id: 'bar', name: 'Bar', about: 'How full a store is. Quarter marks show how much at a glance.', press: false, pad: 14, props: [number('k', 'Full', .7, 0, 1, .01), choice('of', 'Of', 'mass', ['mass', 'energy'])], draw: p => bar(0, 0, 220, 8, p.k, p.of === 'mass' ? 'gm' : 'ge', p.of === 'mass' ? MASS : ENERGY) },
      { id: 'medal', name: 'Medal', about: 'The round metal seat of a sign.', press: false, props: [choice('sign', 'Sign', 'energy', Object.keys(I).filter(k => typeof I[k] === 'string')), number('r', 'Size', 15, 10, 40)], draw: p => medal(0, 0, I[p.sign], p.sign === 'mass' ? MASS : p.sign === 'energy' ? ENERGY : T.arrow, p.r) },
      { id: 'hotkey', name: 'Hotkey cap', about: 'Under the sign it belongs to, never over it.', press: false, props: [words('Ctrl')], draw: p => key(60, 20, p.words) },
      { id: 'ping-quality', name: 'Round trip', about: 'Four bars and the number. The colour says the same as the bars.', press: false, props: [number('ms', 'Milliseconds', 48, 10, 500, 5), { id: 'label', name: 'Number', is: true }], draw: p => lbPing(0, 16, p.ms, p.label) },
      { id: 'flag', name: 'Country', about: 'The flag beside a player’s name.', press: false, props: [choice('cc', 'Country', 'DE', ['DE', 'RU', 'SE', 'FR', 'US', 'GB', 'PL', 'UA'])], draw: p => cflag(p.cc, 0, 0, 36, 24) },
      { id: 'player', name: 'Player’s name', about: 'Clan, name, and the sign of a friend or foe.', press: false, props: [words('Kazbek_77', 'Name'), { id: 'clan', name: 'Clan', is: 'SNF' }, choice('role', 'Is', 'friend', Object.keys(LBROLE))], draw: p => lbNameTxt(0, 18, p.words, p.clan, p.role)[0] },
      { id: 'veterancy', name: 'Veteran marks', about: 'One mark for each level, up to five.', press: false, props: [number('level', 'Level', 3, 0, 5)], draw: p => row([1, 2, 3, 4, 5], 14, i => vetChev(0, 0, T.glow, i <= p.level)) },
      { id: 'seats', name: 'Seats of a game', about: 'A dot for each seat: you are ringed, friends are green, foes red, open seats hollow.', press: false, props: [choice('of', 'Game', '0', ['0', '1', '2', '3', '4', '5'])], draw: p => lnSeatDots(lnList()[+p.of][0], 0, 10) },
      { id: 'where', name: 'Where a game runs', about: 'On one of our servers, with its city and round trip, or between the players.', press: false, props: [{ id: 'server', name: 'On a server', is: true }], draw: p => lnKind(true, 0, 0, lnList().map(([g]) => g).find(g => (g.k === 'server') === p.server))[0] },
      { id: 'badge', name: 'Server badge', about: 'In the corner of a game’s card.', press: false, props: [{ id: 'server', name: 'On a server', is: true }], draw: p => lnBadge(true, 90, 0, lnList().map(([g]) => g).find(g => (g.k === 'server') === p.server)) },
    ]),
    ...group('In the battle', [
      { id: 'economy', name: 'Mass and energy', about: 'What is stored, what comes in and what goes out.', pad: 20, props: [{ id: 'late', name: 'Late in a game', is: false }], draw: p => held(S, { late: p.late }, economy) },
      { id: 'map-buttons', name: 'Pings and map buttons', about: 'Four like ping buttons, and the overlays of the map.', pad: 20, draw: () => mfd() },
      { id: 'minimap', name: 'Minimap', about: 'The frame, its three buttons and the handle that resizes it.', pad: 20, draw: () => minimap() },
      { id: 'top-menu', name: 'Top menu', about: 'In the middle of the screen’s top edge.', pad: 20, draw: () => tabs() },
      { id: 'mode-strip', name: 'Mode strip', about: 'What the game is in, and the way to the score once it is over.', pad: 20, props: [{ id: 'over', name: 'Game over', is: true }], draw: p => modeStrip([{ t: 'Tracking' }, { t: 'Build Mode' }, ...(p.over ? [{ t: 'Score', b: 1 }] : [])]) },
      { id: 'scoreboard', name: 'Scoreboard', about: 'The players, the map, the time and the frame rate, which is always there.', pad: 20, props: [{ id: 'late', name: 'Late in a game', is: false }], draw: p => held(S, { late: p.late }, score) },
      { id: 'avatars', name: 'Engineers and factories', about: 'Who is idle, at the right edge.', pad: 20, draw: () => avatars() },
      { id: 'unit-view', name: 'Unit view', about: 'The unit under the pointer or the one selected.', pad: 20, props: [{ id: 'veteran', name: 'A veteran', is: false }], draw: p => p.veteran ? unitviewVet() : unitview() },
      { id: 'orders', name: 'Orders', about: 'What the selected units can do.', pad: 20, draw: () => orders() },
      { id: 'construction', name: 'Construction', about: 'What the selected units can build, and what they are building.', pad: 20, draw: () => construction() },
      { id: 'priority', name: 'Target priority', about: 'What the selected units shoot at first.', pad: 20, draw: () => prioPanel() },
      { id: 'ping-ring', name: 'Ping in the world', about: 'A ring that grows where it was put, in the kind’s colour.', press: false, props: [choice('kind', 'Kind', 'alert', ['alert', 'move', 'attack', 'nuke'])], draw: p => pingRing(p.kind) },
      { id: 'ping-arrow', name: 'Ping out of sight', about: 'At the screen’s edge, toward the ping.', press: false, props: [choice('kind', 'Kind', 'alert', ['alert', 'move', 'attack', 'nuke']), number('deg', 'Direction', 0, 0, 360, 15), choice('state', 'Pointer', 'up', ['up', 'over', 'down'])], draw: p => pingEdge(p.kind, p.deg, p.state) },
      { id: 'recall', name: 'Recall vote', about: 'The team leaves the battle together, when enough say yes.', pad: 20, props: [number('yes', 'Yes', 1, 0, 3), { id: 'can', name: 'You can still vote', is: true }], draw: p => held(VOTE.recall, { yes: p.yes, no: Math.min(1, 4 - p.yes), can: p.can }, () => recallVote(210, 0)) },
      { id: 'save-vote', name: 'Save vote', about: 'Every player has to agree.', pad: 20, draw: () => saveVote(210, 0) },
      { id: 'transmission', name: 'Transmission', about: 'A mission’s speaker under the minimap, as a hologram in the faction’s light.', pad: 20, draw: () => txSmall() },
    ]),
    ...group('In the game room', [
      { id: 'slot', name: 'A player’s row', about: 'The slot of one player. The columns go when the room gets narrow.', pad: 10, props: [choice('slot', 'Slot', '2', ['1', '2', '3', '4', '5', '6', '7', '8']), choice('width', 'Room', 'full', Object.keys(LBCOLS))],
        draw: p => { const w = { full: 980, compact: 700, tablet: 760, phone: 600 }[p.width], [, gap, rh] = LBCOLS[p.width]; return lbRow(p.slot - 1, 0, 0, w, rh, lbCols(LBCOLS[p.width], w), gap); } },
      { id: 'room-map', name: 'Map and start places', about: 'Point at a place and its player’s row lights up too.', draw: () => lbMap(0, 0, 420) },
      { id: 'room-chat', name: 'Room chat', about: 'What the players say, and what the room reports.', draw: () => lbChat(0, 0, 560, 260) },
      { id: 'room-options', name: 'Game options', about: 'What the host has changed stands out.', draw: () => lbOptions(0, 0, 460, 300) },
      { id: 'observers', name: 'Observers', about: 'Who watches.', draw: () => lbObservers(0, 0, 460, 120) },
    ]),
    ...group('Questions', [
      { id: 'question', name: 'Question', about: 'One, two or three answers, as wide as FAF’s own dialog.', box: [738, 440, 444, 200], props: [choice('answers', 'Answers', '2', ['1', '2', '3']), words('Are you sure you’d like to quit?', 'Question')], draw: p => { const q = QDC[p.answers]; return quickDialog(q.title, p.words, q.b); } },
      { id: 'name-dialog', name: 'Name dialog', about: 'For the new name of a unit or a marker.', box: [722, 361, 476, 218], props: [words('Enter New Name', 'Title'), { id: 'value', name: 'Value', is: 'Thunder Two' }], draw: p => inputDialog(p.words, p.value) },
    ]),
  ];
})();

// ---- Foundations: the values that all of it is drawn from. ----
function designValues() {
  const sign = (name, view, inner) => ({ name, view, svg: inner });
  return {
    factions: F, metal: METAL, meaning: { Mass: MASS, Energy: ENERGY, Good: GOOD, Bad: BAD },
    signs: [
      ['Orders and values', Object.entries(I).filter(([, v]) => typeof v === 'string').map(([k, v]) => sign(k, '0 0 48 48', v)).concat([1, 2, 3].map(k => sign('tier ' + k, '0 0 48 48', I.t(k))))],
      ['Pings and overlays', Object.entries(ping).map(([k, v]) => sign(k, '0 0 44 28', v))],
      ['Launcher', Object.entries(LCI).map(([k, v]) => sign(k, '0 0 24 24', `<g fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">${v}</g>`))],
      ['Windows', Object.entries(socIc).map(([k, v]) => sign(k, '0 0 18 18', v(0, 0, 'currentColor')))],
    ],
    type: [['Window title', 26, 400, 1], ['Page tab', 16.5, 400, 1], ['Number that matters', 23, 600], ['Button', 18, 700], ['Text', 16, 500], ['Small text', 14, 500], ['Table heading', 13.5, 700], ['Least text', 12.5, 500]],
    motion: Object.keys(FXS).map(k => ({ id: k, name: { win: 'Window', panel: 'Battle panel', note: 'Notice', tx: 'Transmission' }[k] ?? k, open: fxLen(k, 'o'), close: fxLen(k, 'c'), parts: Object.entries(FXS[k]).map(([p, { o, c }]) => [p, o[0][0], o.at(-1)[0], c.at(-1)[0]]) })),
    easing: EZ,
    glass: [['Clear', 0], ['As designed', 70], ['Solid', 100]],
  };
}
