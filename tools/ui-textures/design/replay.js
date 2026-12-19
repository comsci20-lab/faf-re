// ---- The replay screen: the timeline bar with the match's key moments. Match data below is made up. ----
const R = { t: 1688, end: 2456, play: false, sp: 10, focus: -1, ahead: true, open: false, pin: false, k: 0, graph: false, off: new Set(), scan: 2130, hov: null, mx: null, lost: -1, rest: null, out: 0 };
const TEAM = ['#5cc0ff', '#ffa24a'], TP = i => i < 4 ? 0 : 1;
const mmss = s => `${String(Math.floor(s / 60)).padStart(2, '0')}:${String(Math.floor(s % 60)).padStart(2, '0')}`;
// kind: x = experimental finished, k = experimental lost, c = commander lost, n = nuclear launch, g = game ender, t = first of a tech level
const EV = [[345, 1, 't', 2, 'Tech 2', 'First Tech 2 factory of the match'], [372, 4, 't', 2, 'Tech 2', 'First Tech 2 factory of team 2'], [704, 4, 't', 3, 'Tech 3', 'First Tech 3 factory of the match'], [798, 2, 't', 3, 'Tech 3', 'First Tech 3 factory of team 1'],
  [946, 1, 'x', 'url0402', 'Monkeylord', 'Experimental spiderbot finished'], [1004, 1, 'k', 'url0402', 'Monkeylord', 'Experimental spiderbot destroyed'], [1050, 6, 'x', 'xsl0401', 'Ythotha', 'Experimental assault bot finished'], [1122, 2, 'x', 'ual0401', 'Galactic Colossus', 'Experimental assault bot finished'],
  [1212, 3, 'c', 'acu', 'Commander lost', 'Destroyed by Player 7\'s Ythotha'], [1246, 6, 'k', 'xsl0401', 'Ythotha', 'Caught in the commander\'s explosion'], [1310, 5, 'x', 'uel0401', 'Fatboy', 'Experimental mobile factory finished'], [1395, 4, 'n', 'nuke', 'Nuclear launch', 'Aimed at Player 1, stopped by missile defence'], [1478, 1, 'x', 'xrl0403', 'Megalith', 'Experimental megabot finished'], [1570, 6, 'x', 'xsa0402', 'Ahwassa', 'Experimental bomber finished'], [1634, 0, 'n', 'nuke', 'Nuclear launch', 'Hit Player 8\'s main base'],
  [1810, 2, 'g', 'xab1401', 'Paragon', 'Experimental resource generator finished'], [1886, 7, 'c', 'acu', 'Commander lost', 'Destroyed by Player 2\'s Megalith'], [1990, 4, 'x', 'uaa0310', 'CZAR', 'Experimental aircraft carrier finished'], [2068, 0, 'n', 'nuke', 'Nuclear launch', 'Hit Player 6\'s main base'], [2176, 5, 'c', 'acu', 'Commander lost', 'Destroyed by a nuclear missile'], [2262, 6, 'g', 'xsb2401', 'Yolona Oss', 'Experimental missile launcher finished'], [2345, 1, 'x', 'ura0401', 'Soul Ripper', 'Experimental gunship finished'], [2420, 4, 'c', 'acu', 'Commander lost', 'Destroyed by Player 2\'s Soul Ripper']].map(([t, p, k, u, n, d], i) => ({ i, t, p, k, u, n, d }));
const KIND = { x: 'Experimentals', c: 'Commanders lost', n: 'Nuclear launches', g: 'Game enders', t: 'Tech levels' };
const kindOf = e => e.k === 'k' ? 'x' : e.k, NUKE = `<path d="M24 3L29.500 12V30L37 37V44H30L27 40H21L18 44H11V37L18.500 30V12Z" ${cc}/><path d="M18.500 17H29.500M18.500 21H29.500" stroke="#0a0d0f" stroke-width="2"/>`;
const SKULLX = `<path d="M6 6L42 42M42 6L6 42" fill="none" stroke="#0a0203" stroke-width="10"/><path d="M6 6L42 42M42 6L6 42" fill="none" stroke="#ff4a3c" stroke-width="5.500"/>`;
// How much was destroyed around each moment, and each team's army over time: shapes only.
const noise = (t, s) => Math.sin(t / 41 + s) * .5 + Math.sin(t / 17 + s * 2.1) * .3 + Math.sin(t / 97 + s * .7) * .4;
const heat = t => { let v = Math.max(0, .16 + noise(t, 1) * .16) * Math.min(1, t / 420); for (const e of EV) if ('kcn'.includes(e.k)) v += (e.k === 'c' ? .9 : .62) * Math.exp(-(((t - e.t) / 34) ** 2)); return Math.min(1, v); };
const army = (t, m) => { let v = (t / 60) ** 1.55 * (m ? 1.02 : .96) + noise(t, m ? 5 : 3) * t / 130; for (const e of EV) if (e.t < t) { const k = 1 - Math.exp(-(t - e.t) / 40); if (TP(e.p) === m) v += ({ x: 24, g: 34, k: -30, c: -34 })[e.k] * k || 0; else if (e.k === 'n' && !/stopped/.test(e.d)) v -= 30 * k; } return Math.max(0, v); };

