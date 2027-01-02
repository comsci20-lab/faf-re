// ---- Hotbuild sets: one key builds a set's units; each press takes the next row. After ReUI.Hotbuild (HotBuild
// Overhaul, its per-tech version): rows per faction, templates in sets (marked yellow), Fill to make a row for every
// faction from one entry, and for factories a row per layer and tech (a T2 land factory builds its T2 row). The mod
// dropped sharing a set: one with templates is too long to send. ----
const HBF = ['uef', 'cybran', 'aeon', 'seraphim'], HBN = { uef: 'UEF', cybran: 'Cybran', aeon: 'Aeon', seraphim: 'Seraphim' };
const TPL = '#ffd24a';
// A cell: [blueprint, name] for a unit, ['tpl', name, picture] for a template, null for empty. Units per faction in
// the order of HBF; Fill copies the first filled cell's unit across by its role.
const HBU = {
  mex1: [['ueb1103', 'urb1103', 'uab1103', 'xsb1103'], 'Mass Extractor', 'T1'], mex2: [['ueb1202', 'urb1202', 'uab1202', 'xsb1202'], 'Mass Extractor', 'T2'],
  pgen3: [['ueb1301', 'urb1301', 'uab1301', 'xsb1301'], 'Power Generator', 'T3'], shield: [['ueb4202', 'urb4202', 'uab4202', 'xsb4202'], 'Shield Generator', 'T2'],
  aa: [['ueb2301', 'urb2301', 'uab2301', 'xsb2301'], 'Point Defense', 'T2'],
  eng2: [['uel0208', 'url0208', 'ual0208', 'xsl0208'], 'Engineer', 'T2'], eng3: [['uel0309', 'url0309', 'ual0309', 'xsl0309'], 'Engineer', 'T3'],
  tank: [['uel0201', 'url0107', 'ual0201', 'xsl0201'], 'Tank', 'T1'], asf: [['uea0303', 'ura0303', 'uaa0303', 'xsa0303'], 'Air Superiority', 'T3'],
  frig: [['ues0103', 'urs0103', 'uas0103', 'xss0103'], 'Frigate', 'T1'], gate: [['ueb0304', 'urb0304', 'uab0304', 'xsb0304'], 'Quantum Gateway', 'T3'],
  land2: [['uel0202', 'url0202', 'ual0202', 'xsl0203'], 'Heavy Tank', 'T2'], land3: [['uel0303', 'url0303', 'ual0303', 'xsl0303'], 'Assault Bot', 'T3'],
  bomb: [['uea0103', 'ura0103', 'uaa0103', 'xsa0103'], 'Attack Bomber', 'T1'], gun: [['uea0203', 'ura0203', 'uaa0203', 'xsa0203'], 'Gunship', 'T2'],
  dest: [['ues0201', 'urs0201', 'uas0201', 'xss0201'], 'Destroyer', 'T2'], bship: [['ues0302', 'urs0302', 'uas0302', 'xss0302'], 'Battleship', 'T3'],
  sacu: [['uel0301', 'url0301', 'ual0301', 'xsl0301'], 'Support Commander', 'T3'],
};
// The factory layers: their rows by tech, top to bottom, as the mod lists them.
const HBL = [['Land', ['T3', 'T2', 'T1']], ['Air', ['T3', 'T2', 'T1']], ['Naval', ['T3', 'T2', 'T1']], ['Gate', ['T3']]];
const HBLN = { Land: 'Land layer', Air: 'Air layer', Naval: 'Naval layer', Gate: 'Quantum Gate' };
const all4 = r => HBF.map(f => u(r, f)), none4 = () => [null, null, null, null];
const emptyLayers = () => Object.fromEntries(HBL.map(([k, t]) => [k, t.map(none4)]));
function u(r, f) { return { r, f }; }
const tp = (name, r, f) => ({ tpl: name, r, f });
const HB = {
  set: 0, picked: null, saved: 0, open: { eng: true, Land: true, Air: true, Naval: false, Gate: false },
  sets: [
    { name: 'Mass and T2 engineer', key: 'M', eng: [[tp('Mex with storages', 'mex2', 'uef'), null, null, null], [u('mex2', 'uef'), u('mex2', 'cybran'), u('mex2', 'aeon'), u('mex2', 'seraphim')], [u('mex1', 'uef'), u('mex1', 'cybran'), null, null], [null, null, null, null]],
      act: '', lay: { ...emptyLayers(), Land: [none4(), all4('eng2'), none4()], Gate: [[u('eng3', 'uef'), null, null, null]] } },
    { name: 'Power and shields', key: 'P', eng: [[u('pgen3', 'uef'), u('pgen3', 'cybran'), u('pgen3', 'aeon'), u('pgen3', 'seraphim')], [tp('Shielded power', 'shield', 'uef'), tp('Shielded power', 'shield', 'cybran'), null, null], [null, null, null, null], [null, null, null, null]],
      act: '', lay: emptyLayers() },
    { name: 'Front line', key: 'G', eng: [[u('aa', 'uef'), null, null, null], [null, null, null, null], [null, null, null, null], [null, null, null, null]],
      act: 'Select all idle factories', lay: { Land: [all4('land3'), all4('land2'), all4('tank')], Air: [all4('asf'), [u('gun', 'uef'), u('gun', 'cybran'), u('gun', 'aeon'), null], all4('bomb')], Naval: [all4('bship'), all4('dest'), [u('frig', 'uef'), u('frig', 'cybran'), null, null]], Gate: [all4('sacu')] } },
    { name: 'Defences', key: 'D', eng: [[null, null, null, null], [null, null, null, null], [null, null, null, null], [null, null, null, null]], act: '', lay: emptyLayers() },
  ],
};
const bpOf = c => HBU[c.r][0][HBF.indexOf(c.f)];
const ORD = ['1st', '2nd', '3rd', '4th'];

