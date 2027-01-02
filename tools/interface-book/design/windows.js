// ---- The windows FAF still draws its own way in the engine, in the same glass and metal. ----
// Each keeps what FAF's window has (its file is named above it); the look, the order and the motion are the design's.
const W = { files: 0, name: 'Setons north, before the push', mine: true, chat: null, obj: 0, objTab: 0, nt: { ACU: true, Experimentals: false, Buildings: false }, ntOff: new Set(['Teleporter']), op: 5, diff: 1, fac: 0, log: true, play: true, key: 0, room: 'map', rmap: 0, mods: new Set([1, 3]), pre: 0, lan: 0, train: 0, ufac: 0, usel: 'uel0401', tut: 0, load: 0 };

// A window that opens and goes with the effects of anim.js (effect 'win'). body: drawn over the glass.
function fwin(X, Y, w, h, title, body, o = {}) {
  const cx = X + w / 2, d = notched(X, Y, w, h, 23, Math.min(o.nt ?? 190, w * .24), 7);
  return `<g ${fx('win', 'dim')}>${dimWorld(o.dim ?? .42)}</g><g ${fx('win', 'glass', fxo(cx, Y + h / 2))}>` + holoWin(X, Y, w, h, Math.min(o.nt ?? 190, w * .24)) + `<g pointer-events="none">${holoTitle(cx, Y + 47, Math.min(w - 170, 900), title, 26)}</g>` +
    btn('w_x', 'Close (Esc)', `<rect x="${X + w - 60}" y="${Y + 20}" width="38" height="38" fill="transparent"/><path class="ic" d="M${X + w - 49} ${Y + 31}l16 16m0 -16l-16 16" stroke="${T.arrow}" stroke-width="2.6" fill="none"/>`) + body + '</g>' + rimDraw(X, Y, w, h, 23) + scanSweep(d, X, Y, w, h);
}
const wBtn = (id, x, y, w, t, o = {}) => hbtn(id, n(x), y, n(w), o.h ?? 48, t, { s: o.s ?? 18, in: 6, c: 9, f: '#eef8fa', dl: o.dl ?? 220, ...(o.red ? { rim: '#ff5a4a', f: '#ffb0a6' } : {}) });
const wList = (x, y, w, h) => `<path d="${box(x, y, w, h, 8)}" fill="#04080a" fill-opacity=".62" stroke="${T.dim}" stroke-opacity=".4"/>`;
const wRow = (id, x, y, w, h, on, inner, tip = '') => { const d = box(x, y, w, h, 5); return btn(id, tip, `<path class="rim" d="${d}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .2 : .32}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .95 : .28}"/><path class="lit" d="${d}" fill="${T.glow}"/>` + inner); };
const wSw = (id, x, y, label, on) => { const d = box(x, y - 12, 44, 22, 5); // a two-state switch with its words
  return btn(id, '', `<rect x="${x - 6}" y="${y - 17}" width="${label.length * 8 + 74}" height="32" fill="transparent"/>` + (on ? `<path d="${d}" fill="${T.glow}" opacity=".4" filter="url(#bl4)"/>` : '') + `<path class="rim" d="${d}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .5 : .7}" stroke="${on ? T.core : T.dim}"/><g style="transition:transform .14s" transform="translate(${on ? 22 : 0} 0)"><path d="${box(x + 3, y - 9, 16, 16, 3)}" fill="${on ? '#fff' : T.soft}"/></g>` + `<g class="ic">${txt(x + 56, y + 5, label, { s: 15.5, f: '#e6f0f2' })}</g>`); };
const wTab = (id, x, y, w, t, on) => btn(id, '', `<rect x="${x}" y="${y}" width="${w}" height="38" fill="${T.glow}" fill-opacity="${on ? .16 : 0}"/><rect class="lit" x="${x}" y="${y}" width="${w}" height="38" fill="${T.glow}"/><g class="ic">${txt(n(x + w / 2), y + 25, t, { s: 16.5, t: 1, w: 400, a: 'middle', f: on ? '#fff' : T.soft })}</g>`) + (on ? tube(`M${x + 4} ${y + 38}H${n(x + w - 4)}`, 1.6, 1) : hair(x + 4, y + 38, x + w - 4, y + 38, .4));

// ---- Save and load (/lua/ui/dialogs/saveload.lua, controls/filepicker.lua) ----
const SAVES = [['Setons north, before the push', 'scmp_009', 'Seton\u2019s Clutch', '2026-12-24 17:42', 'Draiget'], ['Black Day - phase 2', '', 'Mission: Black Day', '2026-12-23 21:05', 'Draiget'], ['AIx Rush 1v3', '', '', '2026-12-22 23:18', 'Draiget'], ['coop overlord hard', '', 'Mission: Overlord', '2026-12-20 19:40', 'Kazbek_77'], ['test naval', '', '', '2026-12-18 14:26', 'Draiget'], ['Ditch comeback', '', '', '2026-12-11 22:51', 'Draiget'],
  ...['isis late', 'before the nuke', 'Dawn - rescue', 'crossfire 3v3', 'bench t4 fight', 'Red Flag start', 'fabs test', 'arctic 2v2', 'last stand', 'turtle ai', 'Mind Games end', 'islands', 'first win'].map((t, i) => [t, '', / - |Flag|Games/.test(t) ? 'Mission: ' + t : '', `2026-1${1 - (i > 8)}-${String(29 - i * 2).padStart(2, '0')} ${String(23 - i).padStart(2, '0')}:${10 + i * 3}`, i % 5 === 2 ? 'Kazbek_77' : 'Draiget'])];
const saveSeen = () => SAVES.map((f, i) => [f, i]).filter(([f]) => !W.mine || f[4] === 'Draiget');
// as in the engine: a saved file gives its name, whose profile it is and when it was written, nothing about the game in it
function saveWin(load) {
  const w = 860, h = 740, X = 960 - w / 2, Y = 170, L = X + 40, lw = w - 80, top = Y + 92, list = saveSeen(), sel = SAVES[W.files] ?? list[0]?.[0], c2 = L + lw * .56;
  let s = txt(L + 8, top + 14, 'Name', { s: 13.5, w: 700, f: T.glow }) + txt(n(c2), top + 14, 'Profile', { s: 13.5, w: 700, f: T.glow }) + txt(L + lw - 20, top + 14, 'Saved', { s: 13.5, w: 700, a: 'end', f: T.glow }) + wList(L - 8, top + 26, lw + 16, 400);
  s += sbox('save', L - 6, top + 30, lw + 12, 392, list.length * 44 + 4, list.map(([f, i], k) => { const y = top + 34 + k * 44; return wRow('w_f' + i, L - 2, y, lw - 6, 39, i === W.files, txt(L + 12, y + 25, f[0], { s: 16, w: 600, f: '#eef4f5' }) + txt(n(c2), y + 25, f[4], { s: 15, f: T.soft }) + txt(L + lw - 20, y + 25, f[3], { s: 14, a: 'end', f: T.soft })); }).join(''));
  if (!list.length) s += txt(L + lw / 2, top + 230, 'No saved games', { s: 16, a: 'middle', f: T.soft });
  s += wSw('w_mine', L, top + 454, 'Show only my files', W.mine);
  s += txt(L, top + 502, load ? 'File' : 'File name', { s: 13.5, w: 700, f: T.glow }) + `<path d="${box(L - 4, top + 512, lw + 8, 40, 6)}" fill="#04080a" fill-opacity=".85" stroke="${load ? T.dim : T.core}" stroke-opacity=".8"/>` + txt(L + 12, top + 538, load ? sel?.[0] ?? '' : W.name, { s: 17, w: 600, f: '#fff' }) + (load ? '' : `<rect class="pulse" x="${n(L + 14 + mw(W.name, 17, 600))}" y="${top + 521}" width="2" height="22" fill="${T.core}"/>`);
  const by = Y + h - 76;
  s += wBtn('w_del', L - 4, by, 150, 'Delete', { red: 1 }) + wBtn('w_x2', X + w - 36 - 420, by, 200, 'Cancel', { dl: 240 }) + wBtn(load ? 'w_load' : 'w_save', X + w - 36 - 204, by, 204, load ? 'Load' : 'Save', { dl: 280 });
  return fwin(X, Y, w, h, load ? 'Load Game' : 'Save Game', s);
}

