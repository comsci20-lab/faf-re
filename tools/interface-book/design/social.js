// ---- Multiplayer: chat and diplomacy, in the metal design, where FAF has them today. ----
// Chat sits at the lower left, above the unit view (FAF's window covers it). Diplomacy drops from the top menu.
const SOC = { filter: 0, to: 1, share: true, mass: 50, energy: 30, offer: true, never: new Set(), sent: new Set() };
const CHATL = [
  [62, 1, 0, 'hi all'], [66, 4, 0, 'gl'], [70, 6, 0, 'hf'], [95, 2, 1, 'who takes air?'], [101, 0, 1, 'I go air, you take the ridge'], [118, 1, 1, 'scouting the north'], [134, 1, 1, 'they went 3 land factories'], [156, 2, 1, 'engineers to the middle for reclaim'], [181, 6, 0, 'nice try'], [203, 0, 1, 'interceptors out'], [219, 2, 1, 'thx'],
  [238, 1, 1, 'mex on the left is mine'], [245, 4, 0, 'gl hf'], [271, 2, 1, 'need T2 air asap, their bombers are coming'],
  [280, 0, 1, 'on it, 2 ASF in 30 s'], [292, 6, 0, 'lol'], [310, -1, 0, 'Player 4 [1433] has been defeated'],
  [314, 6, 2, 'Hall: You will not stop the UEF!'], [318, 1, 1, 'pushing mid with the monkeylord, cover me'],
];
const socIc = {
  gear: (x, y, c) => `<g transform="translate(${x} ${y})" fill="none" stroke="${c}" stroke-width="1.8"><circle cx="9" cy="9" r="3"/><path d="M9 1.500v3M9 13.500v3M1.500 9h3M13.500 9h3M3.700 3.700l2.100 2.100M12.200 12.200l2.100 2.100M3.700 14.300l2.100-2.100M12.200 5.800l2.100-2.100"/></g>`,
  pin: (x, y, c) => `<g transform="translate(${x} ${y})" fill="none" stroke="${c}" stroke-width="1.800" stroke-linejoin="round"><path d="M5.500 1.500h7M7 1.500v5.500l-3 3h10l-3-3v-5.500M9 10v6.500"/></g>`,
  close: (x, y, c) => `<path d="M${x + 3} ${y + 3}l10 10M${x + 13} ${y + 3}l-10 10" stroke="${c}" stroke-width="2" stroke-linecap="round"/>`,
  send: (x, y, c) => `<path d="M${x} ${y}L${x + 16} ${y + 8}L${x} ${y + 16}L${x + 3} ${y + 8}Z" fill="${c}"/>`,
  units: (x, y, c) => `<g transform="translate(${x} ${y})" fill="${c}"><rect x="0" y="6" width="7" height="7" rx="1"/><rect x="9" y="6" width="7" height="7" rx="1"/><rect x="4.500" y="-1" width="7" height="6" rx="1"/></g>`,
  link: (x, y, c) => `<g transform="translate(${x} ${y})" fill="none" stroke="${c}" stroke-width="2"><circle cx="6" cy="8" r="4.500"/><circle cx="12" cy="8" r="4.500"/></g>`,
  cut: (x, y, c) => `<g transform="translate(${x} ${y})" fill="none" stroke="${c}" stroke-width="2"><circle cx="5" cy="8" r="4"/><circle cx="13" cy="8" r="4"/><path d="M8 1l2 14"/></g>`,
};
// A small square button with an icon (diplomacy rows): lit ring on hover, red when it breaks something.
function sqBtn(id, x, y, tip, ic, o = {}) {
  const rim = o.red ? '#ff5a4a' : T.dim, d = box(x, y, 32, 28, 5);
  return btn(id, tip, `<path class="rim" d="${d}" fill="${o.on ? T.glow : '#04080a'}" fill-opacity="${o.on ? .22 : .6}" stroke="${o.on ? T.core : rim}" stroke-opacity="${o.red ? .8 : .7}"/><path class="lit" d="${d}" fill="${o.red ? '#ff5a4a' : T.glow}"/><g class="ic">${ic(x + 8, y + 6, o.red ? '#ff8a7c' : o.on ? T.core : T.arrow)}</g>`);
}

