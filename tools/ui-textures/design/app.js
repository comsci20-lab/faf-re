const $ = s => document.querySelector(s), svg = $('#stage');
const V = { scr: 'hud', fac: 'uef', mode: 'wipe', wipe: 960, vb: [0, 0, 1920, 1080] };
const SCR = {
  hud: { vb: [0, 0, 1920, 1080], before: f => 'hud_' + f, draw: hud, note: 'Every panel sits on the pixels it has today. Factions change only the colour of the light. Buttons react to the pointer, and the FPS readout in the scoreboard opens a graph.' },
  score: { vb: [1416, 0, 504, 283.5], before: f => 'hud_' + f, draw: hud, note: 'The FPS meter uses the empty middle of the header, so nothing moves. Click it for the graph: the portraits below slide down, as they already do when the player list grows.' },
  menu: { vb: [0, 0, 1920, 1080], before: () => 'menu', draw: () => hud() + opened(gamemenu), note: 'The original here is our current flat menu. The remaster keeps the same list on glass buttons in a light glass window.' },
  options: { vb: [0, 0, 1920, 1080], before: () => 'options', draw: () => hud() + opened(options), note: 'Drag any side or corner to resize, the title to move, double-click the title for the first size. More rows show as it grows, in two columns when wide.' },
  end: { vb: [0, 0, 1920, 1080], before: () => ES.page ? ['', 'end_chart', 'end_graph', 'end_dual'][ES.page] : ['end_general', 'end_units', 'end_resources'][ES.sub], draw: endscore, note: 'FAF\'s four pages and its 24 graph statistics, in the metal design. Point at the graph for everyone\'s value at that time; click a name to pick out its line. The original side shows the page captured from the game.' },
  replay: { vb: [0, 0, 1920, 1080], old: () => replayOld(), draw: () => replay(), note: 'Rest the pointer on the bar for the events view, or click Events to keep it open. Click a moment to go there, five seconds early. The match is made up, and the original here is put together from captures.' },
};
const opened = f => `<g id="dlg" class="${S.open ? 'draw' : ''}">${f()}</g>`;
function render() {
  T = F[V.fac]; uid = 0; const c = SCR[V.scr];
  svg.innerHTML = `<defs>${defs()}<radialGradient id="ivig"><stop offset=".45" stop-color="#000" stop-opacity=".1"/><stop offset="1" stop-color="#000" stop-opacity=".62"/></radialGradient><clipPath id="wl"><rect id="wlr" width="${V.wipe}" height="1080"/></clipPath></defs>
    <g id="after"><image href="${IMG.world}" width="1920" height="1080"/>${c.draw()}</g><g id="before" clip-path="url(#wl)">${c.old ? c.old() : `<image href="${IMG[c.before(V.fac)]}" width="1920" height="1080"/>`}</g><path id="hl" stroke="#fff" vector-effect="non-scaling-stroke" stroke-width="2"/>`;
  setMode(); perfDraw();
  for (const [a, v] of [['scr', V.scr], ['fac', V.fac]]) document.querySelectorAll(`[data-${a}]`).forEach(e => e.setAttribute('aria-pressed', e.dataset[a] === v));
  $('#note').textContent = c.note; $('#late').setAttribute('aria-pressed', S.late);
}
function setMode() {
  const p = V.mode === 'wipe', w = V.mode === 'before' ? 1920 : p ? V.wipe : 0;
  $('#wlr').setAttribute('width', w); $('#before').style.display = w ? '' : 'none'; $('#hl').setAttribute('d', p ? `M${w} 0V1080` : 'M0 0');
  svg.setAttribute('viewBox', V.vb.join(' ')); $('#knob').hidden = !p; $('#knob').style.left = (V.wipe - V.vb[0]) / V.vb[2] * 100 + '%';
  $('#tagL').hidden = V.mode === 'after'; $('#tagR').hidden = V.mode === 'before';
  document.querySelectorAll('[data-mode]').forEach(e => e.setAttribute('aria-pressed', e.dataset.mode === V.mode));
  $('#zoom').textContent = Math.round(1920 / V.vb[2] * 100) + '%';
}
const fit = () => { V.vb = [...SCR[V.scr].vb]; V.wipe = V.vb[0] + V.vb[2] / 2; };
function go(s) { V.scr = s; fit(); S.open = 1; render(); S.open = 0; }
document.querySelectorAll('[data-scr]').forEach(e => e.onclick = () => go(e.dataset.scr));
document.querySelectorAll('[data-fac]').forEach(e => e.onclick = () => { V.fac = e.dataset.fac; render(); });
document.querySelectorAll('[data-mode]').forEach(e => e.onclick = () => { V.mode = e.dataset.mode; setMode(); });
$('#late').onclick = () => { S.late = !S.late; render(); };
$('#fit').onclick = () => { fit(); setMode(); };
const pt = e => { const r = svg.getBoundingClientRect(); return [V.vb[0] + (e.clientX - r.left) / r.width * V.vb[2], V.vb[1] + (e.clientY - r.top) / r.height * V.vb[3]]; };
function view(x, y, w) { // keeps the slider at its place on the screen
  const f = (V.wipe - V.vb[0]) / V.vb[2]; w = Math.min(1920, Math.max(160, w)); const h = w * .5625;
  V.vb = [Math.min(1920 - w, Math.max(0, x)), Math.min(1080 - h, Math.max(0, y)), w, h]; V.wipe = V.vb[0] + f * w; setMode();
}
svg.addEventListener('wheel', e => { e.preventDefault(); const [x, y] = pt(e), b = V.vb; if (V.scr === 'options' && O.max && x > O.list[0] && x < O.list[0] + O.list[2] && y > O.list[1] && y < O.list[1] + O.list[3]) return scrollTo(O.s + Math.sign(e.deltaY)); const w = Math.min(1920, Math.max(160, b[2] * Math.exp(e.deltaY * .0012))), r = w / b[2]; view(x - (x - b[0]) * r, y - (y - b[1]) * r, w); }, { passive: false });
let drag = null, prev = 0;
$('#knob').onpointerdown = e => { drag = { k: 'wipe' }; e.preventDefault(); };
svg.onpointerdown = e => { if (V.scr === 'replay' && !e.target.closest('.b:not([data-sp])')) { if (e.target.closest('[data-tl]')) { R.rest = null; if (R.near) { const t = R.near.t - 5; R.mx = null; return seek(t); } drag = { k: 'tl' }; return tlMove(e, 1); } if (e.target.closest('[data-sp]')) { drag = { k: 'sp' }; return spMove(e); } } const rz = e.target.closest('[data-rz]'); if (rz) { const [x, y] = pt(e); drag = { k: 'rz', d: rz.dataset.rz, o: { ...O }, x, y }; return; } if (e.target.closest('[data-sb]')) { drag = { k: 'sb' }; return barTo(e); } const sl = e.target.closest('[data-sl]'); if (sl) { drag = { k: 'sl', i: +sl.dataset.sl }; slide(e); } else drag = { k: 'pan', x: e.clientX, y: e.clientY, b: [...V.vb], t: e.target }; };
function slide(e) { const r = OPTS[optTab][1][drag.i], v = Math.round(r.a + Math.min(1, Math.max(0, (pt(e)[0] - r.gx) / r.gw)) * (r.b - r.a)); if (v !== r.v) { r.v = v; dlgDraw(); hint(drag.i); } }
function scrollTo(s) { s = Math.min(O.max, Math.max(0, Math.round(s))); if (s !== O.s) { O.s = s; dlgDraw(); } }
svg.addEventListener('dblclick', e => { if (e.target.closest?.('[data-rz=m]')) { Object.assign(O, O0); dlgDraw(); } });
svg.addEventListener('pointerleave', () => { if (!drag && V.scr === 'replay') pointerOnBar(-1, -1); });
const hint = i => { const h = $('#hint'); if (h) h.textContent = hintText(i); };
svg.addEventListener('pointerover', e => { if (V.scr === 'options' && !drag) { const r = e.target.closest?.('[data-hint]'); hint(r ? +r.dataset.hint : -1); } });
function barTo(e) { const [b0, bh, th] = O.bar; scrollTo((pt(e)[1] - b0 - th / 2) / (bh - th) * O.max); }
function tlMove(e) { R.mx = pt(e)[0]; seek((R.mx - TX) / TW * R.end); }
function spMove(e) { const v = Math.round(Math.min(1, Math.max(0, (pt(e)[0] - 1512) / 336)) * 20) - 10; if (v !== R.sp) { R.sp = v; render(); } }
function hoverTl(e) { const q = e.target.closest?.('[data-ev]'), h = q ? +q.dataset.ev : null, o = !q && e.target.closest?.('[data-tl]') ? pt(e)[0] : null; if (h === R.hov && o === R.mx) return; const c = h !== R.hov; R.hov = h; R.mx = o; c ? tlDraw() : tlCard(); }
addEventListener('pointermove', e => {
  if (V.scr === 'end' && !drag) { const g = e.target.closest?.('#esgr'); esCursor(g ? pt(e)[0] : null); esCard(e.target.closest?.('[data-hc]'), pt(e)); }
  if (V.scr === 'replay' && !drag) { hoverTl(e); pointerOnBar(...pt(e), !!e.target.closest?.('.b')); } if (!drag) return; if (drag.k === 'rz') { const [x, y] = pt(e); O.drag = drag.d !== 'm'; optResize(drag.d, drag.o, x - drag.x, y - drag.y); return dlgDraw(); } if (drag.k === 'sb') return barTo(e); if (drag.k === 'sl') return slide(e); if (drag.k === 'tl') return tlMove(e, 1); if (drag.k === 'sp') return spMove(e);
  if (drag.k === 'wipe') { V.wipe = Math.min(V.vb[0] + V.vb[2], Math.max(V.vb[0], pt(e)[0])); return setMode(); }
  const r = svg.getBoundingClientRect(), dx = e.clientX - drag.x, dy = e.clientY - drag.y; if (Math.hypot(dx, dy) > 4) drag.moved = 1;
  if (drag.moved && V.vb[2] < 1920) view(drag.b[0] - dx / r.width * V.vb[2], drag.b[1] - dy / r.height * V.vb[3], V.vb[2]);
});
addEventListener('pointercancel', () => drag = null);
addEventListener('pointerup', () => {
  const d = drag; drag = null; if (O.drag) { O.drag = false; dlgDraw(); } if (!d || d.k !== 'pan' || d.moved) return; const b = d.t.closest?.('.b'), id = b?.dataset.id; if (!id) return;
  if (b.dataset.ev) { const g = R.gs[+b.dataset.ev]; R.hov = null; return seek(g.ev[0].t - 5); } if (id === 'r_play') { R.play = !R.play; return tlDraw(); } if (id === 'r_prev') return step(-1); if (id === 'r_next') return step(1); if (id === 'r_eye') { R.ahead = !R.ahead; return tlDraw(); } if (id === 'r_exp') return setOpen(!R.pin, !R.pin); if (id === 'r_graph') { R.graph = !R.graph; return tlDraw(); } if (/^rf_/.test(id)) { const k = id[3]; R.off.has(k) ? R.off.delete(k) : R.off.add(k); return tlDraw(); }
  if (id === 'r_id' || id === 'es_id') { navigator.clipboard?.writeText('26928802'); const c = $(id === 'r_id' ? '#ridc' : '#esidc'); if (c) { c.textContent = 'Copied'; setTimeout(() => { if (c.isConnected) c.textContent = 'Copy'; }, 1400); } return; }
  if (/^r_f/.test(id)) { R.focus = +id.slice(3); return render(); }
  if (/^es_/.test(id)) { endClick(id); if (/^es_p/.test(id)) render(); return; }
  if (id === 'fps') S.perf = !S.perf; else if (b.dataset.opt) { optTab = +b.dataset.opt; O.s = 0; return dlgDraw(); } else if (b.dataset.set) { const [i, v] = b.dataset.set.split(':').map(Number); OPTS[optTab][1][i].v = v; dlgDraw(); return hint(i); }
  else if (id === 'tab_menu') return go('menu'); else if (id === 'gm2') return go('options'); else if (id === 'gmc' || /^ob[123]$/.test(id)) return go('hud'); else if (/^(gm|ob|sc|os)/.test(id)) return;
  else { const g = b.dataset.group; if (g) { document.querySelectorAll(`[data-group="${g}"]`).forEach(x => S.sel.delete(x.dataset.id)); S.sel.add(id); } else S.sel.has(id) ? S.sel.delete(id) : S.sel.add(id); }
  render();
});
addEventListener('keydown', e => { if (e.key === ' ' && !e.target.closest('button')) { e.preventDefault(); if (!e.repeat) { prev = V.mode; V.mode = 'before'; setMode(); } } else if ('123456'.includes(e.key)) go(Object.keys(SCR)[e.key - 1]); });
addEventListener('keyup', e => { if (e.key === ' ' && prev) { V.mode = prev; prev = 0; setMode(); } });
document.querySelectorAll('button').forEach(b => b.addEventListener('click', e => e.detail && b.blur()));
// The FPS meter runs on sample data: one frame time each tick.
let tick = 0; function sample() { tick++; return 6.6 + Math.sin(tick / 9) * .35 + Math.random() * .6 + (tick % 47 === 0 ? 8 : 0); }
for (let i = 0; i < 120; i++) S.hist.push(sample());
function perfDraw() {
  const sp = $('#fpsSpark'); if (!sp) return; const h = S.hist, avg = h.slice(-30).reduce((a, b) => a + b) / 30, fps = Math.round(1000 / avg), low = Math.round(1000 / [...h].sort((a, b) => b - a)[1]);
  const c = fps >= 60 ? GOOD : fps >= 30 ? '#ffc04a' : BAD, L = (w, H, cnt, mx) => h.slice(-cnt).map((v, i) => `${i ? 'L' : 'M'}${n(i / (cnt - 1) * w)} ${n(H - Math.min(1, v / mx) * H)}`).join('');
  sp.innerHTML = `<path d="${L(35, 13, 30, 15)}" fill="none" stroke="${c}" stroke-width="1.3" stroke-linejoin="round"/>`; $('#fpsNum').textContent = fps; $('#fpsNum').setAttribute('fill', c);
  const p = $('#perf'); if (!p) return; const W = 250, H = 44, g = L(W, H, 120, 20);
  p.innerHTML = `<rect x="-2" y="-1" width="${W + 4}" height="${H + 2}" fill="#03070a" fill-opacity=".75" stroke="${T.dim}" stroke-opacity=".5"/>` + [[16.7, '60'], [6.94, '144']].map(([v, l]) => `<path d="M0 ${n(H - v / 20 * H)}H${W}" stroke="${T.dim}" stroke-dasharray="2 4" opacity=".7"/>` + txt(W - 2, n(H - v / 20 * H + 9), l + ' FPS', { s: 8.5, a: 'end', f: T.soft })).join('') +
    `<path d="${g}L${W} ${H}L0 ${H}Z" fill="${c}" opacity=".16"/><path d="${g}" fill="none" stroke="${c}" stroke-width="1.4" stroke-linejoin="round"/>` + [['Frame time', avg.toFixed(1) + ' ms'], ['1% low', low + ' FPS'], ['Sim speed', '+0'], ['Ping', '48 ms']].map(([a, b], i) => txt(266, 8 + i * 12, a, { s: 12, f: T.soft }) + txt(374, 8 + i * 12, b, { s: 12, a: 'end', w: 700 })).join('');
}
setInterval(() => { S.hist.push(sample()); S.hist.shift(); if (!document.hidden) perfDraw(); }, 250);
{ const [a, b, c, ...r] = location.hash.slice(1).split('/'); if (SCR[a]) V.scr = a; if (F[b]) V.fac = b; if (c) V.mode = c; S.late = r.includes('late'); S.perf = r.includes('perf'); { const q = r.find(q => /^tab\d$/.test(q)); if (q) optTab = +q[3]; } if (r.includes('exp')) { R.open = R.pin = true; R.k = 1; } if (r.includes('graph')) R.graph = true; { const q = r.find(q => /^size/.test(q)); if (q) { const [x, y, w, h] = q.slice(4).split(',').map(Number); Object.assign(O, { x, y, w, h }); } } if (r.includes('nospoil')) R.ahead = false; { const q = r.find(q => /^page\d$/.test(q)); if (q) ES.page = +q[4]; } { const q = r.find(q => /^stat\d+$/.test(q)); if (q) ES.stat = +q.slice(4); } { const q = r.find(q => /^chart\d$/.test(q)); if (q) ES.chart = +q[5]; } { const q = r.find(q => /^sub\d$/.test(q)); if (q) ES.sub = +q[3]; } if (r.includes('dd')) ES.dd = true; if (r.includes('scan')) R.scan = R.end; { const q = r.find(q => /^hov\d+$/.test(q)); if (q) setTimeout(() => { R.hov = +q.slice(3); tlDraw(); }, 60); } go(V.scr); const z = r.find(q => q.startsWith('z')); if (z) { const [x, y, w] = z.slice(1).split(',').map(Number); view(x, y, w); } }
