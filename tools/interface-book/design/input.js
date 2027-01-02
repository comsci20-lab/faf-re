svg.addEventListener('wheel', e => { e.preventDefault(); const [x, y] = pt(e); if (V.scr === 'patchnotes' && pnWheel(x, y, e.deltaY)) return; if (V.scr === 'options' && O.max && x > O.list[0] && x < O.list[0] + O.list[2] && y > O.list[1] && y < O.list[1] + O.list[3]) return scrollTo(O.s + Math.sign(e.deltaY)); if (sbWheel(x, y, e.deltaMode ? e.deltaY * 34 : e.deltaY * .8)) return; }, { passive: false });
let drag = null;
svg.onpointerdown = e => { W.shift = e.shiftKey; { const q = e.target.closest('[data-sbt]'); if (q) { drag = { k: 'sbt', key: q.dataset.sbt }; return sbDrag(drag.key, pt(e)[1]); } } if (V.scr === 'replay' && !e.target.closest('.b:not([data-sp])')) { if (e.target.closest('[data-tl]')) { R.rest = null; if (R.near) { const t = R.near.t - 5; R.mx = null; return seek(t); } drag = { k: 'tl' }; return tlMove(e, 1); } if (e.target.closest('[data-sp]')) { drag = { k: 'sp' }; return spMove(e); } } const rz = e.target.closest('[data-rz]'); if (rz) { const [x, y] = pt(e); drag = { k: 'rz', d: rz.dataset.rz, o: { ...win() }, x, y }; return; } if (e.target.closest('[data-sb]')) { drag = { k: 'sb' }; return barTo(e); } const ws = e.target.closest('[data-wsl]'); if (ws) { drag = { k: 'wsl', el: ws }; return dragSlider(e, ws); } const sl = e.target.closest('[data-sl]'); if (sl) { drag = { k: 'sl', i: +sl.dataset.sl }; slide(e); } else drag = { k: 'pan', x: e.clientX, y: e.clientY, t: e.target }; };
function slide(e) { const r = OPTS[optTab][1][drag.i], v = Math.round(r.a + Math.min(1, Math.max(0, (pt(e)[0] - r.gx) / r.gw)) * (r.b - r.a)); if (v !== r.v) { r.v = v; /^Glass/.test(r.t) ? render() : dlgDraw(); hint(drag.i); } }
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
  if (V.scr === 'netgraph' && !drag) ngHover(e);
  if (V.scr === 'launcher' && !drag) lnHover(e);
  if (V.scr === 'replay' && !drag) { hoverTl(e); pointerOnBar(...pt(e), !!e.target.closest?.('.b')); } if (!drag) return; if (drag.k === 'rz') { const [x, y] = pt(e); win().drag = drag.d !== 'm'; optResize(drag.d, drag.o, x - drag.x, y - drag.y); return dlgDraw(); } if (drag.k === 'sb') return barTo(e); if (drag.k === 'sbt') return sbDrag(drag.key, pt(e)[1]); if (drag.k === 'wsl') return dragSlider(e, drag.el); if (drag.k === 'sl') return slide(e); if (drag.k === 'tl') return tlMove(e, 1); if (drag.k === 'sp') return spMove(e);
  if (Math.hypot(e.clientX - drag.x, e.clientY - drag.y) > 4) drag.moved = 1;
});
addEventListener('pointercancel', () => drag = null);
addEventListener('pointerup', () => {
  const d = drag; drag = null; if (win().drag) { win().drag = false; dlgDraw(); } if (!d || d.k !== 'pan' || d.moved) return; const b = d.t.closest?.('.b'), id = b?.dataset.id; if (!id) return; if (flowClick(id)) return;
  if (b.dataset.ev) { const g = R.gs[+b.dataset.ev]; R.hov = null; return seek(g.ev[0].t - 5); } if (id === 'r_play') { R.play = !R.play; return tlDraw(); } if (id === 'r_prev') return step(-1); if (id === 'r_next') return step(1); if (id === 'r_eye') { R.ahead = !R.ahead; return tlDraw(); } if (id === 'r_exp') return setOpen(!R.pin, !R.pin); if (id === 'r_graph') { R.graph = !R.graph; return tlDraw(); } if (/^rf_/.test(id)) { const k = id[3]; R.off.has(k) ? R.off.delete(k) : R.off.add(k); return tlDraw(); }
  if (id === 'r_id' || id === 'es_id') { navigator.clipboard?.writeText('26928802'); const c = $(id === 'r_id' ? '#ridc' : '#esidc'); if (c) { c.textContent = 'Copied'; setTimeout(() => { if (c.isConnected) c.textContent = 'Copy'; }, 1400); } return; }
  if (/^r_f/.test(id)) { R.focus = +id.slice(3); return render(); }
  if (/^es_/.test(id)) { endClick(id); if (/^es_p/.test(id)) render(); return; }
  if (/^hb_/.test(id) && hbClick(id)) return;
  if (/^(ds|cn)_/.test(id) && dlgClick(id)) return;
  if (/^(ch|dp)_/.test(id) && socialClick(id)) return;
  if (/^(rv|sv)_/.test(id) && voteClick(id)) return;
  if (/^(qd|lb|co|sk|tx)_/.test(id) && feClick(id)) return;
  if (/^ng_/.test(id) && ngClick(id)) return;
  if (/^pn_/.test(id) && pnClick(id)) return;
  if (/^ln_/.test(id) && lnClick(id)) return;
  if (id === 'fps') S.perf = !S.perf; else if (b.dataset.opt) { optTab = +b.dataset.opt; O.s = 0; return dlgDraw(); } else if (b.dataset.set) { const [i, v] = b.dataset.set.split(':').map(Number); const r = OPTS[optTab][1][i]; r.v = v; /^Glass/.test(r.t) ? render() : dlgDraw(); return hint(i); }
  else if (id === 'tab_menu') return go('menu'); else if (id === 'gm2') return go('options'); else if (id === 'gmc' || /^ob[123]$/.test(id)) return go('hud'); else if (/^(gm|ob|sc|os)/.test(id)) return;
  else { const g = b.dataset.group; if (g) { document.querySelectorAll(`[data-group="${g}"]`).forEach(x => S.sel.delete(x.dataset.id)); S.sel.add(id); } else S.sel.has(id) ? S.sel.delete(id) : S.sel.add(id); }
  render();
});
addEventListener('keydown', e => { if (V.scr === 'hotbuild' && hbKeyDown(e)) return; if (V.scr === 'save' && saveKey(e)) return; if (flowKey(e)) { e.preventDefault(); return; } if (V.scr === 'patchnotes' && pnKey(e)) return; });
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
