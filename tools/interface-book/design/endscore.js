// ---- The screen at the end of a game: FAF's four pages (Standard, Chart, Graph, Dual) in the metal design. ----
// Same made-up match as on the replay screen: eight players, ends at 40:56, team 1 wins.
const ES = { page: 2, stat: 4, sub: 0, type: 0, sort: 0, dir: -1, chart: 0, dd: false, mx: null, hov: null };
const END = 2456, STEP = 30, NPT = Math.ceil(END / STEP) + 1, PAGES = ['Standard', 'Chart', 'Graph', 'Dual'];
const DIED = {}; EV.forEach(e => { if (e.k === 'c') DIED[e.p] = e.t; });
const alive = (p, t) => DIED[p] == null || t < DIED[p];
// Graph statistics: FAF's own list and order (hotstats.lua info_dialog); r = how fast it grows, m = rate instead of total.
const GSTAT = [['Total Units Built', 1.1e3], ['Units Still Alive', 260, 'live'], ['Total Energy Produced', 3.6e6], ['Total Mass Produced', 1.6e5], ['Score', 3.3e5], ['Total Kills', 900], ['Total Losses', 820],
  ['Energy Rate', 4.2e3, 'rate'], ['Total Energy Spent', 3.3e6], ['Total Energy Wasted', 3e5], ['Mass Rate', 210, 'rate'], ['Total Mass Spent', 1.5e5], ['Total Mass Wasted', 1.1e4],
  ['Air Units Built', 260], ['Air Units Killed', 210], ['Air Units Lost', 190], ['Land Units Built', 540], ['Land Units Killed', 430], ['Land Units Lost', 400], ['Naval Units Built', 40], ['Naval Units Killed', 30], ['Naval Units Lost', 30],
  ['Experimentals Built', 3, 'few'], ['Experimentals Killed', 2, 'few'], ['Experimentals Lost', 2, 'few'], ['Structures Built', 300], ['Structures Killed', 120], ['Structures Lost', 110], ['ACUs Killed', 2, 'few'], ['ACUs Lost', 1, 'few']];
const QUICK = [['Score', 4], ['Mass in', 3], ['Energy in', 2], ['Total built', 0], ['Total kills', 5]];
const SKILL = [1.04, .97, .74, .66, 1.08, .8, 1.16, .58];
// One series per statistic and player, sampled every 30 s like the game's history.
const SER = GSTAT.map(([, top, kind], s) => ARMY1.map((_, p) => {
  const out = []; let v = 0;
  for (let i = 0; i < NPT; i++) { const t = Math.min(END, i * STEP), up = alive(p, t);
    const shape = (t / END) ** 1.45 * (1 + .07 * noise(t, p * 3 + s)) * SKILL[p];
    if (kind === 'rate') v = up ? top * Math.max(.05, Math.min(1.2, (t / 1500) ** .8 * (1 + .3 * noise(t, p + s)))) * SKILL[p] : 0;
    else if (kind === 'live') v = up ? Math.round(top * Math.min(1, (t / 1300) ** .9) * (.8 + .25 * noise(t, p * 2)) * SKILL[p]) : 0;
    else if (kind === 'few') v = Math.min(top, Math.floor(top * SKILL[p] * Math.max(0, t - 900) / 1400 + (p % 3) * .4));
    else if (up) v = Math.max(v, top * shape);
    out.push(v); }
  return out; }));
const val = (s, p, t) => { const a = SER[s][p], f = Math.min(NPT - 1, t / STEP), i = Math.floor(f), k = f - i; return a[i] + ((a[i + 1] ?? a[i]) - a[i]) * k; };
const fmtK = v => v >= 1e6 ? (v / 1e6).toFixed(v >= 1e7 ? 0 : 1) + 'M' : v >= 1e4 ? Math.round(v / 1e3) + 'k' : v >= 1e3 ? (v / 1e3).toFixed(1) + 'k' : String(Math.round(v));
// who destroyed each commander: the icon goes on the killer's line, as the game's graph does
const KILLS = EV.filter(e => e.k === 'c').map(e => ({ t: e.t, p: +((/Player (\d)/.exec(e.d) || [0, 1])[1]) - 1, v: e.p }));