// The window's place and size: dragged by its title, resized from any side or corner, as the Options window.
const HB0 = { x: 250, y: 62, w: 1420, h: 944 }, HBW = { ...HB0 }, HBMIN = [1060, 640];
const fitText = (t, px, size) => { const max = Math.floor(px / (size * .56)); return t.length <= max ? t : t.slice(0, Math.max(1, max - 1)) + '…'; };

// One cell of the grid: the unit's picture, name and blueprint; a template marked in yellow; an empty slot dashed.
// Narrow cells drop the blueprint first, then the name (it stays in the tooltip).
function hbCell(c, x, y, w, h, f, id) {
  const col = F[f].glow, on = HB.picked === id;
  let s = `<path d="${box(x, y, w, h, 6)}" fill="${col}" fill-opacity="${c ? .07 : .02}" stroke="${on ? '#fff' : col}" stroke-opacity="${on ? .95 : c ? .55 : .28}" ${c ? '' : 'stroke-dasharray="5 4"'}/>`;
  if (!c) return btn(id, 'Empty: pick a unit or a template for this press', s + txt(x + w / 2, y + h / 2 + 5, '+', { s: 18, a: 'middle', f: col, x: 'opacity=".45"' }));
  const bp = bpOf(c), p = 4, ps = h - p * 2, name = c.tpl ?? HBU[c.r][1], tx = x + ps + p + 10, room = x + w - 8 - tx, mid = y + h / 2;
  s += `<clipPath id="hbc${++uid}"><path d="${box(x + p, y + p, ps, ps, 4)}"/></clipPath><g clip-path="url(#hbc${uid})"><rect x="${x + p}" y="${y + p}" width="${ps}" height="${ps}" fill="#05080a"/><image href="${IMG['u_' + bp]}" x="${x + p}" y="${y + p}" width="${ps}" height="${ps}" class="ui"/></g>`;
  if (c.tpl) s += `<path d="${box(x + p, y + p, ps, ps, 4)}" fill="none" stroke="${TPL}" stroke-width="1.6"/>` + at(x + p + ps - 19, y + p + 2, 17, `<g color="${TPL}">${I.tpl}</g>`);
  const two = h >= 46, ty = two ? mid - 7 : mid + 4;
  if (c.tpl) s += room >= 64 ? `<path d="${box(tx, ty - 13, 62, 17, 3)}" fill="${TPL}" fill-opacity=".16" stroke="${TPL}" stroke-opacity=".7"/>` + txt(tx + 31, ty, 'Template', { s: 11.5, w: 700, a: 'middle', f: TPL }) : '';
  else s += txt(tx, ty, HBU[c.r][2], { s: 12, w: 700, f: col });
  if (room >= 150 + 52) s += txt(x + w - 8, ty, bp, { s: 11, a: 'end', f: T.soft });
  if (two && room >= 60) s += txt(tx, mid + 14, fitText(name, room, 14), { s: 14, w: 700, f: '#eef4f5' });
  return btn(id, `${name} (${c.tpl ? 'template' : bp}). ` + (c.tpl ? 'Everything in it is placed at once.' : 'Click to pick, then Fill to use it for every faction.'), s);
}