// ---- Chat settings (/lua/ui/game/chat/config/ChatConfigInterface.lua): its colours, sliders, five switches, muted players ----
const CHCOL = ['#ffffff', '#ff6a5a', '#ffb238', '#ffee2e', '#9be52e', '#39c8ff', '#8e8cff', '#ff7ad9'];
const CHC0 = () => ({ col: { All: 0, Allies: 4, Private: 7, Links: 5, Notify: 2 }, font: 14, fade: 15, alpha: 100, sw: [false, false, true, false, false], mute: new Set() });
const CHSW = ['Default recipient: allies', 'Show feed background', 'Show camera links', 'Mute unit sharing messages', 'Mute resource sharing messages'];
W.chat = CHC0();
function wSlider(id, x, y, w, v, a, b, unit) {
  const q = (v - a) / (b - a), kx = n(x + w * q);
  return `<g class="b" data-wsl="${id}" data-r="${x},${w},${a},${b}"><rect x="${x - 10}" y="${y - 16}" width="${w + 20}" height="32" fill="transparent"/><path d="M${x} ${y}H${x + w}" stroke="${T.dim}" stroke-width="1.600" opacity=".7"/>${q > 0 ? tube(`M${x} ${y}H${kx}`, 2.2, 1) : ''}<g class="ic"><path d="M${n(kx - 5)} ${y - 10}h10l3 4v12l-3 4h-10l-3 -4v-12z" fill="#0b1113" stroke="${T.core}" stroke-width="1.500"/></g></g>` + txt(x + w + 66, y + 5.5, v + unit, { s: 15.5, a: 'end', w: 700, f: '#fff' });
}
function chatSet() {
  const X = 500, Y = 160, w = 920, h = 760, L = X + 40, C = W.chat, mid = X + w / 2 + 10;
  let s = secHead(L, mid - 34, Y + 104, 'Message colours');
  Object.keys(C.col).forEach((k, i) => { const y = Y + 138 + i * 40; s += txt(L, y + 5, k, { s: 16, f: '#e6f0f2' }) + CHCOL.map((c, j) => { const on = C.col[k] === j, x = L + 96 + j * 36; return btn(`w_cc${i}_${j}`, '', `<path class="rim" d="${box(x, y - 12, 28, 24, 5)}" fill="${c}" fill-opacity="${on ? 1 : .55}" stroke="${on ? '#fff' : '#04080a'}" stroke-width="${on ? 2.4 : 1}"/>`); }).join(''); });
  s += secHead(L, mid - 34, Y + 358, 'Size and time') + txt(L, Y + 396, 'Font size', { s: 16, f: '#e6f0f2' }) + wSlider('font', L + 130, Y + 391, 190, C.font, 12, 18, '') + txt(L, Y + 440, 'Fades after', { s: 16, f: '#e6f0f2' }) + wSlider('fade', L + 130, Y + 435, 190, C.fade, 5, 30, ' s') + txt(L, Y + 484, 'Window', { s: 16, f: '#e6f0f2' }) + wSlider('alpha', L + 130, Y + 479, 190, C.alpha, 20, 100, ' %');
  s += secHead(mid, X + w - 40, Y + 104, 'Behaviour') + CHSW.map((t, i) => wSw('w_cs' + i, mid, Y + 138 + i * 40, t, C.sw[i])).join('');
  s += secHead(mid, X + w - 40, Y + 358, 'Muted players') + ARMY1.slice(1, 5).map((a, i) => wSw('w_cm' + i, mid, Y + 392 + i * 38, a.name.replace(/ \[.*/, ''), C.mute.has(i))).join('');
  // what it will look like, live
  const fy = Y + 550; s += `<path d="${box(L - 6, fy - 14, w - 68, 108, 7)}" fill="#04080a" fill-opacity="${n(.2 + C.alpha / 100 * .7)}" stroke="${T.dim}" stroke-opacity=".5"/>` + txt(L + 8, fy + 8, 'Sample', { s: 12.5, w: 700, f: T.glow }) +
    [['All', 'Player 2 to all:', 'good luck, have fun'], ['Allies', 'Player 4 to allies:', 'I take the north mexes'], ['Notify', 'Player 4 to allies:', 'T3 Engineering started']].map(([k, a, b], i) => txt(L + 8, fy + 32 + i * (C.font + 6), a, { s: C.font, w: 700, f: ['#ff7847', '#eebf3a', '#eebf3a'][i] }) + txt(n(L + 16 + mw(a, C.font, 700)), fy + 32 + i * (C.font + 6), b, { s: C.font, f: CHCOL[C.col[k]] })).join('');
  const bw = 196, b0 = X + w / 2 - (bw * 4 + 42) / 2; s += ['Apply', 'Reset', 'Ok', 'Cancel'].map((t, i) => wBtn('w_cb' + i, b0 + i * (bw + 14), Y + h - 78, bw, t, { dl: 180 + i * 40 })).join('');
  return fwin(X, Y, w, h, 'Chat Settings', s);
}

// ---- Objectives: the list in the battle (/lua/ui/game/objectives2.lua) and its window with the transmission log
// (objectiveDetail.lua, transmissionlog.lua), one window with two tabs. ----
const OBJ = [['p', 'Destroy the Order Base', 'Crush the Order forces north of Fort Clarke. They must not reach the fort\u2019s shields.', '7 / 12 buildings', 0, '04:12', 'u_uab0301'], ['p', 'Protect Fort Clarke', 'The fort\u2019s command centre must survive. At least a third of its structures have to stand.', '86 % standing', 0, '00:35', 'u_ueb4301'], ['s', 'Capture the Quantum Relay', 'Take the Aeon relay in the west to see the enemy\u2019s Gate traffic. Send an engineer.', '', 0, '09:47', 'u_uel0309'], ['p', 'Establish Mass Extraction', 'Build four mass extractors on the plateau.', 'Complete', 1, '06:05', 'u_ueb1103'], ['b', 'No Engineers Lost', 'Finish the first phase without losing an engineer.', 'Failed', -1, '05:20', 'u_uel0105']];
const OKIND = { p: ['Primary', '#ffd24a'], s: ['Secondary', '#7fd8ff'], b: ['Bonus', '#c79bff'] };
const OLOG = [['HQ', 'uef', '00:12', 'Commander, Fort Clarke is under attack from every side. You are the relief force.'], ['Fletcher', 'uef', '00:35', 'If the fort falls, we lose Griffin IV and everyone on it. Get that base up.'], ['Order Commander', 'aeon', '02:48', 'You bring children to fight us. The Seraphim will be pleased.'], ['HQ', 'uef', '04:12', 'We have their forward base on the scanners. Take it apart before they dig in.'], ['Fletcher', 'uef', '06:05', 'Good, the extractors are up. That will pay for a proper army.'], ['HQ', 'uef', '09:47', 'There is an old Quantum Relay in the west. Capture it and we can hear them coming.']];
// an objective's sign: a cut plate in its kind's colour, the way it stands in the corner
function objIcon(x, y, s, o, i) {
  const [, c] = OKIND[o[0]], done = o[4], d = box(x, y, s, s, 7), g = { p: '<path d="M24 5L42 40H6Z" fill="none" stroke="currentColor" stroke-width="4" stroke-linejoin="round"/><circle cx="24" cy="29" r="4.500" fill="currentColor"/>', s: '<path d="M24 5L43 24L24 43L5 24Z" fill="none" stroke="currentColor" stroke-width="4"/><circle cx="24" cy="24" r="4.500" fill="currentColor"/>', b: '<path d="M24 5l5.500 12.500 13.500 1.300-10.200 9 3 13.200L24 34l-11.800 7 3-13.200-10.200-9 13.500-1.300z" fill="none" stroke="currentColor" stroke-width="3.600" stroke-linejoin="round"/>' }[o[0]];
  return `<path d="${d}" fill="url(#btnFace)"/><path class="rim" d="${d}" fill="none" stroke="${c}" stroke-width="1.6" stroke-opacity="${done ? .5 : 1}"/><g opacity="${done ? .45 : 1}">${at(x + s * .16, y + s * .16, s * .68, glowIc(g, c))}</g>` +
    (done ? `<circle cx="${x + s - 7}" cy="${y + s - 7}" r="9" fill="#05090b" stroke="${done > 0 ? GOOD : BAD}" stroke-width="1.6"/><path d="${done > 0 ? `M${x + s - 11.5} ${y + s - 7}l3.500 3.500l6 -7` : `M${x + s - 10.5} ${y + s - 10.5}l7 7m0 -7l-7 7`}" fill="none" stroke="${done > 0 ? GOOD : BAD}" stroke-width="2.2"/>` : '');
}
function objectives() {
  const X = 1560, Y = 16, w = 332, info = box(X + 88, Y, w - 88, 40, 9), h = 44 + OBJ.length * 56, d = box(X, Y + 48, w, h, 10);
  let s = glass(info, { a: .92 }) + tube(info, 1.3, .85) + at(X + 104, Y + 8, 24, `<g color="${T.arrow}">${I.clock}</g>`) + txt(X + 136, Y + 26, '10:26', { s: 16, w: 700 }) + at(X + 216, Y + 8, 24, `<g color="${T.arrow}">${I.tank}</g>`) + txt(X + 248, Y + 26, '118 / 500', { s: 16, w: 700 });
  s += glass(d, { a: .92 }) + `${coat(d, .35)}` + tube(d, 1.4, .9) + bracket(X - 7, Y + 60, h - 24, -1, 9) + btn('ob_log', 'All objectives and the transmission log', `<rect x="${X + 6}" y="${Y + 52}" width="${w - 12}" height="34" fill="transparent"/><g class="ic">${txt(X + 16, Y + 75, 'Objectives', { s: 16, t: 1, w: 400, f: '#f4fbfc' })}${txt(X + w - 16, Y + 75, 'Details', { s: 13.5, w: 700, a: 'end', f: T.glow })}</g>`) + hair(X + 12, Y + 86, X + w - 12, Y + 86, .5);
  OBJ.forEach((o, i) => { const y = Y + 92 + i * 56, c = o[4] > 0 ? GOOD : o[4] < 0 ? BAD : T.soft; s += btn('ob_g' + i, OKIND[o[0]][0] + ': ' + o[2], `<rect x="${X + 6}" y="${y}" width="${w - 12}" height="52" fill="transparent"/><rect class="lit" x="${X + 6}" y="${y}" width="${w - 12}" height="52" fill="${T.glow}"/>` + objIcon(X + 14, y + 5, 42, o, i) + txt(X + 68, y + 23, fitW(o[1], w - 82, 15, 700), { s: 15, w: 700, f: o[4] ? T.soft : '#eef4f5' }) + txt(X + 68, y + 42, o[3] || 'Not started', { s: 13.5, f: c })); });
  return s;
}
function objWin() {
  const X = 360, Y = 160, w = 1200, h = 760, L = X + 38, top = Y + 84, o = OBJ[W.obj];
  let s = wTab('w_ot0', L, top, 240, 'Objectives', !W.objTab) + wTab('w_ot1', L + 246, top, 240, 'Transmissions', !!W.objTab), y = top + 56;
  if (!W.objTab) { const lw = 500; s += wList(L - 8, y, lw + 8, 520);
    let yy = y + 10; const oh = s; s = ''; for (const k of ['p', 's', 'b']) { s += secHead(L + 6, L + lw - 14, yy + 18, OKIND[k][0] + ' objectives'); yy += 30; OBJ.forEach((q, i) => { if (q[0] !== k) return; s += wRow('w_o' + i, L, yy, lw - 8, 58, i === W.obj, objIcon(L + 8, yy + 8, 42, q, i) + txt(L + 64, yy + 26, q[1], { s: 16, w: 700, f: q[4] ? T.soft : '#fff' }) + txt(L + 64, yy + 45, q[4] > 0 ? 'Completed at ' + q[5] : q[4] < 0 ? 'Failed at ' + q[5] : 'Assigned at ' + q[5], { s: 13, f: T.soft })); yy += 64; }); yy += 4; } s = oh + sbox('obj', L - 6, y + 3, lw + 4, 514, yy - y, s);
    const px = L + lw + 24, pw = X + w - 38 - px, st = o[4] > 0 ? ['Complete', GOOD] : o[4] < 0 ? ['Failed', BAD] : [o[3] || 'Not started', '#ffd24a'];
    s += wList(px, y, pw, 520) + `<path d="${box(px + 24, y + 24, 128, 128, 9)}" fill="#0b1316" stroke="${T.glow}" stroke-opacity=".7"/><image href="${IMG.bg_land}" x="${px + 30}" y="${y + 30}" width="116" height="116"/><image href="${IMG[o[6]]}" x="${px + 30}" y="${y + 30}" width="116" height="116"/>` + txt(px + 174, y + 52, OKIND[o[0]][0] + ' objective', { s: 14, w: 700, f: OKIND[o[0]][1] }) + wrapWords(o[1], 28).map((l, i) => txt(px + 174, y + 84 + i * 28, l, { s: 22, t: 1, w: 400, f: '#f4fbfc' })).join('') +
      wrapWords(o[2], 62).map((l, i) => txt(px + 24, y + 196 + i * 26, l, { s: 17, f: '#e6f0f2' })).join('') + secHead(px + 24, px + pw - 24, y + 318, 'Progress') + txt(px + 24, y + 356, st[0], { s: 20, w: 700, f: st[1] });
    if (W.obj < 2) { const q = [7 / 12, .86][W.obj]; s += `<path d="M${px + 24} ${y + 382}H${px + pw - 24}" stroke="${T.dim}" stroke-width="3" opacity=".5"/>` + tube(`M${px + 24} ${y + 382}H${n(px + 24 + (pw - 48) * q)}`, 3, 1); }
    s += wBtn('w_go', px + 24, y + 440, 230, 'Show on Map', { s: 16, h: 44 });
  } else { s += wList(L - 8, y, w - 60, 520); const oh = s; s = ''; OLOG.forEach(([who, f, t, line], i) => { const yy = y + 16 + i * 82; s += txt(L + 10, yy + 22, t, { s: 14.5, f: T.soft }) + `<circle cx="${L + 98}" cy="${yy + 22}" r="22" fill="#04080a" stroke="${F[f].glow}"/>` + flag(f, F[f].glow, L + 84, yy + 8, 28) + txt(L + 138, yy + 16, who, { s: 16, w: 700, f: F[f].glow }) + txt(L + 138, yy + 40, line, { s: 16.5, f: '#e6f0f2' }) + btn('w_say' + i, 'Play this line again', `<rect x="${X + w - 104}" y="${yy + 2}" width="40" height="40" fill="transparent"/><g class="ic"><circle cx="${X + w - 84}" cy="${yy + 22}" r="15" fill="none" stroke="${T.arrow}" stroke-width="1.6"/><path d="M${X + w - 89} ${yy + 14}l13 8l-13 8z" fill="${T.arrow}"/></g>`) + (i ? hair(L + 6, yy - 10, X + w - 58, yy - 10, .25) : ''); }); s = oh + sbox('olog', L - 6, y + 3, w - 64, 514, 16 + OLOG.length * 82, s, { end: 1 }); }
  return fwin(X, Y, w, h, 'Mission Log', s + wBtn('w_x2', X + w / 2 - 110, Y + h - 72, 220, 'Close', { h: 44 }));
}

// ---- Notify (/lua/ui/notify/customiser.lua): what allies are told, by category; the words are FAF's defaults ----
const NTC = { ACU: [['T2 Engineering', 'T2', 1], ['T3 Engineering', 'T3', 1], ['Resource Allocation', 'RAS', 1], ['Heavy Anti Matter Cannon', 'Gun (Damage&amp;Range)', 1], ['Personal Teleporter', 'Teleporter', 1], ['Shield', 'Shield', 1], ['Shield Generator Field', 'Shield Field', 1], ['Tactical Missile', 'Tactical Missile', 1], ['Nano-Repair', 'Nano-Repair', 1]], Experimentals: [['Fatboy', 'Fatboy started', 1], ['Atlantis', 'Atlantis started', 1], ['Mavor', 'Mavor started', 1]], Buildings: [['Nuke launcher', 'Nuke started', 1], ['Anti-nuke', 'SMD ready', 1]] };
const NTN = { ACU: 'ACU upgrades', Experimentals: 'Experimentals', Buildings: 'Important buildings' };
function notifySet() {
  const X = 480, Y = 130, w = 960, h = 820, L = X + 38; let s = txt(L, Y + 96, 'Messages your allies get when you start or finish one of these.', { s: 15.5, f: T.soft }), y = Y + 114; s += wList(L - 8, y, w - 60, 606); const nh = s, ny = y; s = ''; y += 10;
  for (const k of Object.keys(NTC)) { const open = W.nt[k]; s += btn('w_nc_' + k, open ? 'Fold' : 'Open', `<rect x="${L}" y="${y}" width="${w - 180}" height="36" fill="transparent"/><path class="ic" d="${open ? `M${L + 6} ${y + 14}l6 6l6 -6` : `M${L + 8} ${y + 11}l6 6l-6 6`}" fill="none" stroke="${T.arrow}" stroke-width="2"/>${txt(L + 28, y + 24, NTN[k], { s: 17, t: 1, w: 400, f: '#f4fbfc' })}`) + wSw('w_nt_' + k, X + w - 114, y + 18, '', !W.ntOff.has(k)); y += 40;
    if (open) NTC[k].forEach(([t, m], i) => { const off = W.ntOff.has(k) || W.ntOff.has(m); s += `<g class="row"><rect class="hov" x="${L}" y="${y}" width="${w - 76}" height="40" fill="${T.glow}"/>${txt(L + 28, y + 26, t, { s: 16, f: off ? T.dim : '#e6f0f2' })}<path d="${box(L + 330, y + 5, 330, 30, 5)}" fill="#04080a" fill-opacity=".75" stroke="${T.dim}" stroke-opacity=".6"/>${txt(L + 342, y + 26, m, { s: 15.5, w: 600, f: off ? T.dim : '#fff' })}` + btn('w_ne', 'Change the message', `<rect x="${L + 666}" y="${y + 4}" width="70" height="32" fill="transparent"/><g class="ic">${txt(L + 700, y + 26, 'Edit', { s: 14.5, w: 700, a: 'middle', f: T.arrow })}</g>`) + `</g>` + wSw('w_nt_' + m, X + w - 114, y + 20, '', !off); y += 44; }); y += 6; } s = nh + sbox('notify', L - 6, ny + 3, w - 64, 600, y - ny + 4, s);
  return fwin(X, Y, w, h, 'Notify Management', s + wBtn('w_nr', L - 4, Y + h - 76, 210, 'Reset All') + wBtn('w_x2', X + w - 40 - 420, Y + h - 76, 200, 'Cancel', { dl: 240 }) + wBtn('w_ok', X + w - 40 - 200, Y + h - 76, 200, 'Ok', { dl: 280 }));
}

// ---- Key bindings, as the game's page has them (launcher/keyspage.lua): FAF's three layouts, the player's own, a search and
// every action of FAF's key files (keymaps.js). A row is picked, then Change key takes the next key pressed. ----
const KPRE = ['GPG default', 'Hotbuild', 'Alternative hotbuild'], KB = { map: 0, own: {}, mine: {}, use: null, q: '', sel: null, listen: false, menu: false, say: '' };
const KALL = KEYMAPS.flatMap(([cat, items]) => items.map(r => ({ id: r[0], name: r[1], keys: r.slice(2), cat })));
const kbKey = r => KB.own[r.id] ?? r.keys[KB.map], kbTake = i => { KB.map = i; KB.own = {}; KB.use = null; KB.say = `The ${KPRE[i]} preset is in use.`; };
const kbRows = () => { const q = KB.q.toLowerCase(); return KALL.filter(r => !q || `${r.name}\n${kbKey(r)}\n${r.cat}`.toLowerCase().includes(q)); };
function keysWin() {
  const X = 262, Y = 108, w = 1396, h = 864, L = X + 30, R = X + w - 30, rows = kbRows(), RH = 30, ly = Y + 176, lh = h - 176 - 92;
  const small = (id, x, y, bw, t, on, ic) => { const d = box(x, y, bw, 34, 6), tw = mw(t, 15, 600) + (ic ? 24 : 0); return btn(id, '', (on ? wash(d, 14, .6) + tube(d, 1.4, 1) : `<path class="rim" d="${d}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}"/>`) + `<path class="lit" d="${d}" fill="${T.glow}"/>` + (ic ? lic(ic, n(x + bw / 2 - tw / 2), y + 9, 16, T.soft) : '') + txt(n(x + bw / 2 + (ic ? 12 : 0)), y + 22, t, { s: 15, w: 600, a: 'middle', f: on ? '#fff' : '#dfe9eb' })); };
  // the search on the left, the player's own presets on the right; FAF's layouts under them
  let s = `<path d="${box(L, Y + 74, 320, 36, 6)}" fill="#04080a" fill-opacity=".85" stroke="${KB.q ? T.core : T.glow}" stroke-opacity=".7"/>` + lic('search', L + 12, Y + 84, 16, T.soft) + txt(L + 38, Y + 97, KB.q || 'Type to search', { s: 15, w: KB.q ? 600 : 400, f: KB.q ? '#fff' : T.dim });
  if (KB.q) s += btn('w_k0', 'Clear', `<rect x="${L + 286}" y="${Y + 75}" width="32" height="34" fill="transparent"/>` + lic('x', L + 294, Y + 85, 14, T.soft));
  const mine = Object.keys(KB.mine).length;
  s += small('w_kn', R - 392, Y + 75, 180, mine ? `My presets (${mine})` : 'My presets', KB.menu) + small('w_ks', R - 202, Y + 75, 202, 'Save as my preset', false);
  s += txt(L, Y + 143, 'PRESET', { s: 11.5, w: 700, f: T.soft }) + KPRE.map((t, i) => small('w_kp' + i, L + 52 + i * 182, Y + 121, 174, t, !KB.use && KB.map === i)).join('') + small('w_kh', R - 202, Y + 121, 202, 'Hotbuild sets', false);
  // the table
  const c2 = L + 290, c3 = L + 970; let b = '', last = null;
  s += wList(L - 4, Y + 164, w - 52, lh + 22) + ['CATEGORY', 'ACTION', 'KEY'].map((t, i) => txt([L + 22, c2, c3][i], ly + 11, t, { s: 11.5, w: 700, f: T.soft })).join('') + hair(L + 14, ly + 20, R - 24, ly + 20, .5);
  rows.forEach((r, i) => { const y = ly + 26 + i * RH, k = kbKey(r), on = KB.sel === r.id;
    b += btn('w_ka' + i, '', `<rect x="${L + 10}" y="${y}" width="${w - 96}" height="${RH - 2}" fill="${T.glow}" fill-opacity="${on ? .22 : 0}"/><rect class="lit" x="${L + 10}" y="${y}" width="${w - 96}" height="${RH - 2}" fill="${T.glow}"/>` + (r.cat !== last ? txt(L + 22, y + 19, r.cat.toUpperCase(), { s: 14, w: 700, f: '#eef6f7' }) : '') + txt(c2, y + 19, r.name.length > 84 ? r.name.slice(0, 82) + '\u2026' : r.name, { s: 14.5, f: k ? '#eef6f7' : T.soft }) + txt(c3, y + 19, on && KB.listen ? 'Press a key\u2026' : k || 'not bound', { s: 14.5, w: KB.own[r.id] != null ? 700 : 400, f: on && KB.listen ? T.core : k ? '#eef6f7' : T.soft }), `data-ka="${r.id}"`); last = r.cat; });
  s += sbox('keys', L, ly + 22, w - 62, lh - 24, rows.length * RH + 14, b);
  const cur = KALL.find(r => r.id === KB.sel), own = Object.keys(KB.own).length;
  s += txt(L, Y + h - 42, KB.listen ? `Press the key for ${cur.name}, with Ctrl, Alt or Shift if you like. Esc leaves it.` : KB.say || (cur ? `${cur.name}: ${kbKey(cur) || 'not bound'}` : `${rows.length} actions${own ? ', with your own changes' : ''}. Pick one to change its key.`), { s: 15, w: 600, f: '#dfe9eb' });
  s += wBtn('w_kc', R - 352, Y + h - 70, 160, 'Clear key', { h: 42, s: 16 }) + wBtn('w_kb', R - 180, Y + h - 70, 180, 'Change key', { h: 42, s: 16, dl: 260 });
  if (KB.menu) { const names = Object.keys(KB.mine), mh = Math.max(1, names.length) * 38 + 14, d = box(R - 392, Y + 114, 260, mh, 8);
    s += glass(d, { a: .96 }) + coat(d, .6) + tube(d, 1.2, .8) + (names.length ? names.map((t, i) => wRow('w_ku' + i, R - 384, Y + 122 + i * 38, 244, 32, KB.use === t, txt(R - 370, Y + 143 + i * 38, t, { s: 15, f: '#eef6f7' }))).join('') : txt(R - 374, Y + 146, 'None saved yet', { s: 15, f: T.soft })); }
  return fwin(X, Y, w, h, 'Key Bindings', s);
}
function keysClick(id, e) {
  const cur = KALL.find(r => r.id === KB.sel), m = id.match(/^w_k([a-z])(\d*)$/); if (id === 'w_k0') { KB.q = ''; SBS.keys = 0; return true; } if (!m) return false;
  const k = m[1], i = +m[2]; if (k !== 'n' && k !== 'u') KB.menu = false; if (k !== 'b') KB.listen = false; KB.say = '';
  if (k === 'a') { const r = kbRows()[i]; KB.listen = KB.sel === r.id && !!e?.again; KB.sel = r.id; } // a second click on the same row asks for its key
  else if (k === 'p') { const here = V.scr; ask2(`Use the ${KPRE[i]} preset`, 'It takes the place of every key binding, your own changes too.', ['Use it', 'Cancel'], [() => { kbTake(i); swap(here); }, () => swap(here)]); return true; }
  else if (k === 'b') { if (cur) KB.listen = true; else KB.say = 'Pick an action first.'; } else if (k === 'c') { if (cur) { KB.own[cur.id] = ''; KB.say = `${cur.name} has no key now.`; } else KB.say = 'Pick an action first.'; }
  else if (k === 'n') KB.menu = !KB.menu; else if (k === 's') { const t = 'My keys ' + (Object.keys(KB.mine).length + 1); KB.mine[t] = [KB.map, { ...KB.own }]; KB.use = t; KB.say = `Saved as your preset "${t}".`; }
  else if (k === 'u') { const t = Object.keys(KB.mine)[i]; [KB.map] = KB.mine[t]; KB.own = { ...KB.mine[t][1] }; KB.use = t; KB.menu = false; KB.say = `Your preset "${t}" is in use.`; }
  else return false;
  return true;
}
function keysKey(e) { // a key press in the window: the new key of the picked action, else the search
  if (KB.listen) { if (['Shift', 'Control', 'Alt', 'Meta'].includes(e.key)) return true; const cur = KALL.find(r => r.id === KB.sel); KB.listen = false; if (e.key === 'Escape') { render(); return true; }
    const name = { ' ': 'Space', ArrowLeft: 'Left', ArrowRight: 'Right', ArrowUp: 'Up', ArrowDown: 'Down' }[e.key] ?? (/^Key/.test(e.code) ? e.code.slice(3) : /^Digit/.test(e.code) ? e.code.slice(5) : e.key), key = [e.ctrlKey && 'Ctrl', e.altKey && 'Alt', e.shiftKey && 'Shift', name].filter(Boolean).join(' + ');
    const was = KALL.find(r => r !== cur && kbKey(r).toLowerCase() === key.toLowerCase()); if (was) KB.own[was.id] = ''; KB.own[cur.id] = key; KB.say = `${cur.name} is on ${key} now.` + (was ? ` ${was.name} has no key.` : ''); render(); return true; }
  if (e.ctrlKey || e.altKey) return false; if (e.key === 'Backspace') KB.q = KB.q.slice(0, -1); else if (e.key.length === 1 && KB.q.length < 24) KB.q += e.key; else return false; KB.say = ''; SBS.keys = 0; render(); return true;
}

// ---- Faction choice in a mission and in the tutorial (/lua/ui/game/factionselect.lua) ----
function factionPick() {
  const X = 510, Y = 300, w = 900, h = 440, FL3 = ['uef', 'aeon', 'cybran'];
  let s = FL3.map((f, i) => { const P = F[f], x = X + 40 + i * 278, y = Y + 96, d = box(x, y, 264, 210, 10), on = i === W.fac, t0 = T; T = P;
    const g = `<path d="${d}" fill="#04080a" fill-opacity=".7"/>` + (on ? wash(d, 26, .5) + tube(d, 1.5, 1) : `<path class="rim" d="${d}" fill="none" stroke="${P.dim}"/>`) + `<path class="lit" d="${d}" fill="${P.glow}"/><g class="ic">${flag(f, on ? P.core : P.glow, x + 82, y + 26, 100)}</g>` + txt(x + 132, y + 176, FACN[f], { s: 24, t: 1, w: 400, a: 'middle', f: on ? '#fff' : P.text }); T = t0; return `<g class="holo" style="animation-delay:${120 + i * 60}ms">${btn('w_fp' + i, 'Play as ' + FACN[f], g)}</g>`; }).join('');
  return fwin(X, Y, w, h, 'Select Your Faction', s + wBtn('w_fgo', X + w / 2 - 130, Y + h - 90, 260, 'Continue', { h: 52, s: 20 }));
}

// ---- What the tutorial has of its own (/lua/ui/game/tutorial.lua, simdialogue.lua): for 5.7 seconds everything but the panel
// it talks about is dark, and at its end it asks as any mission does, in a small glass question. ----
const simAsk = (t, cx, cy, w, labels) => { const lines = wrapWords(t, Math.floor(w / 9.4)), h = 74 + lines.length * 24, X = cx - w / 2, Y = cy - h / 2, d = box(X, Y, w, h, 12), bw = (w - 48 - (labels.length - 1) * 8) / labels.length;
  return `<g ${fx('note', 'bar')}>` + glass(d, { a: .94 }) + `${coat(d, .45)}` + tube(d, 1.5, 1) + bracket(X - 6, Y + 12, h - 24, -1, 8) + bracket(X + w + 6, Y + 12, h - 24, 1, 8) + lines.map((l, i) => txt(X + 24, Y + 36 + i * 24, l, { s: 17, w: 600, f: '#f4fbfc' })).join('') + labels.map(([id, l], i) => hbtn(id, n(X + 24 + i * (bw + 8)), n(Y + h - 50), n(bw), 34, l, { s: 15, in: 4, c: 7, f: '#eef8fa' })).join('') + '</g>'; };
function tutorCard() {
  if (W.tut) return simAsk('Congratulations, Colonel. Training exercise completed.', 960, 540, 380, [['tu_next', 'Ok']]);
  W.tutT ??= setTimeout(() => { W.tutT = null; if (FL.game === 'tutorial' && V.scr === 'hud') { W.tut = 1; render(); } }, 5700);
  const [x, y, w, h] = [8, 0, 424, 94], d = box(x, y, w, h, 12);
  return `<g pointer-events="none"><path fill-rule="evenodd" fill="#020507" fill-opacity=".61" d="M0 0H1920V1080H0Z${d}"/>${tube(d, 2, 1)}</g>`;
}

// ---- A mission's briefing (/lua/ui/campaign/operationbriefing.lua); the mission is chosen on the launcher's Campaign page ----
function briefing() {
  const X = WM, Y = WM, w = 1920 - 2 * WM, H = 1080 - 2 * WM, L = X + 44, top = Y + 108, by = Y + H - 82, op = cmMission(), fw = W.log ? 1260 : w - 72, fh = 692; let s = feFrame('Operation: ' + op[1], (op[3] ? 'Planet ' + op[3] + '  \u00b7  ' : '') + 'Briefing');
  const d = box(L - 8, top, fw, fh, 10), id = 'bf' + (++uid); s += `<path d="${d}" fill="#020507"/><clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})"><image href="${IMG.world_blur}" x="${L - 8}" y="${top}" width="${fw}" height="${fh}" preserveAspectRatio="xMidYMid slice" opacity=".35"/><path d="${d}" fill="url(#scan)"/></g>` + planetHolo(L + fw / 2 - 90, top + 300, 190) + tube(d, 1.5, .9);
  const cy = top + fh - 38; s += `<path d="${box(L + 8, cy - 24, fw - 32, 48, 7)}" fill="#04080a" fill-opacity=".78"/>` + [['bf_re', 'Start again', 'M-8 -8v16M8 -9L-5 0L8 9z'], ['bf_pp', W.play ? 'Pause' : 'Play', W.play ? 'M-6 -9h4v18h-4zM2 -9h4v18h-4z' : 'M-6 -10L10 0L-6 10z'], ['bf_sk', 'Skip the film', 'M8 -8v16M-8 -9L5 0L-8 9z']].map(([k, t, p], i) => btn(k, t, `<rect x="${L + 18 + i * 44}" y="${cy - 20}" width="40" height="40" fill="transparent"/><path class="ic" transform="translate(${L + 38 + i * 44} ${cy})" d="${p}" fill="${T.arrow}" stroke="${T.arrow}" stroke-width="2"/>`)).join('') + `<path d="M${L + 170} ${cy}H${L + fw - 130}" stroke="${T.dim}" stroke-width="3" opacity=".5"/>` + tube(`M${L + 170} ${cy}H${n(L + 170 + (fw - 300) * .38)}`, 3, 1) + txt(L + fw - 40, cy + 5, '0:41 / 1:48', { s: 14, a: 'end', f: T.text });
  if (W.log) { const lx = L + fw + 8, lw = X + w - 36 - lx; s += panelBox(lx, top, lw, fh, 'Log'); let y = top + 66; OLOG.slice(0, 4).forEach(([who, f, , line]) => { s += txt(lx + 18, y, who, { s: 15, w: 700, f: F[f].glow }); wrapWords(line, 54).forEach((l, i) => s += txt(lx + 18, y + 24 + i * 22, l, { s: 16, f: '#e6f0f2' })); y += 44 + wrapWords(line, 54).length * 22 + 10; }); }
  const oy = top + fh + 16; s += panelBox(L - 8, oy, w - 72, 118) + txt(L + 14, oy + 32, 'Difficulty', { s: 14, w: 700, f: T.glow }) + chips('bf_d', L + 14, oy + 46, 420, 46, ['Easy', 'Normal', 'Hard'], W.diff, 16) + txt(L + 474, oy + 32, 'Your faction', { s: 14, w: 700, f: T.glow });
  ['uef', 'aeon', 'cybran'].forEach((f, i) => { const P = F[f], t0 = T, on = i === W.fac; T = P; const x = L + 474 + i * 206, q = box(x, oy + 46, 196, 46, 6), g = `<path class="rim" d="${q}" fill="${on ? P.glow : '#04080a'}" fill-opacity="${on ? .22 : .55}" stroke="${on ? P.core : P.dim}"/><path class="lit" d="${q}" fill="${P.glow}"/>` + flag(f, on ? P.core : P.glow, x + 34, oy + 58, 22) + txt(x + 68, oy + 75, FACN[f], { s: 17, w: 700, f: on ? '#fff' : P.soft }); T = t0; s += btn('bf_f' + i, '', g); });
  return s + wSw('bf_log', L + 1130, oy + 68, 'Show the log', W.log) + wBtn('bf_back', L - 8, by, 200, 'Back', { h: 52, s: 19 }) + wBtn('bf_go', X + w - 44 - 320, by, 320, 'Launch', { h: 52, s: 21 });
}

// ---- The game loads: the map, who plays, how far it is ----
function loading() {
  const mission = FL.game === 'mission', name = mission ? 'Operation: ' + cmMission()[1] : FL.game === 'tutorial' ? 'Tutorial' : FL.game === 'replay' ? 'Replay: Seton\u2019s Clutch' : SKMAPS[SK.map][0];
  let s = `<image href="${IMG.world_blur}" width="1920" height="1080"/>` + dimWorld(.5) + holoWin(460, 150, 1000, 780, 220) + holoTitle(960, 200, 860, name, 28);
  if (mission || FL.game === 'tutorial') s += planetHolo(900, 460, 170); else s += mapPrev(760, 236, 400, LBSPOT.map(([u, v], i) => { const p = FL.game === 'skirmish' ? SKP[i] : LBP[i]; return [u, v, p ? (FL.game === 'skirmish' ? p[3] : p[4]) : null, i + 1, i === 0]; }), 'w_none');
  const ps = mission || FL.game === 'tutorial' ? [] : (FL.game === 'skirmish' ? SKP.map(p => p && [p[0], p[3], p[1]]) : LBP.map(p => p && [p[0], p[4], p[5]])).filter(Boolean); ps.forEach(([nm, c, f], i) => { const x = 510 + (i % 2) * 470, y = 676 + Math.floor(i / 2) * 32; s += `<rect x="${x}" y="${y - 14}" width="8" height="20" fill="${c}"/>` + (F[f] ? flag(f, F[f].glow, x + 18, y - 13, 18) : '') + txt(x + 46, y + 3, nm, { s: 16, w: 600, f: '#eef4f5' }) + `<g class="fxready" style="animation-delay:${300 + i * 190}ms">${txt(x + 410, y + 3, 'Ready', { s: 14.5, w: 700, a: 'end', f: GOOD })}</g>`; });
  s += `<path d="M510 846H1410" stroke="${T.dim}" stroke-width="4" opacity=".45"/><g class="fxbar" style="transform-origin:510px 846px">${tube('M510 846H1410', 4, 1)}</g>` + txt(960, 886, 'Hold Shift while giving orders to queue them.', { s: 15.5, a: 'middle', f: T.soft });
  return btn('w_ld', '', `<rect width="1920" height="1080" fill="transparent"/>`) + `<g pointer-events="none">${s}</g>`;
}

// ---- The game room's own windows (built in the engine as roompages.lua and the map picker) ----
const RMT = [['map', 'Maps'], ['opt', 'Game Options'], ['mod', 'Mods'], ['pre', 'Presets']];
function roomWin() {
  const X = 260, Y = 90, w = 1400, h = 900, L = X + 40, top = Y + 84, by = Y + h - 76, host = FL.from !== 'lobby' || LB.host; let s = RMT.map(([k, t], i) => wTab('w_rt_' + k, L + i * 252, top, 246, t, k === W.room)).join(''), y = top + 56, H = by - 18 - y; s += wList(L - 8, y, w - 64, H); const rh = s; s = ''; let ch0 = 0;
  if (W.room === 'map') { const ks = Object.keys(LNMAP), cw = 306, ch = 296; ch0 = Math.ceil(ks.length / 4) * (ch + 12) + 18; ks.forEach((k, i) => { const x = L + 8 + (i % 4) * (cw + 14), yy = y + 14 + Math.floor(i / 4) * (ch + 12), d = box(x, yy, cw, ch, 8), on = i === W.rmap; s += btn('w_mp' + i, '', `<path class="rim" d="${d}" fill="#04080a" fill-opacity=".7" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? 1 : .5}"/>${on ? wash(d, 16, .4) + tube(d, 1.2, .9) : ''}<image href="${IMG['mp_' + k]}" x="${x + 42}" y="${yy + 14}" width="222" height="222" class="ui"/><path class="lit" d="${d}" fill="${T.glow}"/>` + txt(x + cw / 2, yy + 260, LNMAP[k][0], { s: 17, w: 700, a: 'middle', f: '#fff' }) + txt(x + cw / 2, yy + 281, `${LNPLY[k]} players  \u00b7  ${LNMAP[k][1]} km`, { s: 13.5, a: 'middle', f: T.soft })); }); }
  else if (W.room === 'opt') ch0 = Math.ceil(LBOPT.length / 2) * 60 + 26, LBOPT.forEach(([k, v, ch], i) => { const x = L + 14 + (i % 2) * 662, yy = y + 18 + Math.floor(i / 2) * 60; s += `<g class="row"><rect class="hov" x="${x - 8}" y="${yy}" width="640" height="50" fill="${T.glow}"/>${txt(x + 4, yy + 31, k, { s: 17, f: '#e6f0f2' })}<path d="${box(x + 330, yy + 9, 290, 32, 6)}" fill="#04080a" fill-opacity=".7" stroke="${ch ? T.core : T.dim}" stroke-opacity=".8"/>${txt(x + 475, yy + 30, v, { s: 15.5, w: 700, a: 'middle', f: ch ? '#ffe9a0' : '#fff' })}` + [-1, 1].map(q => btn(`w_op_${i}_${q}`, '', `<rect x="${q < 0 ? x + 332 : x + 578}" y="${yy + 9}" width="40" height="32" fill="transparent"/><path class="ic" d="M${q < 0 ? x + 350 : x + 600} ${yy + 19}l${q * 6} 6l${-q * 6} 6" fill="none" stroke="${T.arrow}" stroke-width="2.200"/>`)).join('') + `</g>`; });
  else if (W.room === 'mod') ch0 = LNMODS.length * 98 + 18, LNMODS.forEach((m, i) => { const yy = y + 14 + i * 98, on = W.mods.has(i); s += wRow('w_md' + i, L + 6, yy, w - 92, 88, on, `<path d="${box(L + 22, yy + 14, 60, 60, 7)}" fill="${on ? T.glow : '#0b1316'}" fill-opacity="${on ? .3 : 1}" stroke="${T.dim}"/>` + txt(L + 52, yy + 53, m[0][0], { s: 28, t: 1, w: 400, a: 'middle', f: on ? '#fff' : T.soft }) + txt(L + 104, yy + 34, m[0], { s: 18, w: 700, f: '#fff' }) + txt(L + 104, yy + 60, m[7], { s: 15, f: T.soft }) + txt(X + w - 90, yy + 34, m[2] === 'Sim' ? 'Changes the game' : 'Interface only', { s: 14, w: 700, a: 'end', f: m[2] === 'Sim' ? '#ffd24a' : T.glow }) + txt(X + w - 90, yy + 60, on ? 'On' : 'Off', { s: 15, w: 700, a: 'end', f: on ? GOOD : T.dim })); });
  else [['Seton\u2019s 4v4, 1500 cap', 'Seton\u2019s Clutch  \u00b7  Full share  \u00b7  no restrictions'], ['Coffee break 1v1', 'Winter Duel  \u00b7  Assassination  \u00b7  Unit cap 500'], ['No nukes, no T4', 'Open Palms  \u00b7  2 restrictions']].forEach(([t, b], i) => { const yy = y + 14 + i * 82; s += wRow('w_pr' + i, L + 6, yy, w - 92, 72, i === W.pre, txt(L + 26, yy + 31, t, { s: 18, w: 700, f: '#fff' }) + txt(L + 26, yy + 54, b, { s: 14.5, f: T.soft })); });
  s = rh + sbox('room' + W.room, L - 6, y + 3, w - 68, H - 6, ch0, s);
  return fwin(X, Y, w, h, host ? 'Game Setup' : 'Game Setup (the host decides)', s + (W.room === 'pre' ? wBtn('w_ps', L - 4, by, 280, 'Save This Setup') : '') + wBtn('w_x2', X + w - 40 - 420, by, 200, 'Cancel', { dl: 240 }) + wBtn('w_ok', X + w - 40 - 200, by, 200, W.room === 'pre' ? 'Load' : 'Ok', { dl: 280 }), { nt: 240 });
}

// ---- More of the launcher's pages: Training, LAN, Units (all three are built in the engine) ----
const LNTR = [['Tutorial', 'Fletcher\u2019s tutorial: your commander, mass and energy, the first factory.', '15 min', 'tut'], ['Build orders', 'Your first five minutes against a clock, on Open Palms.', '5 min', 'sk'], ['Raiding', 'Keep three groups busy at once and stop theirs.', '10 min', 'sk'], ['Against the AI', 'A calm game against AI: Easy with hints.', '30 min', 'sk']];
function lnTraining(K, M, L, R, ay0, ay1) {
  let s = lnPlayTabs(K, M, L, ay0 + 22); const top = ay0 + 56, cw = (R - L - 24) / 2, ch = 230;
  LNTR.forEach(([t, b, tm, go2], i) => { const x = L + (i % 2) * (cw + 24), y = top + Math.floor(i / 2) * (ch + 22); s += K.panel(x, y, cw, ch) + `<g opacity=".9">${planetHolo(x + 130, y + ch / 2, 62, 1)}</g>` + K.title(x + 300, y + 58, t, 24) + wrapWords(b, 44).map((l, j) => txt(x + 300, y + 92 + j * 24, l, { s: 17, f: TXT })).join('') + txt(x + 300, y + ch - 34, tm, { s: 15, f: SUB }) + K.go('ln_tr_' + go2, x + cw - 190, y + ch - 66, 166, 44, 'Start'); });
  return s;
}
const LNLAN = [['Sorvel\u2019s game', 'Open Palms', '2 / 6', 'This network', '1 ms'], ['LAN party', 'Seton\u2019s Clutch', '5 / 8', 'This network', '2 ms']];
function lnLan(K, M, L, R, ay0, ay1) {
  let s = lnPlayTabs(K, M, L, ay0 + 22); const top = ay0 + 56, dw = 460, lw = R - L - dw - 24; s += K.big(L, top, lw, ay1 - top) + K.head(L + 28, top + 38, 'Game') + K.head(L + 480, top + 38, 'Map') + K.head(L + 800, top + 38, 'Players') + K.head(L + lw - 40, top + 38, 'Ping', 'end');
  LNLAN.forEach((g, i) => { const y = top + 56 + i * 64; s += btn('ln_lan' + i, '', K.row(L + 16, y, lw - 40, 56, i === W.lan) + txt(L + 34, y + 35, g[0], { s: 18, w: 700, f: TXT }) + txt(L + 480, y + 35, g[1], { s: 16, f: SUB }) + txt(L + 800, y + 35, g[2], { s: 16, f: SUB }) + txt(L + lw - 44, y + 35, g[4], { s: 16, w: 700, a: 'end', f: '#8fe06a' })); });
  const x = L + lw + 24; s += K.big(x, top, dw - 8, ay1 - top) + K.title(x + 28, top + 48, LNLAN[W.lan][0], 24) + txt(x + 28, top + 76, LNLAN[W.lan][1] + '  \u00b7  ' + LNLAN[W.lan][2] + ' players', { s: 16, f: SUB }) + K.go('ln_lanjoin', x + 28, top + 100, dw - 64, 52, 'Join') + K.head(x + 28, top + 206, 'Join by address') + lnField(x + 28, top + 220, dw - 64, '192.0.2.10:15000', { mono: 1 }) + K.go('ln_lanaddr', x + 28, top + 270, dw - 64, 44, 'Connect') + K.head(x + 28, top + 368, 'Or open one here') + K.go('ln_lanhost', x + 28, top + 384, dw - 64, 52, 'Host a LAN Game');
  return s;
}
// Units: every unit of a faction with the game's own numbers (units.json)
function lnUnits(K, M, L, R, ay0, ay1) {
  const top = ay0, dw = 440, lw = R - L - dw - 24; let s = '', x0 = L; ['uef', 'cybran', 'aeon', 'seraphim'].forEach((f, i) => { const [g, cw] = K.chip('ln_uf' + i, x0, top, FACN[f], i === W.ufac); s += g; x0 += cw + 8; });
  const y0 = top + 46; s += K.big(L, y0, lw, ay1 - y0); let y = y0 + 14, b = ''; const mine = RSHOW.filter(i => UD.u[i][1] === W.ufac);
  RG.forEach(([g, t]) => { const l = mine.filter(i => UD.u[i][2] === g).sort((a, c) => (UD.u[a][3] || 9) - (UD.u[c][3] || 9)); if (!l.length) return; b += K.head(L + 26, y + 16, t) + txt(L + lw - 34, y + 16, l.length, { s: 12.5, a: 'end', f: DIM }); y += 26; const per = Math.floor((lw - 50) / 80);
    l.forEach((i, j) => { const u = UD.u[i], x = L + 24 + (j % per) * 80, yy = y + Math.floor(j / per) * 80, on = u[0] === W.usel; b += btn('ln_un_' + u[0], rName(u) + (u[4] ? ', ' + u[5] : ''), K.row(x, yy, 74, 74, on) + (u[15] ? '' : `<image href="${IMG['bg_' + u[14]] ?? IMG.bg_land}" x="${x + 5}" y="${yy + 5}" width="64" height="64"/>`) + `<image href="${IMG['un_' + u[0]]}" x="${x + 5}" y="${yy + 5}" width="64" height="64" class="ui"/>` + (u[3] ? txt(x + 8, yy + 18, 'T' + u[3], { s: 11, w: 800, f: '#fff' }) : '')); }); y += Math.ceil(l.length / per) * 80 + 10; });
  s += sbox('lunit', L + 6, y0 + 6, lw - 12, ay1 - y0 - 12, y - y0, b);
  const x = L + lw + 24, u = UD.u[UQ[W.usel] ?? 0], num = q => q.toLocaleString('en'); s += K.big(x, y0, dw - 8, ay1 - y0) + `<image href="${IMG['bg_' + u[14]] ?? IMG.bg_land}" x="${x + 28}" y="${y0 + 28}" width="128" height="128"/><image href="${IMG['un_' + u[0]]}" x="${x + 28}" y="${y0 + 28}" width="128" height="128"/>` + wrapWords(rName(u), 15).slice(0, 3).map((l, i) => K.title(x + 178, y0 + 56 + i * 28, l, 23)).join('') + txt(x + 178, y0 + 142, u[15] ? 'Upgrade' : u[3] === 4 ? 'Experimental' : u[3] ? 'Tech ' + u[3] : '', { s: 14, f: SUB });
  if (u[4]) s += wrapWords(u[5], 40).map((l, i) => txt(x + 28, y0 + 190 + i * 21, l, { s: 15.5, f: TXT })).join('');
  s += K.head(x + 28, y0 + 236, 'Numbers'); [['Mass', num(u[6]), '#8fe06a'], ['Energy', num(u[7]), '#ffd24a'], ['Build time', num(u[8])], ['Health', num(u[9])], ['Shield', num(u[10])], ['Speed', u[11]], ['Weapon range', u[12]], ['Vision', u[13]]].filter(r => r[1] && r[1] !== '0').forEach(([k, v, c], i) => { const yy = y0 + 270 + i * 30; s += txt(x + 28, yy, k, { s: 15.5, f: SUB }) + txt(x + dw - 40, yy, v, { s: 16, w: 700, a: 'end', f: c ?? '#f4fbfc' }) + `<path d="M${x + 28} ${yy + 9.5}H${x + dw - 40}" stroke="#fff" stroke-opacity=".07"/>`; });
  const ban = Object.values(PRE).filter(p => p.ban.has(UQ[u[0]])).length; s += txt(x + 28, y0 + 540, `${ban} of FAF\u2019s restriction presets ban it.`, { s: 14, f: DIM });
  return s;
}
// typing the file name
function saveKey(e) { if (e.key === 'Backspace') W.name = W.name.slice(0, -1); else if (e.key === 'Enter') { winClick('w_save', 0); return true; } else if (e.key.length === 1 && !e.ctrlKey && !e.altKey && !/[\\/:*?<>|"]/.test(e.key) && W.name.length < 40) W.name += e.key; else return false; e.preventDefault(); render(); return true; }
const OPTV = [['Assassination', 'Supremacy', 'Annihilation', 'Sandbox'], ['Full share', 'Share until death', 'Traitors', 'Defectors', 'Civilian desertion'], ['500', '750', '1000', '1250', '1500'], ['Explored', 'Unexplored', 'None'], ['Normal', 'Fast', 'Adjustable'], ['Fixed', 'Random', 'Balanced'], ['Locked', 'Unlocked'], ['Yes', 'No'], ['Off', 'On'], ['Off', '5 min', '10 min', '20 min'], ['0', '3', 'Unlimited'], ['Enemy', 'Neutral', 'None'], ['None', 'Allies', 'All allies'], ['10 s', '30 s', '90 s'],
  ['Off', 'On'], ['Off', '1 minute', '2 minutes', '3 minutes', '5 minutes', '10 minutes'], ['Each player’s own', 'No weather', 'Rain', 'Snow', 'Thunderstorm', 'Changing', 'The map’s own'], ['2 minutes', '5 minutes', '10 minutes', '15 minutes', '20 minutes'], ['Each player’s own', 'Morning', 'Noon', 'Evening', 'Night', 'Day and night', 'The map’s own'], ['10 minutes', '20 minutes', '30 minutes', '60 minutes']];