function esTabs(X, W, y) {
  const tw = Math.min(250, (W - 44) / 4), x0 = X + W / 2 - tw * 2, ax = x0 + ES.page * tw + tw / 2, cell = c => `M${n(c - tw / 2 + 4)} ${y + 1}H${n(c + tw / 2 - 4)}V${y + 43}H${n(c - tw / 2 + 4)}Z`;
  let s = `<path d="${cell(ax)}" fill="url(#ktab)"/><path d="M${n(ax - tw / 2 + 4)} ${y + 41.500}H${n(ax + tw / 2 - 4)}" stroke="${T.glow}" stroke-width="6" opacity=".55" filter="url(#bl4)"/><path d="M${n(ax - tw / 2 + 4)} ${y + 42}H${n(ax + tw / 2 - 4)}" stroke="${T.core}" stroke-width="2"/>` +
    [1, 2, 3].map(k => `<path d="M${n(x0 + k * tw)} ${y + 12}V${y + 32}" stroke="${T.dim}" opacity=".45"/>`).join('') +
    `<rect x="${X + 22}" y="${y + 44}" width="${W - 44}" height="5" fill="url(#ky)" stroke="#020303"/><path d="M${X + 28} ${y + 51.500}H${X + W - 28}" stroke="${T.glow}" stroke-width="2" stroke-dasharray="1 7" opacity=".4"/>` +
    `<g transform="translate(${n(ax)} ${y - 251})"><path d="M-44 300L-37 291H37L44 300L37 305H-37Z" fill="url(#ky)" stroke="#020303"/><path d="M-36.500 291.500H36.500" stroke="#a5b0b5" stroke-width=".8"/><path d="M-27 296H27V299.500H-27Z" fill="#040505"/><rect x="-25" y="297" width="50" height="1.600" fill="${T.core}"/>${bolt(-36, 298.500, 1.300)}${bolt(36, 298.500, 1.300)}</g>`;
  const IC = ['<path d="M3 5h18v14H3zM3 10h18M3 14.500h18M9 5v14"/>', '<path d="M4 20V11h3.500v9M10.250 20V5h3.500v15M16.500 20v-6H20v6M2 20.500h20"/>', '<path d="M3 20h18M4 17l5-6 4 3 7-9"/>', '<path d="M3 4h18v7H3zM5 9l3-3 3 2 4-3M3 13h18v7H3zM6 20v-3M10 20v-5M14 20v-2M18 20v-4"/>'];
  PAGES.forEach((t, i) => { const cx = x0 + i * tw + tw / 2, on = i === ES.page, lw = t.length * 10.6 + 30;
    s += btn('es_p' + i, '', `<rect x="${n(cx - tw / 2)}" y="${y - 3}" width="${n(tw)}" height="48" fill="transparent"/><path class="lit" d="${cell(cx)}" fill="${T.glow}" opacity="0"/><path class="lit2" d="M${n(cx - tw / 2 + 4)} ${y + 42}H${n(cx + tw / 2 - 4)}" stroke="${T.core}" stroke-width="2"/><g class="ic"><g transform="translate(${n(cx - lw / 2)} ${y + 11}) scale(.83)" fill="none" stroke="${on ? T.core : T.soft}" stroke-width="2">${IC[i]}</g>${txt(n(cx - lw / 2 + 28), y + 28, t, { s: 19, t: 1, w: 400, f: on ? '#fff' : T.soft })}</g>`); });
  return s;
}
const chip = (id, x, y, w, label, on, o = {}) => btn(id, o.tip ?? '', `<path class="rim" d="${box(x, y, w, 30, 5)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .24 : .55}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .95 : .6}"/>` + txt(x + w / 2, y + 20, label, { s: 14, w: 700, a: 'middle', f: on ? '#fff' : T.text }));
const faceIc = (p, x, y, s = 16) => `<mask id="esm${p}_${++uid}"><image href="${IMG['w_' + ARMY1[p].f]}" x="${x}" y="${y}" width="${s}" height="${s}"/></mask><rect x="${x}" y="${y}" width="${s}" height="${s}" fill="${ARMY1[p].c}" mask="url(#esm${p}_${uid})"/>`;

