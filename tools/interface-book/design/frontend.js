// ---- Front-end menus: co-op mission select and skirmish setup. ----
// The original side for views with no capture: the backdrop and a line saying what it would show.


// A map with its start places: [u, v, colour or null for open, slot label, me]. Shared by the lobby and skirmish.
function mapPrev(x, y, s0, spots, idp) {
  const id = 'mp' + (++uid), d = box(x, y, s0, s0, 8);
  let s = `<path d="${d}" fill="#030506"/><clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})"><image href="${IMG.lobbymap}" x="${x}" y="${y}" width="${s0}" height="${s0}" preserveAspectRatio="none"/><path d="${d}" fill="url(#gloss)" opacity=".18"/></g>` + tube(d, 1.2, .7);
  spots.forEach(([u, v, c, lab, me, tip], i) => { const cx = n(x + u * s0), cy = n(y + v * s0);
    s += btn(idp + i, tip, c ? `<circle cx="${cx}" cy="${cy}" r="15" fill="#000" opacity=".5"/><circle cx="${cx}" cy="${cy}" r="12" fill="${c}" stroke="#04080a" stroke-width="2"/><circle class="rim" cx="${cx}" cy="${cy}" r="14" fill="none" stroke="${me ? '#fff' : T.core}" stroke-width="${me ? 2 : 1.2}"/>` + txt(cx, cy + 5, lab, { s: 14, w: 800, a: 'middle', f: '#fff', x: 'style="paint-order:stroke" stroke="#000" stroke-width="2.600"' })
      : `<circle cx="${cx}" cy="${cy}" r="12" fill="#04080a" fill-opacity=".7" stroke="${T.glow}" stroke-dasharray="3 3"/>` + txt(cx, cy + 5, lab, { s: 14, w: 700, a: 'middle', f: T.glow })); });
  return s;
}
// a row of choices, one lit (chips, as the chat filters)
function chips(idp, x, y, w, h, items, on, s = 14) {
  const g = 8, cw = (w - g * (items.length - 1)) / items.length;
  return items.map((t, i) => { const lit = i === on, cx = n(x + i * (cw + g));
    return btn(idp + i, '', `<path class="rim" d="${box(cx, y, n(cw), h, 5)}" fill="${lit ? T.glow : '#04080a'}" fill-opacity="${lit ? .24 : .55}" stroke="${lit ? T.core : T.dim}" stroke-opacity="${lit ? .95 : .6}"/><path class="lit" d="${box(cx, y, n(cw), h, 5)}" fill="${T.glow}"/>` + (typeof t === 'string' ? txt(n(cx + cw / 2), y + h / 2 + s * .36, t, { s, w: 700, a: 'middle', f: lit ? '#fff' : T.text }) : t(cx, cw, lit))); }).join('');
}
const panelBox = (x, y, w, h, t) => `<path d="${box(x, y, w, h, 8)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".45"/>` + (t ? txt(x + 16, y + 28, t, { s: 17, t: 1, w: 400, f: '#f4fbfc' }) + hair(x + 22 + t.length * 10.5, y + 23, x + w - 16, y + 23, .4) : '');
const feFrame = (title, sub) => { const X = WM, Y = WM, W = 1920 - 2 * WM, H = 1080 - 2 * WM, cx = X + W / 2;
  return `<image href="${IMG.world_blur}" width="1920" height="1080"/>` + dimWorld(.55) + holoWin(X, Y, W, H, 330, true) + holoTitle(cx, Y + 50, 1100, title, 30) + txt(cx, Y + 82, sub, { s: 15, a: 'middle', f: T.soft }); };

