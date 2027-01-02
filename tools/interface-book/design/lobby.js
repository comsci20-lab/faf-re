// ---- FAF's game lobby (lua/ui/lobby/lobby.lua), in the metal design, at any screen size. ----
// Five layouts (LBLAY): the full 1920 x 1080 one; compact for small windows (1280 x 720, 1366 x 768); a touch tablet; a
// touch phone in landscape. Sizes are layout pixels: the phone is 2400 x 1080 at UI scale 2.25, the tablet 2560 x 1600 at
// 2. Touch layouts keep every hit area at least 44 px.
// What FAF's lobby does and the design shows: a slot and its start place light up together under the pointer; a free
// start place takes you there when clicked; the host swaps two players by clicking their slot numbers (or their start
// places) one after the other; the name opens the slot's menu (kick, to observers, close, open, add an AI, move to a
// slot); double-click on an open slot takes it; country, rating, games, CPU and ping explain themselves under the
// pointer; a player's own ready tick locks their colour, faction and team. The players are made up.
const LB = { me: 0, host: true, hostName: 'Draiget', ready: new Set([1, 2, 4, 5, 6]), closed: new Set(), hot: null, swap: null, menu: null, pick: null, tip: null, lay: 'full', tab: 0, rtab: 0, anch: {}, items: [], draft: 'all ready? launching in 10' };
const LBLAY = { full: { W: 1920, H: 1080 }, s720: { W: 1280, H: 720 }, s768: { W: 1366, H: 768 }, tablet: { W: 1280, H: 800, touch: 1 }, phone: { W: 1067, H: 480, touch: 1 } };
const lbL = () => LBLAY[LB.lay], lbT = () => !!lbL().touch;
const lbVB = () => [0, 0, lbL().W, lbL().H];
// name, country, rating (shown), games, colour, faction, team, cpu, ping, deviation, AI, clan, relation; null = an open slot
const LBP = [['Draiget', 'DE', 1240, 812, '#ff2a22', 'uef', 1, 148, 38, 60], ['Kazbek_77', 'RU', 1612, 2306, '#ff7847', 'cybran', 2, 172, 61, 45, 0, 'SNF', 'friend'], ['Sorvel', 'SE', 987, 141, '#ffee2e', 'aeon', 1, 226, 92, 110],
  ['Tuskhorn', 'US', 1433, 960, '#ff9a2e', 'seraphim', 2, 131, 140, 70, 0, '', 'foe'], ['Ivar Mak', 'PL', 1508, 1520, '#39c8ff', 'aeon', 1, 160, 55, 50, 0, 'KZ'], ['Petrichor', 'GB', 1120, 388, '#4a6cff', 'uef', 2, 304, 210, 95],
  ['Lyle.N', 'FR', 1705, 3120, '#9be52e', 'random', 1, 155, 47, 40, 0, '', 'special'], null];
const LBO = [['greyhawk', 1105, 74, 'NL', '', 'friend'], ['Quorra', 1388, 120, 'CZ', 'PWN']];
const LBCHAT = [[-1, 'Sorvel has joined the game.'], [-1, 'Tuskhorn has joined the game.'], ['Sorvel', 'hi'], [-1, 'Kazbek_77 has joined the game.'], [-1, 'Connection to Kazbek_77 established.'], ['Kazbek_77', 'gl hf all'], ['Tuskhorn', 'can I get north spot?'], ['Draiget', 'teams are fixed, sorry, but you can swap with Petrichor'],
  ['Petrichor', 'sure, swapping'], [-1, 'Petrichor moved to slot 6.'], ['Lyle.N', 'ready when you are'], ['Sorvel', 'brb 1 min'], ['Ivar Mak', 'Sorvel you are not ready'], ['Sorvel', 'back, readying now'], ['greyhawk', 'gl, will cast this one']];
const FACN = { uef: 'UEF', cybran: 'Cybran', aeon: 'Aeon', seraphim: 'Seraphim', random: 'Random' };
// each faction's own light (kit.js palettes), for its mark wherever a faction is chosen; Random stays neutral
const FACC = { uef: F.uef.glow, cybran: F.cybran.glow, aeon: F.aeon.glow, seraphim: F.seraphim.glow, random: '#c9d0d2' };
const CNAME = { DE: 'Germany', RU: 'Russia', SE: 'Sweden', US: 'United States', PL: 'Poland', GB: 'United Kingdom', FR: 'France', NL: 'Netherlands', CZ: 'Czechia' };
// sixteen player colours (a sample in FAF's spirit, not its exact list)
const LBCOL = ['#ff2a22', '#ff7847', '#ffee2e', '#ff9a2e', '#39c8ff', '#4a6cff', '#9be52e', '#2fae4e', '#c84aff', '#ff4ab0', '#e8e8e8', '#7a5a3a', '#5ae0c8', '#b0b04a', '#8a8a8a', '#4a9a4a'];
const LBAI = ['AI: Easy', 'AI: Normal', 'AI: Adaptive', 'AI: Rush', 'AI: Turtle', 'AI: Tech', 'AIx: Adaptive', 'AIx: Rush'];
// FAF's game options; c = the host changed it from the default
const LBOPT = [['Victory condition', 'Assassination'], ['Share conditions', 'Full share', 1], ['Unit cap', '1500', 1], ['Fog of war', 'Explored'], ['Game speed', 'Normal'], ['Team spawn', 'Fixed'],
  ['Team lock', 'Locked'], ['Allow observers', 'Yes', 1], ['Prebuilt units', 'Off'], ['No rush', 'Off'], ['Timeouts', '3'], ['Civilians', 'Enemy'], ['Share unit cap', 'All allies', 1], ['Disconnect delay', '90 s', 1],
  ['Crash Protection', 'Off'], ['Wait for a Lost Player', '5 minutes'], ['Weather', 'Each player’s own'], ['Weather Changes Every', '5 minutes'], ['Time of Day', 'Each player’s own'], ['Day and Night Take', '30 minutes']]; // the last six are this engine's
const LBSPOT = [[.12, .58], [.72, .12], [.3, .62], [.645, .345], [.14, .85], [.9, .18], [.38, .88], [.88, .42]];
const LBMB = ['Change Map', 'Game Options', 'Mods (1)', 'Unit Manager', 'Presets'];
const lbName = i => LBP[i] ? LBP[i][0] : '';
// Name colours, first match wins: a player's own proven colour; FAF's host orange; you, in the
// faction's light; a friend (green, with a mark); a foe (muted red, with a mark: ours); FAF's AI beige; everyone else.
const LBROLE = { special: ['Special colour', '#ff7ad9', 'own colour, proven by the engine'], host: ['Host', '#ffc726', 'FAF’s host orange'], you: ['You', null, 'in your faction’s light'],
  friend: ['Friend', '#62d08a', 'from your FAF friends'], foe: ['Foe', '#d98b8b', 'from your FAF foes'], ai: ['AI', '#dbdbb9', 'FAF’s AI beige'], player: ['Player', '#eef4f5', 'anyone else'] };
const lbRoleOf = (name, rel, i, ai) => rel === 'special' ? 'special' : name === LB.hostName ? 'host' : i === LB.me ? 'you' : ai ? 'ai' : rel || 'player';
const lbRoleC = r => r === 'you' ? T.glow : LBROLE[r][1];
// the small mark before a friend's or foe's name, and the special one's diamond
const lbMark = (r, x, cy) => r === 'friend' ? `<g transform="translate(${x} ${cy - 7})" fill="none" stroke="#62d08a" stroke-width="1.600" stroke-linecap="round"><circle cx="5" cy="4" r="3"/><path d="M0 13c0-3 2-5 5-5s4 1 4.500 2M8.500 10.500l2 2 3.500-4"/></g>`
  : r === 'foe' ? `<g transform="translate(${x} ${cy - 7})" fill="none" stroke="#d98b8b" stroke-width="1.600"><circle cx="7" cy="7" r="6"/><path d="M2.800 11.200L11.200 2.800"/></g>`
  : r === 'special' ? `<path d="M${x + 7} ${cy - 7}l6 7-6 7-6-7z" fill="#ff7ad9" opacity=".9"/>` : '';
// "[CLAN] name" as FAF writes it, the tag quieter than the name; returns [svg, width]
function lbNameTxt(x, y, name, clan, role, s = 15.5, max = 400) {
  const mk = role === 'friend' || role === 'foe' || role === 'special', mx = mk ? 18 : 0, tag = clan ? `[${clan}] ` : '', tw = [...tag].reduce((a2, c) => a2 + (/[WM]/.test(c) ? .82 : /[A-Z]/.test(c) ? .64 : /[\[\]]/.test(c) ? .36 : c === ' ' ? .4 : .52), 0) * (s - 1.5), nm = fitText(name, max - mx - tw, s);
  const g = lbMark(role, x, y - s * .33) + (tag ? txt(x + mx, y, tag, { s: s - 1.5, w: 700, f: T.soft }) : '') + txt(n(x + mx + tw), y, nm, { s, w: 700, f: lbRoleC(role) });
  return [g, mx + tw + nm.length * s * .55]; }