// Graph: one line a player, commander kills on the killer's line, the match's key moments under the time axis.
function esGraph(X, Y, W, H, small) {
  const gx = X + 82, gw = W - 82 - 190, gy = Y + (small ? 56 : 58), gh = H - (small ? 100 : 172), s = ES.stat, mx = Math.max(...SER[s].map(a => Math.max(...a))) * 1.05 || 1;
  const px = t => gx + gw * t / END, py = v => gy + gh - gh * Math.sqrt(Math.max(0, v) / mx); // square-root scale, as FAF's graph: small players stay readable
  let o = small ? '' : txt(X + 8, Y + 26, GSTAT[s][0], { s: 26, t: 1, w: 400, f: '#fff' });
  // which statistic: FAF's combo box, as a dropdown on the right
  const ddx = X + W - 330;
  o += btn('es_dd', 'Choose what the graph shows', `<path class="rim" d="${box(ddx, Y + 4, 330, 32, 5)}" fill="#04080a" fill-opacity=".7" stroke="${ES.dd ? T.core : T.dim}"/>` + txt(ddx + 14, Y + 25.500, GSTAT[s][0], { s: 15, w: 600, f: '#fff' }) + at(ddx + 300, Y + 11, 18, `<g class="ic" color="${T.arrow}">${CHEV(ES.dd)}</g>`));
  o += `<path d="${box(gx - 10, gy - 12, gw + 20, gh + 24, 6)}" fill="#04080a" fill-opacity=".5"/>`;
  for (let j = 0; j < 5; j++) { const y = gy + gh - gh * j / 4; o += `<path d="M${gx} ${n(y)}H${gx + gw}" stroke="${T.dim}" opacity="${j ? .3 : .7}"/>` + txt(gx - 14, n(y + 5), fmtK(mx * (j / 4) ** 2), { s: 13, a: 'end', f: T.soft }); }
  for (let m = 0; m <= 40; m += 5) { const x = px(m * 60); o += `<path d="M${n(x)} ${gy}V${gy + gh}" stroke="${T.dim}" opacity=".16"/>` + txt(n(x), gy + gh + 22, mmss(m * 60), { s: 12.500, a: 'middle', f: T.soft }); }
  const ln = p => SER[s][p].map((v, i) => `${i ? 'L' : 'M'}${n(px(Math.min(END, i * STEP)))} ${n(py(v))}`).join('');
  const order = ARMY1.map((_, p) => p).sort((a, b) => (ES.hov === a) - (ES.hov === b));
  o += order.map(p => { const dim = ES.hov != null && ES.hov !== p; return `<path d="${ln(p)}" fill="none" stroke="${ARMY1[p].c}" stroke-width="${ES.hov === p ? 3.400 : 2.200}" stroke-linejoin="round" opacity="${dim ? .25 : 1}"/>`; }).join('');
  // commander deaths end a line's growth: a small cross where it happened
  for (const [p, t] of Object.entries(DIED)) o += `<g data-hc="${mmss(t)}  Commander lost|${ARMY1[p].name}|${EV.find(e => e.k === 'c' && e.p == p).d}" data-hcc="#ff7a6c" data-hct="${t}" opacity="${ES.hov != null && ES.hov != p ? .3 : 1}" transform="translate(${n(px(t))} ${n(py(val(s, +p, t)))})"><circle r="6.500" fill="#05090b" stroke="#ff4a3c" stroke-width="1.400"/><path d="M-3 -3L3 3M3 -3L-3 3" stroke="#ff4a3c" stroke-width="1.800"/></g>`;
  for (const k of KILLS) { const x = px(k.t), y = py(val(s, k.p, k.t)); o += `<g data-hc="${mmss(k.t)}  Commander destroyed|${ARMY1[k.p].name.replace(/ \[.*/, '')} destroyed ${ARMY1[k.v].name.replace(/ \[.*/, '')}'s commander" data-hcc="${ARMY1[k.p].c}" data-hct="${k.t}" transform="translate(${n(x)} ${n(y - 15)})"><rect x="-11" y="-11" width="22" height="24" fill="transparent"/><path d="M-9 -9H9V5L0 11L-9 5Z" fill="#05090b" stroke="${ARMY1[k.p].c}" stroke-width="1.300"/>${at(-7, -8, 14, `<g color="#f2f7f8">${I.acu}</g>`)}</g>`; }
  // names at the line ends, spread so none overlap
  const ends = ARMY1.map((a, p) => ({ p, y: py(SER[s][p][NPT - 1]) })).sort((a, b) => a.y - b.y); for (let i = 1; i < ends.length; i++) ends[i].y = Math.max(ends[i].y, ends[i - 1].y + 19); const over = ends[ends.length - 1].y - (gy + gh); if (over > 0) ends.forEach(e => e.y -= over);
  const rank = ARMY1.map((_, q) => q).sort((a, b) => SER[s][b][NPT - 1] - SER[s][a][NPT - 1]);
  o += ends.map(({ p, y }) => btn('es_h' + p, '', `<rect x="${gx + gw + 6}" y="${n(y - 10)}" width="182" height="19" fill="transparent"/><path d="M${gx + gw + 2} ${n(py(SER[s][p][NPT - 1]))}L${gx + gw + 10} ${n(y)}" stroke="${ARMY1[p].c}" stroke-dasharray="1.500 2.500" opacity=".55"/>` + faceIc(p, gx + gw + 14, n(y - 8), 15) + txt(gx + gw + 34, n(y + 5), ARMY1[p].name.replace(/ \[.*/, ''), { s: 13.500, w: ES.hov === p ? 800 : 600, f: alive(p, END) ? '#eef4f5' : '#8d9a9d', x: alive(p, END) ? '' : 'text-decoration="line-through"' }), `data-esp="${p}" data-hc="${ARMY1[p].name}|${GSTAT[s][0]}: ${fmtK(SER[s][p][NPT - 1])}, place ${rank.indexOf(p) + 1} of 8|${alive(p, END) ? (TP(p) ? 'Defeat' : 'Victory') : 'Commander lost ' + mmss(DIED[p])}|Click to pick out this line" data-hcc="${ARMY1[p].c}"`)).join('');
  if (!small) { // key moments of the match under the time axis, as on the replay bar
    const ky = gy + gh + 46; o += txt(gx - 14, ky + 5, 'Moments', { s: 12.500, a: 'end', f: T.soft });
    o += EV.filter(e => e.k !== 't').map(e => { const x = px(e.t); return `<g data-hc="${mmss(e.t)}  ${e.n}${e.k === 'k' ? ' lost' : ''}|${ARMY1[e.p].name}|${e.d}" data-hcc="${ARMY1[e.p].c}" data-hct="${e.t}" style="cursor:help"><path d="${box(x - 10, ky - 10, 20, 20, 4)}" fill="#070c0e" stroke="${e.k === 'c' ? '#ff4a3c' : e.k === 'g' ? '#ffd76a' : ARMY1[e.p].c}"/>${glyph(e, x, ky, 18)}</g>`; }).join('');
    const qx = X + 8; o += QUICK.map(([t, k], i) => chip('es_q' + k, qx + i * 150, Y + H - 34, 140, t, ES.stat === k)).join('');
  }
  o += `<rect id="esgr" x="${gx}" y="${gy - 12}" width="${gw}" height="${gh + 24}" fill="transparent" data-esg="${[gx, gw, gy, gh, mx].join(',')}" style="cursor:crosshair"/><g id="escur" pointer-events="none"></g>`;
  if (ES.dd) { const lx = ddx, ly = Y + 40, h = GSTAT.length * 26 + 12; ddLayer = `<g><path d="${box(lx, ly, 330, h, 6)}" fill="#05090b" fill-opacity=".97" stroke="${T.glow}" stroke-opacity=".7"/>` + GSTAT.map(([t], i) => btn('es_s' + i, '', `<rect class="hov" x="${lx + 4}" y="${ly + 6 + i * 26}" width="322" height="26" fill="${T.glow}"/><rect x="${lx + 4}" y="${ly + 6 + i * 26}" width="322" height="26" fill="transparent"/>` + (i === s ? `<rect x="${lx + 4}" y="${ly + 6 + i * 26}" width="3" height="26" fill="${T.core}"/>` : '') + txt(lx + 16, ly + 24 + i * 26, t, { s: 14, w: i === s ? 700 : 500, f: i === s ? '#fff' : T.text }), 'class="row"')).join('') + '</g>'; } // drawn last, over every page part
  return o;
}
function esCursor(x) { // the time under the pointer, and everyone's value then, best first
  const g = $('#esgr'), el = $('#escur'); if (!g || !el) return; if (x == null) { el.innerHTML = ''; return; }
  const [gx, gw, gy, gh, mx] = g.dataset.esg.split(',').map(Number), t = Math.min(END, Math.max(0, (x - gx) / gw * END)), cx = gx + gw * t / END, s = ES.stat;
  const rows = ARMY1.map((a, p) => ({ p, v: val(s, p, t) })).sort((a, b) => b.v - a.v), w = 230, h = rows.length * 20 + 40, bx = cx + 16 + w > gx + gw ? cx - 16 - w : cx + 16;
  el.innerHTML = `<path d="M${n(cx)} ${gy - 8}V${gy + gh + 8}" stroke="#fff" opacity=".55"/>` + rows.map(({ p, v }) => `<circle cx="${n(cx)}" cy="${n(gy + gh - gh * Math.sqrt(v / mx))}" r="4" fill="${ARMY1[p].c}" stroke="#05090b"/>`).join('') +
    `<path d="${box(bx, gy + 8, w, h, 7)}" fill="#05090b" fill-opacity=".93" stroke="${T.glow}" stroke-opacity=".7"/>` + txt(bx + 12, gy + 30, mmss(t), { s: 15, w: 800, f: T.core }) + txt(bx + w - 12, gy + 30, GSTAT[s][0], { s: 11.500, a: 'end', f: T.soft }) +
    rows.map(({ p, v }, i) => `<rect x="${bx + 12}" y="${gy + 42 + i * 20}" width="10" height="10" fill="${ARMY1[p].c}"/>` + txt(bx + 28, gy + 51.500 + i * 20, ARMY1[p].name.replace(/ \[.*/, ''), { s: 13, w: 600, f: alive(p, t) ? '#eef4f5' : '#8d9a9d' }) + txt(bx + w - 12, gy + 51.500 + i * 20, fmtK(v), { s: 13, w: 700, a: 'end', f: '#fff' })).join('');
}

// Chart: FAF's bar charts. Overview has four groups (mass, energy, built, kills); the other buttons show one group in detail.
const CHARTS = [['Overview'], ['Mass', [['Mass collected', '#7fd23a', 3], ['Mass wasted', '#3e6a17', 12]]], ['Energy', [['Energy collected', '#ffb02e', 2], ['Energy wasted', '#9a6418', 9]]],
  ['Built Stats', [['Air', '#39b0be', 13], ['Land', '#a9783a', 16], ['Naval', '#4a5ee0', 19], ['Experimental', '#b04aa8', 22], ['Structures', '#7d8a8e', 25]]], ['Kill Stats', [['Air', '#39b0be', 14], ['Land', '#a9783a', 17], ['Naval', '#4a5ee0', 20], ['Experimental', '#b04aa8', 23], ['Structures', '#7d8a8e', 26]]]];
function esBars(X, Y, W, H, grp, title) {
  const parts = CHARTS[grp][1], tot = p => parts.reduce((a, [, , s]) => a + val(s, p, END), 0), mx = Math.max(...ARMY1.map((_, p) => tot(p))) * 1.08, bw = Math.min(54, (W - 40) / 8 * .58), step = (W - 40) / 8, base = Y + H - 44, hh = H - 110;
  let o = `<path d="${box(X, Y, W, H, 8)}" fill="#04080a" fill-opacity=".5"/>` + txt(X + 16, Y + 28, title ?? CHARTS[grp][0], { s: 18, t: 1, w: 400, f: '#fff' });
  o += parts.map(([t, c], i) => `<rect x="${n(X + W - 16 - (parts.length - i) * 128)}" y="${Y + 16}" width="10" height="10" fill="${c}"/>` + txt(n(X + W - 16 - (parts.length - i) * 128 + 16), Y + 26, t, { s: 12, f: T.text })).join('');
  for (let j = 0; j <= 4; j++) { const y = base - hh * j / 4; o += `<path d="M${X + 14} ${n(y)}H${X + W - 14}" stroke="${T.dim}" opacity="${j ? .22 : .6}"/>`; }
  ARMY1.forEach((a, p) => { const cx = X + 20 + step * (p + .5); let y = base;
    o += `<g data-hc="${a.name.replace(/ \[.*/, '')}: ${CHARTS[grp][0]} ${fmtK(tot(p))}|${parts.map(([t, , k]) => t + ': ' + fmtK(val(k, p, END))).join('|')}" data-hcc="${a.c}"><rect x="${n(cx - bw / 2 - 4)}" y="${n(base - hh)}" width="${n(bw + 8)}" height="${n(hh)}" fill="transparent"/>`;
    parts.forEach(([t, c, s]) => { const h = hh * val(s, p, END) / mx; o += `<rect x="${n(cx - bw / 2)}" y="${n(y - h)}" width="${n(bw)}" height="${n(Math.max(0, h - 1))}" fill="${c}"/>`; y -= h; });
    o += '</g>';
    o += `<rect x="${n(cx - bw / 2)}" y="${n(y - 3)}" width="${n(bw)}" height="3" fill="${a.c}"/>` + txt(n(cx), n(y - 10), fmtK(tot(p)), { s: 12.500, w: 700, a: 'middle', f: '#fff' }) + faceIc(p, n(cx - 8), base + 8, 16) + txt(n(cx), base + 38, 'P' + (p + 1), { s: 12, w: 600, a: 'middle', f: alive(p, END) ? T.text : '#8d9a9d' }); });
  return o;
}
// Overview: a panel a player, as FAF's chart: mass, energy, units built and units killed, each bar on the same scale for everyone.
const BARS = [[2, 3], [3, 2], [4, 3], [5, 4]].map(([g]) => g), BIC = [() => I.mass, () => I.energy, () => `<path d="M10 40L27 23M24 8a9 9 0 0 0 12 12l4 4-6 6-4-4a9 9 0 0 0-12-12z" ${cs(4)}/>`, () => `<circle cx="24" cy="24" r="13" ${cs(4)}/><path d="M24 4V16M24 32V44M4 24H16M32 24H44" ${cs(4)}/>`];
function esPanel(X, Y, W, H, p, small) {
  const a = ARMY1[p], d = box(X, Y, W, H, 7), dead = !alive(p, END), base = Y + H - (small ? 22 : 34), hh = H - (small ? 62 : 92), bw = Math.min(46, (W - 40) / 4 * .62), step = (W - 24) / 4;
  let o = `<path d="${d}" fill="#04080a" fill-opacity=".55"/><path d="${d}" fill="${a.c}" opacity=".07"/><path d="${box(X, Y, W, 4, [7, 7, 0, 0])}" fill="${a.c}" opacity=".85"/>` + faceIc(p, X + 12, Y + 13, 17) + txt(X + 36, Y + 27, a.name, { s: 14.500, w: 700, f: dead ? '#8d9a9d' : '#eef4f5', x: dead ? 'text-decoration="line-through"' : '' }) + txt(X + W - 12, Y + 27, dead ? '' : TP(p) === 0 ? 'Victory' : 'Defeat', { s: 12, w: 700, a: 'end', f: TP(p) === 0 ? '#7fe08a' : T.soft });
  for (let j = 0; j <= 2; j++) o += `<path d="M${X + 10} ${n(base - hh * j / 2)}H${X + W - 10}" stroke="${T.dim}" opacity="${j ? .18 : .5}"/>`;
  [1, 2, 3, 4].forEach((g, i) => { const parts = CHARTS[g][1], tot = q => parts.reduce((s, [, , k]) => s + val(k, q, END), 0), mx = Math.max(...ARMY1.map((_, q) => tot(q))) * 1.12, cx = X + 12 + step * (i + .5); let y = base;
    o += `<g data-hc="${a.name.replace(/ \[.*/, '')}: ${['Mass', 'Energy', 'Units built', 'Units killed'][i]} ${fmtK(tot(p))}|${parts.map(([t, , k]) => t + ': ' + fmtK(val(k, p, END))).join('|')}" data-hcc="${a.c}"><rect x="${n(cx - bw / 2 - 4)}" y="${n(base - hh)}" width="${n(bw + 8)}" height="${n(hh)}" fill="transparent"/>`;
    parts.forEach(([t, c, k]) => { const h = hh * val(k, p, END) / mx; o += `<rect x="${n(cx - bw / 2)}" y="${n(y - h)}" width="${n(bw)}" height="${n(Math.max(0, h - .8))}" fill="${c}"/>`; y -= h; });
    o += '</g>' + txt(n(cx), n(y - 7), fmtK(tot(p)), { s: 12, w: 700, a: 'middle', f: '#fff' }) + at(cx - 8, base + 5, 16, `<g color="${[MASS, ENERGY, '#d9e3e6', '#d9e3e6'][i]}">${BIC[i]()}</g>`); });
  return o;
}
function esChart(X, Y, W, H, small) {
  let o = '';
  if (ES.chart === 0) { const w = (W - 3 * 16) / 4, h = (H - (small ? 10 : 56)) / 2; ARMY1.forEach((_, p) => o += esPanel(X + (p % 4) * (w + 16), Y + Math.floor(p / 4) * (h + 10), w, h, p, small)); }
  else o += esBars(X, Y, W, H - 50, ES.chart);
  if (!small) o += CHARTS.map(([t], i) => chip('es_c' + i, X + i * 150, Y + H - 34, 140, t, ES.chart === i)).join('');
  return o;
}

// Standard: the 2007 table, with its General, Units and Resources pages and their value buttons.
const STAB = [['General', [['Score', 4], ['Kills', 5], ['Built', 0], ['Losses', 6], ['Mass', 3], ['Energy', 2]], ['Count', 'Mass Value', 'Energy Value']],
  ['Units', [['ACU', 28], ['Land', 17], ['Naval', 20], ['Air', 14], ['Structures', 26], ['Experimental', 23]], ['Kills', 'Built', 'Losses']],
  ['Resources', [['Mass Collected', 3], ['Mass Spent', 11], ['Mass Wasted', 12], ['Energy Collected', 2], ['Energy Spent', 8], ['Energy Wasted', 9]], ['Total', 'Rate']]];
function esStandard(X, Y, W, H) {
  const [, cols, types] = STAB[ES.sub], shift = ES.sub === 1 ? [1, -1, 0][ES.type] ?? 0 : 0, mul = ES.sub === 0 ? [1, 30, 300][ES.type] : 1, rate = ES.sub === 2 && ES.type === 1;
  const cell = (p, c) => { let s = cols[c][1] + shift; if (ES.sub === 1 && c === 0) s = [28, 28, 29][ES.type]; const v = val(s, p, END) * (c > 2 && ES.sub === 0 ? 1 : mul) / (rate ? END / 10 : 1); return v; };
  let o = STAB.map(([t], i) => chip('es_t' + i, X + i * 150, Y, 140, t, ES.sub === i)).join('') + types.map((t, i) => chip('es_y' + i, X + W - (types.length - i) * 150, Y, 140, t, ES.type === i)).join('');
  const ty = Y + 52, cw = (W - 420) / 6, rows = ARMY1.map((_, p) => p).sort((a, b) => ES.dir * (cell(a, ES.sort) - cell(b, ES.sort)) || a - b);
  o += `<path d="${box(X, ty, W, 60 + rows.length * 50, 8)}" fill="#04080a" fill-opacity=".5"/>` + txt(X + 24, ty + 37, 'Player', { s: 15, w: 700, f: T.soft });
  cols.forEach(([t], c) => { const cx = X + 420 + cw * (c + .5), on = ES.sort === c; o += btn('es_o' + c, 'Sort by ' + t, `<rect x="${n(cx - cw / 2 + 4)}" y="${ty + 8}" width="${n(cw - 8)}" height="44" fill="transparent"/><path class="lit" d="${box(cx - cw / 2 + 4, ty + 8, cw - 8, 44, 5)}" fill="${T.glow}"/>` + txt(n(cx), ty + 36, t, { s: 15, w: 700, a: 'middle', f: on ? '#fff' : T.soft }) + (on ? `<path d="M${n(cx - 5)} ${ty + (ES.dir < 0 ? 44 : 49)}l5 ${ES.dir < 0 ? 5 : -5}l5 ${ES.dir < 0 ? -5 : 5}" fill="none" stroke="${T.core}" stroke-width="2"/>` : '')); });
  rows.forEach((p, i) => { const y = ty + 60 + i * 50, a = ARMY1[p], win = TP(p) === 0, dead = !alive(p, END);
    o += `<g class="row"><rect class="hov" x="${X + 8}" y="${y + 2}" width="${W - 16}" height="46" fill="${T.glow}"/>` + (i ? hair(X + 16, y, X + W - 16, y, .3) : '') + `<rect x="${X + 8}" y="${y + 6}" width="3" height="38" fill="${TEAM[TP(p)]}"/>` + faceIc(p, X + 24, y + 13, 24) +
      txt(X + 60, y + 31, a.name, { s: 17, w: p === 0 ? 700 : 500, f: p === 0 ? '#ff9d2e' : dead ? '#8d9a9d' : '#eef4f5' }) + txt(X + 400, y + 31, dead ? 'Commander lost ' + mmss(DIED[p]) : win ? 'Victory' : 'Defeat', { s: 12.500, a: 'end', w: 600, f: dead ? '#ff7a6c' : win ? '#7fe08a' : T.soft }) +
      cols.map((_, c) => txt(n(X + 420 + cw * (c + .5)), y + 31, fmtK(cell(p, c)), { s: 17, w: ES.sort === c ? 800 : 600, a: 'middle', f: ES.sort === c ? '#fff' : T.text })).join('') + '</g>'; });
  return o;
}

let ddLayer = '';
function endscore() {
  ddLayer = '';
  const X = 44, Y = 30, W = 1832, H = 1020, cx = X + W / 2;
  let s = `<image href="${IMG.world_blur}" width="1920" height="1080"/>` + dimWorld(.55) + holoWin(X, Y, W, H, 330);
  s += holoTitle(cx, Y + 52, 1100, 'Victory', 34) + txt(cx, Y + 84, 'Seton\'s Clutch  ·  20x20  ·  Share Until Death  ·  Game time 40:56  ·  Q:88.98%', { s: 15, a: 'middle', f: T.soft });
  s += esTabs(X, W, Y + 98);
  const cX = X + 40, cY = Y + 170, cW = W - 80, cH = H - 270;
  if (ES.page === 0) s += esStandard(cX, cY, cW, cH);
  else if (ES.page === 1) s += esChart(cX, cY, cW, cH);
  else if (ES.page === 2) s += esGraph(cX, cY, cW, cH);
  else s += esGraph(cX, cY, cW, cH / 2 - 8, 1) + esChart(cX, cY + cH / 2 + 8, cW, cH / 2 - 8, 1);
  s += hbtn('es_exit', X + W - 300, Y + H - 84, 250, 52, 'Exit', { s: 20, in: 7, c: 9, f: '#eef8fa' }) + btn('es_id', 'Copy the replay ID', `<path class="rim" d="${box(X + 40, Y + H - 72, 250, 30, 5)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}"/><path class="lit" d="${box(X + 40, Y + H - 72, 250, 30, 5)}" fill="${T.glow}"/>` + txt(X + 52, Y + H - 52, 'Replay ID', { s: 13, f: T.soft }) + txt(X + 120, Y + H - 52, '26928802', { s: 14, w: 700, f: '#eef4f5' }) + `<g class="ic" fill="none" stroke="${T.core}" stroke-width="1.300"><rect x="${X + 205.500}" y="${Y + H - 63.500}" width="8" height="10" rx="1"/><path d="M${X + 208.500} ${Y + H - 63.500}V${Y + H - 65.500}H${X + 216.500}V${Y + H - 55.500}H${X + 213.500}"/></g>` + txt(X + 224, Y + H - 52, 'Copy', { s: 12.500, w: 700, f: T.core, id: 'esidc' }));
  s += ddLayer + '<g id="escard" pointer-events="none"></g>';
  return `<g id="esw">${s}</g>`;
}
const esDraw = () => { const g = $('#esw'); if (g) g.outerHTML = endscore(); };
function endClick(id) {
  const k = +id.slice(4);
  if (id === 'es_dd') ES.dd = !ES.dd; else if (/^es_s/.test(id)) { ES.stat = k; ES.dd = false; } else if (/^es_q/.test(id)) { ES.stat = k; ES.dd = false; }
  else if (/^es_p/.test(id)) { ES.page = k; ES.dd = false; } else if (/^es_c/.test(id)) ES.chart = k; else if (/^es_t/.test(id)) { ES.sub = k; ES.type = 0; ES.sort = 0; ES.dir = -1; }
  else if (/^es_y/.test(id)) ES.type = k; else if (/^es_o/.test(id)) { if (ES.sort === k) ES.dir = -ES.dir; else { ES.sort = k; ES.dir = -1; } } else if (/^es_h/.test(id)) ES.hov = ES.hov === k ? null : k; else return;
  esDraw();
}

// The details card under the pointer: title in the player's colour, then its lines; a moment also marks its time on the graph.
function esCard(el, [x, y]) {
  const c = $('#escard'); if (!c) return; if (!el) { if (c.innerHTML) c.innerHTML = ''; return; }
  const L = el.dataset.hc.split('|'), w = Math.max(...L.map((l, i) => l.length * (i ? 7.200 : 8.200))) + 28, h = L.length * 21 + 16, bx = x + 18 + w > 1900 ? x - 18 - w : x + 18, by = Math.min(1070 - h, y + 14), col = el.dataset.hcc || T.core;
  let s = '', g = $('#esgr'), t = el.dataset.hct;
  if (g && t != null) { const [gx, gw, gy, gh] = g.dataset.esg.split(',').map(Number), lx = gx + gw * t / END; s += `<path d="M${n(lx)} ${gy - 8}V${gy + gh + 30}" stroke="${col}" stroke-width="1.400" stroke-dasharray="3 4" opacity=".85"/>`; }
  c.innerHTML = s + `<path d="${box(bx, by, w, h, 7)}" fill="#05090b" fill-opacity=".95" stroke="${col}" stroke-opacity=".85"/><rect x="${bx}" y="${by + 6}" width="3" height="${h - 12}" fill="${col}"/>` + L.map((l, i) => txt(bx + 14, by + 24 + i * 21, l, { s: i ? 13 : 14.500, w: i ? 500 : 800, f: i ? '#dfe9eb' : '#fff' })).join('');
}