// Keys the game already uses (the orders panel's), so a set given one of them says what it takes over.
const HBTAKEN = { A: 'Attack', Q: 'Patrol', S: 'Stop', I: 'Assist', R: 'Reclaim', C: 'Capture', E: 'Repair', Tab: 'Move', '[': 'Call transport' };
// The set's key: a large cap; click it and press a key (with Ctrl, Alt or Shift if wanted) to change it here.
function hbKey(set, x, y, Rr) {
  const k = HB.listen ? 'Press a key' : set.key, w = HB.listen ? 132 : Math.max(46, 24 + set.key.length * 13), h = 38, lit = HB.listen;
  let s = txt(x, y + 26, 'Key', { s: 13, f: T.soft });
  s += btn('hb_key', 'Click, then press the key for this set', `<rect x="${x + 36}" y="${y - 2}" width="${w + 4}" height="${h + 6}" fill="transparent"/>` + (lit ? `<path d="${box(x + 38, y, w, h, 6)}" fill="${T.glow}" opacity=".45" filter="url(#bl4)"/>` : '') +
    `<path d="${box(x + 38, y + 3, w, h, 6)}" fill="#000" opacity=".6"/><path class="rim" d="${box(x + 38, y, w, h, 6)}" fill="url(#btnFace)" stroke="${lit ? T.core : T.dim}" stroke-width="${lit ? 1.6 : 1.2}"/><path d="M${x + 44} ${y + 3.5}H${x + 32 + w}" stroke="#fff" opacity=".22"/>` +
    txt(x + 38 + w / 2, y + (lit ? 24 : 27), k, { s: lit ? 14 : 20, w: 700, a: 'middle', f: lit ? T.core : '#f4fbfc' }));
  const other = HB.sets.find(o => o !== set && o.key === set.key), taken = HBTAKEN[set.key], tx = x + 52 + w;
  if (HB.listen) s += txt(tx, y + 25, 'Esc keeps ' + set.key, { s: 13, f: T.soft });
  else if (taken || other) s += `<g transform="translate(${tx} ${y + 11})" fill="none" stroke="#ffb04a" stroke-width="1.8"><path d="M8 0L16 15H0Z" stroke-linejoin="round"/><path d="M8 5.5v4M8 11.5v1"/></g>` +
    txt(tx + 24, y + 25, fitText(taken ? `Also ${taken}: this set takes it over` : `Also the key of “${other.name}”`, Rr - tx - 24, 13.5), { s: 13.5, w: 600, f: '#ffc07a' });
  else s += txt(tx, y + 25, 'Also listed in Key Bindings', { s: 13, f: T.dim });
  return s;
}