// ---- small parts ----
// A country's flag, drawn: stripes, crosses and cantons, 24 x 16.
function cflag(cc, x, y, w = 24, h = 16) {
  const id = 'cf' + (++uid), R = (a, b, c, d, f) => `<rect x="${n(x + a * w)}" y="${n(y + b * h)}" width="${n(c * w)}" height="${n(d * h)}" fill="${f}"/>`;
  const hs = c => c.map((f, i) => R(0, i / c.length, 1, 1 / c.length + .02, f)).join(''), vs = c => c.map((f, i) => R(i / c.length, 0, 1 / c.length + .02, 1, f)).join('');
  const g = { DE: hs(['#111', '#dd0000', '#ffce00']), RU: hs(['#fff', '#0039a6', '#d52b1e']), PL: hs(['#fff', '#dc143c']), NL: hs(['#ae1c28', '#fff', '#21468b']), FR: vs(['#0055a4', '#fff', '#ef4135']),
    SE: R(0, 0, 1, 1, '#006aa7') + R(5 / 16, 0, 2 / 16, 1, '#fecc00') + R(0, .4, 1, .2, '#fecc00'),
    CZ: hs(['#fff', '#d7141a']) + `<path d="M${x} ${y}L${n(x + w / 2)} ${n(y + h / 2)}L${x} ${y + h}Z" fill="#11457e"/>`,
    US: Array.from({ length: 7 }, (_, i) => R(0, i / 7, 1, 1 / 7 + .02, i % 2 ? '#fff' : '#b22234')).join('') + R(0, 0, .44, 4 / 7, '#3c3b6e') + [[.08, .14], [.22, .14], [.36, .14], [.15, .36], [.29, .36]].map(([a, b]) => `<circle cx="${n(x + a * w)}" cy="${n(y + b * h)}" r="${n(h * .045)}" fill="#fff"/>`).join(''),
    GB: R(0, 0, 1, 1, '#012169') + `<path d="M${x} ${y}L${x + w} ${y + h}M${x + w} ${y}L${x} ${y + h}" stroke="#fff" stroke-width="${n(h * .2)}"/><path d="M${x} ${y}L${x + w} ${y + h}M${x + w} ${y}L${x} ${y + h}" stroke="#c8102e" stroke-width="${n(h * .07)}"/>` + R(.4, 0, .2, 1, '#fff') + R(0, .34, 1, .32, '#fff') + R(.45, 0, .1, 1, '#c8102e') + R(0, .41, 1, .18, '#c8102e') }[cc] || R(0, 0, 1, 1, '#3a4448');
  return `<clipPath id="${id}"><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="1.5"/></clipPath><g clip-path="url(#${id})">${g}<rect x="${x}" y="${y}" width="${w}" height="${n(h * .45)}" fill="#fff" opacity=".12"/></g><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="1.5" fill="none" stroke="#000" stroke-opacity=".7"/>`;
}
// a lobby drop-down: the value, a chevron; lit while open; read-only (someone else's, or locked by Ready) has no chevron
function lbDrop(id, x, y, w, h, inner, tip, on, ro) {
  const d = box(x, y, w, h, 4);
  if (ro) return `<g opacity="${ro === 'lock' ? .55 : 1}">${title(tip)}<path d="${d}" fill="#04080a" fill-opacity=".45" stroke="${T.dim}" stroke-opacity=".3"/>${inner}</g>`;
  return btn(id, tip, `<path class="rim" d="${d}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .2 : .62}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .95 : .55}"/><path class="lit" d="${d}" fill="${T.glow}"/>` + inner +
    `<path class="ic" d="M${x + w - 17} ${y + h / 2 - 2.5}l4.5 4.5l4.5 -4.5" fill="none" stroke="${T.arrow}" stroke-width="1.800"/>`);
}
const lbPingC = ms => ms < 150 ? '#8fe06a' : ms < 300 ? '#ffc04a' : '#ff5a4a';
const lbPing = (x, y, ms, label = true) => { const bars = ms < 80 ? 4 : ms < 150 ? 3 : ms < 300 ? 2 : 1, c = lbPingC(ms);
  return [0, 1, 2, 3].map(j => `<rect x="${x + j * 5}" y="${y - 3 - j * 3}" width="3" height="${3 + j * 3}" fill="${j < bars ? c : T.dim}" opacity="${j < bars ? 1 : .5}"/>`).join('') + (label ? txt(x + 26, y, ms + ' ms', { s: 13, f: T.soft }) : ''); };
// an invisible hover area that explains a cell; its anchor is where the explanation opens
const lbTipA = (k, x, y, w, h) => { LB.anch[k] = [x, y + h]; return `<rect data-tip="${k}" x="${n(x)}" y="${n(y)}" width="${n(w)}" height="${n(h)}" fill="transparent"/>`; };
function lbIco(id, x, y, s, tip, ic) {
  const d = box(x, y, s, s, 5);
  return btn(id, tip, `<path class="rim" d="${d}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".7"/><path class="lit" d="${d}" fill="${T.glow}"/><g class="ic" transform="translate(${n(x + s / 2 - 9)} ${n(y + s / 2 - 9)})" fill="none" stroke="${T.arrow}" stroke-width="1.800" stroke-linecap="round" stroke-linejoin="round">${ic}</g>`);
}
const LBI = { home: '<path d="M1.500 9L9 2l7.500 7M4 7v9h10V7M7.500 16v-5h3v5"/>', bal: '<path d="M9 1v16M2 4h14M2 4l-2.500 6h5zM16 4l-2.500 6h5z"/>', cpu: '<rect x="3" y="3" width="12" height="12"/><path d="M6 0v3M12 0v3M6 15v3M12 15v3M0 6h3M0 12h3M15 6h3M15 12h3"/>',
  dice: '<rect x="1" y="1" width="16" height="16" rx="3"/><circle cx="5.500" cy="5.500" r="1.200"/><circle cx="12.500" cy="12.500" r="1.200"/><circle cx="9" cy="9" r="1.200"/>', shut: '<circle cx="9" cy="9" r="7.500"/><path d="M3.700 14.300L14.300 3.700"/>',
  reset: '<path d="M15 9a6 6 0 1 1-2-4.500"/><path d="M13.500 1v4h-4"/>', big: '<path d="M1 6V1h5M17 6V1h-5M1 12v5h5M17 12v5h-5"/>', exit: '<path d="M11 3H3v12h8M7 9h10M13 5l4 4-4 4"/>', gear: '<circle cx="9" cy="9" r="3"/><path d="M9 1.500v3M9 13.500v3M1.500 9h3M13.500 9h3M3.700 3.700l2.100 2.100M12.200 12.200l2.100 2.100M3.700 14.300l2.100-2.100M12.200 5.800l2.100-2.100"/>' };

// ---- the slots ----
const LBHEAD = { num: '#', rating: 'Rating', games: 'Games', name: 'Nickname', colour: 'Colour', faction: 'Faction', team: 'Team', cpu: 'Sim speed', ping: 'Ping', ready: 'Ready' };
// columns per layout: [key, width]; the name takes what is left. Compact drops Games (in the rating's explanation), the
// tablet drops CPU (in the ping's), the phone keeps the rating under the name and the faction as its mark only.
const LBCOLS = { full: [[['num', 34], ['flag', 30], ['rating', 56], ['games', 52], ['name', 0], ['colour', 78], ['faction', 150], ['team', 62], ['cpu', 88], ['ping', 96], ['ready', 44]], 10, 44],
  compact: [[['num', 30], ['flag', 28], ['rating', 48], ['name', 0], ['colour', 62], ['faction', 124], ['team', 56], ['cpu', 56], ['ping', 26], ['ready', 36]], 8, 34],
  tablet: [[['num', 44], ['flag', 30], ['rating', 54], ['name', 0], ['colour', 64], ['faction', 140], ['team', 64], ['ping', 28], ['ready', 48]], 10, 52],
  phone: [[['num', 40], ['flag', 28], ['name', 0], ['colour', 48], ['faction', 52], ['team', 52], ['ready', 44]], 6, 56] };