// Forged Alliance's six operations: their names and words as the game has them (loc OPNAME_X0n, X1CA_00n_description)
const COOPS = [['Black Day', 'Griffin IV', 'Fort Clarke, located on the planet Griffin IV, is the UEF\u2019s last stronghold. Seraphim and Order forces are attacking the fort with overwhelming force. If Fort Clarke falls, the UEF is finished. You will defeat the enemy commanders on Griffin IV and end the siege of Fort Clarke.'],
  ['Dawn', '', 'Aeon Loyalists, led by Crusader Rhiza, were captured while conducting sabotage and intelligence missions against Order and QAI positions. You must rescue the Loyalists being held by QAI and defeat all enemy commanders operating on the planet.'],
  ['Red Flag', 'Blue Sky', 'Princess Burke has returned, but she is in grave danger. Seraphim forces have her trapped on the planet Blue Sky, and she has no chance of escaping. You will go to Blue Sky, destroy the Seraphim commanders, and save Princess Burke.'],
  ['Meltdown', 'Hades', 'Coalition Command has received unverified intel that the Seraphim are massing on the planet Hades -- control of Hades will let the Seraphim attack any location within Coalition-controlled space. Elite Commander Dostya will join you for this mission, and the two of you will eliminate any Seraphim forces found on Hades.'],
  ['Mind Games', 'Pearl II', 'Because of the events on Hades, QAI must be destroyed once and for all. Using intelligence acquired from the Seven Hand Node, the Coalition has learned that QAI\u2019s mainframe is on the planet Pearl II. Your mission is to establish a foothold on Pearl II, thus clearing the way for Dr. Brackman, who will arrive and personally shut down QAI.'],
  ['Overlord', 'Earth', 'Using Gate codes recovered from the remains of QAI, Coalition forces can now gate directly to Earth, where the Seraphim are constructing a Quantum Arch. Once complete, the Arch will let the Seraphim summon untold reinforcements. The Arch must be destroyed, no matter the cost.']];