const TX = 512, TW = 896, TY = 1046, BAR = 1022, LANE = 27, tx = t => TX + t / R.end * TW;
const shown = () => EV.filter(e => e.t <= R.scan && (R.ahead || e.t <= R.t) && !R.off.has(kindOf(e)));
// The events view: a lane for each player, and one tile for moments of a lane that would touch.
const GRAPH = 98, extra = () => 46 + LANE * ARMY1.length + 16 + (R.graph ? GRAPH : 0), barTop = () => BAR - extra() * R.k, laneY = p => BAR - extra() + 46 + p * LANE + (p > 3 ? 8 : 0) + LANE / 2;
function groups() {
  const out = []; ARMY1.forEach((_, p) => { let g = null; for (const e of shown().filter(e => e.p === p)) { if (g && tx(e.t) - g.x < 25) g.ev.push(e); else out.push(g = { p, x: tx(e.t), y: laneY(p), ev: [e] }); } }); return out;
}
const RANK = { c: 5, g: 4, n: 3, x: 2, k: 1, t: 0 };
function glyph(e, x, y, s) { // the picture of a moment, centred
  const c = ARMY1[e.p].c, at0 = (k, g) => at(x - s * k / 2, y - s * k / 2, s * k, g);
  if (e.k === 't') return at0(.74, `<g color="${T.glow}">${I.t(e.u)}</g>`);
  if (e.k === 'n') return at0(.78, `<g color="#ffd23e">${NUKE}</g>`);
  if (e.k === 'c') return at0(.78, `<g color="#f1f6f7">${I.acu}</g>`) + at(x - s * .02, y - s * .02, s * .42, SKULLX);
  return `<image href="${IMG['u_' + e.u]}" x="${n(x - s * .46)}" y="${n(y - s * .46)}" width="${n(s * .92)}" height="${n(s * .92)}" ${e.k === 'k' ? 'opacity=".5"' : ''}/>` + (e.k === 'k' ? at(x - s * .02, y - s * .02, s * .42, SKULLX) : '');
}
function marker(g, i) {
  const e = [...g.ev].sort((a, b) => RANK[b.k] - RANK[a.k])[0], s = 24, big = 'cg'.includes(e.k), rim = e.k === 'c' ? '#ff4a3c' : e.k === 'g' ? '#ffd76a' : ARMY1[g.p].c, d = box(g.x - s / 2, g.y - s / 2, s, s, 5), hot = R.hov === i;
  return btn('ev' + i, '', `<g opacity="${g.ev[0].t > R.t && !hot ? .7 : 1}">${big || hot ? `<path d="${d}" fill="${rim}" opacity=".6" filter="url(#bl4)"/>` : ''}<path d="${d}" fill="#070c0e" stroke="${hot ? '#fff' : rim}" stroke-width="${big ? 1.700 : 1.200}"/>${glyph(e, g.x, g.y, s - 2)}
    ${g.ev.length > 1 ? `<circle cx="${n(g.x + 11)}" cy="${n(g.y - 10)}" r="6" fill="#e9f4f6" stroke="#05090b"/>${txt(n(g.x + 11), n(g.y - 6.300), g.ev.length, { s: 10, w: 800, a: 'middle', f: '#071013' })}` : ''}</g>`, `data-ev="${i}"`);
}
// The slim bar's small marks: team 1 above the line, team 2 below. Shape says what, not only colour.
function pip(e) {
  const x = tx(e.t), k = TP(e.p) ? 1 : -1, y = TY + k * 13, o = e.t > R.t ? .75 : 1, g = e.k;
  return `<g opacity="${o}">` + (g === 'c' ? `<path d="M${n(x)} ${y - 6}l5.500 6l-5.500 6l-5.500 -6z" fill="#ff4a3c" stroke="#05090b"/>` : g === 'g' ? `<path d="M${n(x)} ${y - 6.500}l1.900 4.400l4.700 .3l-3.600 3l1.200 4.600l-4.200 -2.500l-4.200 2.500l1.200 -4.600l-3.600 -3l4.700 -.3z" fill="#ffd76a" stroke="#05090b" stroke-width=".8"/>` : g === 'n' ? `<path d="M${n(x)} ${y - 5.500}l5 9.500h-10z" fill="#ffd23e" stroke="#05090b" stroke-width=".8"/>` : g === 't' ? `<circle cx="${n(x)}" cy="${y}" r="2.200" fill="${T.soft}"/>` : `<rect x="${n(x - 2)}" y="${y - 5}" width="4" height="10" rx="1" fill="${g === 'k' ? '#05090b' : TEAM[TP(e.p)]}" stroke="${g === 'k' ? TEAM[TP(e.p)] : '#05090b'}" stroke-width="${g === 'k' ? 1.200 : .8}"/>`) + '</g>';
}
const tbtn = (id, x, y, w, g, tip, on, s = 18) => btn(id, tip, `<path class="rim" d="${box(x, y, w, 28, 5)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .3 : .6}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .9 : .6}"/>${at(x + w / 2 - s / 2, y + 14 - s / 2, s, glowIc(g, T.arrow))}`);
const EYE = on => I.eye + (on ? '' : `<path d="M8 41L40 7" ${cs(4)}/>`), CHEV = up => `<path d="M9 ${up ? 32 : 16}L24 ${up ? 17 : 31}L39 ${up ? 32 : 16}" ${cs(5.500)}/>`, PLAY = `<path d="M14 8V40L39 24Z" ${cc}/>`, NEXTEV = `<path d="M8 9V39L28 24Z" ${cc}/><path d="M37 9L43 16V32L37 39L31 32V16Z" ${cc}/>`;