const lbCols = ([spec, gap], w) => { const fixed = spec.reduce((a, [, c]) => a + c, 0) + gap * (spec.length - 1); return spec.map(([k, c]) => [k, c || w - fixed]); };
function lbCell(k, i, x, w, y, rh, cols) {
  const p = LBP[i], me = i === LB.me, cy = y + rh / 2, t = lbT(), dh = t ? Math.min(44, rh - 8) : Math.min(26, rh - 8), ai = p && p[10];
  const edit = p && (me || LB.host && ai), ro = !edit ? 'ro' : me && !LB.host && LB.ready.has(i) ? 'lock' : '';
  switch (k) {
    case 'num': { const on = LB.swap === i, d = box(x, n(cy - dh / 2), w, dh, 4);
      const g = `<path class="rim" d="${d}" fill="${on ? T.glow : '#0b1214'}" fill-opacity="${on ? .5 : 1}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? 1 : .5}"/>` + txt(x + w / 2, cy + 5.5, i + 1, { s: 15, w: 700, a: 'middle', f: !p ? T.dim : '#f1f6f7' });
      return LB.host && p ? btn('lb_k' + i, on ? 'Now click another slot number to swap these two' : 'Swap: click this number, then another one', g) : g; }
    case 'flag': return p && p[1] ? cflag(p[1], x + (w - 24) / 2, cy - 8) + lbTipA('c' + i, x, cy - 10, w, 20) : '';
    case 'rating': return p ? txt(x + w, cy + 5, ai ? 'AI' : p[2], { s: 15, w: 700, a: 'end', f: ai ? T.soft : '#f1f6f7' }) + (ai ? '' : lbTipA('r' + i, x, cy - 11, w, 22)) : '';
    case 'games': return p && !ai ? txt(x + w, cy + 5, p[3], { s: 13, a: 'end', f: T.soft }) + lbTipA('g' + i, x, cy - 11, w, 22) : '';
    case 'name': {
      const two = !cols.some(c => c[0] === 'rating'), hit = `<rect x="${x - 4}" y="${n(cy - dh / 2)}" width="${w + 4}" height="${dh}" fill="transparent"/><path class="lit" d="${box(x - 4, n(cy - dh / 2), w + 4, dh, 4)}" fill="${T.glow}"/>`;
      const chev = `<path class="ic" d="M${x + w - 14} ${cy - 2.5}l4 4l4 -4" fill="none" stroke="${T.arrow}" stroke-width="1.600" opacity=".8"/>`;
      LB.anch['n' + i] = [x - 4, cy + dh / 2];
      if (LB.closed.has(i)) return btn('lb_n' + i, 'Slot menu: open it again', hit + txt(x + 4, cy + 5, 'Closed', { s: 15, w: 700, f: '#dc143c' }) + (LB.host ? chev : ''));
      if (!p) return btn('lb_n' + i, LB.host ? 'Slot menu: take it, close it or add an AI' : 'Slot menu: take this slot', hit + txt(x + 4, cy + 5, 'Open', { s: 15, w: 700, f: '#b9bfb9' }) + (w > 330 && !t ? txt(x + 54, cy + 5, 'double-click to take it, or open its menu', { s: 13, f: T.dim }) : '') + chev);
      const host = p[0] === LB.hostName, role = lbRoleOf(p[0], p[12], i, ai), [ng, nw] = lbNameTxt(x + 4, two ? cy - 1 : cy + 5, p[0], p[11], role, 15.5, w - (host ? 70 : 30));
      let g = hit + ng + chev;
      if (host) g += `<path d="${box(x + 12 + nw, (two ? cy - 6 : cy) - 8, 38, 16, 3)}" fill="#ffc726" fill-opacity=".16" stroke="#ffc726" stroke-opacity=".7"/>` + txt(x + 31 + nw, (two ? cy - 6 : cy) + 4, 'Host', { s: 10.5, w: 700, a: 'middle', f: '#ffc726' });
      if (two) g += txt(x + 4, cy + 16, ai ? 'AI' : `${p[2]}  ·  ${p[3]} games`, { s: 12, f: T.soft });
      return btn('lb_n' + i, `${LBROLE[role][0]}${role === 'player' ? '' : ': ' + LBROLE[role][2]}. ` + (me ? 'Your slot: go observer' : LB.host ? `Slot menu: message, move, kick ${p[0]}` : 'Send a private message'), g) + (two && !ai ? lbTipA('r' + i, x, cy + 4, 110, 16) : ''); }
    case 'colour': LB.anch['col' + i] = [x, cy + dh / 2]; return p ? lbDrop('lb_c' + i, x, n(cy - dh / 2), w, dh, `<rect x="${x + 8}" y="${cy - 6}" width="${w - (ro ? 16 : 34)}" height="12" rx="2" fill="${p[4]}"/>`, ro === 'lock' ? 'Untick Ready to change' : 'Colour', LB.pick === i, ro) : '';
    case 'faction': { if (!p) return ''; const f = p[5], ic = f === 'random' ? `<g transform="translate(${x + 7} ${cy - 8})"><circle cx="8" cy="8" r="7" fill="none" stroke="${FACC.random}" stroke-width="1.600"/>${txt(8, 12.5, '?', { s: 12, w: 700, a: 'middle', f: FACC.random })}</g>` : `<g filter="url(#bl1)" opacity=".7">${flag(f, FACC[f], x + 7, cy - 8, 16)}</g>` + flag(f, FACC[f], x + 7, cy - 8, 16);
      return lbDrop('lb_f' + i, x, n(cy - dh / 2), w, dh, ic + (w >= 100 ? txt(x + 31, cy + 5, FACN[f], { s: 14, f: '#eef4f5' }) : ''), ro === 'lock' ? 'Untick Ready to change' : 'Faction: ' + FACN[f], false, ro); }
    case 'team': return p ? lbDrop('lb_t' + i, x, n(cy - dh / 2), w, dh, txt(x + 12, cy + 5, p[6], { s: 14, w: 700, f: '#eef4f5' }), ro === 'lock' ? 'Untick Ready to change' : 'Team ' + p[6], false, ro) : '';
    case 'cpu': { if (!p || ai) return ''; const e = lbSS(p), tx = lbSSShort(e), c = lbSSCol(e), tw = tx.length * 7.4, bar = tw + 14 <= w, bw = n(w - tw - 6), held = e.known ? Math.max(.04, 1 - e.share) : .04; // a range too wide for the column takes it without the bar
      const g = (bar ? `<rect x="${x}" y="${cy - 2.5}" width="${bw}" height="5" fill="${T.dim}" opacity=".35"/>` + (e.known ? `<rect x="${x}" y="${cy - 2.5}" width="${n(bw * held)}" height="5" fill="${c}"/>` : '') : '') + txt(bar ? n(x + w) : x, cy + 5, tx, { s: 13.5, w: 700, f: c, a: bar ? 'end' : 'start' }) + lbTipA('u' + i, x, cy - 11, w, 22);
      return me ? `<g class="b" data-id="lb_ms">${g}</g>` : g; }
    case 'ping': if (!p || ai) return ''; return me ? txt(x, cy + 5, '–', { s: 13, f: T.soft }) : lbPing(x, cy + 6, p[8], w >= 70) + lbTipA('p' + i, x, cy - 11, w, 22);
    case 'ready': { if (!p) return ''; if (p[0] === LB.hostName) return txt(x + w / 2, cy + 5, 'Host', { s: 12.5, w: 700, a: 'middle', f: T.soft }); if (ai) return '';
      const r = LB.ready.has(i), bs = t ? 26 : 18, hh = t ? 44 : 24, g = `<rect x="${x}" y="${n(cy - hh / 2)}" width="${w}" height="${hh}" fill="transparent"/><path class="rim" d="${box(x + (w - bs) / 2, cy - bs / 2, bs, bs, 3)}" fill="${r ? T.glow : '#04080a'}" fill-opacity="${r ? .9 : .6}" stroke="${r ? T.core : T.dim}"/>` +
        (r ? `<path d="M${x + w / 2 - bs * .28} ${cy}l${n(bs * .22)} ${n(bs * .22)}l${n(bs * .38)} ${n(-bs * .48)}" fill="none" stroke="#04090b" stroke-width="2.400"/>` : '');
      return me ? btn('lb_r' + i, r ? 'Ready: untick to change your settings' : 'Tick when you are ready', g) : `<g>${title(p[0] + (r ? ' is ready' : ' is not ready'))}${g}</g>`; }
  }
  return '';
}
function lbRow(i, x, y, w, rh, cols, gap) {
  const p = LBP[i], me = i === LB.me, d = box(x - 8, y + 2, w + 16, rh - 4, 6), free = !p && !LB.closed.has(i);
  let s = `<g class="lbrow${LB.hot === i ? ' lbhot' : ''}" data-slot="${i}" ${free ? `data-open="${i}"` : ''}><path d="${d}" fill="${me ? T.glow : '#04080a'}" fill-opacity="${me ? .1 : LB.closed.has(i) ? .25 : .5}" stroke="${me ? T.glow : T.dim}" stroke-opacity="${me ? .65 : .3}"/>` +
    `<path class="lbhl" d="${d}" fill="${T.glow}" fill-opacity=".14" stroke="${T.core}" stroke-width="1.500"/>` + (p ? `<rect x="${x - 8}" y="${y + 7}" width="3" height="${rh - 14}" fill="${p[4]}"/>` : '');
  let cx = x; for (const [k, cw] of cols) { s += lbCell(k, i, cx, cw, y + 2, rh - 4, cols); cx += cw + gap; }
  return s + '</g>';
}
function lbSlots(x, y, w, lay, from = 0, to = 8) {
  const [, gap, rh] = LBCOLS[lay], cols = lbCols(LBCOLS[lay], w);
  let cx = x, s = cols.map(([k, cw]) => { const a = k === 'rating' || k === 'games' ? 'end' : k === 'num' || k === 'ready' ? 'middle' : 'start', tx = a === 'end' ? cx + cw : a === 'middle' ? cx + cw / 2 : cx; cx += cw + gap; return (LBHEAD[k] ? txt(tx, y + 14, k === 'cpu' && cw < 70 ? 'Speed' : LBHEAD[k], { s: 12.5, w: 700, a, f: T.soft }) : '') + (k === 'name' && from === 0 ? lbLegBtn(tx + 70, y + 2) + (LN.lobby?.local || lay === 'phone' ? '' : lbSteamBtn(tx + (lay === 'full' ? 102 : 94), y + 2)) : ''); }).join('') + hair(x - 8, y + 22, x + w + 8, y + 22, .5);
  for (let i = from; i < to; i++) s += lbRow(i, x, y + 26 + (i - from) * rh, w, rh, cols, gap);
  return s;
}

// what carries the links between the players, and how many of them there are; nothing when playing alone
function lbNet(xe, y, s0 = 12.5) {
  if (LN.lobby?.local) return ''; const kd = LN.lobby?.kind ?? 0, ps = LBP.filter((p, i) => p && !p[10] && i !== LB.me).map(p => p[8]).concat(LBO.map(o => o[2])), rel = ps.filter(v => v >= 200).length, dir = ps.length - rel;
  const t = kd === 1 ? 'Our server  -  ' + (ps.length ? `${ps.length} of ${ps.length} connected` : 'waiting for players') : `P2P (${kd === 2 ? 'Steam' : 'ICE'})  -  ` + (ps.length ? [dir && `${dir} ${kd === 2 ? 'over Steam' : 'direct'}`, rel && `${rel} relayed`].filter(Boolean).join(', ') : 'waiting for players'), w = mw(t, s0, 600);
  return `<g>${title('The links between the players. Ctrl+Shift+F11 opens the network panel')}${lic(kd === 1 ? 'server' : 'net', xe - w - 21, y - 11.5, 14, T.soft, 2.2)}${txt(xe, y, t, { s: s0, w: 600, a: 'end', f: T.soft })}</g>`; }
// Steam: invite a friend from the players' heading or an empty slot's menu
const LBSF = [['Mireille', 1], ['Okonkwo', 1], ['Brynja', 0], ['Ptero', 0], ['tank_kid', 0]], LBNOCP = new Set(['Tuskhorn', 'Petrichor']); // friends, and who plays now; players whose build has no crash protection
function lbSteamBtn(x, y) { const t = lbT(), s0 = t ? 11 : 12.5, w = mw('Invite from Steam', s0, 700) + 20, hh = t ? 44 : 22; LB.anch.steam = [x - 8, y + 18];
  return btn('lb_steam', 'Invite a Steam friend to this game, without having to type its password', `<rect x="${x - 4}" y="${y + 7 - hh / 2}" width="${n(w + 8)}" height="${hh}" fill="transparent"/><g class="ic">${lic('users', x, y, 14, T.glow, 2.4)}${txt(x + 19, y + 12, 'Invite from Steam', { s: s0, w: 700, f: T.glow })}</g>`); }