function chat() {
  const x = 18, y = 498, w = 566, h = 292, d = box(x, y, w, h, 10), L = x + 16, Rr = x + w - 16;
  let s = glass(d, { a: .92 }) + `${coat(d, .42)}` + wash(d, 18, .18) + tube(d, 1.3, .8);
  // header: title, what the feed shows, settings and close
  s += txt(L, y + 26, 'Chat', { s: 19, t: 1, w: 400, f: '#f4fbfc' });
  s += ['All', 'Allies', 'Notices'].map((t, i) => { const on = SOC.filter === i, cx = x + 92 + i * 86;
    return btn('ch_f' + i, i ? `Show ${t.toLowerCase()} only` : 'Show every message', `<path class="rim" d="${box(cx, y + 9, 78, 24, 5)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .24 : .55}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .95 : .6}"/>` + txt(cx + 39, y + 25.500, t, { s: 13, w: 700, a: 'middle', f: on ? '#fff' : T.text })); }).join('');
  // keep open: the window stays up while it is lit, else it closes when nothing happened for a while
  s += btn('ch_pin', SOC.pin ? 'Kept open: click to let it close by itself' : 'Keep the chat open', `<path class="rim" d="${box(Rr - 88, y + 9, 24, 24, 5)}" fill="${SOC.pin ? T.glow : 'transparent'}" fill-opacity="${SOC.pin ? .24 : 0}" stroke="${SOC.pin ? T.core : 'none'}" stroke-opacity=".95"/><g class="ic">${socIc.pin(Rr - 85, y + 12, SOC.pin ? '#fff' : T.soft)}</g>`);
  s += btn('ch_cfg', 'Chat settings: text size, how long lines stay, who to mute', `<rect x="${Rr - 58}" y="${y + 9}" width="24" height="24" fill="transparent"/><g class="ic">${socIc.gear(Rr - 55, y + 12, T.arrow)}</g>`) + btn('ch_x', 'Close (Esc)', `<rect x="${Rr - 24}" y="${y + 9}" width="24" height="24" fill="transparent"/><g class="ic">${socIc.close(Rr - 20, y + 13, T.soft)}</g>`);
  s += hair(x + 10, y + 42, x + w - 10, y + 42, .45);
  // the feed, newest at the bottom: time, sign in the sender's colour, name, to whom, the words on the next line
  const shown = CHATL.filter(([, p, ch]) => SOC.filter === 0 || (SOC.filter === 1 ? p >= 0 && ch === 1 : p < 0));
  const fh = y + h - 50 - (y + 44), tall = Math.max(fh, shown.reduce((v, [, p]) => v + (p < 0 ? 26 : 46), 0) + 12); let yy = y + 44 + tall - 14;
  const rows = [];
  for (let i = shown.length - 1; i >= 0; i--) { const [t, p, ch, m] = shown[i];
    if (p < 0) { rows.push(`<circle cx="${L + 52}" cy="${yy - 4}" r="3" fill="${T.glow}"/>` + txt(L, yy, mmssS(t), { s: 12.500, f: T.soft }) + txt(L + 62, yy, m, { s: 14, f: T.glow, x: 'font-style="italic"' })); yy -= 26; continue; }
    const a = ARMY1[p];
    rows.push(txt(L, yy - 20, mmssS(t), { s: 12.500, f: T.soft }) + flag(a.f, a.c, L + 44, yy - 33, 15) + txt(L + 64, yy - 20, a.name.replace(/ \[.*/, '') + (a.me ? ' (you)' : ''), { s: 14.500, w: 700, f: a.c }) +
      txt(L + 64 + a.name.replace(/ \[.*/, '').length * 8.3 + (a.me ? 44 : 0) + 8, yy - 20, ch === 2 ? 'taunt' : ch ? 'to allies' : 'to all', { s: 12.500, w: 600, f: ch === 2 ? '#ffcf3a' : ch ? T.glow : T.soft }) + txt(L + 64, yy, m, { s: 15, f: ch === 2 ? '#ffe7a8' : '#eef4f5' }));
    yy -= 46; }
  s += sbox('chat' + SOC.filter, x + 6, y + 44, w - 12, fh, tall, rows.reverse().join(''), { end: 1 });
  // the line being written: whom it goes to (a click switches), the words, send
  const iy = y + h - 42, to = SOC.to ? 'To allies' : 'To all';
  s += btn('ch_to', 'Send to allies or to everyone (Tab)', `<path class="rim" d="${box(L - 4, iy, 96, 30, 5)}" fill="${SOC.to ? T.glow : '#04080a'}" fill-opacity="${SOC.to ? .24 : .6}" stroke="${SOC.to ? T.core : T.dim}"/>` + txt(L + 44, iy + 20, to, { s: 13.500, w: 700, a: 'middle', f: SOC.to ? '#fff' : T.text }));
  s += `<path d="${box(L + 100, iy, Rr - L - 146, 30, 5)}" fill="#04080a" fill-opacity=".75" stroke="${T.glow}" stroke-opacity=".7"/>` + txt(L + 112, iy + 20, 'need a hand on the right?', { s: 15, f: '#f1f6f7' }) + `<rect x="${L + 112 + 25 * 7.3}" y="${iy + 7}" width="1.600" height="17" fill="${T.core}"/>`;
  s += btn('ch_send', 'Send (Enter)', `<path class="rim" d="${box(Rr - 38, iy, 38, 30, 5)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}"/><path class="lit" d="${box(Rr - 38, iy, 38, 30, 5)}" fill="${T.glow}"/><g class="ic">${socIc.send(Rr - 27, iy + 7, T.arrow)}</g>`);
  return s;
}

function diplomacy() {
  const x = 742, y = 126, w = 436, rh = 40, allies = [1, 2, 3], enemies = [4, 5, 6, 7], free = SOC.free !== false;
  const h = 96 + (allies.length + enemies.length) * rh + 2 * 34 + 52 + 2 * 28 + 36, d = box(x, y, w, h, 10), L = x + 16, Rr = x + w - 16;
  let s = glass(d, { a: .92 }) + `${coat(d, .42)}` + wash(d, 18, .18) + tube(d, 1.3, .8);
  s += holoTitle(x + w / 2, y + 34, w - 60, 'Diplomacy', 21);
  let yy = y + 66;
  const row = (p, ally) => { const a = ARMY1[p], dead = a.dead, cy = yy + rh / 2;
    let r = `<g class="row"><rect class="hov" x="${x + 8}" y="${yy}" width="${w - 16}" height="${rh}" fill="${T.glow}"/>` + flag(a.f, dead ? '#5a6468' : a.c, L, cy - 9, 18) + txt(L + 28, cy + 5, a.name.replace(/ \[.*/, ''), { s: 15, w: 700, f: dead ? '#7d8a8e' : '#f1f6f7' });
    if (dead) r += txt(Rr, cy + 5, 'Defeated', { s: 13, a: 'end', f: '#8a9599' });
    else if (ally) r += sqBtn('dp_r' + p, Rr - 108, cy - 14, 'Send mass and energy', (x2, y2, c) => `<g transform="translate(${x2 - 2} ${y2 - 1}) scale(.375)" color="${c}">${I.mass}</g>`, { on: SOC.share && p === 1 }) +
      sqBtn('dp_u' + p, Rr - 72, cy - 14, 'Give the selected units', socIc.units) + (free ? sqBtn('dp_b' + p, Rr - 36, cy - 14, 'Break the alliance', socIc.cut, { red: 1 }) : '');
    else if (free) r += SOC.sent.has(p) ? txt(Rr, cy + 5, 'Offer sent', { s: 13, w: 700, a: 'end', f: T.glow }) : sqBtn('dp_o' + p, Rr - 36, cy - 14, 'Offer an alliance', socIc.link);
    yy += rh; return r + '</g>'; };
  s += secHead(L, Rr, yy + 22, 'Allies'); yy += 30; s += allies.map(p => row(p, 1)).join('');
  yy += 4; s += secHead(L, Rr, yy + 22, 'Enemies'); yy += 30; s += enemies.map(p => row(p, 0)).join('');
  // what the lobby leaves to the players: sharing, allied victory, a draw (every player has to offer it)
  s += hair(x + 10, yy + 10, x + w - 10, yy + 10, .35) + chk('dp_sr', L, yy + 36, 'Share extra mass and energy with your allies') +
    chk('dp_av', L, yy + 64, 'Allied victory: win together with your allies') + chk('dp_dr', L, yy + 92, 'Offer a draw (every player has to)');
  // recall: asks the team to leave the battle together
  s += hbtn('dp_recall', x + w / 2 - 110, yy + 112, 220, 42, 'Recall from battle', { s: 17, in: 6, c: 8, f: '#eef8fa' });
  // sending resources: how much of what is stored now, in tenths
  if (SOC.share) { const sx = x + w + 18, sy = y + 100, sw = 380, sh = 222, sd = box(sx, sy, sw, sh, 10), a = ARMY1[1], SL = sx + 18, SR = sx + sw - 18;
    s += glass(sd, { a: .94 }) + `${coat(sd, .5)}` + tube(sd, 1.2, .8);
    s += txt(SL, sy + 30, 'Send to', { s: 15, f: T.soft }) + flag(a.f, a.c, SL + 62, sy + 16, 17) + txt(SL + 86, sy + 30, a.name.replace(/ \[.*/, ''), { s: 16, w: 700, f: a.c });
    const slider = (k, label, ic, col, v, have, yy2) => { const tx = SL + 96, tw = SR - tx - 92, kx = tx + tw * v / 100;
      return at(SL, yy2 - 11, 22, `<g color="${col}">${ic}</g>`) + txt(SL + 30, yy2 + 5, label, { s: 14.500, f: '#e6f0f2' }) + btn('dp_s' + k, '', `<rect x="${tx - 8}" y="${yy2 - 14}" width="${tw + 16}" height="28" fill="transparent"/><path d="M${tx} ${yy2}H${tx + tw}" stroke="${T.dim}" stroke-width="1.600" opacity=".7"/>` +
        Array.from({ length: 11 }, (_, j) => `<path d="M${n(tx + tw * j / 10)} ${yy2 + 5}v${j % 5 ? 3 : 6}" stroke="${T.dim}" opacity=".8"/>`).join('') + (v ? tube(`M${tx} ${yy2}H${n(kx)}`, 2.200, 1) : '') + `<g class="ic"><path d="M${n(kx - 5)} ${yy2 - 10}h10l3 4v12l-3 4h-10l-3 -4v-12z" fill="#0b1113" stroke="${T.core}" stroke-width="1.500"/></g>`) +
        txt(SR, yy2 + 5, `${v}%`, { s: 15, w: 700, a: 'end', f: '#fff' }) + txt(SR, yy2 + 23, fmtK(have * v / 100), { s: 12.500, a: 'end', f: col }); };
    s += slider('m', 'Mass', I.mass, MASS, SOC.mass, 1450, sy + 70) + slider('e', 'Energy', I.energy, ENERGY, SOC.energy, 63900, sy + 118);
    s += hbtn('dp_send', SR - 200, sy + sh - 62, 96, 42, 'Send', { s: 17, in: 6, c: 8, f: '#eef8fa' }) + hbtn('dp_cancel', SR - 96, sy + sh - 62, 96, 42, 'Cancel', { s: 17, in: 6, c: 8, f: '#eef8fa' }); }
  // an alliance offered to you: under the top menu, until answered
  if (SOC.offer) { const a = ARMY1[5], ow = 556, ox = 960 - ow / 2, oy = y + h + 18, od = box(ox, oy, ow, 58, 9);
    s += glass(od, { a: .94 }) + `${coat(od, .5)}` + tube(od, 1.2, .9) + socIc.link(ox + 16, oy + 21, T.core) + flag(a.f, a.c, ox + 46, oy + 20, 17) +
      txt(ox + 70, oy + 34, `${a.name.replace(/ \[.*/, '')} offers you an alliance`, { s: 15, w: 700, f: '#f1f6f7' }) + hbtn('dp_yes', ox + ow - 264, oy + 10, 80, 38, 'Accept', { s: 15, in: 6, c: 7, f: '#eef8fa' }) + hbtn('dp_no', ox + ow - 178, oy + 10, 80, 38, 'Reject', { s: 15, in: 6, c: 7, rim: '#ff5a4a', f: '#ffd2cb' }) +
      // never: this player's offers no longer reach you
      hbtn('dp_never', ox + ow - 92, oy + 10, 80, 38, 'Never', { s: 15, in: 6, c: 7, rim: '#8a9599', f: '#d9e3e6' }); }
  return s;
}

function socialClick(id) {
  const k = +id.slice(4);
  if (/^ch_f/.test(id)) SOC.filter = k; else if (id === 'ch_pin') SOC.pin = !SOC.pin; else if (id === 'ch_to') SOC.to = 1 - SOC.to; else if (id === 'ch_x') { go('hud'); return true; }
  else if (/^dp_r/.test(id)) SOC.share = !SOC.share; else if (id === 'dp_send' || id === 'dp_cancel') SOC.share = false; else if (/^dp_o/.test(id)) SOC.sent.add(k);
  else if (id === 'dp_yes' || id === 'dp_no' || id === 'dp_never') SOC.offer = false; else if (id === 'dp_av' || id === 'dp_sr' || id === 'dp_dr') { S.sel.has(id) ? S.sel.delete(id) : S.sel.add(id); } else if (id === 'dp_recall') { }
  else return false;
  render(); return true;
}

// Votes under the top menu: the recall (the team leaves the battle together; the game sends how many voted yes and
// no, not who) and the save (every player has to agree; names with their answers). One shows at a time in the game;
// the design shows both, the recall at the top and the save below it.
const VOTE = { recall: { blocks: 4, yes: 1, no: 1, can: true, left: .62 }, save: { can: true, left: .45, secs: 17,
  voters: [['FAF_Draiget', 1, ''], ['Player 2', 0, 'yes'], ['Player 5', 0, 'no'], ['Player 6', 0, '']] } };
function voteFrame(cx, y, w, h, title) {
  const x = cx - w / 2, d = box(x, y, w, h, 10);
  return glass(d, { a: .92 }) + `${coat(d, .42)}` + wash(d, 18, .18) + tube(d, 1.3, .8) + holoTitle(cx, y + 34, w - 60, title, 21);
}
// the time left to answer: a light that shrinks to the middle
function voteTimer(x0, x1, y, left) {
  const c = (x0 + x1) / 2, wing = (x1 - x0) / 2 * left;
  return `<path d="M${x0} ${y}H${x1}" stroke="${T.dim}" stroke-width="1.600" opacity=".6"/>` + (left > 0 ? tube(`M${n(c - wing)} ${y}H${n(c + wing)}`, 2, 1) : '');
}
function recallVote(cx, y) {
  const R = VOTE.recall, w = 420, x = cx - w / 2, L = x + 22, Rr = x + w - 22, h = 66 + 30 + 22 + 22 + (R.can ? 56 : 0) + 30;
  let s = voteFrame(cx, y, w, h, 'Recall');
  s += txt(cx, y + 70, R.can ? 'Your team asks to leave the battle together' : 'Waiting for your team to answer', { s: 14, a: 'middle', f: T.text });
  // one block a voter: yes in the light, no in red, the rest still to answer
  const gap = 6, bw = (Rr - L - (R.blocks - 1) * gap) / R.blocks;
  for (let i = 0; i < R.blocks; i++) { const k = i < R.yes ? 'y' : i < R.yes + R.no ? 'n' : '', bx = L + i * (bw + gap);
    s += `<path d="${box(bx, y + 86, bw, 14, 3)}" fill="${k === 'y' ? T.glow : k === 'n' ? '#ff5a4a' : '#04080a'}" fill-opacity="${k ? .8 : .6}" stroke="${k === 'y' ? T.core : k === 'n' ? '#ffb0a6' : T.dim}"/>`; }
  s += txt(cx, y + 122, `${R.yes} yes · ${R.no} no · ${R.blocks - R.yes - R.no} to answer`, { s: 12.500, a: 'middle', f: T.soft });
  let yy = y + 136;
  if (R.can) { s += hbtn('rv_yes', cx - 130, yy, 120, 40, 'Yes', { s: 17, in: 6, c: 8, f: '#eef8fa' }) + hbtn('rv_no', cx + 10, yy, 120, 40, 'No', { s: 17, in: 6, c: 8, rim: '#ff5a4a', f: '#ffd2cb' }); yy += 56; }
  return s + voteTimer(L, Rr, yy + 12, R.left);
}
function saveVote(cx, y) {
  const V2 = VOTE.save, w = 420, x = cx - w / 2, L = x + 22, Rr = x + w - 22, rows = V2.voters.length, h = 66 + 30 + rows * 28 + 8 + (V2.can ? 56 : 0) + 30;
  let s = voteFrame(cx, y, w, h, 'Save the game');
  s += txt(cx, y + 70, `Every player has to agree · ${V2.secs} s`, { s: 14, a: 'middle', f: T.text });
  let yy = y + 100;
  for (const [name, me, a] of V2.voters) {
    s += txt(L, yy + 4, name + (me ? ' (you)' : ''), { s: 14.500, w: 700, f: '#f1f6f7' }) + txt(Rr, yy + 4, a === 'yes' ? 'agreed' : a === 'no' ? 'said no' : 'waiting', { s: 13, w: 700, a: 'end', f: a === 'yes' ? T.glow : a === 'no' ? '#ff7a6a' : T.soft });
    yy += 28; }
  yy += 4;
  if (V2.can) { s += hbtn('sv_yes', cx - 130, yy, 120, 40, 'Save', { s: 17, in: 6, c: 8, f: '#eef8fa' }) + hbtn('sv_no', cx + 10, yy, 120, 40, 'No', { s: 17, in: 6, c: 8, rim: '#ff5a4a', f: '#ffd2cb' }); yy += 56; }
  return s + voteTimer(L, Rr, yy + 12, V2.left);
}
function votes() { return recallVote(960, 126) + saveVote(960, 470); }
function voteClick(id) {
  if (id === 'rv_yes' || id === 'rv_no') { VOTE.recall.can = false; VOTE.recall[id === 'rv_yes' ? 'yes' : 'no']++; }
  else if (id === 'sv_yes' || id === 'sv_no') { VOTE.save.can = false; VOTE.save.voters[0][2] = id === 'sv_yes' ? 'yes' : 'no'; }
  else return false;
  render(); return true;
}

// Notices: what the game announces (a player defeated, a vote's result, a mission's word) in a glass bar under the
// top menu for a few seconds; and the player's own result, a banner in the middle with the way to the score.
const NOTE = { title: 'Player 4 has been defeated!', body: '', result: 'victory' };
function notice(cx, y, title, body) {
  const w = Math.max(body ? 620 : 600, title.length * 22 * .62 + 220), h = body ? 104 : 66, x = cx - w / 2, d = box(x, y, w, h, 12);
  let s = glass(d, { a: .92 }) + `${coat(d, .45)}` + wash(d, 18, .2) + tube(d, 1.3, .9);
  s += holoTitle(cx, y + 42, w - 60, title, 22);
  if (body) s += txt(cx, y + 78, body, { s: 15, a: 'middle', f: T.text });
  return s;
}
function resultBanner(cx, y, won) {
  const w = 640, h = 176, x = cx - w / 2, d = notched(x, y, w, h, 18, 110, 6), red = !won;
  let s = `<path d="${d}" fill="#000" opacity=".6" filter="blur(9)"/>` + glass(d, { a: .9 }) + `${coat(d, .4)}` + wash(d, 30, .3);
  const g0 = T.glow, c0 = T.core; if (red) { T.glow = '#ff5a4a'; T.core = '#ffd9d3'; }
  s += tube(d, 1.5, 1) + bracket(x - 8, y + 28, h - 56, -1, 16) + bracket(x + w + 8, y + 28, h - 56, 1, 16);
  s += txt(cx, y + 70, won ? 'Victory!' : 'Defeat', { s: 46, a: 'middle', t: 1, w: 400, f: T.core });
  T.glow = g0; T.core = c0;
  s += txt(cx, y + 102, won ? 'You have won the battle' : 'You have been defeated', { s: 16, a: 'middle', f: T.text });
  s += hbtn('nt_score', cx - 90, y + 118, 180, 44, 'Score', { s: 18, in: 6, c: 8, f: '#eef8fa', rim: red ? '#ff5a4a' : undefined });
  return s;
}
function notices() { return notice(960, 126, NOTE.title, '') + notice(960, 220, 'The recall vote passed.', 'Your team leaves the battle together.') + resultBanner(960, 400, NOTE.result === 'victory'); }

// Pings, drawn in the world: a ring that grows from where it was put (alert yellow, move blue, attack red, nuke), with
// the kind's sign; an arrow at the screen's edge toward one out of sight; a marker, a pin in the player's colour with
// its name on a plate. Each is drawn on the game's own texture square (ring 200, arrow 52, pin 20, plate pieces).
const PINGC = { alert: '#ffcf3a', move: '#46d2ff', attack: '#ff5a4a', nuke: '#ffcf3a' };
const pingSign = {
  alert: c => `<path d="M100 74L124 100L100 126L76 100Z" fill="none" stroke="${c}" stroke-width="4"/><path d="M100 88V104M100 110V113" stroke="${c}" stroke-width="5" stroke-linecap="round"/>`,
  move: c => `<g fill="none" stroke="${c}" stroke-width="4" stroke-linejoin="round"><path d="M100 72V128M72 100H128"/><path d="M92 80L100 72L108 80M92 120L100 128L108 120M80 92L72 100L80 108M120 92L128 100L120 108"/></g>`,
  attack: c => `<g fill="none" stroke="${c}" stroke-width="4"><circle cx="100" cy="100" r="18"/><path d="M100 70V86M100 114V130M70 100H86M114 100H130"/></g><circle cx="100" cy="100" r="4" fill="${c}"/>`,
  nuke: c => `<circle cx="100" cy="100" r="34" fill="#0b0f10" stroke="${c}" stroke-width="4"/><g fill="${c}">${[0, 120, 240].map(a => `<path d="M100 100L${n(100 + 30 * Math.sin((a - 30) * Math.PI / 180))} ${n(100 - 30 * Math.cos((a - 30) * Math.PI / 180))}A30 30 0 0 1 ${n(100 + 30 * Math.sin((a + 30) * Math.PI / 180))} ${n(100 - 30 * Math.cos((a + 30) * Math.PI / 180))}Z" transform="rotate(0)"/>`).join('')}</g><circle cx="100" cy="100" r="8" fill="#0b0f10"/><circle cx="100" cy="100" r="5" fill="${c}"/>`,
};
// the ring on the 200-pixel texture square
function pingRing(kind) {
  const c = PINGC[kind];
  return `<circle cx="100" cy="100" r="88" fill="none" stroke="${c}" stroke-width="12" opacity=".3" filter="blur(5)"/><circle cx="100" cy="100" r="88" fill="none" stroke="${c}" stroke-width="3.5"/>` +
    `<circle cx="100" cy="100" r="88" fill="none" stroke="#fff" stroke-width="1.2" opacity=".7"/><circle cx="100" cy="100" r="64" fill="none" stroke="${c}" stroke-width="2" stroke-dasharray="3 7" opacity=".8"/>` +
    [0, 90, 180, 270].map(a => `<path d="M100 4V18" stroke="${c}" stroke-width="4" transform="rotate(${a} 100 100)"/>`).join('') + pingSign[kind](c);
}
// the edge arrow on the 52-pixel square: two chevrons pointing up, turned to `deg`; `state` up, over or down
function pingEdge(kind, deg, state) {
  const c = PINGC[kind], hot = state !== 'up', core = state === 'down' ? '#ffffff' : hot ? '#fff6d8' : c;
  const g = `<path d="M15 22L26 11L37 22M15 30L26 19L37 30" fill="none" stroke-linecap="round" stroke-linejoin="round"`;
  return `<g transform="rotate(${deg} 26 26)">${g} stroke="${c}" stroke-width="8" opacity="${hot ? .55 : .35}" filter="blur(2.5)"/>${g} stroke="${core}" stroke-width="3.4"/></g>`;
}
// the marker's pin on the 20-pixel square: a frame round the player's colour (the game lays the colour under it)
const pingPin = () => `<path d="M10 1.5L18.5 10L10 18.5L1.5 10Z" fill="none" stroke="#04080a" stroke-width="3"/><path d="M10 1.5L18.5 10L10 18.5L1.5 10Z" fill="none" stroke="${T.core}" stroke-width="1.6"/>`;
const optOn = t => OPTS[1][1].find(r => r.t === t).v, newPings = () => optOn('Remastered UI look') && optOn('Updated map pings');
const PINGOLD = { alert: 'pg_yellow', move: 'pg_blue', attack: 'pg_red', nuke: 'pg_nuke' };
function pings() {
  let s = ''; const now = newPings();
  [['alert', 640, 470, 190], ['move', 960, 560, 230], ['attack', 1250, 440, 200], ['nuke', 820, 760, 170]].forEach(([k, x, y, d]) =>
    s += now ? `<g transform="translate(${x - d / 2} ${y - d / 2}) scale(${d / 200})">${pingRing(k)}</g>` : `<image href="${IMG[PINGOLD[k]]}" x="${x - d / 2}" y="${y - d / 2}" width="${d}" height="${d}"/>`);
  // a marker: the pin with the colour under it, under it its name on one plate with straight edges
  const mx = 1420, my = 690, name = 'Expand here', w = name.length * 7.6 + 34, x = mx - w / 2, y = my + 11;
  s += `<rect x="${mx - 6}" y="${my - 6}" width="12" height="12" fill="#ff7847"/><g transform="translate(${mx - 10} ${my - 10})">${pingPin()}</g>`;
  s += now ? `<path d="M${n(x + 7.5)} ${y}H${n(x + w - 7.5)}L${n(x + w)} ${y + 7.5}V${y + 16.5}L${n(x + w - 7.5)} ${y + 24}H${n(x + 7.5)}L${n(x)} ${y + 16.5}V${y + 7.5}Z" fill="#05090b" fill-opacity=".82" stroke="${T.glow}" stroke-width="1.7"/>` + txt(mx, y + 17, name, { s: 14, a: 'middle', f: '#f1f6f7', w: 700 })
    : `<rect x="${n(x)}" y="${y + 2}" width="${n(w)}" height="20" fill="#000" fill-opacity=".7"/>` + txt(mx, y + 17, name, { s: 14, a: 'middle', f: '#00cc00', w: 400 });
  // arrows at the screen's edge toward pings out of sight
  [['alert', 1860, 520, 90, 'up'], ['attack', 934, 96, 0, 'over'], ['move', 40, 980, 225, 'down']].forEach(([k, x, y, deg, st]) =>
    s += now ? `<g transform="translate(${x - 26} ${y - 26})">${pingEdge(k, deg, st)}</g>` : `<image href="${IMG[{ alert: 'pg_ea', attack: 'pg_et', move: 'pg_em' }[k]]}" x="${x - 26}" y="${y - 26}" width="52" height="52"/>`);
  return s;
}

// Paused: the world dims and the screen's edges carry the light (each edge the game's 20-pixel strip, stretched along
// it), with the notice of who paused under the top menu.
function pauseEdge(side) {
  const r = { top: [0, 0, 0, 1], bottom: [0, 1, 0, 0], left: [0, 0, 1, 0], right: [1, 0, 0, 0] }[side], id = 'pe' + side;
  const edge = { top: 'M0 1.6H20', bottom: 'M0 18.4H20', left: 'M1.6 0V20', right: 'M18.4 0V20' }[side];
  return `<defs><linearGradient id="${id}" x1="${r[0]}" y1="${r[1]}" x2="${r[2]}" y2="${r[3]}"><stop offset="0" stop-color="${T.glow}" stop-opacity=".75"/><stop offset="1" stop-color="${T.glow}" stop-opacity="0"/></linearGradient></defs>` +
    `<rect width="20" height="20" fill="url(#${id})"/><path d="${edge}" stroke="${T.core}" stroke-width="1.600"/>`;
}
function paused() {
  let s = `<rect width="1920" height="1080" fill="#000" opacity=".33"/><g opacity=".8">`;
  s += `<g transform="scale(96 1)">${pauseEdge('top')}</g><g transform="translate(0 1060) scale(96 1)">${pauseEdge('bottom')}</g>`;
  s += `<g transform="scale(1 54)">${pauseEdge('left')}</g><g transform="translate(1900 0) scale(1 54)">${pauseEdge('right')}</g></g>`;
  return s + notice(960, 126, 'Game Paused', 'By Player 2');
}

// Connectivity (FAF's network window, with what the engine's network panel knows): the game's mode and how its links
// run, then every client: FAF's ping and quiet time, the link's loss, resends and packets both ways, its path (direct
// or through a relay), whether the player runs the engine's own ICE or an external adapter (FAF's Java one or Pioneer,
// not told apart), and whether it is encrypted. A defeated player keeps a row. Close or Esc leaves it.
const NETM = { get mode() { return NG.mode === 'steam' ? 'P2P (Steam)' : 'P2P (ICE)'; }, get links() { return NG.mode === 'steam' ? 'Steam + ICE' : 'Native ICE (this game)'; }, enc: 'Partly encrypted' }; // the links' lanes: all, some or none encrypted
// player, ping, quiet, connected, loss %, resends, sent, received, path, ice, encrypted
const NETC = [[0, 62, 0, 1, 0, 3, 18420, 18377, 'direct', 'native', 1], [1, 88, 0, 1, .12, 21, 18402, 18350, 'direct', 'native', 1], [2, 140, 0, 1, .4, 64, 18390, 18291, 'relayed', 'native', 1], [3, 236, 0, 1, 1.8, 212, 18355, 18012, 'direct', 'external', 0], [4, 412, 6200, 1, 6.5, 741, 18101, 16930, 'relayed', 'external', 0], [5, 74, 0, 1, 0, 5, 18410, 18366, 'direct', 'native', 1], [6, 0, 0, 0, 0, 0, 9120, 8870, '-', 'external', 0], [7, 95, 0, 1, .05, 9, 18398, 18340, 'direct', 'native', 1]];
// a link's path: in a game through Steam, a player on our build (native ICE) is linked over Steam, the others as ever
const netPath = ([p, , , , , , , , path, ice]) => NG.mode === 'steam' && p && ice === 'native' ? 'steam' : path;
function netPing(ms) { return ms < 200 ? '#7fe08a' : ms < 400 ? '#ffcf3a' : '#ff5a4a'; }
function netLoss(p) { return p < 1 ? '#7fe08a' : p < 3 ? '#ffcf3a' : '#ff5a4a'; }
function connectivity() {
  const w = 1060, rh = 40, top = 132, h = top + NETC.length * rh + 74, x = 960 - w / 2, y = 540 - h / 2, d = box(x, y, w, h, 12), L = x + 24, Rr = x + w - 24;
  let s = `<rect width="1920" height="1080" fill="#000" opacity=".45"/>` + glass(d, { a: .92 }) + `${coat(d, .42)}` + wash(d, 18, .18) + tube(d, 1.3, .8);
  s += holoTitle(960, y + 34, w - 60, 'Connectivity', 21);
  // the game: its mode, who runs its links, the lane's encryption
  [['Mode', NETM.mode], ['Links', NETM.links], ['Lane', NETM.enc]].forEach(([k, v], i) => { const cx = L + i * 250;
    s += `<path d="${box(cx, y + 56, 236, 28, 5)}" fill="#04080a" fill-opacity=".55" stroke="${T.dim}" stroke-opacity=".6"/>` + txt(cx + 12, y + 75, k, { s: 12.5, f: T.soft }) + txt(cx + 62, y + 75, v, { s: 13.5, w: 700, f: '#f1f6f7' }); });
  const C = { ping: x + 290, quiet: x + 360, loss: x + 440, res: x + 515, data: x + 640, path: x + 690, ice: x + 770, enc: x + 850 };
  const cols = [[L, 'Player', 'start'], [C.ping, 'Ping', 'end'], [C.quiet, 'Quiet', 'end'], [C.loss, 'Loss', 'end'], [C.res, 'Resends', 'end'], [C.data, 'Sent / received', 'end'], [C.path, 'Path', 'start'], [C.ice, 'ICE', 'start'], [C.enc, 'Lane', 'start'], [Rr, 'State', 'end']];
  s += cols.map(([cx, t, a]) => txt(cx, y + 118, t, { s: 12.500, w: 700, a, f: T.soft })).join('') + hair(x + 12, y + 128, x + w - 12, y + 128, .5);
  let yy = y + top;
  for (const link of NETC) { const [p, ping, quiet, on, loss, res, sent, recv, , ice, enc] = link, path = netPath(link), a = ARMY1[p] || { name: 'Player ' + (p + 1), c: '#ccc', f: 'uef' }, cy = yy + rh / 2, bad = !on || quiet > 3000, me = p === 0; // your own row: no link to yourself
    s += flag(a.f, a.c, L, cy - 9, 18) + txt(L + 28, cy + 5, a.name.replace(/ \[.*/, ''), { s: 15, w: 700, f: bad ? '#ff7a6a' : '#f1f6f7' });
    s += txt(C.ping, cy + 5, on ? ping + ' ms' : '–', { s: 14, w: 700, a: 'end', f: on ? netPing(ping) : T.soft });
    s += txt(C.quiet, cy + 5, quiet > 3000 ? `${Math.floor(quiet / 60000)}:${String(Math.floor(quiet / 1000) % 60).padStart(2, '0')}` : '', { s: 14, a: 'end', f: '#ffcf3a' });
    s += txt(C.loss, cy + 5, on && !me ? loss.toFixed(loss < 1 ? 2 : 1) + ' %' : '–', { s: 13.5, a: 'end', f: on && !me ? netLoss(loss) : T.soft });
    s += txt(C.res, cy + 5, me ? '–' : String(res), { s: 13.5, a: 'end', f: res > 500 ? '#ffcf3a' : '#eef4f5' });
    s += txt(C.data, cy + 5, me ? '–' : `${(sent / 1000).toFixed(1)}k / ${(recv / 1000).toFixed(1)}k`, { s: 13.5, a: 'end', f: '#eef4f5' });
    s += txt(C.path, cy + 5, !me && path === 'relayed' ? 'Relayed' : !me && path === 'direct' ? 'Direct' : !me && path === 'steam' ? 'Steam' : '–', { s: 13.5, f: !me && path === 'relayed' ? '#ffcf3a' : '#eef4f5' });
    s += txt(C.ice, cy + 5, ice === 'native' ? 'Native' : 'External', { s: 13.5, w: 700, f: ice === 'native' ? T.glow : T.soft });
    s += txt(C.enc, cy + 5, me ? '–' : enc ? 'Encrypted' : 'Plain', { s: 13.5, f: enc && !me ? '#7fe08a' : T.soft });
    s += txt(Rr, cy + 5, !on ? 'Not connected' : a.dead ? 'Defeated' : 'Connected', { s: 13, w: 700, a: 'end', f: !on ? '#ff7a6a' : a.dead ? T.soft : T.glow });
    s += hair(x + 12, yy + rh, x + w - 12, yy + rh, .2); yy += rh; }
  return s + hbtn('nc_close', 960 - 80, y + h - 62, 160, 44, 'Close', { s: 18, in: 6, c: 8, f: '#eef8fa' });
}


// A line to write (FAF's input dialog, in a game: a unit's new name, a marker's name): the title, the field with the
// words and the caret, how to leave it, Cancel and Ok. Opens over the world; Enter is Ok, Esc or a click outside Cancel.
function inputDialog(title, value) {
  const w = 460, h = 202, x = 960 - w / 2, y = 470 - h / 2, d = box(x, y, w, h, 12), L = x + 24, Rr = x + w - 24;
  let s = `<rect width="1920" height="1080" fill="#000" opacity=".35"/>` + glass(d, { a: .92 }) + `${coat(d, .42)}` + wash(d, 18, .18) + tube(d, 1.3, .8);
  s += holoTitle(960, y + 34, w - 60, title, 21);
  s += `<path d="${box(L, y + 60, Rr - L, 36, 5)}" fill="#04080a" fill-opacity=".75" stroke="${T.glow}" stroke-opacity=".7"/>` + txt(L + 12, y + 84, value, { s: 16, f: '#f1f6f7' }) + `<rect x="${n(L + 12 + value.length * 8.75)}" y="${y + 69}" width="1.600" height="19" fill="${T.core}"/>`;
  s += txt(960, y + 122, 'Enter keeps it, Esc leaves it', { s: 13, a: 'middle', f: T.soft });
  s += hbtn('in_cancel', L, y + 140, 150, 44, 'Cancel', { s: 18, in: 6, c: 8, f: '#eef8fa' });
  return s + hbtn('in_ok', Rr - 150, y + 140, 150, 44, 'Ok', { s: 18, in: 6, c: 8, f: '#eef8fa' });
}
function rename() { return inputDialog('Enter New Name', 'Thunder Two'); }