// A planet as a hologram: the globe in lines of light, its lands as a faint wash, an orbit, the landing zone marked
function planetHolo(cx, cy, r, plain) {
  const id = 'pl' + (++uid), gid = 'plg' + uid;
  let s = `<defs><radialGradient id="${gid}" cx=".38" cy=".34" r=".75"><stop offset="0" stop-color="${T.glow}" stop-opacity=".42"/><stop offset=".7" stop-color="${T.glow}" stop-opacity=".12"/><stop offset="1" stop-color="${T.glow}" stop-opacity=".3"/></radialGradient></defs>`;
  s += `<circle cx="${cx}" cy="${cy}" r="${r + 18}" fill="${T.glow}" opacity=".16" filter="url(#bl9)"/><circle cx="${cx}" cy="${cy}" r="${r}" fill="#020507" opacity=".6"/><circle cx="${cx}" cy="${cy}" r="${r}" fill="url(#${gid})"/>`;
  s += `<clipPath id="${id}"><circle cx="${cx}" cy="${cy}" r="${r}"/></clipPath><g clip-path="url(#${id})"><g transform="rotate(-18 ${cx} ${cy})" fill="none" stroke="${T.glow}" stroke-width="1" opacity=".55">`;
  for (let k = -3; k <= 3; k++) { const dy = k * r / 4, rx = r * Math.sqrt(1 - (dy / r) ** 2); s += `<ellipse cx="${cx}" cy="${n(cy + dy)}" rx="${n(rx)}" ry="${n(rx * .18)}"/>`; }
  for (let k = 0; k < 6; k++) s += `<ellipse cx="${cx}" cy="${cy}" rx="${n(r * Math.abs(Math.cos(k * Math.PI / 6)))}" ry="${r}"/>`;
  s += `</g><g fill="${T.glow}" opacity=".22">` + [[-.45, -.3, .5, .3, 20], [.2, .15, .55, .28, -15], [-.2, .5, .35, .16, 8], [.45, -.5, .3, .2, 30]].map(([u, v, a, b, rot]) => `<ellipse cx="${n(cx + u * r)}" cy="${n(cy + v * r)}" rx="${n(a * r)}" ry="${n(b * r)}" transform="rotate(${rot} ${n(cx + u * r)} ${n(cy + v * r)})"/>`).join('') + `</g><rect x="${cx - r}" y="${cy - r}" width="${2 * r}" height="${2 * r}" fill="url(#scan)" opacity="1"/></g>`;
  s += `<circle cx="${cx}" cy="${cy}" r="${r}" fill="none" stroke="${T.core}" stroke-width="1.4" opacity=".8"/><ellipse cx="${cx}" cy="${cy}" rx="${n(r * 1.45)}" ry="${n(r * .32)}" transform="rotate(-18 ${cx} ${cy})" fill="none" stroke="${T.glow}" stroke-dasharray="2 6" opacity=".6"/>`;
  if (plain) return s;
  const lx = n(cx + r * .28), ly = n(cy + r * .1);
  s += `<circle cx="${lx}" cy="${ly}" r="9" fill="none" stroke="${T.core}" stroke-width="1.6"/><circle cx="${lx}" cy="${ly}" r="3" fill="${T.core}"/><path d="M${lx + 9} ${ly - 6}L${n(cx + r + 30)} ${n(cy - r * .55)}H${n(cx + r + 150)}" fill="none" stroke="${T.glow}" opacity=".8"/>` + txt(n(cx + r + 34), n(cy - r * .55 - 8), 'Landing zone', { s: 13, w: 700, f: T.core });
  return s;
}
// ---- Skirmish: the map, the opponents, the options, then Start. ----
const LNMAP0 = Object.fromEntries(Object.entries(MAP_DATA).filter(([k]) => !k.startsWith('x1ca')).sort((a, b) => a[1][0] < b[1][0] ? -1 : 1));
const SK = { map: 0, players: 0, size: 0, spawn: 0 };
// a sample list (names of maps that ship with the game; sizes and player counts as listed)
const SKMAPS = Object.keys(LNMAP0).map(k => [LNMAP0[k][0], LNMAP0[k][1], LNMAP0[k][2], k]);
SK.map = SKMAPS.findIndex(m => m[3] === 'scmp_009');
// you and the AI: name, faction, team, colour; null = open
const SKP = [['You', 'uef', 1, '#ff2a22', 1], ['AI: Adaptive', 'aeon', 1, '#39c8ff'], ['AI: Rush', 'cybran', 2, '#ff7847'], ['AIx: Turtle', 'seraphim', 2, '#9be52e'], null, null, null, null];
const SKOPT = [['Victory condition', 'Assassination'], ['Unit cap', '1000'], ['AIx cheat multiplier', '1.5'], ['AIx build multiplier', '1.5'], ['Share conditions', 'Full share'], ['Fog of war', 'Explored'], ['Prebuilt units', 'Off'], ['Game speed', 'Adjustable']];
function skirmish() {
  const X = WM, Y = WM, W = 1920 - 2 * WM, H = 1080 - 2 * WM, L = X + 44, top = Y + 108, bot = Y + H - 104;
  let s = feFrame('Skirmish', 'Against the AI, on this computer');
  // the maps: search, players, size, the list
  const lw = 440; s += panelBox(L - 8, top, lw, bot - top, 'Maps');
  s += `<path d="${box(L + 8, top + 46, lw - 32, 34, 5)}" fill="#04080a" fill-opacity=".8" stroke="${T.glow}" stroke-opacity=".6"/><g transform="translate(${L + 18} ${top + 54})" fill="none" stroke="${T.soft}" stroke-width="2"><circle cx="7" cy="7" r="6"/><path d="M11.500 11.500l5 5"/></g>` + txt(L + 46, top + 68, 'Search maps', { s: 15, f: T.dim });
  s += txt(L + 8, top + 106, 'Players', { s: 13, w: 700, f: T.glow }) + chips('sk_p', L + 70, top + 90, lw - 94, 26, ['Any', '2', '4', '6', '8+'], SK.players, 13);
  s += txt(L + 8, top + 140, 'Size', { s: 13, w: 700, f: T.glow }) + chips('sk_z', L + 70, top + 124, lw - 94, 26, ['Any', '5', '10', '20', '40', '81'], SK.size, 13);
  s += hair(L, top + 164, L + lw - 24, top + 164, .4);
  const sh = s; s = ''; const skl = SKMAPS.map((m, i) => [m, i]).filter(([m]) => (!SK.players || (SK.players === 4 ? m[2] >= 8 : m[2] === SK.players * 2)) && (!SK.size || m[1] === [0, 5, 10, 20, 40, 80][SK.size])); skl.forEach(([[name, km, pl], i], k) => { const y = top + 174 + k * 44, on = i === SK.map, d = box(L + 4, y, lw - 32, 38, 5);
    s += btn('sk_m' + i, '', `<path class="rim" d="${d}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .2 : .35}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .9 : .3}"/><path class="lit" d="${d}" fill="${T.glow}"/>` + txt(L + 18, y + 25, name, { s: 15.5, w: 700, f: on ? '#fff' : '#eef4f5' }) + txt(L + lw - 108, y + 25, km + ' km', { s: 13.5, a: 'end', f: T.soft }) + txt(L + lw - 44, y + 25, pl + ' pl', { s: 13.5, a: 'end', f: T.soft })); }); s = sh + sbox('skmap', L - 4, top + 170, lw - 10, bot - top - 176, skl.length * 44 + 8, s);
  // the chosen map: its picture with who starts where
  const mx = L + lw + 12, mw = 620, ms = 560, [mn, mk, mp] = SKMAPS[SK.map];
  s += panelBox(mx, top, mw, bot - top);
  const SPOT = [[.12, .58], [.72, .12], [.3, .62], [.645, .345], [.14, .85], [.9, .18], [.38, .88], [.88, .42]], order = [0, 2, 1, 3];
  s += mapPrev(mx + (mw - ms) / 2, top + 22, ms, SPOT.map(([u, v], i) => { const k = order.indexOf(i), p = k >= 0 ? SKP[k] : null; return [u, v, p && p[3], k >= 0 ? k + 1 : i + 1, p && p[4], p ? p[0] + ' starts here' : 'Free: click to put an AI here']; }), 'sk_s').replace(/<image href="[^"]*"/, `<image href="${IMG['mp_' + SKMAPS[SK.map][3]]}"`);
  s += txt(mx + mw / 2, top + ms + 60, mn, { s: 22, t: 1, w: 400, a: 'middle', f: '#f4fbfc' }) + txt(mx + mw / 2, top + ms + 84, `${mk} x ${mk} km  \u00b7  up to ${mp} players  \u00b7  click a start place to move a player there`, { s: 14, a: 'middle', f: T.soft });
  s += txt(mx + 30, bot - 46, 'Spawn', { s: 13, w: 700, f: T.glow }) + chips('sk_sp', mx + 86, bot - 64, mw - 116, 32, ['Fixed', 'Random', 'Balanced', 'Optimal'], SK.spawn, 14);
  // who plays: you and the AI, their sides and teams; open slots take an AI
  const rx = mx + mw + 12, rw = X + W - 36 - rx;
  s += panelBox(rx, top, rw, 470, 'Players');
  SKP.forEach((p, i) => { const y = top + 48 + i * 52, cy = y + 19;
    s += `<path d="${box(rx + 10, y, rw - 20, 44, 5)}" fill="${p && p[4] ? T.glow : '#04080a'}" fill-opacity="${p && p[4] ? .1 : .4}" stroke="${p && p[4] ? T.glow : T.dim}" stroke-opacity="${p && p[4] ? .6 : .3}"/>` + txt(rx + 30, cy + 9, i + 1, { s: 15, w: 700, a: 'middle', f: p ? '#f1f6f7' : T.dim });
    if (!p) { s += btn('sk_add' + i, 'Add an AI to this slot', `<path class="rim" d="${box(rx + 50, cy - 9, 120, 28, 5)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-dasharray="3 3"/><path class="lit" d="${box(rx + 50, cy - 9, 120, 28, 5)}" fill="${T.glow}"/>` + txt(rx + 110, cy + 10, '+ Add AI', { s: 14, w: 700, a: 'middle', f: T.glow })) + txt(rx + 186, cy + 10, 'Open', { s: 13.5, f: T.dim }); return; }
    const [nm, f, team, col, me] = p;
    s += `<rect x="${rx + 50}" y="${cy - 4}" width="8" height="26" rx="2" fill="${col}"/>` + (me ? txt(rx + 68, cy + 10, nm, { s: 16, w: 700, f: '#fff' }) : lbDrop('sk_ai' + i, rx + 66, cy - 8, 240, 28, txt(rx + 76, cy + 10, nm, { s: 14.5, w: 700, f: '#eef4f5' }), 'Which AI'));
    s += lbDrop('sk_f' + i, rx + 318, cy - 8, 170, 28, flag(f, T.text, rx + 325, cy - 3, 16) + txt(rx + 348, cy + 10, FACN[f], { s: 14, f: '#eef4f5' }), 'Faction') + lbDrop('sk_t' + i, rx + 500, cy - 8, 104, 28, txt(rx + 512, cy + 10, 'Team ' + team, { s: 13.5, w: 700, f: '#eef4f5' }), 'Team'); });
  // the game options, as the lobby shows them
  const oy = top + 482; s += panelBox(rx, oy, rw, bot - oy, 'Game Options');
  SKOPT.forEach(([k, v], i) => { const yy = oy + 64 + i * 26; s += txt(rx + 22, yy, k, { s: 14, f: T.soft }) + txt(rx + rw - 22, yy, v, { s: 14, w: 700, a: 'end', f: '#eef4f5' }); });
  s += hbtn('sk_opts', rx + 16, bot - 60, rw - 32, 44, 'All Options', { s: 16, in: 6, c: 8, f: '#eef8fa' });
  const by = Y + H - 82;
  return s + hbtn('sk_back', L - 8, by, 200, 52, 'Back', { s: 19, in: 7, c: 9, f: '#eef8fa' }) + hbtn('sk_go', X + W - 44 - 300, by, 300, 52, 'Start Game', { s: 20, in: 7, c: 9, f: '#eef8fa' });
}