function lbSteamMenu() { const a = LB.anch[LB.steam]; if (!a) return ''; const t = lbT(), ih = t ? 44 : 30, w = t ? 300 : 260, [x, y, g] = lbPop(a[0], a[1] + 4, w, 44 + LBSF.length * ih);
  return lbCatch() + g + txt(x + 14, y + 24, 'Invite a Steam friend', { s: 14, w: 700, f: T.glow }) + hair(x + 8, y + 34, x + w - 8, y + 34, .4) + LBSF.map(([nm, on], j) => { const yy = y + 38 + j * ih; return btn('lb_sf' + j, '', `<rect x="${x + 6}" y="${yy}" width="${w - 12}" height="${ih}" fill="transparent"/><path class="lit" d="${box(x + 6, yy, w - 12, ih, 4)}" fill="${T.glow}"/>` + txt(x + 16, yy + ih / 2 + 5, on ? nm + '  -  in the game' : nm, { s: 15, w: 600, f: on ? '#8fe06a' : '#eef4f5' })); }).join(''); }
function lbSteamAsk(j) { const nm = LBSF[j][0]; lbSay(LN.lobby?.host && LN.hd.vis === 2 ? `Invited ${nm} over Steam. The invite brings the password along.` : `Invited ${nm} over Steam.`); lbSay(`${nm} needs scfa-re running to accept it: the original game ignores the invite.`); }

// the "name colours" key: a small (i) beside Nickname, opening the legend
function lbLegBtn(x, y) { const t = lbT(), hs = t ? 44 : 22; LB.anch.leg = [x - 8, y + 18];
  return btn('lb_leg', 'What the name colours mean', `<rect x="${x - (hs - 16) / 2}" y="${y + 7 - hs / 2}" width="${hs}" height="${hs}" fill="transparent"/><circle class="rim" cx="${x + 8}" cy="${y + 7}" r="7.500" fill="${LB.leg ? T.glow : '#04080a'}" fill-opacity="${LB.leg ? .4 : .7}" stroke="${T.core}" stroke-opacity=".8"/>` + txt(x + 8, y + 11, 'i', { s: 11, w: 800, a: 'middle', f: T.core })); }
function lbLegend() {
  const a = LB.anch.leg; if (!a) return ''; const rows = ['special', 'host', 'you', 'friend', 'foe', 'ai', 'player'], rh = lbT() ? 30 : 24, w = 500, h = 50 + rows.length * rh + 52;
  const [x, y, g] = lbPop(a[0], a[1] + 6, w, h); let s = lbCatch() + g + txt(x + 14, y + 24, 'Name colours', { s: 14, w: 700, f: T.glow }) + txt(x + w - 14, y + 24, 'first match wins', { s: 11.5, a: 'end', f: T.soft }) + hair(x + 8, y + 34, x + w - 8, y + 34, .4);
  rows.forEach((r, k) => { const yy = y + 56 + k * rh, [ng] = lbNameTxt(x + 14, yy, ['Lyle.N', 'Draiget', 'You', 'Kazbek_77', 'Tuskhorn', 'AI: Rush', 'Petrichor'][k], r === 'friend' ? 'SNF' : '', r, 14, 170); s += ng + txt(x + 196, yy, LBROLE[r][0] + ': ' + LBROLE[r][2], { s: 12.5, f: '#dfe8ea' }); });
  const fy = y + 56 + rows.length * rh;
  return s + txt(x + 14, fy, '[TAG] before a name is the player’s clan. In chat, names take', { s: 12, f: T.soft }) + txt(x + 14, fy + 17, 'the player’s army colour; observers write in grey.', { s: 12, f: T.soft }) + txt(x + 14, fy + 34, 'Closed slots read in crimson, open ones in grey.', { s: 12, f: T.soft });
}

// ---- the map: start places in the player's colour with the team beside, light on the one under the pointer ----
function lbMap(x, y, s0) {
  const id = 'lbm' + (++uid), d = box(x, y, s0, s0, 8), t = lbT(), r = s0 < 320 ? 10 : 12;
  let s = `<path d="${d}" fill="#030506"/><clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})"><image href="${IMG.lobbymap}" x="${x}" y="${y}" width="${s0}" height="${s0}" preserveAspectRatio="none"/><path d="${d}" fill="url(#gloss)" opacity=".18"/></g>` + tube(d, 1.2, .7);
  LBSPOT.forEach(([u, v], i) => { const cx = n(x + u * s0), cy = n(y + v * s0), p = LBP[i], me = i === LB.me, sw = LB.swap === i;
    let g = `<circle cx="${cx}" cy="${cy}" r="${t ? 24 : 17}" fill="transparent"/><circle class="lbhl lbbeacon" cx="${cx}" cy="${cy}" r="${r + 9}" fill="${T.glow}" fill-opacity=".18" stroke="${T.core}" stroke-width="2"/>`;
    if (LB.closed.has(i)) g += `<circle cx="${cx}" cy="${cy}" r="${r}" fill="#04080a" fill-opacity=".8" stroke="${T.dim}"/><path d="M${cx - 5} ${cy - 5}l10 10M${cx + 5} ${cy - 5}l-10 10" stroke="${T.dim}" stroke-width="2"/>`;
    else if (p) { g += `<circle cx="${cx}" cy="${cy}" r="${r + 3}" fill="#000" opacity=".5"/><circle cx="${cx}" cy="${cy}" r="${r}" fill="${p[4]}" stroke="#04080a" stroke-width="2"/><circle class="rim" cx="${cx}" cy="${cy}" r="${r + 2}" fill="none" stroke="${me || sw ? '#fff' : T.core}" stroke-width="${me || sw ? 2.200 : 1.200}" ${sw ? 'stroke-dasharray="4 3"' : ''}/>` +
        txt(cx, cy + 5, i + 1, { s: r > 10 ? 14 : 12, w: 800, a: 'middle', f: '#fff', x: 'style="paint-order:stroke" stroke="#000" stroke-width="2.600"' }) +
        // the team beside it, and a tick once ready
        `<path d="${box(cx + r - 2, cy - r - 9, 14, 14, 2)}" fill="#04080a" fill-opacity=".9" stroke="${T.core}" stroke-opacity=".8"/>` + txt(cx + r + 5, cy - r + 2, p[6], { s: 10, w: 800, a: 'middle', f: T.core }) +
        (LB.ready.has(i) ? `<circle cx="${cx + r}" cy="${cy + r - 1}" r="6" fill="${T.glow}" stroke="#04080a"/><path d="M${cx + r - 3} ${cy + r - 1}l2 2l4 -4.500" fill="none" stroke="#04090b" stroke-width="1.600"/>` : ''); }
    else g += `<circle cx="${cx}" cy="${cy}" r="${r}" fill="#04080a" fill-opacity=".7" stroke="${T.glow}" stroke-dasharray="3 3"/>` + txt(cx, cy + 5, i + 1, { s: 13, w: 700, a: 'middle', f: T.glow });
    const tip = LB.closed.has(i) ? 'Closed' : !p ? 'Free: click to start here' : `${p[0]}, team ${p[6]}` + (LB.host && !me ? (LB.swap == null ? ': click, then another player, to swap them' : ': click to swap with the marked one') : '');
    s += `<g class="lbspot${LB.hot === i ? ' lbhot' : ''}" data-slot="${i}">${btn('lb_s' + i, tip, g)}</g>`; });
  const bs = t ? 44 : 28;
  return s + lbIco('lb_big', x + s0 - bs - 6, y + 6, bs, 'Large map preview', LBI.big);
}
const lbMapButtons = (x, y, w, bh, cols = 1, gap = 10) => LBMB.map((t, i) => hbtn('lb_m' + i, n(x + (i % cols) * (w + gap) / cols), y + Math.floor(i / cols) * (bh + gap), n((w - gap * (cols - 1)) / cols), bh, t, { s: bh < 40 ? 14 : 16, in: bh < 40 ? 4 : 6, c: 7, f: '#eef8fa', dl: i * 22 })).join('');