function timeline() {
  const X = 344, W = 1232, top = n(barTop()), H = 1070 - top, px = tx(R.t), full = R.k > .98, gs = R.gs = R.k > 0 ? groups() : [];
  const d = box(X, top, W, H, 14), area = (f, a, b, y0, h, st = 9) => { let s = ''; for (let t = a; t < b; t += st) s += `L${n(tx(t))} ${n(y0 - f(t) * h)}`; return s + `L${n(tx(b))} ${n(y0 - f(b) * h)}`; };
  let s = glass(d, { a: .8, shadow: .5 }) + wash(d, 18, .2);
  const end = `<g transform="translate(${X} 1046) scale(1.050)">${holder()}</g>`;
  s += tube(d, 1.4, .85) + tube(`M${X + 14} ${top}L${X} ${top + 14}V1056L${X + 14} 1070M${X + W - 14} ${top}L${X + W} ${top + 14}V1056L${X + W - 14} 1070`, 2.600, 1);
  // the row that never moves: transport, time, the groove, length, and the two switches
  s += `<rect x="${TX - 8}" y="${R.open ? n(top + 44) : BAR + 2}" width="${TW + 16}" height="${R.open ? n(1066 - top - 44) : 44}" fill="transparent" data-tl="1" style="cursor:pointer"/>`;
  s += tbtn('r_prev', 358, 1032, 27, `<g transform="translate(48 0) scale(-1 1)">${NEXTEV}</g>`, 'Previous key moment', 0, 16) + tbtn('r_play', 388, 1032, 34, R.play ? I.pause : PLAY, R.play ? 'Pause' : 'Play', R.play, 18) + tbtn('r_next', 425, 1032, 27, NEXTEV, 'Next key moment', 0, 16) + txt(458, 1051.500, mmss(R.t), { s: 17, w: 700, f: '#fff' });
  s += txt(1418, 1051.500, mmss(R.end), { s: 14.500, w: 600, f: T.soft }) + tbtn('r_eye', 1462, 1032, 34, EYE(R.ahead), R.ahead ? 'Hide what is still to come' : 'Show what is still to come', R.ahead, 20) +
    btn('r_exp', R.pin ? 'Close the events view' : R.open ? 'Keep the events view open' : 'Open the events view', `<path class="rim" d="${box(1500, 1032, 64, 28, 5)}" fill="${R.pin ? T.glow : '#04080a'}" fill-opacity="${R.pin ? .3 : .6}" stroke="${R.pin ? T.core : T.dim}" stroke-opacity="${R.pin ? .9 : .6}"/>` + txt(1508, 1050.500, 'Events', { s: 12.500, w: 700, f: R.pin ? '#fff' : T.text }) + at(1548, 1040, 12, `<g class="ic" color="${T.arrow}">${CHEV(!R.pin)}</g>`));
  const hb = R.ahead ? R.scan : Math.min(R.t, R.scan), hp = `M${TX} ${TY}${area(heat, 0, hb, TY - 2, 17)}V${TY}Z`, mir = `<g transform="translate(0 ${2 * TY}) scale(1 -1)">`, both = o => `<path d="${hp}" fill="${T.glow}" opacity="${o}"/>${mir}<path d="${hp}" fill="${T.glow}" opacity="${o}"/></g>`;
  s += `<g pointer-events="none"><clipPath id="tlp"><rect x="${TX}" y="900" width="${n(px - TX)}" height="180"/></clipPath>${both(.14)}<g clip-path="url(#tlp)">${both(.28)}</g>`;
  s += `<rect x="${TX - 6}" y="${TY - 4}" width="${TW + 12}" height="8" fill="url(#ky)" stroke="#020303"/><rect x="${TX}" y="${TY - 1.800}" width="${TW}" height="3.600" fill="#020405"/>`;
  if (R.scan < R.end) s += `<path d="M${n(tx(R.scan))} ${TY}H${TX + TW}" stroke="${T.dim}" stroke-width="3" stroke-dasharray="2 5" opacity=".7"/>`;
  s += Array.from({ length: Math.floor(R.scan / 30) }, (_, i) => (i + 1) * 30 < R.t ? '' : `<path d="M${n(tx((i + 1) * 30))} ${TY - (i % 10 === 9 ? 3.500 : 2)}V${TY + (i % 10 === 9 ? 3.500 : 2)}" stroke="${T.core}" opacity=".5"/>`).join('');
  s += tube(`M${TX} ${TY}H${n(px)}`, 2.400, 1) + shown().map(pip).join('') + '</g>';
  if (R.k > 0) { const id = 'tv' + (++uid); s += `<clipPath id="${id}"><rect x="${X}" y="${top}" width="${W}" height="${n(BAR - top)}"/></clipPath><g clip-path="url(#${id})" opacity="${n(R.k)}">${events(px)}${gs.map(marker).join('')}</g>`; }
  const pt0 = full ? BAR - extra() + 46 : BAR + 3;
  s += `<g pointer-events="none"><path d="M${n(px)} ${pt0}V${TY + 21}" stroke="${T.glow}" stroke-width="6" opacity=".35" filter="url(#bl2)"/><path d="M${n(px)} ${pt0}V${TY + 21}" stroke="${T.core}" stroke-width="1.500"/><path d="M${n(px - 6)} ${TY - 9}L${n(px - 3.500)} ${TY - 12}H${n(px + 3.500)}L${n(px + 6)} ${TY - 9}V${TY + 9}L${n(px + 3.500)} ${TY + 12}H${n(px - 3.500)}L${n(px - 6)} ${TY + 9}Z" fill="url(#kx)" stroke="#020303"/><rect x="${n(px - 1.500)}" y="${TY - 7}" width="3" height="14" fill="${T.core}"/></g><path id="rest" d="" stroke="${T.core}" stroke-width="3" pointer-events="none"/>`;
  return s;
}
function events(px) {
  const t0 = BAR - extra(), seen = R.ahead ? R.scan : Math.min(R.t, R.scan); let s = '', x = 358;
  // filters: one per kind of moment, with how many there are
  const chip = (id, icon, t, on, c, tip, col) => { const w = 34 + t.length * 7.100 + (c == null ? 6 : 24), q = x; x += w + 8; return btn(id, tip, `<path class="rim" d="${box(q, t0 + 11, w, 26, 5)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .2 : .5}" stroke="${on ? T.glow : T.dim}" stroke-opacity="${on ? .9 : .5}"/>` + at(q + 7, t0 + 15, 18, `<g color="${on ? '#fff' : T.soft}">${icon}</g>`) + txt(q + 30, t0 + 28.500, t, { s: 13, w: 600, f: on ? '#fff' : T.soft }) + (c == null ? '' : txt(q + w - 9, t0 + 28.500, c, { s: 13, w: 800, a: 'end', f: on ? T.core : T.soft }))); };
  for (const [k, t] of Object.entries(KIND)) s += chip('rf_' + k, { x: I.shapes, c: I.acu, n: NUKE, g: `<path d="M24 4L30 18L45 19L33.500 28.500L37.500 43L24 35L10.500 43L14.500 28.500L3 19L18 18Z" ${cc}/>`, t: I.t(3) }[k], t, !R.off.has(k), EV.filter(e => kindOf(e) === k && e.k !== 'k' && e.t <= seen).length, R.off.has(k) ? 'Show these' : 'Hide these');
  x = 1562 - 34 - 10 * 7.100 - 6; s += chip('r_graph', `<path d="M5 40H44M7 33L18 20L27 27L42 9" ${cs(4)}/>`, 'Army value', R.graph, null, 'Show both teams\' army value over time') + (R.scan < R.end ? txt(1448, t0 + 28.500, 'Reading ahead ' + mmss(R.scan), { s: 12, a: 'end', f: T.soft }) : '');
  // lanes: a player's line runs until the commander is lost
  s += `<g pointer-events="none">`; ARMY1.forEach((a, p) => { const y = laneY(p), die = EV.find(e => e.k === 'c' && e.p === p && e.t <= seen), live = Math.min(R.t, die ? die.t : R.end), gone = die && die.t <= R.t;
    s += `<rect x="352" y="${y - LANE / 2 + 1}" width="1216" height="${LANE - 2}" fill="${p % 2 ? '#000' : T.glow}" opacity="${p % 2 ? .22 : .045}"/><rect x="352" y="${y - LANE / 2 + 1}" width="3" height="${LANE - 2}" fill="${TEAM[TP(p)]}"/><g opacity="${gone ? .5 : 1}"><mask id="lm${p}"><image href="${IMG['w_' + a.f]}" x="362" y="${y - 7.500}" width="15" height="15"/></mask><rect x="362" y="${y - 7.500}" width="15" height="15" fill="${a.c}" mask="url(#lm${p})"/>${txt(383, y + 4.800, `Player ${p + 1}`, { s: 13.500, w: 600, f: '#eef4f5', x: gone ? 'text-decoration="line-through"' : '' })}</g>` +
      `<path d="M${TX} ${y}H${TX + TW}" stroke="${T.dim}" opacity=".35" stroke-dasharray="2 5"/><path d="M${TX} ${y}H${n(tx(live))}" stroke="${a.c}" stroke-width="2" opacity=".75"/>${die ? '' : ''}` + txt(1560, y + 4.800, EV.filter(e => e.p === p && e.k !== 'k' && e.t <= seen).length, { s: 13, w: 700, a: 'end', f: T.soft }); });
  for (let m = 5; m < R.end / 60; m += 5) s += `<path d="M${n(tx(m * 60))} ${t0 + 48}V${BAR - 12}" stroke="${T.dim}" opacity=".16"/>` + txt(n(tx(m * 60)), BAR - 3, mmss(m * 60), { s: 10.500, a: 'middle', f: T.soft });
  return s + '</g>' + (R.graph ? graph(px) : '');
}
function graph(px) {
  const y0 = BAR - 20, h = 80, b = Math.min(R.scan, R.ahead ? R.end : R.t), mx = Math.max(60, army(b, 0), army(b, 1), army(b * .8, 0), army(b * .8, 1)) * 1.08;
  const ln = m => { let q = ''; for (let t = 0; t <= b; t += 12) q += `${t ? 'L' : 'M'}${n(tx(t))} ${n(y0 - army(t, m) / mx * h)}`; return q; };
  const a = army(R.t, 0), c = army(R.t, 1), ya = y0 - a / mx * h, yc = y0 - c / mx * h, side = px > TX + TW - 130 ? -1 : 1;
  let s = `<g pointer-events="none">` + [0, 1].map(k => `<path d="M${TX} ${y0 - k * h}H${TX + TW}" stroke="${T.dim}" opacity="${k ? .22 : .5}"/>`).join('') + [0, 1].map(m => { const q = ln(m); return `<path d="${q}L${n(tx(b))} ${y0}H${TX}Z" fill="${TEAM[m]}" opacity=".08"/><path d="${q}" fill="none" stroke="${TEAM[m]}" stroke-width="2" stroke-linejoin="round"/>`; }).join('');
  const sep = Math.abs(ya - yc) < 15 ? (ya < yc ? -1 : 1) * (15 - Math.abs(ya - yc)) / 2 : 0;
  s += [[ya + sep, ya, 0, a], [yc - sep, yc, 1, c]].map(([yl, y, m, v]) => `<circle cx="${n(px)}" cy="${n(y)}" r="3.600" fill="${TEAM[m]}" stroke="#05090b"/><path d="${box(n(px + (side > 0 ? 9 : -55)), n(yl - 7.500), 46, 15, 3)}" fill="#05090b" opacity=".9"/>` + txt(n(px + side * 32), n(yl + 4), n(v * 1.7 | 0) + 'k', { s: 11.500, w: 700, a: 'middle', f: TEAM[m] })).join('') + '</g>';
  return s + txt(362, y0 - 62, 'Army value', { s: 13, w: 700, f: T.text }) + ['Team 1', 'Team 2'].map((t, m) => `<rect x="362" y="${y0 - 46 + m * 20}" width="10" height="10" fill="${TEAM[m]}"/>` + txt(378, y0 - 37 + m * 20, t, { s: 13, w: 600, f: '#fff' })).join('');
}
// What the pointer is on: a moment's card, or the time under it and what a click there does.
function tlCard() {
  const el = $('#tlc'); if (!el) return; const near = !R.k && R.mx != null && shown().filter(e => Math.abs(tx(e.t) - R.mx) < 6), g = R.hov != null ? R.gs?.[R.hov] : near?.length ? { x: tx(near[0].t), y: BAR + 4, ev: near } : null, base = R.hov != null ? 0 : R.k ? BAR - extra() + 44 : BAR - 6; R.near = near?.length ? near[0] : null;
  if (g) { const h = g.ev.length * 46 + 18, w = 300, x = Math.min(1570 - w, Math.max(350, g.x - w / 2)), y = (R.hov != null ? g.y - 20 : base) - h, d = box(x, y, w, h, 9);
    el.innerHTML = glass(d, { a: 1, shadow: .7 }) + `<path d="${d}" fill="#05090b" opacity=".55"/>` + tube(d, 1.3, .9) + g.ev.map((e, i) => { const q = y + 12 + i * 46, c = ARMY1[e.p].c; return `<path d="${box(x + 12, q, 38, 38, 6)}" fill="#04080a" stroke="${c}"/>` + glyph(e, x + 31, q + 19, 34) + txt(x + 60, q + 12, e.n + (e.k === 'k' ? ' lost' : ''), { s: 15, w: 700, f: '#fff' }) + txt(x + w - 12, q + 12, mmss(e.t), { s: 14, w: 700, a: 'end', f: T.core }) + `<rect x="${n(x + 60)}" y="${q + 18}" width="8" height="8" fill="${c}"/>` + txt(x + 73, q + 26, 'Player ' + (e.p + 1), { s: 12, w: 600, f: '#e6eef0' }) + txt(x + 60, q + 39.500, e.d, { s: 11, f: T.soft }); }).join(''); return; }
  if (R.mx == null) { el.innerHTML = ''; return; }
  const t = Math.min(R.end, Math.max(0, (R.mx - TX) / TW * R.end)), jump = t < R.t || t - R.t > 75, lab = Math.abs(t - R.t) < 3 ? '' : jump && t <= R.scan ? 'Jump' : 'Fast forward', w = lab ? (lab === 'Jump' ? 98 : 146) : 58, x = n(tx(t)), d = box(x - w / 2, base - 24, w, 24, 5);
  el.innerHTML = `<path d="M${x} ${R.k ? base : TY - 18}V${TY + 18}" stroke="#fff" opacity=".6"/><path d="${d}" fill="#05090b" fill-opacity=".94" stroke="${T.glow}" stroke-opacity=".8"/>` + txt(x - w / 2 + 9, base - 7, mmss(t), { s: 14, w: 700, f: '#fff' }) + (lab ? txt(x + w / 2 - 9, base - 7, lab, { s: 13, w: 700, a: 'end', f: lab === 'Jump' ? '#7fd4ff' : '#ffc040' }) : '');
}
// Resting on the slim bar opens the events view for a look, and leaving closes it; the Events button keeps it.
const REST = 700, LEAVE = 450, calm = matchMedia('(prefers-reduced-motion:reduce)').matches;
function pointerOnBar(x, y, onButton) {
  const now = performance.now(), inside = x > 344 && x < 1576 && y > barTop() && y < 1072;
  R.out = inside ? 0 : R.out || now; if (R.open || !inside || onButton) { R.rest = null; return; }
  if (!R.rest || Math.hypot(x - R.rest.x, y - R.rest.y) > 8) R.rest = { x, y, at: now };
}
function setOpen(o, pin) { R.open = o; R.pin = !!pin; R.rest = null; R.hov = null; if (calm) { R.k = o ? 1 : 0; return tlDraw(); } const a = { from: R.k, at: performance.now() }; R.anim = a; tlDraw(); requestAnimationFrame(() => grow(a)); setTimeout(() => grow(a), 200); } // the timer ends it when no frames are drawn
function grow(a) { if (R.anim !== a) return; const go = R.open ? 1 : 0, q = Math.min(1, (performance.now() - a.at) / 180); R.k = q < 1 ? a.from + (go - a.from) * (1 - (1 - q) ** 3) : go; if (q === 1) R.anim = null; tlDraw(); if (q < 1) requestAnimationFrame(() => grow(a)); }
setInterval(() => { if (V.scr !== 'replay') return; const now = performance.now(), el = $('#rest');
  if (R.rest && !drag) { const q = (now - R.rest.at - 150) / (REST - 150); if (q >= 1) setOpen(true); else if (el && q > 0) el.setAttribute('d', `M${960 - 590 * q} ${BAR}H${960 + 590 * q}`); } else if (el?.getAttribute('d')) el.setAttribute('d', '');
  if (R.open && !R.pin && R.out && now - R.out > LEAVE && !drag) setOpen(false); }, 30);