function hotbuild() {
  const { x: X, y: Y, w: W, h: H } = HBW, cx0 = X + W / 2, L = X + 40, Rr = X + W - 40, set = HB.sets[HB.set], bot = Y + H - 100;
  let s = dimWorld(.38) + holoWin(X, Y, W, H, Math.min(210, W * .16)) + `<rect data-rz="m" x="${X + 40}" y="${Y + 12}" width="${W - 80}" height="52" fill="transparent" style="cursor:move"/><g pointer-events="none">${holoTitle(cx0, Y + 47, Math.min(W - 160, 1100), 'Hotbuild Sets', 27)}</g>`;
  // the sets, each with its key
  const lx = L, lw = 262, ly = Y + 84;
  s += secHead(lx, lx + lw, ly + 12, 'Sets');
  HB.sets.forEach((st, i) => { const y = ly + 28 + i * 48, on = i === HB.set;
    s += btn('hb_s' + i, 'Edit this set', `<path class="rim" d="${box(lx, y, lw, 40, 6)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .2 : .55}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .9 : .5}"/><path class="lit" d="${box(lx, y, lw, 40, 6)}" fill="${T.glow}"/>` +
      txt(lx + 14, y + 26, fitText(st.name, lw - 60, 15), { s: 15, w: on ? 700 : 500, f: on ? '#f4fbfc' : '#d6e4e7' }) + key(lx + lw - 10, y + 28, st.key, on ? '#f4fbfc' : '#cfe6ea')); });
  const ny = ly + 28 + HB.sets.length * 48;
  s += btn('hb_new', 'A new set', `<path class="rim" d="${box(lx, ny, lw, 38, 6)}" fill="#04080a" fill-opacity=".4" stroke="${T.dim}" stroke-opacity=".5" stroke-dasharray="5 4"/><path class="lit" d="${box(lx, ny, lw, 38, 6)}" fill="${T.glow}"/>` + txt(lx + lw / 2, ny + 25, '+  New set', { s: 15, w: 600, a: 'middle', f: T.soft }));
  // what the faction you play gets on each press, and how a set is used when there is room for it
  const mine = set.eng.map((r, i) => [r[HBF.indexOf(V.fac)], i]).filter(([c]) => c), listH = 30 + Math.max(1, mine.length) * 54, how = bot - (ny + 68) - listH >= 150;
  let cy = ny + 68;
  if (how) { s += secHead(lx, lx + lw, cy, 'How it works');
    ['Press the set’s key to build its', 'first row; press it again for the', 'next. Engineers use the presses;', 'a factory builds the row of its', 'layer and tech, one unit a press.'].forEach((t, i) => s += txt(lx, cy + 26 + i * 21, t, { s: 13.5, f: T.soft }));
    cy += 148; }
  s += secHead(lx, lx + lw, cy, `${HBN[V.fac]}, key ${set.key}`);
  if (!mine.length) s += txt(lx, cy + 30, 'Nothing for this faction yet: Fill a row.', { s: 13.5, f: T.dim });
  mine.filter((_, i) => cy + 16 + (i + 1) * 54 <= bot).forEach(([c, press], i) => { const y = cy + 16 + i * 54, bp = bpOf(c);
    s += key(lx + 26, y + 38, String(press + 1) + '×', '#cfe6ea') + `<path d="${box(lx + 34, y + 4, 44, 44, 4)}" fill="#05080a" stroke="${c.tpl ? TPL : T.dim}" stroke-opacity=".8"/><image href="${IMG['u_' + bp]}" x="${lx + 35}" y="${y + 5}" width="42" height="42" class="ui"/>` +
      txt(lx + 88, y + 24, fitText(c.tpl ?? HBU[c.r][1], lw - 90, 14), { s: 14, w: 700, f: c.tpl ? TPL : '#eef4f5' }) + txt(lx + 88, y + 42, c.tpl ? 'template' : HBU[c.r][2] + ' · ' + bp, { s: 12, f: T.soft }); });
  // the set: its name and key, then the grid of presses and factory rows by faction, sharing the height there is
  const gx = lx + lw + 34, gw = Rr - gx, nw = Math.min(400, gw - 330);
  s += `<path d="M${gx - 17} ${ly}V${bot}" stroke="${T.dim}" opacity=".35"/>`;
  s += txt(gx, ly + 12, 'Name', { s: 13, f: T.soft }) + `<path d="${box(gx + 52, ly - 10, nw, 34, 5)}" fill="#04080a" fill-opacity=".75" stroke="${T.dim}" stroke-opacity=".7"/>` + txt(gx + 66, ly + 13, fitText(set.name, nw - 30, 18), { s: 18, w: 700, f: '#f4fbfc' });
  s += hbKey(set, gx + nw + 78, ly - 12, Rr);
  // the mod's custom action: a key action run with the set's press (a selection, a camera jump), or none
  const ay = ly + 36, aw = Math.min(460, gw - 150);
  s += txt(gx, ay + 20, 'Action', { s: 13, f: T.soft }) + btn('hb_act', 'An action from Key Bindings that runs with each press of this set, or none', `<path class="rim" d="${box(gx + 52, ay, aw, 30, 5)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".6" ${set.act ? '' : 'stroke-dasharray="5 4"'}/><path class="lit" d="${box(gx + 52, ay, aw, 30, 5)}" fill="${T.glow}"/>` +
    txt(gx + 66, ay + 20, set.act || 'None: click to pick one', { s: 14, w: set.act ? 600 : 400, f: set.act ? '#eef4f5' : T.dim }));
  const fw = 86, cw = (gw - 60 - fw - 3 * 10) / 4, c0 = gx + 60, colX = i => c0 + i * (cw + 10), top = ay + 50;
  // open sections share the height; a closed one is its heading with what it holds
  const open = HB.open, openRows = (open.eng ? 4 : 0) + HBL.reduce((a, [k, t]) => a + (open[k] ? t.length : 0), 0), heads = 1 + HBL.length;
  const note = 24, rh = Math.max(40, Math.min(80, (bot - (top + 34) - heads * 30 - note) / Math.max(1, openRows)));
  HBF.forEach((f, i) => s += flag(f, F[f].glow, colX(i), top - 2, 16) + txt(colX(i) + 22, top + 12, HBN[f], { s: 15, w: 700, f: F[f].glow }) + `<rect x="${colX(i)}" y="${top + 20}" width="${n(cw)}" height="2" fill="${F[f].glow}" opacity=".55"/>`);
  const row = (label, sub, cells, y, id) => {
    let r = txt(gx, y + rh / 2 + (sub && rh >= 56 ? 2 : 1), label, { s: 15, w: 700, f: '#eef4f5' }) + (sub && rh >= 56 ? txt(gx, y + rh / 2 + 19, sub, { s: 11.5, f: T.soft }) : '');
    cells.forEach((c, i) => r += hbCell(c, colX(i), y, cw, rh - 8, HBF[i], `hb_c${id}_${i}`));
    const has = cells.filter(Boolean).length, full = has === 4, fx = c0 + 4 * (cw + 10), bh = Math.min(44, rh - 18);
    r += has && !full ? hbtn('hb_f' + id, fx, y + (rh - 8 - bh) / 2, fw, bh, 'Fill', { s: 16, in: 5, c: 7, f: '#eef8fa' })
      : `<path d="${box(fx + 8, y + (rh - 8 - bh) / 2 + 5, fw - 16, bh - 10, 5)}" fill="#04080a" fill-opacity=".35" stroke="${T.dim}" stroke-opacity=".3"/>` + txt(fx + fw / 2, y + (rh - 8) / 2 + 5, full ? 'Full' : 'Fill', { s: 13, a: 'middle', f: T.dim });
    return r;
  };
  let y = top + 34;
  // a section's heading: a click opens or closes it; closed, it says how many of its slots are set
  const head = (k, label, rows) => { const on = open[k], set_ = rows.reduce((a, r) => a + r.filter(Boolean).length, 0), all = rows.length * 4;
    const r = btn('hb_o' + k, on ? 'Close this section' : 'Open this section', `<rect x="${gx}" y="${y - 2}" width="${Rr - gx}" height="26" fill="transparent"/>` +
      `<path d="${on ? `M${gx + 1} ${y + 7}h11l-5.5 7z` : `M${gx + 3} ${y + 5}v11l7-5.5z`}" fill="${T.glow}"/>` + secHead(gx + 18, Rr, y + 10, label) +
      (on ? '' : txt(Rr, y + 15, set_ ? `${set_} of ${all} set` : 'empty', { s: 12.5, a: 'end', f: set_ ? T.soft : T.dim })));
    y += on ? 30 : 30; return r; };
  s += head('eng', 'Engineers: one row per press', set.eng);
  if (open.eng) set.eng.forEach((cells, i) => { s += row(ORD[i], 'press', cells, y, 'e' + i); y += rh; });
  HBL.forEach(([k, techs]) => { s += head(k, HBLN[k] + (k === 'Gate' ? ': support commanders' : ': a row per factory tech'), set.lay[k]);
    if (open[k]) techs.forEach((t, i) => { s += row(k === 'Gate' ? 'Gate' : `${k === 'Naval' ? 'Naval' : k} ${t}`, k === 'Gate' ? '' : 'factory', set.lay[k][i], y, `l${k}_${i}`); y += rh; }); });
  s += txt(gx, y + 14, gw >= 1050 ? 'Fill makes the row for every faction from the unit or template you set: the same role, each faction’s own unit.' : 'Fill: each faction’s own unit for the same role.', { s: 13.5, f: T.soft }) +
    `<path d="${box(Rr - 150, y + 1, 14, 14, 2)}" fill="${TPL}" fill-opacity=".2" stroke="${TPL}"/>` + txt(Rr - 128, y + 13, 'yellow: a template', { s: 13.5, f: TPL });
  // the set's buttons; the size while it is being dragged
  const by = Y + H - 76, bw = Math.min(180, (W - 80 - 3 * 16) / 4);
  s += hbtn('hb_del', L, by, bw, 46, 'Delete', { s: 18, in: 7, c: 9, rim: '#ff5a4a', f: '#ffd2cb' }) +
    hbtn('hb_save', Rr - 2 * bw - 16, by, bw, 46, HB.saved ? 'Saved' : 'Save', { s: 18, in: 7, c: 9, f: '#eef8fa' }) + hbtn('hb_close', Rr - bw, by, bw, 46, 'Close', { s: 18, in: 7, c: 9, f: '#eef8fa' });
  if (HBW.drag) s += txt(cx0, by + 29, `${Math.round(W)} x ${Math.round(H)}`, { s: 15, w: 700, a: 'middle', f: T.core });
  const e = (d, x, y2, w, h, c) => `<rect data-rz="${d}" x="${x}" y="${y2}" width="${w}" height="${h}" fill="transparent" style="cursor:${c}-resize"/>`;
  s += e('n', X + 60, Y - 8, W - 120, 16, 'ns') + e('s', X + 60, Y + H - 9, W - 120, 18, 'ns') + e('w', X - 9, Y + 60, 18, H - 120, 'ew') + e('e', X + W - 9, Y + 60, 18, H - 120, 'ew');
  s += [['nw', X, Y, 'nwse'], ['ne', X + W, Y, 'nesw'], ['sw', X, Y + H, 'nesw'], ['se', X + W, Y + H, 'nwse']].map(([d, x, y2, c]) => e(d, x - 36, y2 - 36, 62, 62, c)).join('');
  return s + `<g pointer-events="none" stroke="${T.core}" stroke-width="2" stroke-linecap="round">${[0, 6, 12].map((k, i) => `<path d="M${n(X + W - 27 - k)} ${Y + H - 9}L${X + W - 9} ${n(Y + H - 27 - k)}" opacity="${[.95, .65, .35][i]}"/>`).join('')}</g>`;
}