// ---- chat, observers, options ----
function lbChat(x, y, w, h) {
  const t = lbT(), d = box(x, y, w, h, 8), ih = t ? 44 : 32, lh = t ? 26 : 24;
  let s = `<path d="${d}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".45"/>` + txt(x + 16, y + 26, 'Chat', { s: 17, t: 1, w: 400, f: '#f4fbfc' }) + hair(x + 70, y + 21, x + w - 16, y + 21, .4);
  const iy = y + h - ih - 10, ct = y + 42, chh = iy - 8 - ct, tall = Math.max(chh, LBCHAT.length * lh + 8); let yy = ct + tall - 8 - (LBCHAT.length - 1) * lh, b = '';
  const chars = Math.floor((w - 40) / 7.6);
  for (const [who, tx] of LBCHAT) { const y1 = yy; yy += lh;
    if (who === -1) { b += txt(x + 16, y1, fitText(tx, w - 32, 14), { s: 14, f: T.glow, x: 'font-style="italic"' }); continue; }
    const pl = LBP.find(p => p && p[0] === who), ob = LBO.find(o => o[0] === who), rel = pl ? pl[12] : ob && ob[5], col = pl ? pl[4] : '#aaaaaa', mk = rel === 'friend' || rel === 'foe' ? 18 : 0;
    b += (mk ? lbMark(rel, x + 16, y1 - 5) : '') + txt(x + 16 + mk, y1, who + ':', { s: 14.5, w: 700, f: col }) + txt(x + 24 + mk + who.length * 8.3, y1, fitText(tx, w - 48 - mk - who.length * 8.3, 14.5), { s: 14.5, f: pl ? (rel === 'foe' ? '#b8a9a9' : '#eef4f5') : '#aaaaaa' }); }
  s += sbox('lbchat', x + 4, ct, w - 8, chh, tall, b, { end: 1 });
  s += `<path d="${box(x + 12, iy, w - 24 - ih - 8, ih, 5)}" fill="#04080a" fill-opacity=".8" stroke="${T.glow}" stroke-opacity=".6"/>` + txt(x + 24, iy + ih / 2 + 5, fitText(LB.draft, w - 60 - ih, 15), { s: 15, f: '#f1f6f7' }) + `<rect x="${n(x + 24 + Math.min(LB.draft.length, chars) * 7.25)}" y="${iy + ih / 2 - 9}" width="1.600" height="17" fill="${T.core}"/>`;
  return s + btn('lb_send', 'Send (Enter)', `<path class="rim" d="${box(x + w - 12 - ih, iy, ih, ih, 5)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}"/><path class="lit" d="${box(x + w - 12 - ih, iy, ih, ih, 5)}" fill="${T.glow}"/><g class="ic">${socIc.send(x + w - 12 - ih / 2 - 7, iy + ih / 2 - 8, T.arrow)}</g>`);
}
// the observers, and the host's tools: Go Observer, autobalance, the CPU test, a random map, close empty slots, default options
function lbTools(x, y, w) {
  const t = lbT(), s0 = t ? 44 : 30, gap = 6, tools = [['lb_bal', 'Autobalance: two teams of equal rating', LBI.bal], ['lb_cpu', 'Measure this PC\u2019s sim speed again', LBI.cpu], ['lb_rnd', 'A random map', LBI.dice], ['lb_shut', 'Close the empty slots', LBI.shut], ['lb_def', 'Back to the default (rated) options', LBI.reset]];
  return tools.map(([id, tip, ic], i) => lbIco(id, n(x + w - (tools.length - i) * (s0 + gap) + gap), y, s0, tip, ic)).join('');
}
function lbObservers(x, y, w, h) {
  const t = lbT(), d = box(x, y, w, h, 8), rh = t ? 44 : 34, s0 = t ? 44 : 30;
  let s = `<path d="${d}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".45"/>` + txt(x + 16, y + 26, 'Observers', { s: 17, t: 1, w: 400, f: '#f4fbfc' }) + txt(x + w - 16, y + 26, LBO.length, { s: 15, w: 700, a: 'end', f: T.glow });
  LBO.forEach(([nm, r, ping, cc, clan, rel], i) => { const yy = y + 40 + i * rh + rh / 2, [ng, nw] = lbNameTxt(x + 48, yy + 5, nm, clan, lbRoleOf(nm, rel, -9), 15, w - 190); s += cflag(cc, x + 16, yy - 8) + ng + txt(x + 56 + nw, yy + 5, r, { s: 13, f: T.soft }) + lbPing(x + w - 86, yy + 6, ping); });
  let yy = y + 48 + LBO.length * rh;
  if (h > 300) { s += secHead(x + 16, x + w - 16, yy + 10, 'Mods') + txt(x + 16, yy + 36, 'Advanced Target Priorities', { s: 14.5, w: 700, f: '#eef4f5' }) + txt(x + 16, yy + 56, 'sim mod: every player runs it', { s: 13, f: T.soft });
    s += secHead(x + 16, x + w - 16, yy + 94, 'Unit restrictions') + txt(x + 16, yy + 120, 'No experimentals, no nukes', { s: 14.5, w: 700, f: '#eef4f5' }) + txt(x + 16, yy + 140, '2 build restrictions: see Unit Manager', { s: 13, f: T.soft }); }
  // Go Observer on its own row, the host's tools under it
  const by = y + h - (t ? 56 : 42) - (LB.host ? s0 + 10 : 0);
  s += hbtn('lb_obs', x + 14, by, w - 28, t ? 48 : 36, 'Go Observer', { s: 16, in: 5, c: 8, f: '#eef8fa' });
  return s + (LB.host ? lbTools(x + 14, y + h - s0 - 10, w - 28) : '');
}
function lbOptions(x, y, w, h, cols = 1) {
  const t = lbT(), d = box(x, y, w, h, 8), rows = S.sel.has('lb_hide') ? LBOPT.filter(o => o[2]) : LBOPT, rh = t ? 40 : 24.5, cw = (w - 24 - (cols - 1) * 24) / cols, per = Math.max(1, Math.floor((h - 60) / rh));
  let s = `<path d="${d}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".45"/>` + txt(x + 16, y + 26, 'Game Options', { s: 17, t: 1, w: 400, f: '#f4fbfc' }) + chk('lb_hide', x + w - 220, y + 22, 'Hide default options') + (t ? `<rect x="${x + w - 228}" y="${y + 2}" width="216" height="44" fill="transparent"/>` : '');
  s += hair(x + 12, y + 40, x + w - 12, y + 40, .4);
  const pr = Math.max(per, Math.ceil(rows.length / cols)); let b = '';
  rows.forEach(([k, v, c], i) => { const col = Math.floor(i / pr), r = i % pr, xx = x + 12 + col * (cw + 24), yy = y + 46 + r * rh + rh / 2 + 5;
    b += (c ? `<rect x="${xx - 2}" y="${yy - 15}" width="3" height="19" fill="${T.core}"/>` : '') + txt(xx + 10, yy, k, { s: 14, f: c ? '#eef4f5' : T.soft }) + txt(xx + cw - 6, yy, v, { s: 14, w: 700, a: 'end', f: c ? T.glow : '#dfe8ea' }) + (t ? hair(xx, yy + rh / 2 - 4, xx + cw, yy + rh / 2 - 4, .15) : ''); });
  s += sbox('lbopt', x + 4, y + 43, w - 8, h - 50, pr * rh + 6, b);
  return s;
}
// the status line: who is ready, open slots, observers
function lbStatus() {
  const others = LBP.map((p, i) => [p, i]).filter(([p, i]) => p && !p[10] && p[0] !== LB.hostName), nr = others.filter(([, i]) => LB.ready.has(i)).length, open = LBP.filter((p, i) => !p && !LB.closed.has(i)).length;
  return [nr, others.length, `${nr} of ${others.length} players ready  ·  ${open} open slot${open === 1 ? '' : 's'}  ·  ${LBO.length} observers`];
}
function lbGoButton(x, y, w, h) {
  if (LB.host) return hbtn('lb_go', x, y, w, h, 'Launch Game', { s: h < 48 ? 18 : 20, in: 6, c: 9, f: '#eef8fa' });
  const r = LB.ready.has(LB.me);
  return hbtn('lb_ready', x, y, w, h, r ? 'Ready  ✓' : 'Ready', { s: h < 48 ? 18 : 20, in: 6, c: 9, f: r ? '#fff' : '#eef8fa', glass: r });
}