// Clicks on the new views; true when handled.
function feClick(id) {
  if (/^qd_n/.test(id)) { QD.n = +id[4]; render(); return true; }
  if (/^qd_b/.test(id)) { const g = $('#dlg'); g.classList.remove('draw'); g.classList.add('shut'); setTimeout(() => go('hud'), calm ? 0 : 190); return true; }
  if (/^lb_/.test(id)) return lobbyClick(id);
  if (/^(co|sk)_/.test(id)) return menuClick(id);
  if (/^tx_/.test(id)) return txClick(id);
  return false;
}
function menuClick(id) {
  const k = +id.replace(/\D/g, '');
  if (/^sk_m/.test(id)) SK.map = k; else if (/^sk_sp/.test(id)) SK.spawn = k; else if (/^sk_p/.test(id)) SK.players = k; else if (/^sk_z/.test(id)) SK.size = k;
  else if (id === 'co_back' || id === 'sk_back') { go('hud'); return true; } else if (id === 'co_host') { go('lobby'); return true; } else return false;
  render(); return true;
}
// Words of the address: b1, b2, b3 (QuickDialog buttons), big (the transmission), inreplay (the desync), opt mod pre (the tab of a room’s window).
function feHash(r) { const q = r.find(q => /^b[123]$/.test(q)); if (q) QD.n = +q[1]; lbHash(r); pnHash(r); TXM.big = r.includes('big'); if (r.includes('hosted')) { lnHost(); lnJoin(); lnJoin(); LN.toast.at = Date.now() + 6e8; } if (r.includes('inreplay')) DESYNC.mode = 'replay'; for (const tab of ['opt', 'mod', 'pre']) if (r.includes(tab)) W.room = tab; }