function hbClick(id) {
  const set = HB.sets[HB.set];
  if (id === 'hb_key') HB.listen = !HB.listen;
  else if (/^hb_s\d/.test(id)) { HB.set = +id.slice(4); HB.picked = null; HB.listen = false; }
  else if (/^hb_c/.test(id)) HB.picked = HB.picked === id ? null : id;
  else if (/^hb_f/.test(id)) { // every empty cell of the row gets the same role (or template) for its faction
    const k = id.slice(4), [lk, li] = k.slice(1).split('_'), cells = k[0] === 'e' ? set.eng[+k.slice(1)] : set.lay[lk][+li], src = cells.find(Boolean);
    if (src) cells.forEach((c, i) => { if (!c) cells[i] = src.tpl ? tp(src.tpl, src.r, HBF[i]) : u(src.r, HBF[i]); });
  }
  else if (/^hb_o/.test(id)) HB.open[id.slice(4)] = !HB.open[id.slice(4)];
  else if (id === 'hb_act') set.act = set.act ? '' : 'Select all idle factories';
  else if (id === 'hb_save') { HB.saved = 1; setTimeout(() => { HB.saved = 0; render(); }, 1400); }
  else if (id === 'hb_close') { go('hud'); return true; }
  else if (id === 'hb_new') { HB.sets.push({ name: 'New set', key: '?', eng: [0, 1, 2, 3].map(() => [null, null, null, null]), act: '', lay: emptyLayers() }); HB.set = HB.sets.length - 1; }
  else if (id === 'hb_del') { if (HB.sets.length > 1) { HB.sets.splice(HB.set, 1); HB.set = 0; } }
  else return false;
  render();
  return true;
}

// While the key cap listens, the next key (with its modifiers) becomes the set's key; Esc leaves it as it was.
function hbKeyDown(e) {
  if (!HB.listen || ['Shift', 'Control', 'Alt', 'Meta'].includes(e.key)) return false;
  e.preventDefault();
  if (e.key !== 'Escape') { const k = e.key === ' ' ? 'Space' : e.key.length === 1 ? e.key.toUpperCase() : e.key;
    HB.sets[HB.set].key = [e.ctrlKey && 'Ctrl', e.altKey && 'Alt', e.shiftKey && 'Shift', k].filter(Boolean).join('+'); }
  HB.listen = false; render(); return true;
}