// ---- the five layouts ----
const lbFrame = (W, H, m, nt) => `<image href="${IMG.world_blur}" width="${W}" height="${H}" preserveAspectRatio="xMidYMid slice"/><rect width="${W}" height="${H}" fill="#020507" opacity=".55"/>` + holoWin(m, m, W - 2 * m, H - 2 * m, nt, true);
let LBTITLE = '4v4 Seton’s, 1200+ please', LBSUB = 'Rules: no early air snipes  ·  FAF  ·  Rated  ·  Game quality 84.21 %';
function lbBar(x, y, w, h, exit = true) {
  const [nr, np, line] = lbStatus(), cx = x + w / 2, gw = Math.min(300, w * .26);
  let s = exit ? hbtn('lb_exit', x, y, Math.min(200, w * .16), h, 'Exit', { s: h < 48 ? 17 : 19, in: 6, c: 9, f: '#ffd2cb', rim: '#ff5a4a' }) : '';
  if (exit) s += hbtn('lb_ln', x + Math.min(200, w * .16) + 12, y, 190, h, 'Launcher', { s: h < 48 ? 17 : 19, in: 6, c: 9, f: '#d8f4ff' }); // the lobby stays open
  s += txt(cx, y + h / 2 - 2, line, { s: h < 48 ? 14 : 16, w: 700, a: 'middle', f: nr === np ? '#d8f4d0' : '#ffd98a' }) + txt(cx, y + h / 2 + 18, LB.host ? (nr === np ? 'Everyone is ready.' : 'Launch Game starts the match when every player has ticked Ready.') : LB.ready.has(LB.me) ? 'Your colour, faction and team are locked while you are ready.' : 'Tick Ready when your settings are right.', { s: 13, a: 'middle', f: T.soft });
  return s + lbGoButton(x + w - gw, y, gw, h);
}
function lobbyFull(W, H) {
  const X = WM, Y = WM, cx = W / 2, L = X + 44, PW = 1190, RX = W - L, bot = H - Y - 104;
  let s = lbFrame(W, H, WM, 330) + holoTitle(cx, Y + 50, 1100, LBTITLE, 30) + txt(cx, Y + 82, LBSUB, { s: 15, a: 'middle', f: T.soft }) + lbIco('lb_set', W - X - 84, Y + 34, 32, 'Lobby settings: background, chat size', LBI.gear) + lbNet(W - X - 98, Y + 55);
  s += lbSlots(L, Y + 108, PW, 'full');
  const py = Y + 108 + 26 + 8 * 44 + 14, ph = bot - py;
  s += lbChat(L - 8, py, 850, ph) + lbObservers(L + 858, py, PW - 842, ph);
  const mx = RX - 600, ms = 380, fx0 = mx + ms + 18;
  s += lbMap(mx, Y + 110, ms) + txt(fx0, Y + 132, 'Seton’s Clutch', { s: 19, t: 1, w: 400, f: '#f4fbfc' }) + txt(fx0, Y + 156, '20 x 20 km  ·  8 players  ·  v4', { s: 13.5, f: T.soft }) + lbMapButtons(fx0, Y + 176, RX - fx0, 50, 1, 12);
  s += lbOptions(mx, Y + 110 + ms + 16, 600, bot - (Y + 110 + ms + 16));
  return s + lbBar(L - 8, H - Y - 82, W - 2 * L + 16, 52);
}
// small windows: the same places, tighter; Games goes into the rating's explanation, ping keeps its bars
function lobbyCompact(W, H) {
  const m = WM, L = 38, rw = 408, rx = W - 32 - rw, lw = rx - 22 - L, cx = W / 2;
  let s = lbFrame(W, H, m, 220) + holoTitle(cx, 46, Math.min(620, W - 300), LBTITLE, 24) + txt(cx, 68, LBSUB, { s: 13, a: 'middle', f: T.soft }) + lbIco('lb_set', W - 32 - 30, 28, 30, 'Lobby settings', LBI.gear) + lbNet(W - 32 - 42, 48);
  s += lbSlots(L, 80, lw, 'compact');
  const py = 80 + 26 + 8 * 34 + 10, ph = H - 80 - py, chw = Math.round(lw * .6);
  s += lbChat(L - 8, py, chw, ph) + lbObservers(L - 8 + chw + 10, py, lw + 16 - chw - 10, ph);
  const ms = 262; s += lbMap(rx, 84, ms) + lbMapButtons(rx + ms + 12, 84, rw - ms - 12, 34, 1, 9);
  s += lbOptions(rx, 84 + ms + 12, rw, H - 80 - (84 + ms + 12));
  return s + lbBar(L - 8, H - 68, W - 2 * L + 16, 44);
}
// touch tablet: slots and chat on the left, the map / options / observers as tabs on the right
function lobbyTablet(W, H) {
  const m = WM, L = 40, lw = 758, rx = L + lw + 30, rw = W - 34 - rx, cx = W / 2, t0 = 96;
  let s = lbFrame(W, H, m, 230) + holoTitle(cx, 50, 660, LBTITLE, 26) + txt(cx, 76, LBSUB, { s: 13.5, a: 'middle', f: T.soft }) + lbIco('lb_set', W - 34 - 44, 24, 44, 'Lobby settings', LBI.gear) + lbNet(W - 34 - 56, 51);
  s += lbSlots(L, t0, lw, 'tablet');
  const py = t0 + 26 + 8 * 52 + 10; s += lbChat(L - 8, py, lw + 16, H - 84 - py);
  s += chips('lb_rt', rx, t0, rw, 44, ['Map', 'Options', 'Observers'], LB.rtab, 15);
  const cy0 = t0 + 56, ch = H - 84 - cy0;
  if (LB.rtab === 0) { const ms = Math.min(rw, ch - 3 * 54 + 8 - 8); s += lbMap(rx + (rw - ms) / 2, cy0, ms) + lbMapButtons(rx, cy0 + ms + 12, rw, 44, 2, 10); }
  else if (LB.rtab === 1) s += lbOptions(rx, cy0, rw, ch);
  else s += lbObservers(rx, cy0, rw, ch);
  return s + lbBar(L - 8, H - 72, W - 2 * L + 16, 52);
}
// touch phone, landscape: a rail of four tabs (players, map, options, chat), the slots in two columns of four
const LBTABS = [['Players', '<circle cx="6" cy="5" r="3"/><circle cx="13" cy="6" r="2.500"/><path d="M1 16c0-4 2.500-6 5-6s5 2 5 6M11 11c1-1 4-1 5.500 1.500V16"/>'], ['Map', '<path d="M1 3l5-2 6 2 5-2v14l-5 2-6-2-5 2z"/><path d="M6 1v14M12 3v14"/>'], ['Options', '<path d="M2 4h14M2 9h14M2 14h14"/><circle cx="6" cy="4" r="2" fill="currentColor"/><circle cx="12" cy="9" r="2" fill="currentColor"/><circle cx="8" cy="14" r="2" fill="currentColor"/>'], ['Chat', '<path d="M2 3h14v9H8l-4 4v-4H2z"/>']];
function lobbyPhone(W, H) {
  const m = WM, rail = 96, cx0 = 26 + rail + 12, cw = W - 26 - cx0, cy0 = 72, ch = H - 78 - cy0;
  let s = lbFrame(W, H, m, 150);
  // top: leave, the game's title and line, settings
  s += lbIco('lb_exit', 22, 18, 44, 'Leave the lobby', LBI.exit) + txt(78, 38, fitText(LBTITLE, W - 260, 19), { s: 19, t: 1, w: 400, f: '#f4fbfc' }) + txt(78, 57, 'Seton’s Clutch  ·  FAF  ·  Rated  ·  Q 84 %', { s: 12.5, f: T.soft }) + lbIco('lb_ln', W - 22 - 44 - 54, 18, 44, 'Browse the launcher; you keep your place here', LBI.home) + lbIco('lb_set', W - 22 - 44, 18, 44, 'Lobby settings', LBI.gear);
  // the rail
  LBTABS.forEach(([t, ic], i) => { const y = cy0 + i * 70, on = LB.tab === i, d = box(26, y, rail, 62, 6);
    s += btn('lb_tab' + i, t, `<path class="rim" d="${d}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .22 : .55}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .95 : .5}"/><path class="lit" d="${d}" fill="${T.glow}"/>` + (on ? `<rect x="26" y="${y + 10}" width="3" height="42" fill="${T.core}"/>` : '') +
      `<g class="ic" transform="translate(${26 + rail / 2 - 13} ${y + 8}) scale(1.45)" fill="none" stroke="${on ? T.core : T.arrow}" stroke-width="1.400" color="${on ? T.core : T.arrow}" stroke-linejoin="round">${ic}</g>` + txt(26 + rail / 2, y + 54, t, { s: 12.5, w: 700, a: 'middle', f: on ? '#fff' : T.text }) +
      (i === 3 ? `<circle cx="${26 + rail - 14}" cy="${y + 13}" r="9" fill="${T.glow}"/>${txt(26 + rail - 14, y + 17.5, 2, { s: 12, w: 800, a: 'middle', f: '#04090b' })}` : '')); });
  if (LB.tab === 0) { const colw = (cw - 24) / 2; s += lbSlots(cx0 + 8, cy0, colw - 8, 'phone', 0, 4) + lbSlots(cx0 + colw + 24, cy0, colw - 8, 'phone', 4, 8);
    const oy = cy0 + 26 + 4 * 56 + 8; s += `<path d="${box(cx0, oy, cw, ch - (oy - cy0), 6)}" fill="#04080a" fill-opacity=".5" stroke="${T.dim}" stroke-opacity=".4"/>` + txt(cx0 + 14, oy + 30, 'Observers', { s: 14, w: 700, f: T.glow }) +
      LBO.map(([nm, r, , cc, clan, rel], i) => cflag(cc, cx0 + 104 + i * 190, oy + 18) + lbNameTxt(cx0 + 134 + i * 190, oy + 31, nm, clan, lbRoleOf(nm, rel, -9), 14, 150)[0]).join('') + hbtn('lb_obs', cx0 + cw - 190, oy + 12, 180, 44, 'Go Observer', { s: 15, in: 5, c: 7, f: '#eef8fa' }) + (LB.host ? lbTools(cx0 + cw - 200 - 250, oy + 12, 244) : ''); }
  else if (LB.tab === 1) { const ms = ch; s += lbMap(cx0, cy0, ms); const bx = cx0 + ms + 16, bw = cw - ms - 16;
    s += txt(bx, cy0 + 22, 'Seton’s Clutch', { s: 18, t: 1, w: 400, f: '#f4fbfc' }) + txt(bx, cy0 + 44, '20 x 20 km  ·  8 players. Tap a free start place to', { s: 13, f: T.soft }) + txt(bx, cy0 + 62, 'take it; as host, tap two players to swap them.', { s: 13, f: T.soft });
    s += lbMapButtons(bx, cy0 + 82, bw, 44, 2, 10) + (LB.host ? lbTools(bx, cy0 + ch - 44, bw) : ''); }
  else if (LB.tab === 2) s += lbOptions(cx0, cy0, cw, ch, 3);
  else s += lbChat(cx0, cy0, cw, ch);
  // the bottom: the status, Ready or Launch
  const [nr, np, line] = lbStatus(), by = H - 70;
  s += txt(cx0, by + 22, line, { s: 14, w: 700, f: nr === np ? '#d8f4d0' : '#ffd98a' }) + txt(cx0, by + 42, LB.host ? 'Launch starts the match when every player is ready.' : 'Tap Ready when your settings are right.', { s: 12.5, f: T.soft });
  return s + lbGoButton(W - 26 - 240, by, 240, 52);
}
// ---- what opens over the lobby: the slot menu, the colour choice, an explanation ----
function lbMenuItems(i) {
  const p = LBP[i], H = LB.host, it = [];
  if (LB.closed.has(i)) { if (H) it.push(['Open', 'open']); }
  else if (!p) { it.push(['Occupy', 'occupy']); if (H) { it.push(['Close', 'close'], ['-'], ...LBAI.map(a => ['Add ' + a, 'ai:' + a])); } if (!LN.lobby?.local) it.push(['-'], ['Invite a Steam friend...', 'steam', 2]); }
  else if (i === LB.me) it.push(['Go Observer', 'obs']);
  else { if (!p[10]) it.push(['Private Message', 'pm']); if (H) { if (!p[10]) it.push(['Move Player to Observer', 'toobs']); it.push([p[10] ? 'Remove AI' : 'Kick Player', 'kick', 1], ['move']); } }
  return it;
}
const lbCatch = () => { const { W, H } = lbL(); return `<g class="b" data-id="lb_x" style="cursor:default"><rect width="${W}" height="${H}" fill="#000" opacity=".001"/></g>`; };
function lbPop(x, y, w, h) { const { W, H } = lbL(); x = Math.min(x, W - w - 14); if (y + h > H - 10) y = Math.max(10, y - h - 40); const d = box(x, y, w, h, 7); return [x, y, glass(d, { a: .96 }) + `${coat(d, .6)}` + tube(d, 1.1, .85)]; }
function lbMenu(i) {
  const a = LB.anch['n' + i]; if (!a) return '';
  const t = lbT(), ih = t ? 44 : 30, w = t ? 300 : 260, it = LB.items = lbMenuItems(i), others = [...Array(8).keys()].filter(k => k !== i);
  const hh = it.reduce((s2, e) => s2 + (e[0] === '-' ? 9 : e[0] === 'move' ? 22 + (t ? 2 : 1) * (ih + 6) : ih), 0) + 42, vh = Math.min(hh, lbL().H - 20);
  const [x, y, g] = lbPop(a[0], a[1] + 4, w, vh); let s = lbCatch() + g + txt(x + 14, y + 24, LBP[i] ? LBP[i][0] : `Slot ${i + 1}`, { s: 14, w: 700, f: T.glow }) + txt(x + w - 14, y + 24, `slot ${i + 1}`, { s: 12, a: 'end', f: T.soft }) + hair(x + 8, y + 34, x + w - 8, y + 34, .4);
  let yy = y + 38; const s0 = s; s = '';
  it.forEach(([label, act, red], j) => {
    if (label === '-') { s += hair(x + 12, yy + 4, x + w - 12, yy + 4, .3); yy += 9; return; }
    if (label === 'move') { s += txt(x + 14, yy + 15, 'Move Player to slot', { s: 12.5, f: T.soft }); yy += 22; const per = t ? 4 : 7, cwid = (w - 28 - (per - 1) * 6) / per;
      others.forEach((k, q) => { const bx = n(x + 14 + (q % per) * (cwid + 6)), by = yy + Math.floor(q / per) * (ih + 6), d = box(bx, by, n(cwid), ih, 4);
        s += btn('lb_mv' + k, LBP[k] ? `Swap with ${LBP[k][0]}` : `Move to the free slot ${k + 1}`, `<path class="rim" d="${d}" fill="${LBP[k] ? LBP[k][4] : '#04080a'}" fill-opacity="${LBP[k] ? .3 : .6}" stroke="${T.dim}"/><path class="lit" d="${d}" fill="${T.glow}"/>` + txt(n(bx + cwid / 2), by + ih / 2 + 5, k + 1, { s: 14, w: 700, a: 'middle', f: '#fff' })); });
      yy += (t ? 2 : 1) * (ih + 6); return; }
    s += btn('lb_mi' + j, '', `<rect x="${x + 6}" y="${yy}" width="${w - 12}" height="${ih}" fill="transparent"/><path class="lit" d="${box(x + 6, yy, w - 12, ih, 4)}" fill="${red === 1 ? '#ff5a4a' : T.glow}"/>` + txt(x + 16, yy + ih / 2 + 5, label, { s: 15, w: 600, f: red === 2 ? '#8fe06a' : red ? '#ff9a8c' : '#eef4f5' }));
    yy += ih; });
  return s0 + (hh > vh ? sbox('lbmenu', x + 2, y + 36, w - 6, vh - 42, hh - 40, s) : s);
}
function lbPick(i) {
  const p = LBP[i]; if (!p) return '';
  const t = lbT(), sz = t ? 44 : 28, gap = 6, w = Math.max(230, 4 * sz + 3 * gap + 28), h = 4 * sz + 3 * gap + 50, an = LB.cpos || [100, 100];
  const [x, y, g] = lbPop(an[0], an[1] + 4, w, h), taken = new Set(LBP.filter((q, k) => q && k !== i).map(q => q[4]));
  let s = lbCatch() + g + txt(x + 14, y + 24, 'Colour', { s: 14, w: 700, f: T.glow }) + txt(x + w - 14, y + 24, 'taken ones are crossed', { s: 11.5, a: 'end', f: T.soft });
  LBCOL.forEach((c, k) => { const bx = x + 14 + (k % 4) * (sz + gap), by = y + 36 + Math.floor(k / 4) * (sz + gap), cur = c === p[4], tk = taken.has(c), d = box(bx, by, sz, sz, 4);
    const sw = `<path d="${d}" fill="${c}" opacity="${tk ? .35 : 1}"/><path class="rim" d="${d}" fill="none" stroke="${cur ? '#fff' : '#000'}" stroke-width="${cur ? 2.400 : 1}"/>` + (tk ? `<path d="M${bx + 4} ${by + sz - 4}L${bx + sz - 4} ${by + 4}" stroke="#04080a" stroke-width="2"/>` : '');
    s += tk ? `<g>${title('Taken')}${sw}</g>` : btn('lb_cc' + k, cur ? 'Your colour' : '', sw); });
  return s;
}
// Sim speed (issue #779), as the lobby shows it (simspeed.lua): each player's measured PC run through the recorded test
// games closest to this one. The slot shows the speed, or the range it can drop through ("-1..+0"), a bar of how many
// of those games hold +0 (full: all), coloured good, warn (under a third slow down) or bad; "..." while this PC
// measures, "?" without a measurement. The tip is the real one's text; a click on your own measures again. Made up.
const LBREF = 10; // reference games
const LBSS = { Draiget: { speed: 0, lowest: 0, share: 0, throughput: .99, p99: 71 }, Kazbek_77: { speed: 0, lowest: 0, share: 0, throughput: .98, p99: 84, beyond: 1 },
  Sorvel: { speed: 0, lowest: -1, share: 0, throughput: .97, p99: 93 }, Tuskhorn: { speed: 0, lowest: -1, share: .2, below: .03, slowAt: .85, from: 41, to: 46, throughput: .96, p99: 104 },
  'Ivar Mak': { speed: 0, lowest: 0, share: 0, throughput: .99, p99: 74 }, Petrichor: { speed: -1, lowest: -2, share: .7, below: .62, slowAt: .45, from: 17, to: 41, throughput: .81, p99: 151 } };