const tlDraw = () => { const g = $('#tl'); if (!g) return; uid = 5000; const t = T; g.innerHTML = timeline(); tlCard(); T = t; const c = $('#rclock'); if (c) c.textContent = rclock(); };
const sgn = v => (v < 0 ? '' : '+') + v, rclock = () => `00:${mmss(R.t)} (${sgn(R.sp)} / +4) Q:88.98%`;
const deaths = () => EV.filter(e => e.k === 'c' && e.t <= R.t).length;
function seek(t) { R.t = Math.min(R.end, Math.max(0, t)); if (deaths() !== R.lost) render(); else tlDraw(); }
const step = k => { const l = shown().map(e => e.t - 5), t = k > 0 ? l.find(v => v > R.t + 1) : l.filter(v => v < R.t - 1).pop(); if (t != null) seek(t); };

// The observer's scoreboard: everyone's numbers, the game quality, the replay's speed, and the FPS meter by the map line.
function replayScore() {
  const x = 1494, y = 10, w = 402, h = 266 + perfH(), d = box(x, y, w, h, 10), dead = new Set(EV.filter(e => e.k === 'c' && e.t <= R.t).map(e => e.p)); R.lost = deaths();
  const val = ['204k', '311k', '265k', '88k', '342k', '230k', '297k', '121k'];
  let s = glass(d) + `<clipPath id="scc"><path d="${d}"/></clipPath><g clip-path="url(#scc)"><rect x="${x}" y="${y}" width="${w}" height="27" fill="${T.glow}" opacity=".12"/></g>` + hair(x + 2, 37, x + w - 2, 37);
  s += at(1503, 16.5, 14, glowIc(I.clock, '#e9f7fb')) + txt(1520, 29, rclock(), { s: 14.5, f: '#4fd6f7', w: 600, id: 'rclock' }) +
   '' + txt(1843, 29, '0', { s: 15, a: 'end', w: 600, f: '#ff9a2e' }) + at(1846, 9.4, 30, `<g class="ic" color="#dfe8ea">${I.tank}</g>`);
  ARMY1.forEach((a, i) => { const r = 47.5 + i * 17, o = dead.has(i);
    s += `<g class="row b" data-id="r_f${i}" opacity="${o ? .42 : 1}"><title>Watch from ${a.name.replace(/ \[.*/, '')}'s view</title>${R.focus === i ? `<rect x="${x + 4}" y="${r - 8.5}" width="${w - 8}" height="17" fill="url(#me)"/>` : ''}<rect x="${x + 4}" y="${r - 8.5}" width="${w - 8}" height="17" fill="${T.glow}" class="hov"/><rect x="${x + 2}" y="${r - 8}" width="2.500" height="16" fill="${TEAM[TP(i)]}"/>` + (i === 4 ? hair(x + 8, r - 8.5, x + w - 8, r - 8.5, .6) : '') + `<rect x="1501.5" y="${r - 7.5}" width="15" height="15" rx="2" fill="#05080a"/><mask id="fm${i}"><image href="${IMG['w_' + a.f]}" x="1502" y="${r - 7}" width="14" height="14"/></mask><rect x="1502" y="${r - 7}" width="14" height="14" fill="${a.c}" mask="url(#fm${i})"/>` +
      txt(1521, r + 5, i ? a.name : 'Player 1 [1240]', { s: 14.5, f: '#eef4f5', x: o ? 'text-decoration="line-through"' : '' }) + txt(1752, r + 5, val[i], { s: 14, a: 'end', f: '#fff', w: 600 }) + txt(1789, r + 5, o ? 0 : a.m === '0' ? '112' : a.m, { s: 14, a: 'end', f: '#b9ee6a', w: 600 }) + at(1792, r - 6.5, 13, `<g color="${MASS}">${I.mass}</g>`) + txt(1843, r + 5, o ? 0 : a.e === '0' ? '9.8k' : a.e, { s: 14, a: 'end', f: '#ffc861', w: 600 }) + at(1845.5, r - 6.5, 13, `<g color="${ENERGY}">${I.energy}</g>`) +
      at(1865, r - 7, 14, o ? `<g color="#ff6a5c"><path d="M8 8L40 40M40 8L8 40" ${cs(7)}/></g>` : `<g color="#e3ecee">${I.acu}</g>`) + '</g>'; });
  s += `<g class="row b" data-id="r_f-1"><title>Watch as an observer: everything, from no one's side</title>${R.focus < 0 ? `<rect x="${x + 4}" y="176" width="${w - 32}" height="17" fill="${T.glow}" opacity=".16"/><rect x="${x + 4}" y="176" width="2.500" height="17" fill="${T.core}"/>` : ''}<rect x="${x + 4}" y="176" width="${w - 32}" height="17" fill="${T.glow}" class="hov"/>` + at(1502, 176.5, 15, `<g color="#ff9d2e">${I.eye}</g>`) + txt(1521, 189, 'Observer', { s: 14.5, w: 700, f: '#ff9d2e' }) + '</g>' + btn('info', 'Show income, balance or storage', `<circle cx="1851" cy="187" r="7.6" fill="#05080a" stroke="${T.core}" stroke-width="1.3"/>${txt(1851, 191.3, 'I', { s: 11.5, a: 'middle', w: 700 })}`);
  const q = (R.sp + 10) / 20, kx = n(1512 + 336 * q); // the game's own speed slider, -10 to +10, the whole row as in the original
  s += `<g class="b" data-sp="1"><title>Replay speed</title><rect x="1504" y="200" width="352" height="22" fill="transparent"/><path d="M1512 211H1848" stroke="${T.dim}" stroke-width="1.600" opacity=".7"/>${Array.from({ length: 21 }, (_, j) => `<path d="M${n(1512 + 16.8 * j)} ${j % 10 ? 207 : 204}V${j % 10 ? 215 : 218}" stroke="${T.dim}" opacity="${j % 10 ? .45 : .9}"/>`).join('')}${tube(`M1512 211H${kx}`, 2, .9)}<path class="ic" d="M${kx - 5} 202.500h10l2 3v11l-2 3h-10l-2 -3v-11z" fill="#0b1113" stroke="${T.core}" stroke-width="1.400"/></g>` + txt(1886, 216, sgn(R.sp), { s: 14, w: 700, a: 'end', f: '#4fd6f7' });
  s += txt(1506, 240, 'Share Until Death - 20x20 - Seton\'s Clutch', { s: 12.5, f: T.soft }) + btn('fps', 'Frames per second. Click for the frame-time graph', `<path class="rim" d="${box(1790, 227, 96, 19, 4)}" fill="#04080a" fill-opacity=".7" stroke="${T.dim}" stroke-opacity=".75"/><g id="fpsSpark" transform="translate(1795 230.5)"></g>${txt(1859, 241.3, '144', { s: 14, w: 700, a: 'end', f: GOOD, id: 'fpsNum' })}${txt(1862, 240.9, 'FPS', { s: 9.5, w: 600, f: T.soft })}`);
  s += hair(x + 8, 252, x + w - 8, 252, .4) + btn('r_id', 'Copy the replay ID', `<rect x="${x + 6}" y="255" width="${w - 12}" height="18" fill="transparent"/><rect class="lit" x="${x + 6}" y="255" width="${w - 12}" height="18" fill="${T.glow}"/>` + txt(1506, 268.5, 'Replay ID', { s: 12.5, f: T.soft }) + txt(1568, 268.5, '26928802', { s: 13, w: 700, f: '#eef4f5' }) + `<g class="ic" fill="none" stroke="${T.core}" stroke-width="1.300"><rect x="1636.500" y="259.500" width="8" height="10" rx="1"/><path d="M1639.500 259.500V257.500H1647.500V267.500H1644.500"/></g>` + txt(1654, 268.5, 'Copy', { s: 12, w: 600, f: T.core, id: 'ridc' }));
  if (S.perf) s += hair(x + 8, 274, x + w - 8, 274, .5) + `<g id="perf" transform="translate(1506 280)"></g>`;
  return s + tube(d) + bracket(x - 4, y - 1, h + 2, -1) + clamp(5, h + 10, 1, 39);
}
const replay = () => minimap() + mfd() + tabs() + replayScore() + `<g id="tl">${timeline()}</g><g id="tlc" pointer-events="none"></g>`;
// Today's screen: captured panels, and the bar redrawn from replay_timeline.lua's own sizes and colours.
function replayOld() {
  const cut = [[0, 92, 312, 340], [838, 0, 244, 92], [1478, 0, 442, 232]], x0 = 574, w = 772, p = 1688 / 2456;
  return `<image href="${IMG.world}" width="1920" height="1080"/><clipPath id="oldc">${cut.map(([x, y, a, b]) => `<rect x="${x}" y="${y}" width="${a}" height="${b}"/>`).join('')}</clipPath><image href="${IMG['hud_' + V.fac]}" width="1920" height="1080" clip-path="url(#oldc)"/>
    <rect x="510" y="1036" width="900" height="34" fill="#141e22" fill-opacity=".94" stroke="#26323a"/><rect x="${x0}" y="1051" width="${w}" height="4" fill="#26323a"/><rect x="${x0}" y="1051" width="${n(w * p)}" height="4" fill="#1f86e8"/>${Array.from({ length: 52 }, (_, i) => `<rect x="${n(x0 + w * (i + 1) * 30 / 2456)}" y="1047" width="1" height="12" fill="#a8c4cc" opacity=".56"/>`).join('')}<rect x="${n(x0 + w * p - 1)}" y="1044" width="3" height="18" fill="#fff"/><g style="font-family:Arial,sans-serif" font-size="13.500" fill="#b7d5dc"><text x="522" y="1058" class="old">28:08</text><text x="1398" y="1058" class="old" text-anchor="end" opacity=".75">40:56</text></g>`;
}
let last = 0; setInterval(() => { if (V.scr !== 'replay' || document.hidden) return; const now = performance.now(), dt = Math.min(.3, (now - last) / 1000); last = now; let ch = 0;
  if (R.scan < R.end) { R.scan = Math.min(R.end, R.scan + dt * 22); ch = 1; } if (R.play && !drag) { R.t += dt * Math.max(.2, 1 + R.sp * .6); ch = 1; if (R.t >= R.end) { R.t = R.end; R.play = false; } }
  if (ch && !(drag && drag.k === 'pan')) seek(R.t); }, 120);
