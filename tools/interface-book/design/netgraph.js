// ---- Net graph: what the game's link does, beat by beat (console net_Graph 0-3; Shift+F11 steps through it). ----
// After Source's net_graph, over the battle HUD at the lower right, above the build bar, so the scoreboard stays
// clear (today's stats table covers it). 1: two lines and a strip of beats. 2: frame, beat and ping lanes with the
// read-out under them. 3: the same with every player's link (peer to peer) or the server's lanes and the prediction
// counts (client-server). Peer to peer: how many beats of orders are in hand, who the sim waits for and how long,
// every player's ping, loss and resends. Client-server: the server's views in the buffer against its target, late,
// made-up and missing views, catch-ups, the round trip, bytes by lane, own-unit prediction (lead, corrections, snaps).
// Each value is one the engine already counts (the stats table, the network panel, the view buffer, the predictor);
// the numbers here are made up. Point at the graph to hold it and read one beat.
const NG = { mode: 'p2p', lvl: 2, run: 1, hov: null, ev: 0, beat: 0, h: [], tot: null, demo: 0 };
const NGN = 64, NGY = 896, NGR = 1890; // beats shown (6.4 s at speed 0); the panel's bottom and right edge
const NGL = [['Entities', 1650], ['Armies', 120], ['Grids', 310], ['Lua', 420], ['Poses', 1080], ['Effects', 360], ['Commands', 60]]; // bytes a beat
const NGC = { ok: '#7fe08a', warn: '#ffcf3a', bad: '#ff5a4a', made: '#b896ff', fast: '#5fb8ff', res: '#ffa64a' };
const ngT = beat => { const s = Math.floor(beat / 10); return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`; };
const ngName = p => (ARMY1[p] || { name: 'Player ' + (p + 1) }).name.replace(/ \[.*/, '');
const ngMed = a => { const b = [...a].sort((x, y) => x - y); return b.length ? b[b.length >> 1] : 0; };

function ngReset() {
  NG.beat = 21300; NG.h = []; NG.ev = 0; NG.hov = null;
  // a game 35 minutes in: what it counted before the graph opened
  NG.tot = NG.mode !== 'cs' ? { stalls: 1, stallMs: 600, last: 18950, who: 4, res: 4120 }
    : { late: 12, made: 3, under: 1, stalls: 1, stallMs: 400, catch: 1, corr: 41, corrSum: 7.4, corrMax: 1.2, snaps: 0, cmds: 312, moves: 188, answered: 311, refused: 1, shown: 9.1e5, led: 5.8e5, past: 8.2e4, lateMs: [] };
  for (let i = 0; i < NGN; i++) { if (NG.demo && i === NGN - (NG.mode !== 'cs' ? 9 : 8)) NG.ev = 1; ngStep(); }
  NG.demo = 0;
}

// One beat (100 ms at speed 0). Make a stall plays a scripted hiccup over the next 16 beats.
function ngStep() {
  const P = NG.mode !== 'cs', t = NG.tot, r = Math.random, k = NG.ev; if (NG.ev) NG.ev = NG.ev < 16 ? NG.ev + 1 : 0;
  const b = { beat: ++NG.beat, k };
  b.fa = 6.7 + r() * .5 + Math.sin(NG.beat / 7) * .25; b.fm = b.fa + 1 + r() * 2.5 + (r() < .04 ? 8 + r() * 6 : 0); // frame time, mean and worst of the beat's ~14 frames
  if (P) { // Player 5's orders stop coming: the beats in hand run out, then the sim waits for them
    b.ping = NETC.map(([p, ping, , on]) => on && p ? Math.max(20, ping * (.92 + r() * .16) + (k && k <= 12 && p === 4 ? 200 + k * 55 : 0)) : null);
    b.ready = k >= 1 && k <= 4 ? Math.max(0, 2 - k) : k >= 5 && k <= 12 ? 0 : k === 13 ? 6 : k === 14 ? 4 : 2 + (r() < .65 ? 1 : 0);
    b.stall = k >= 5 && k <= 12 ? 100 : 0; b.who = b.stall ? 4 : null;
    b.res = (r() < .22 ? 1 : 0) + (r() < .05 ? 2 : 0) + (k === 13 ? 5 : 0);
    b.sim = 3.6 + r() * 1.1 + (r() < .03 ? 4 : 0); b.in = 390 + r() * 80 + (k === 13 ? 1400 : 0); b.out = 360 + r() * 50;
    b.pend = 2 + (r() < .3 ? 1 : 0);
    b.ahead = NETC.map(([p, , , on]) => !on || !p ? null : p === 4 && k && k <= 12 ? Math.max(0, 2 - k) : p === 4 && k === 13 ? 6 : 2 + (r() < .6 ? 1 : 0) + (p === 3 ? -1 : 0));
    b.behind = NETC.map(([p, ping, , on]) => !on || !p ? null : Math.round(ping / 160 + r() * .6));
    if (b.stall) { t.stallMs += 100; t.last = b.beat; t.who = 4; if (k === 5) t.stalls++; }
    t.res += b.res;
  } else { // the server's views stop for a moment: late ones, made-up beats, a wait, then a burst and a catch-up
    b.view = k >= 1 && k <= 3 ? 'late' : k === 4 || k === 5 ? 'made' : k >= 6 && k <= 9 ? 'none' : k === 10 ? 'burst' : 'real';
    b.depth = [3, 2.2, 1.4, .6, -.3, -1, -1, -1, -1, -1, 4.6, 4.2, 3.8, 3.4, 3.1, 3, 3][k] + (k ? 0 : r() * .35 - .2);
    b.catch = k >= 11 && k <= 14; b.rtt = 44 + r() * 9 + (k >= 1 && k <= 10 ? 40 + k * 22 : 0);
    b.lanes = NGL.map(([, v]) => k >= 6 && k <= 9 ? 0 : v * (.85 + r() * .3) * (k === 10 ? 5 : 1));
    b.in = b.lanes.reduce((a, v) => a + v, 0); b.out = 18 + r() * 14 + (r() < .1 ? 90 : 0);
    b.corr = k === 10 ? 1.2 : r() < .14 ? .05 + r() * .3 : 0; b.lateMs = k >= 1 && k <= 3 ? 40 + k * 35 : r() * 26;
    t.late += b.view === 'late'; t.made += b.view === 'made'; if (k === 6) { t.under++; t.stalls++; } if (b.view === 'none') t.stallMs += 100; if (k === 11) t.catch++;
    if (b.corr) { t.corr++; t.corrSum += b.corr; t.corrMax = Math.max(t.corrMax, b.corr); }
    if (r() < .25) { t.cmds++; t.answered++; if (r() < .6) t.moves++; } t.shown += 14 * 22; t.led += 14 * 14; t.past += 14 * 2;
    t.lateMs.push(b.lateMs); if (t.lateMs.length > 300) t.lateMs.shift();
  }
  NG.h.push(b); if (NG.h.length > NGN) NG.h.shift();
}

// Where everything sits for the level and mode.
function ngGeo() {
  const L = NG.lvl, P = NG.mode !== 'cs', w = L === 1 ? 520 : L === 2 ? 570 : 660;
  const det = L === 3 ? 32 + (P ? 7 : 8) * 20 : 0, lanes = L > 1 ? [['fr', 34], ['bt', 58], ['pg', 42]] : [];
  const rows = P ? 5 : 6, h = L === 1 ? 80 : 36 + det + lanes.reduce((a, [, v]) => a + v + 8, 0) + 26 + rows * 18 + 8;
  const x = NGR - w, y = NGY - h, ln = {}; let ly = y + 36 + det; for (const [k, v] of lanes) { ln[k] = [ly, v]; ly += v + 8; }
  const GX = x + 16 + 70, GW = w - 32 - 70;
  return L === 1 ? { L, P, w, h, x, y, X: x + 16, R: x + w - 16, GX: x + 16, GW: w - 32, bw: (w - 32) / NGN, ln: { bt: [y + 52, 18] } }
    : { L, P, w, h, x, y, X: x + 16, R: x + w - 16, GX, GW, bw: GW / NGN, ln, lg: ly + 6, ty: ly + 30, dy: y + 36, C2: x + Math.round(w * .545) };
}

// The screen: the HUD, the book's own switches above the panel, the panel's frame, its live part, the hover area.
// The title's button: steps 1, 2, 3, 1 (Shift+F11 steps 0 to 3, 0 off). Pips show the level; the chevron says
// whether a click grows the panel (up, it grows upward) or folds it back to level 1 (down).
function ngCyc(R, y, L) {
  const x = R - 50, up = L < 3, tip = up ? `More detail: net_Graph ${L + 1} (Shift+F11 steps 0, 1, 2, 3)` : 'Back to net_Graph 1 (Shift+F11 steps 0, 1, 2, 3)';
  let g = `<path class="rim" d="${box(x, y, 50, 20, 4)}" fill="#04080a" fill-opacity=".75" stroke="${T.dim}"/><path class="lit" d="${box(x, y, 50, 20, 4)}" fill="${T.glow}"/>`;
  [5, 8, 11].forEach((hh, i) => { g += `<rect x="${x + 8 + i * 6}" y="${y + 15.5 - hh}" width="4" height="${hh}" rx="1" fill="${i < L ? T.core : '#3a4448'}"/>`; });
  g += `<path class="ic" d="${up ? `M${x + 33} ${y + 12.5}l5 -5 5 5` : `M${x + 33} ${y + 7.5}l5 5 5 -5`}" fill="none" stroke="${T.arrow}" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>`;
  return btn('ng_cyc', tip, g);
}
function ngScreen() {
  if (!NG.tot) ngReset(); if (!NG.lvl) return ngCtl({ y: NGY }); const g = ngGeo();
  return ngCtl(g) + `<g id="ngw">${ngFrame(g)}<g id="ngd" pointer-events="none">${ngData(g)}</g>` +
    (g.L > 1 ? `<rect id="nggr" x="${g.GX}" y="${g.ln.fr[0] - 4}" width="${g.GW}" height="${g.ln.pg[0] + g.ln.pg[1] - g.ln.fr[0] + 8}" fill="transparent" style="cursor:crosshair"/>` : '') + '</g>';
}
function ngDraw() { const d = $('#ngd'); if (d && NG.lvl) d.innerHTML = ngData(ngGeo()); }

function ngChip(id, x, y, t, on, tip = '') {
  const w = t.length * 7.4 + 22;
  return [btn(id, tip, `<path class="rim" d="${box(x, y, w, 28, 6)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .85 : .72}" stroke="${on ? T.core : T.dim}"/>` + txt(x + w / 2, y + 19, t, { s: 13.5, w: 700, a: 'middle', f: on ? '#04090b' : '#e8f2f4' })), w];
}
function ngCtl(g) {
  const items = [['ng_m_p2p', 'Peer to peer', NG.mode === 'p2p'], ['ng_m_steam', 'Through Steam', NG.mode === 'steam'], ['ng_m_cs', 'Client-server', NG.mode === 'cs'], 0,
    ['ng_l_0', 'net_Graph 0', NG.lvl === 0], ['ng_l_1', '1', NG.lvl === 1], ['ng_l_2', '2', NG.lvl === 2], ['ng_l_3', '3', NG.lvl === 3], 0,
    ['ng_ev', 'Make a stall', !!NG.ev], ['ng_run', NG.run ? 'Pause' : 'Run', !NG.run]];
  const ws = items.map(i => i ? i[1].length * 7.4 + 22 + 6 : 16), tw = ws.reduce((a, v) => a + v, 0);
  let x = NGR - tw + 6, s = ''; const y = g.y - 42;
  items.forEach((i, j) => { if (i) s += ngChip(i[0], x, y, i[1], i[2], i[0] === 'ng_ev' ? 'Play a hiccup: a player’s orders stop coming (peer to peer, also through Steam) or the server’s views stop (client-server)' : '')[0]; x += ws[j]; });
  return s;
}

// The parts that don't move: glass, light, title, lane names, legend, the read-out's labels.
function ngFrame(g) {
  const { x, y, w, h, X, R, P, L } = g, d = box(x, y, w, h, 8);
  let s = glass(d, { a: .8 }) + `<path d="${d}" fill="#03070a" opacity=".38"/>` + tube(d, 1.1, .7);
  if (L === 1) return s + ngCyc(R, y + 7, 1);
  const id = 'ngh' + (++uid);
  s += `<clipPath id="${id}"><path d="${d}"/></clipPath><rect x="${x}" y="${y}" width="${w}" height="27" fill="${T.glow}" opacity=".12" clip-path="url(#${id})"/>` + hair(x + 2, y + 27, x + w - 2, y + 27, .6);
  s += txt(X, y + 19, 'Network', { s: 14, w: 700, f: T.glow }) + txt(X + 72, y + 19, NG.mode === 'steam' ? `Through Steam  ·  8 players  ·  ${NETC.filter(c => c[3] && netPath(c) === 'steam').length} over Steam, ${NETC.filter(c => c[3] && c[0] && netPath(c) !== 'steam').length} by ICE` : P ? 'Peer to peer  ·  8 players  ·  native ICE' : 'Client-server  ·  ru-1 (Moscow)  ·  seat 2 of 4', { s: 13, w: 600, f: '#eef5f6' });
  s += txt(R - 60, y + 18.5, `net_Graph ${L}`, { s: 11.5, a: 'end', f: T.soft }) + ngCyc(R, y + 3.5, L);
  if (L === 3) s += ngDetFrame(g);
  const names = { fr: 'Frame', bt: P ? 'Beats' : 'Buffer', pg: P ? 'Ping' : 'Round trip' };
  for (const k in g.ln) { const [ly, lh] = g.ln[k]; s += txt(X, ly + 11, names[k], { s: 11.5, w: 700, f: T.soft }) + `<rect x="${g.GX}" y="${ly}" width="${g.GW}" height="${lh}" fill="#020406" opacity=".55"/>` + hair(g.GX, ly + lh, g.GX + g.GW, ly + lh, .35); }
  // guides: 60 FPS; beats in hand or the buffer's target; the ping colours' borders
  const [fy, fh] = g.ln.fr, [by, bh] = g.ln.bt, [py, ph] = g.ln.pg, dash = (yy, t) => `<path d="M${g.GX} ${n(yy)}H${g.GX + g.GW}" stroke="#fff" stroke-dasharray="2 4" opacity=".28"/>` + txt(g.GX + g.GW - 3, n(yy - 2.5), t, { s: 9, a: 'end', f: T.soft });
  s += dash(fy + fh - 16.7 / 25 * fh, '60 FPS');
  if (P) s += dash(by + bh - 2 / 6 * bh, '2 beats'); else s += dash(by + bh - 5 / 8 * bh, 'target 3') + `<path d="M${g.GX} ${n(by + bh - 2 / 8 * bh)}H${g.GX + g.GW}" stroke="#fff" opacity=".18"/>`;
  s += dash(py + ph - (P ? 200 / 600 : 100 / 300) * ph, P ? '200 ms' : '100 ms') + (P ? dash(py + ph - 400 / 600 * ph, '400 ms') : '');
  // legend
  const lg = P ? [[NGC.ok, '2+ beats in hand'], [NGC.warn, '1 beat'], [NGC.bad, 'none: the sim waits'], [NGC.res, 'resend'], ['line', 'sim step']]
    : [[NGC.ok, 'view on time'], [NGC.warn, 'late'], [NGC.made, 'made up'], [NGC.bad, 'missing: the display waits'], [NGC.fast, 'catch-up'], [NGC.res, 'correction']];
  let lx = X; for (const [c, t] of lg) { s += (c === 'line' ? `<path d="M${lx} ${g.lg - 4}h10" stroke="${T.core}" stroke-width="1.4"/>` : `<rect x="${lx}" y="${g.lg - 9}" width="9" height="9" rx="1.5" fill="${c}"/>`) + txt(lx + 14, g.lg, t, { s: 11, f: T.soft }); lx += t.length * 5.9 + 26; }
  s += hair(X, g.ty - 17, R, g.ty - 17, .45);
  const lab = P ? [['FPS', 'Ping'], ['Sim', 'Data'], ['Beats', 'Loss'], ['Waiting for'], ['Stalls']] : [['FPS', 'Round trip'], ['Server', 'Data'], ['Buffer', 'Late'], ['Views'], ['Prediction'], ['Corrections']];
  lab.forEach((row, i) => row.forEach((t, j) => { s += txt(j ? g.C2 : X, g.ty + i * 18, t, { s: 12, f: T.soft }); }));
  return s;
}
function ngDetFrame(g) {
  const { X, R, P, dy, x, w } = g; let s = '';
  if (P) [[X, 'Player', 'start'], [X + 232, 'Ping', 'end'], [X + 352, 'Loss', 'end'], [X + 410, 'Resends', 'end'], [X + 462, 'Ahead', 'end'], [X + 514, 'Behind', 'end'], [X + 562, 'Speed', 'end'], [R, 'Path', 'end']]
    .forEach(([cx, t, a]) => { s += txt(cx, dy + 12, t, { s: 11.5, w: 700, a, f: T.soft }); });
  else { s += txt(X, dy + 12, 'Lane', { s: 11.5, w: 700, f: T.soft }) + txt(X + 150, dy + 12, 'kB/s', { s: 11.5, w: 700, a: 'end', f: T.soft }) + txt(X + 300, dy + 12, 'Share', { s: 11.5, w: 700, a: 'end', f: T.soft }) + txt(x + w / 2 + 30, dy + 12, 'Own units', { s: 11.5, w: 700, f: T.soft });
    s += `<path d="M${x + w / 2 + 14} ${dy + 2}V${dy + 22 + 8 * 20}" stroke="${T.dim}" opacity=".35"/>`; }
  return s + hair(X, dy + 19, R, dy + 19, .45) + hair(X, dy + 26 + (P ? 7 : 8) * 20, R, dy + 26 + (P ? 7 : 8) * 20, .6);
}

// The live part: the lanes, the values, the held beat.
function ngData(g) {
  const { P, L, X, R, GX, GW, bw, x, w, y } = g, H = NG.h, last = H[H.length - 1], ten = H.slice(-10);
  const fps = Math.round(1000 / (ten.reduce((a, b) => a + b.fa, 0) / ten.length)), fw = Math.max(...ten.map(b => b.fm));
  const kbs = k => (ten.reduce((a, b) => a + b[k], 0) / ten.length * 10 / 1000).toFixed(1);
  const bx = i => n(GX + i * bw), path = (f, lo, hi, yy, hh) => H.map((b, i) => { const v = f(b); return v == null ? '' : `${i && f(H[i - 1]) != null ? 'L' : 'M'}${n(GX + (i + .5) * bw)} ${n(yy + hh - Math.min(1, Math.max(0, (v - lo) / (hi - lo))) * hh)}`; }).join('');
  let s = '';
  // beats lane (both levels): bars, waits, resends
  const [by, bh] = g.ln.bt;
  if (P) { H.forEach((b, i) => { if (b.stall) s += `<rect x="${bx(i)}" y="${by}" width="${n(bw + .3)}" height="${bh}" fill="${NGC.bad}" opacity=".3"/><rect x="${bx(i)}" y="${by}" width="${n(bw + .3)}" height="2.5" fill="${NGC.bad}"/>`;
      else { const v = Math.max(.25, Math.min(6, b.ready)) / 6 * bh; s += `<rect x="${bx(i)}" y="${n(by + bh - v)}" width="${n(bw - 1)}" height="${n(v)}" fill="${b.ready >= 2 ? NGC.ok : b.ready === 1 ? NGC.warn : NGC.bad}" opacity=".8"/>`; }
      if (b.res && L > 1) s += `<circle cx="${n(GX + (i + .5) * bw)}" cy="${by + 5}" r="${n(1.3 + Math.min(3, b.res) * .5)}" fill="${NGC.res}"/>`; });
    if (L > 1) { // name each wait over its run of beats
      for (let i = 0; i < H.length; i++) if (H[i].stall && !(i && H[i - 1].stall)) { let j = i; while (j + 1 < H.length && H[j + 1].stall) j++; const ms = (j - i + 1) * 100, tx = Math.min(GX + GW - 190, Math.max(GX + 4, GX + i * bw));
        s += txt(n(tx), by + 17, `Waiting for ${ngName(H[i].who)}  ${(ms / 1000).toFixed(1)} s`, { s: 11.5, w: 700, f: '#ffd2cc' }); }
      s += `<path d="${path(b => b.sim, 0, 25, ...g.ln.fr)}" fill="none" stroke="${T.core}" stroke-width="1.2" opacity=".9"/>`; }
  } else {
    const z = by + bh - 2 / 8 * bh, dyv = v => by + bh - (Math.max(-2, Math.min(6, v)) + 2) / 8 * bh;
    H.forEach((b, i) => { if (b.view === 'none') { s += `<rect x="${bx(i)}" y="${by}" width="${n(bw + .3)}" height="${bh}" fill="${NGC.bad}" opacity=".3"/><rect x="${bx(i)}" y="${by}" width="${n(bw + .3)}" height="2.5" fill="${NGC.bad}"/>`; return; }
      const v = dyv(b.depth), c = b.view === 'late' ? NGC.warn : b.view === 'made' ? NGC.made : NGC.ok;
      s += `<rect x="${bx(i)}" y="${n(Math.min(v, z))}" width="${n(bw - 1)}" height="${n(Math.max(1.5, Math.abs(z - v)))}" fill="${c}" opacity="${b.view === 'burst' ? 1 : .8}"/>`;
      if (b.catch) s += `<rect x="${bx(i)}" y="${by + bh - 3}" width="${n(bw + .3)}" height="3" fill="${NGC.fast}"/>`; });
    if (L > 1) for (let i = 0; i < H.length; i++) if (H[i].view === 'none' && !(i && H[i - 1].view === 'none')) { let j = i; while (j + 1 < H.length && H[j + 1].view === 'none') j++;
      s += txt(n(Math.min(GX + GW - 210, Math.max(GX + 4, GX + i * bw))), by + 17, `No view from the server  ${((j - i + 1) / 10).toFixed(1)} s`, { s: 11.5, w: 700, f: '#ffd2cc' }); }
  }
  if (L === 1) { // two lines over the strip
    const pg = last.ping ? last.ping.filter(v => v != null) : null, wait = P && last.stall, t = NG.tot;
    s += txt(X, y + 22, NG.mode === 'steam' ? 'Through Steam' : P ? 'Peer to peer' : 'Client-server', { s: 13, w: 700, f: T.glow }) + txt(X + 104, y + 22, `${fps} FPS  ·  ${P ? `ping ${Math.round(Math.min(...pg))}–${Math.round(Math.max(...pg))} ms` : `round trip ${Math.round(last.rtt)} ms`}  ·  speed +0 / +0`, { s: 13, w: 600, f: '#eef5f6' });
    const run = k => { let j = H.length - 1; while (j > 0 && k(H[j - 1])) j--; return ((H.length - j) / 10).toFixed(1); };
    if (wait) s += txt(X, y + 42, `Waiting for ${ngName(last.who)}  ·  ${run(b => b.stall)} s  ·  no beats in hand`, { s: 12.5, w: 700, f: NGC.bad });
    else if (!P && last.view === 'none') s += txt(X, y + 42, `No view from the server  ·  ${run(b => b.view === 'none')} s  ·  the display waits`, { s: 12.5, w: 700, f: NGC.bad });
    else s += txt(X, y + 42, P ? `in ${kbs('in')} · out ${kbs('out')} kB/s  ·  loss 0.4 %  ·  ${last.ready} beats in hand` : `in ${kbs('in')} · out ${kbs('out')} kB/s  ·  buffer ${Math.max(0, last.depth).toFixed(1)} of 3  ·  ${t.late} late, ${t.made} made up`, { s: 12.5, f: '#dfe9eb' });
    return s;
  }
  // frame lane
  const [fy, fh] = g.ln.fr;
  H.forEach((b, i) => { const v = Math.min(1, b.fm / 25) * fh; s += `<rect x="${bx(i)}" y="${n(fy + fh - v)}" width="${n(bw - 1)}" height="${n(v)}" fill="${b.fm > 16.7 ? NGC.warn : GOOD}" opacity=".3"/>`; });
  s += `<path d="${path(b => b.fa, 0, 25, fy, fh)}" fill="none" stroke="${GOOD}" stroke-width="1.4" stroke-linejoin="round"/>`;
  // ping or round-trip lane
  const [py, ph] = g.ln.pg;
  if (P) NETC.forEach(([p, , , on]) => { if (!on || !p) return; s += `<path d="${path(b => b.ping[p], 0, 600, py, ph)}" fill="none" stroke="${ARMY1[p].c}" stroke-width="${p === 4 ? 1.6 : 1.1}" opacity=".85" stroke-linejoin="round"/>`; });
  else { s += `<path d="${path(b => b.rtt, 0, 300, py, ph)}" fill="none" stroke="${T.core}" stroke-width="1.4" stroke-linejoin="round"/>`;
    H.forEach((b, i) => { if (b.corr) s += `<circle cx="${n(GX + (i + .5) * bw)}" cy="${py + ph - 6}" r="${n(1.4 + b.corr * 3)}" fill="${NGC.res}" opacity=".9"/>`; }); }
  // lane values at the left
  const pg = P ? last.ping.filter(v => v != null) : [];
  s += txt(X, fy + 25, `${fps} FPS`, { s: 12.5, w: 700, f: fps >= 60 ? GOOD : NGC.warn });
  s += P ? txt(X, by + 27, last.stall ? 'waiting' : `${last.ready} ready`, { s: 12.5, w: 700, f: last.stall ? NGC.bad : last.ready >= 2 ? '#eef5f6' : NGC.warn })
    : txt(X, by + 27, last.view === 'none' ? 'empty' : `${last.depth.toFixed(1)} of 3`, { s: 12.5, w: 700, f: last.view === 'none' ? NGC.bad : last.depth < 1 ? NGC.warn : '#eef5f6' });
  s += txt(X, py + 27, P ? `${Math.round(Math.min(...pg))}–${Math.round(Math.max(...pg))} ms` : `${Math.round(last.rtt)} ms`, { s: 12.5, w: 700, f: netPing(P ? Math.max(...pg) : last.rtt) });
  // read-out
  const t = NG.tot, V1 = X + 84, V2 = g.C2 + 72, row = (i, v, c = '#eef5f6', x2) => txt(x2 ? V2 : i >= 3 ? X + 106 : V1, g.ty + i * 18, v, { s: 12.5, w: 600, f: c });
  s += row(0, `${fps}  ·  ${(ten.reduce((a, b) => a + b.fa, 0) / ten.length).toFixed(1)} ms, worst ${fw.toFixed(1)} ms`);
  if (P) { const med = ngMed(pg), lastWait = t.last ? ngT(t.last) : '';
    s += row(0, `${Math.round(Math.min(...pg))} / ${Math.round(med)} / ${Math.round(Math.max(...pg))} ms`, '#eef5f6', 1);
    s += row(1, `${(ten.reduce((a, b) => a + b.sim, 0) / ten.length).toFixed(1)} ms  ·  speed +0/+0  ·  top +3`) + row(1, `in ${kbs('in')}  ·  out ${kbs('out')} kB/s`, '#eef5f6', 1);
    s += row(2, `${last.stall ? 0 : last.ready} ready  ·  ${last.pend} on the way  ·  0 queued`) + row(2, `0.4 %  ·  ${(ten.reduce((a, b) => a + b.res, 0)).toFixed(0)} resends/s`, '#eef5f6', 1);
    if (last.stall) { let j = H.length - 1; while (j > 0 && H[j - 1].stall) j--; s += row(3, `${ngName(last.who)}  ·  ${Math.round(last.ping[last.who])} ms, relayed  ·  ${((H.length - j) / 10).toFixed(1)} s so far`, NGC.bad); }
    else s += row(3, 'nobody', GOOD);
    s += row(4, `${t.stalls} this game, ${(t.stallMs / 1000).toFixed(1)} s in all  ·  last at ${lastWait} for ${ngName(t.who)}`);
  } else { const jit = Math.max(...ten.map(b => b.rtt)) - Math.min(...ten.map(b => b.rtt)), l95 = [...t.lateMs].sort((a, b) => a - b)[Math.floor(t.lateMs.length * .95)] || 0;
    s += row(0, `${Math.round(last.rtt)} ms  ·  jitter ${Math.round(jit)} ms`, '#eef5f6', 1);
    s += row(1, `beat ${last.beat}  ·  ${ngT(last.beat)}  ·  speed +0`) + row(1, `in ${kbs('in')}  ·  out ${kbs('out')} kB/s`, '#eef5f6', 1);
    s += row(2, `${last.view === 'none' ? 'empty' : last.depth.toFixed(1) + ' beats'}, target 3  ·  adaptive`) + row(2, `${t.late} views  ·  95 % in ${Math.round(l95)} ms`, '#eef5f6', 1);
    s += row(3, `${t.made} made up  ·  ${t.under} missing (${(t.stallMs / 1000).toFixed(1)} s waited)  ·  ${t.catch} catch-up${t.catch === 1 ? '' : 's'}`, last.view === 'none' ? NGC.bad : '#eef5f6');
    s += row(4, 'on  ·  lead 2 beats  ·  the server answers an order in 2 beats');
    s += row(5, `${t.corr}  ·  average ${(t.corrSum / t.corr).toFixed(2)}, largest ${t.corrMax.toFixed(2)}  ·  ${t.snaps} snaps`); }
  if (L === 3) s += ngDetData(g);
  if (NG.hov != null && H[NG.hov]) s += ngCard(g, NG.hov);
  return s;
}

// Level 3: every other player's link, or the server's lanes and the prediction counts.
function ngDetData(g) {
  const { X, R, P, dy, x, w } = g, H = NG.h, last = H[H.length - 1], ten = H.slice(-10); let s = '';
  if (P) { NETC.slice(1).forEach((link, i) => { const [p, , , on, loss, res0] = link, path = netPath(link), cy = dy + 26 + i * 20 + 14, a = ARMY1[p];
      s += flag(a.f, a.c, X, cy - 12, 15) + txt(X + 22, cy, ngName(p), { s: 13, w: 700, f: !on ? '#ff7a6a' : last.who === p && last.stall ? '#ffd2cc' : '#eef5f6' });
      if (!on) { s += txt(R, cy, 'Not connected: its seat no longer counts', { s: 12.5, a: 'end', f: T.soft }); return; }
      const pg = last.ping[p]; s += txt(X + 232, cy, Math.round(pg) + ' ms', { s: 12.5, w: 700, a: 'end', f: netPing(pg) });
      s += `<path d="${H.map((b, j) => `${j ? 'L' : 'M'}${n(X + 240 + j / (NGN - 1) * 64)} ${n(cy - 1 - Math.min(1, b.ping[p] / 600) * 12)}`).join('')}" fill="none" stroke="${a.c}" stroke-width="1.1"/>`;
      s += txt(X + 352, cy, loss.toFixed(loss < 1 ? 2 : 1) + ' %', { s: 12.5, a: 'end', f: netLoss(loss) }) + txt(X + 410, cy, String(res0 + (p === 4 ? NG.tot.res - 4120 : 0)), { s: 12.5, a: 'end', f: res0 > 500 ? NGC.warn : '#eef5f6' });
      const ah = last.ahead[p]; s += txt(X + 462, cy, String(ah), { s: 12.5, w: 700, a: 'end', f: ah >= 2 ? '#eef5f6' : ah === 1 ? NGC.warn : NGC.bad }) + txt(X + 514, cy, String(last.behind[p]), { s: 12.5, a: 'end', f: '#eef5f6' });
      s += txt(X + 562, cy, ['+3', '+6', '+4', '+2', '+9', '+7', '+5'][i], { s: 12.5, a: 'end', f: '#eef5f6' }) + txt(R, cy, path === 'relayed' ? 'Relayed' : path === 'steam' ? 'Steam' : 'Direct', { s: 12.5, a: 'end', f: path === 'relayed' ? NGC.warn : '#eef5f6' }); });
  } else {
    const per = NGL.map((_, j) => ten.reduce((a, b) => a + b.lanes[j], 0) / ten.length * 10), tot = per.reduce((a, v) => a + v, 0), mx = Math.max(...per, 1);
    [...NGL.map(([nm], j) => [nm, per[j]]), ['All lanes', tot]].forEach(([nm, v], i) => { const cy = dy + 26 + i * 20 + 14, all = i === NGL.length;
      s += txt(X, cy, nm, { s: 13, w: all ? 700 : 600, f: '#eef5f6' }) + txt(X + 150, cy, (v / 1000).toFixed(1), { s: 12.5, w: 700, a: 'end', f: '#eef5f6' });
      if (!all) s += `<rect x="${X + 160}" y="${cy - 9}" width="${n(Math.max(1, v / mx * 90))}" height="9" rx="1.5" fill="${T.glow}" opacity=".7"/>` + txt(X + 300, cy, tot ? Math.round(v / tot * 100) + ' %' : '–', { s: 12.5, a: 'end', f: T.soft }); });
    const t = NG.tot, cx = x + w / 2 + 30, vx = R;
    [['Orders sent', t.cmds], ['Moves predicted', t.moves], ['Answered', t.answered], ['Refused or dropped', t.refused], ['Shown ahead of the beat', Math.round(t.led / t.shown * 100) + ' %'], ['Shown past the newest view', Math.round(t.past / t.shown * 100) + ' %'], ['Longest lead allowed', '8 beats'], ['Snaps', t.snaps]]
      .forEach(([k, v], i) => { const cy = dy + 26 + i * 20 + 14; s += txt(cx, cy, k, { s: 12.5, f: T.soft }) + txt(vx, cy, String(v), { s: 12.5, w: 700, a: 'end', f: '#eef5f6' }); });
  }
  return s;
}

// The held beat: a line through the lanes and a card to the left of the panel.
function ngCard(g, i) {
  const b = NG.h[i], P = g.P, cx = n(g.GX + (i + .5) * g.bw), top = g.ln.fr[0], bot = g.ln.pg[0] + g.ln.pg[1];
  const rows = [['Game time', ngT(b.beat) + '.' + (b.beat % 10)], ['Frame', `${b.fa.toFixed(1)} ms, worst ${b.fm.toFixed(1)}`]];
  if (P) { const pg = b.ping.map((v, p) => [v, p]).filter(([v]) => v != null).sort((a, c) => c[0] - a[0]);
    rows.push(['Sim step', b.sim.toFixed(1) + ' ms'], ['Beats in hand', b.stall ? 'none' : String(b.ready)], ['Sim waited', b.stall ? `${b.stall} ms, for ${ngName(b.who)}` : 'no'], ['Slowest ping', `${ngName(pg[0][1])} ${Math.round(pg[0][0])} ms`], ['Resends', String(b.res)], ['In / out', `${Math.round(b.in)} / ${Math.round(b.out)} bytes`]); }
  else rows.push(['View', { real: 'on time', late: `late by ${Math.round(b.lateMs)} ms`, made: 'made up from the last two', none: 'none: the display waited', burst: 'five at once (after the wait)' }[b.view]], ['Buffer', b.view === 'none' ? 'empty' : `${b.depth.toFixed(1)} beats${b.catch ? ', catching up 3 % faster' : ''}`], ['Round trip', Math.round(b.rtt) + ' ms'], ['Correction', b.corr ? b.corr.toFixed(2) + ' (faded in 150 ms)' : 'none'], ['In / out', `${Math.round(b.in)} / ${Math.round(b.out)} bytes`]);
  const cw = 300, ch = 34 + rows.length * 18, x0 = g.x - cw - 14, y0 = Math.min(NGY - ch, top - 6), d = box(x0, y0, cw, ch, 6);
  let s = `<path d="M${cx} ${top - 4}V${bot + 4}" stroke="#fff" stroke-width="1.2" opacity=".85"/>`;
  s += `<path d="${d}" fill="#04080a" fill-opacity=".92" stroke="${T.glow}" stroke-opacity=".8"/>` + txt(x0 + 14, y0 + 22, 'Beat ' + b.beat, { s: 14, w: 700, f: T.glow });
  rows.forEach(([k, v], j) => { s += txt(x0 + 14, y0 + 44 + j * 18, k, { s: 12, f: T.soft }) + txt(x0 + 118, y0 + 44 + j * 18, v, { s: 12.5, w: 600, f: '#eef5f6' }); });
  return s;
}
function ngHover(e) {
  const r = e.target.closest?.('#nggr'); let i = null;
  if (r) { const g = ngGeo(); i = Math.max(0, Math.min(NG.h.length - 1, Math.floor((pt(e)[0] - g.GX) / g.bw))); }
  if (i !== NG.hov) { NG.hov = i; ngDraw(); }
}
function ngClick(id) {
  if (/^ng_m_/.test(id)) { const m = id.slice(5); if (m !== NG.mode) { NG.mode = m; ngReset(); } }
  else if (/^ng_l_/.test(id)) NG.lvl = +id[5];
  else if (id === 'ng_cyc') NG.lvl = NG.lvl % 3 + 1;
  else if (id === 'ng_ev') { if (!NG.ev) NG.ev = 1; NG.run = 1; }
  else if (id === 'ng_run') NG.run = !NG.run;
  else return false;
  render(); return true;
}

// The original: today's stats table (ren_ShowNetworkStats, which F11's Connectivity window turns on; F9 in FAF's
// alternative key map), white Courier on half-black at the upper right, over the scoreboard. A client-server game
// shows the server's lanes there instead. Drawn from the panel's code with the same numbers, not captured.

// #netgraph/uef/after/cs/l3/stall opens a case directly.
{ const r = location.hash.slice(1).split('/'); if (r.includes('cs')) NG.mode = 'cs'; if (r.includes('steam')) NG.mode = 'steam'; const q = r.find(q => /^l[0123]$/.test(q)); if (q) NG.lvl = +q[1]; if (r.includes('still')) NG.run = 0; if (r.includes('stall')) { NG.demo = 1; NG.run = 0; } }
setInterval(() => { if (V.scr !== 'netgraph' || !NG.run || NG.hov != null || document.hidden) return; ngStep(); ngDraw(); }, 100);
addEventListener('keydown', e => { if (V.scr === 'netgraph' && e.key === 'F11' && e.shiftKey) { e.preventDefault(); NG.lvl = (NG.lvl + 1) % 4; render(); } }); // the game's Shift+F11