const lbSS = p => LB.meas && LB.me >= 0 && LBP[LB.me] === p ? { meas: 1 } : LBSS[p[0]] ? { known: 1, ...LBSS[p[0]] } : { known: 0 };
const lbSgn = v => v >= 0 ? '+' + v : String(v);
const lbSSShort = e => e.meas ? '...' : !e.known ? '?' : e.lowest != null && e.lowest < e.speed ? lbSgn(e.lowest) + '..' + lbSgn(e.speed) : lbSgn(e.speed);
const lbSSSev = e => e.meas || !e.known ? 'muted' : e.speed < 0 ? 'bad' : e.share <= 0 ? 'good' : e.share < 1 / 3 ? 'warn' : 'bad';
const lbSSCol = e => ({ good: '#8fe06a', warn: '#ffc04a', bad: '#ff5a4a', muted: T.soft })[lbSSSev(e)];
// the game runs at its slowest player's speed; players without a measurement are left out and counted
function lbSSGame() {
  const es = LBP.filter(p => p && !p[10]).map(lbSS), k = es.filter(e => e.known); if (!k.length) return { known: 0 };
  const g = k.reduce((a, e) => e.speed < a.speed || (e.speed === a.speed && (e.lowest < a.lowest || (e.lowest === a.lowest && e.share > a.share))) ? e : a);
  return { ...g, missing: es.filter(e => !e.known && !e.meas).length, nk: k.length };
}
function lbSSDescribe(e) {
  if (e.meas) return [`Measuring this PC\u2019s sim speed (${LB.meas}). The lobby stays usable.`];
  if (!e.known) return ['No sim-speed measurement from this player yet. Players on an older build or the FAF client send none.'];
  const c = LBREF, slowed = Math.round(e.share * c), L = [];
  if (!slowed) L.push(e.lowest < e.speed ? `Estimate: ${lbSgn(e.speed)}, at times down to ${lbSgn(e.lowest)}.` : `Estimate: ${lbSgn(e.speed)} for the whole game.`,
    `Chance of dropping below +0: under 1 in ${c}, from the ${c} recorded test games closest to this one run at this speed.`);
  else { const when = (e.slowAt < 1 / 3 ? 'early in the game' : e.slowAt < 2 / 3 ? 'in the middle of the game' : 'late in the game') + (e.from >= 0 ? (e.to - e.from >= 1 ? ` (minute ${Math.floor(e.from)} to ${Math.ceil(e.to)})` : ` (around minute ${Math.round(e.from)})`) : '');
    L.push(`Estimate: ${lbSgn(e.speed)}, dropping as low as ${lbSgn(e.lowest ?? e.speed)} ${when}; below +0 for about ${Math.round(100 * (e.below || 0))}% of the game.`,
      `Chance of dropping below +0: ${slowed} in ${c}, from the ${c} recorded test games closest to this one run at this speed.`); }
  L.push(`About ${e.throughput.toFixed(2)} game minutes per real minute; the slowest 1 in 100 sim ticks takes about ${Math.round(e.p99)} ms (100 ms at +0).`);
  if (e.beyond) L.push('Some of those games have more units than the measurement reached: less certain.');
  if (e.missing > 0) L.push(`Leaves out ${e.missing} ${e.missing === 1 ? 'player' : 'players'} without a measurement, who may be slower.`);
  return L;
}
function lbWrap(s, k) { const o = []; let l = ''; for (const w of s.split(' ')) { if (l && (l + ' ' + w).length > k) { o.push(l); l = w; } else l = l ? l + ' ' + w : w; } return o.concat(l); }
function lbSSTip(p) {
  const e = lbSS(p), g = lbSSGame(), me = LB.me >= 0 && LBP[LB.me] === p; let L = lbSSDescribe(e);
  if (g.known && !e.meas && (g.nk > 1 || g.missing > 0)) L = L.concat(['', 'The whole game runs at its slowest player\u2019s speed:'], lbSSDescribe(g));
  if (e.known && !e.meas) L = L.concat(['', 'An estimate from a model, not a measurement of this game: the lobby runs each PC\u2019s measured sim speed through recorded test games of similar map size and player count. It can be off by a speed step or more: in two games played on a test PC, sim ticks took 20 to 27% longer than estimated. After each longer game (about 8 minutes with 100 or more units), the lobby corrects this PC\u2019s estimate.']);
  if (me && !e.meas) L = L.concat(['', 'Click to measure this PC again (20 to 60 seconds, in the background).']);
  return L.flatMap(l => l ? lbWrap(l, 52) : ['']);
}
function lbMeasure() { // the probe runs in the background; here it counts up in a few seconds
  if (LB.meas) return; const steps = ['starting', '20 %', '45 %', '70 %', '95 %'];
  steps.forEach((t, j) => setTimeout(() => { LB.meas = t; if (V.scr === 'lobby') render(); }, j * 700));
  setTimeout(() => { LB.meas = 0; if (V.scr === 'lobby') render(); }, steps.length * 700);
}
function lbTipBox(k) {
  const i = +k.slice(1), p = LBP[i], a = LB.anch[k]; if (!p || !a) return '';
  const T3 = { r: ['Rating', [`${p[0]}’s TrueSkill Rating is ${p[2] + 3 * p[9]} +/- ${3 * p[9]}`, `Shown: ${p[2]}  ·  ${p[3]} rated games`]], g: ['Games', [`${p[3]} rated games played`]], c: ['Country', [CNAME[p[1]] || p[1]]],
    u: ['Sim speed', lbSSTip(p)], p: ['Ping', [`${p[8]} ms between ${p[0]} and you${LN.lobby?.kind === 2 ? ', through Steam' : ''}`, `Sim speed ${lbSSShort(lbSS(p))}`]] }[k[0]];
  if (!T3) return ''; const w = Math.max(...[T3[0], ...T3[1]].map(l => l.length)) * 7.4 + 10, { W, H } = lbL(), h = 29 + T3[1].length * 18;
  return tipBox(Math.min(a[0], W - w - 16), Math.max(8, Math.min(a[1] + 6, H - h - 10)), w, T3[0], T3[1]);
}
function lobby() {
  LB.anch = {}; delete SB.lbmenu; const { W, H } = lbL();
  let s = LB.lay === 'full' ? lobbyFull(W, H) : LB.lay === 'tablet' ? lobbyTablet(W, H) : LB.lay === 'phone' ? lobbyPhone(W, H) : lobbyCompact(W, H);
  if (LB.leg) s += lbLegend(); if (LB.steam) s += lbSteamMenu();
  if (LB.menu != null) s += lbMenu(LB.menu);
  if (LB.pick != null) { LB.cpos = LB.anch['col' + LB.pick] || LB.anch['n' + LB.pick]; s += lbPick(LB.pick); }
  return s + `<g id="lbtip" pointer-events="none">${LB.tip ? lbTipBox(LB.tip) : ''}</g>`;
}

// ---- what the pointer and clicks do ----
function lbHot(i) { if (i === LB.hot) return; LB.hot = i; document.querySelectorAll('#stage .lbhot').forEach(e => e.classList.remove('lbhot')); if (i != null) document.querySelectorAll(`#stage [data-slot="${i}"]`).forEach(e => e.classList.add('lbhot')); }
function lbTipShow(k) { const g = document.querySelector('#lbtip'); if (!g || k === LB.tip) return; LB.tip = k; g.innerHTML = k ? lbTipBox(k) : ''; }
{ const st = document.querySelector('#stage');
  st.addEventListener('pointerover', e => { if (V.scr !== 'lobby') return; const sl = e.target.closest?.('[data-slot]'); lbHot(sl ? +sl.dataset.slot : null); const tp = e.target.closest?.('[data-tip]'); lbTipShow(tp ? tp.dataset.tip : null); });
  st.addEventListener('dblclick', e => { if (V.scr !== 'lobby') return; const o = e.target.closest?.('[data-open]'); if (o) { lbTake(+o.dataset.open); render(); } });
  const css = document.createElement('style');
  css.textContent = '.lbhl{opacity:0;transition:opacity .12s}.lbhot .lbhl{opacity:1}.lbhot .lbbeacon{animation:lbb 1.1s ease-out infinite;transform-box:fill-box;transform-origin:center}@keyframes lbb{from{transform:scale(.7);opacity:1}to{transform:scale(1.45);opacity:0}}@media(prefers-reduced-motion:reduce){.lbhot .lbbeacon{animation:none}}';
  document.head.appendChild(css); }
const lbSay = t => LBCHAT.push([-1, t]);
function lbTake(k) { const me = LB.me; if (me < 0 || LBP[k] || LB.closed.has(k)) return; LBP[k] = LBP[me]; LBP[me] = null; if (LB.ready.delete(me)) LB.ready.add(k); LB.me = k; lbSay(`${LBP[k][0]} moved to slot ${k + 1}.`); }
function lbSwap(a, b) { if (a === b) return; [LBP[a], LBP[b]] = [LBP[b], LBP[a]]; const ra = LB.ready.has(a), rb = LB.ready.has(b); LB.ready.delete(a); LB.ready.delete(b); if (ra) LB.ready.add(b); if (rb) LB.ready.add(a); if (LB.me === a) LB.me = b; else if (LB.me === b) LB.me = a; lbSay(`Slots ${a + 1} and ${b + 1} swapped.`); }
function lbAct(i, a) {
  const p = LBP[i];
  if (a === 'occupy') lbTake(i); else if (a === 'close') LB.closed.add(i); else if (a === 'open') LB.closed.delete(i);
  else if (/^ai:/.test(a)) { const free = LBCOL.find(c => !LBP.some(q => q && q[4] === c)); LBP[i] = [a.slice(3), '', 0, 0, free, 'random', i % 2 ? 2 : 1, 0, 0, 0, 1]; }
  else if (a === 'kick') { lbSay(`${p[0]} ${p[10] ? 'was removed' : 'was kicked'}.`); LBP[i] = null; LB.ready.delete(i); }
  else if (a === 'toobs' || a === 'obs') { LBO.push([p[0], p[2], p[8] || 40, p[1]]); lbSay(`${p[0]} moved to the observers.`); LBP[i] = null; LB.ready.delete(i); if (a === 'obs') LB.me = -1; }
  else if (a === 'steam') LB.steam = 'n' + i;
  else if (a === 'pm') LB.draft = `/w ${p[0]} `;
}
function lobbyClick(id) {
  const k = +id.replace(/\D/g, '');
  if (id === 'lb_x') { LB.menu = LB.pick = LB.steam = null; LB.leg = false; }
  else if (id === 'lb_steam') { LB.steam = LB.steam ? null : 'steam'; LB.menu = LB.pick = null; LB.leg = false; } else if (/^lb_sf\d/.test(id)) { LB.steam = null; lbSteamAsk(k); }
  else if (id === 'lb_leg') { LB.leg = !LB.leg; LB.menu = LB.pick = null; }
  else if (/^lb_n/.test(id)) { SBS.lbmenu = 0; LB.menu = LB.menu === k ? null : k; LB.pick = null; }
  else if (/^lb_mi/.test(id)) { const m = LB.menu; LB.menu = null; lbAct(m, LB.items[k][1]); }
  else if (/^lb_mv/.test(id)) { const m = LB.menu; LB.menu = null; if (LBP[k]) lbSwap(m, k); else { LBP[k] = LBP[m]; LBP[m] = null; if (LB.me === m) LB.me = k; lbSay(`${LBP[k][0]} moved to slot ${k + 1}.`); } }
  else if (/^lb_cc/.test(id)) { if (LBP[LB.pick]) LBP[LB.pick][4] = LBCOL[k]; LB.pick = null; }
  else if (/^lb_c\d/.test(id)) { LB.pick = LB.pick === k ? null : k; LB.menu = null; }
  else if (/^lb_k/.test(id)) { if (LB.swap == null) LB.swap = k; else { lbSwap(LB.swap, k); LB.swap = null; } }
  else if (/^lb_s\d/.test(id)) { if (!LBP[k]) lbTake(k); else if (LB.host && k !== LB.me) { if (LB.swap == null) LB.swap = k; else { lbSwap(LB.swap, k); LB.swap = null; } } }
  else if (/^lb_r\d/.test(id) || id === 'lb_ready') { const i = LB.me; if (i >= 0) LB.ready.has(i) ? LB.ready.delete(i) : LB.ready.add(i); }
  else if (/^lb_tab/.test(id)) LB.tab = k; else if (/^lb_rt/.test(id)) LB.rtab = k;
  else if (id === 'lb_ms' || id === 'lb_cpu') lbMeasure();
  else if (id === 'lb_hide') S.sel.has(id) ? S.sel.delete(id) : S.sel.add(id);
  else if (id === 'lb_ln') { go('launcher'); return true; }
  else if (id === 'lb_exit' && LN.lobby) { LN.lobby = null; go('launcher'); return true; }
  else if (id === 'lb_exit' || id === 'lb_go') { if (id === 'lb_go') LN.lobby = null; go('hud'); return true; }
  else return false;
  LB.tip = null; render(); return true;
}
// Words of the address: s720 s768 tablet phone (layout), guest (as a player, not the host), observer, empty (a new room), hot<n> (pointer on slot n), menu<n>,
// pick<n> (colour choice), swap<n>, tip<key> (r rating, g games, c country, u cpu, p ping + slot), tab<n> (phone), rt<n> (tablet), bare,
// steam (the friends' list), viasteam (a room linked over Steam)
function lbHash(r) {
  for (const l of ['s720', 's768', 'tablet', 'phone']) if (r.includes(l)) LB.lay = l;
  if (r.includes('guest')) { LB.host = false; LB.me = 2; LB.ready.delete(2); }
  if (r.includes('observer')) { LB.host = false; LB.hostName = 'Kazbek_77'; lbAct(0, 'obs'); }
  if (r.includes('empty')) enterRoom(true, { empty: 1 });
  if (r.includes('rdy')) LB.ready.add(LB.me);
  LB.leg = r.includes('legend'); LB.steam = r.includes('steam') ? 'steam' : null; if (r.includes('viasteam')) LN.lobby = { t: LBTITLE, m: 'scmp_009', kind: 2, seats: 8, host: LB.host, joined: [], ready: 0, q: [] };
  const num = pre => { const q = r.find(q => new RegExp(`^${pre}\\d+$`).test(q)); return q ? +q.slice(pre.length) : null; };
  LB.hot = num('hot'); LB.menu = num('menu'); LB.pick = num('pick'); LB.swap = num('swap'); LB.tab = num('tab') ?? 0; LB.rtab = num('rt') ?? 0;
  const tq = r.find(q => /^tip[rgcup]\d$/.test(q)); if (tq) LB.tip = tq.slice(3);
  if (r.includes('meas')) LB.meas = '45 %';
}
