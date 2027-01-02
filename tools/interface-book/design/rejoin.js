// ---- Back into a running match after a crash, as the game has it since 29 December (returnmatch.lua, rejoinglass.lua): the
// question at the next start, the match that waits (top bar, first in the games list, its details), the way back, and the
// FAF client's side (its pull request 3638, not merged). ----
// RJ.st: '' nothing waits; 'ask' the question after a crash; 'kept' answered "Not now"; 'back' returning; 'late' the match
// ended meanwhile; 'cant' a player's engine can't take anyone back. RJ.step of 'back': 0 the launcher's window, 1 the players
// are asked for the seat, 2 the match comes over; the map then loads on the ordinary loading screen.
const RJ = { st: '', kind: 'server', sel: true, t0: Date.now() - 38e3, prog: 0, step: 0, ff: 'ask' };
const RJG = {
  server: { k: 'server', t: '2v2 on our server, all welcome', m: 'scmp_009', teams: [[0, 1], [2, 5]], srv: { id: 'ru-1', city: 'Moscow', cc: 'RU', ping: 38, load: '3 of 12 games' }, at: 872 },
  p2p: { k: 'p2p', t: '4v4 Seton’s, 1200+ please', m: 'scmp_009', teams: [[14, 4, 9, 0], [10, 8, 13, 5]], at: 872 } };
// how long the match waits: the lobby's option Wait for a Lost Player, five minutes by itself, on our servers and between players
const RJC = '#ffc04a', RJKEEP = 300;
const rjG = () => RJG[RJ.kind], rjOn = () => ['ask', 'kept', 'back'].includes(RJ.st);
const rjClock = s => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, '0')}`;
const rjLeft = () => RJKEEP - (Date.now() - RJ.t0) / 1000, rjOut = () => rjLeft() <= 0;
const rjPlayed = () => rjClock(rjG().at + Math.max(0, (Date.now() - RJ.t0) / 1000));
// what is left, in the game's words: whole minutes, the last one in seconds; between players "up to", as they can vote you out
const rjSeat = () => { const l = rjLeft(); if (l <= 0) return ['The time to return has run out', '#ff8a7a'];
  const srv = RJ.kind === 'server', m = l >= 60, q = m ? (srv ? Math.floor(l / 60) : Math.ceil(l / 60)) : Math.ceil(l);
  return [`Waits for you for ${srv ? '' : 'up to '}${q} more ${m ? 'minute' : 'second'}${q === 1 ? '' : 's'}`, l > 60 ? '#7fe08a' : l > 20 ? RJC : '#ff8a7a']; };
const rjTeams = g => g.teams.map(t => t.length).join('v'), rjOthers = g => g.teams.flat().length - 1;
const rjAbout = srv => srv ? ['The server sends you the game as it is now. The others don’t wait.', 'Until then your units carry on with their last orders.'] : ['Another player sends you a save of the game: usually under a minute.', 'Everyone waits a few seconds while the save is made.'];
const rjThumb = (g, x, y, s, M) => { const c = 'rjt' + (++uid); return `<clipPath id="${c}">${M ? `<path d="${box(x, y, s, s, 6)}"/>` : `<rect x="${x}" y="${y}" width="${s}" height="${s}" rx="8"/>`}</clipPath><image href="${IMG['mp_' + g.m]}" x="${x}" y="${y}" width="${s}" height="${s}" clip-path="url(#${c})"/>`; };

// the top bar, on every page: the match and its clock, Return, and the way to give the seat up
const rjDock0 = lnDock; lnDock = function (K, M, x, cy, w) {
  if (!LN.lobby?.rj) return rjDock0(K, M, x, cy, w);
  const g = rjG(), y = cy - 26, h = 52, d = box(x, y, w, h, 8), nm = 'Your game is running', nw = mw(nm, 12, 700), out = rjOut();
  return (M ? `<path d="${d}" fill="#04080a" fill-opacity=".8" stroke="${RJC}" stroke-opacity=".85"/>` : `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="12" fill="${RJC}" fill-opacity=".1" stroke="${RJC}" stroke-opacity=".6"/>`) +
    txt(x + 16, cy - 4, nm, { s: 12, w: 700, f: RJC }) + txt(x + 26 + nw, cy - 4, rjPlayed(), { s: 12, w: 700, f: RJC, id: 'rjc_dock' }) +
    txt(x + 16, cy + 16, fitW(g.t, w - 166, 14.5, 700), { s: 14.5, w: 700, f: '#f4fbfc' }) + K.go('rj_go', x + w - 136, y + 9, 94, 34, 'Return', out) +
    btn('rj_drop', 'Give up the seat: the others play on without you', `<rect x="${x + w - 36}" y="${cy - 14}" width="28" height="28" fill="transparent"/>` + lic('x', x + w - 30, cy - 8, 16, SUB, 2.4));
};
const rjTop0 = lnTop; lnTop = function (...a) { if (LN.lobby || !rjOn()) return rjTop0(...a); LN.lobby = { rj: 1 }; try { return rjTop0(...a); } finally { LN.lobby = null; } };

// a game runs or takes players, never both: the open one the sample game was made from leaves the list meanwhile
const rjList0 = lnList; lnList = function () { const v = rjList0(); return rjOn() ? v.filter(([g]) => g.t !== rjG().t) : v; };

// first in the games list, a card or a row like the others, whatever the sorting, the filters and the search say
const rjLit = (M, x, y, w, h, on, r) => M ? `<path class="rim" d="${box(x, y, w, h, 9)}" fill="#0b0803" fill-opacity=".82"/><path d="${box(x, y, w, h, 9)}" fill="${RJC}" fill-opacity="${on ? .2 : .12}" stroke="${on ? T.core : RJC}" stroke-opacity=".9"/>` : `<rect class="rim" x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="#120e08" fill-opacity=".9"/><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${RJC}" fill-opacity="${on ? .2 : .12}" stroke="${on ? T.glow : RJC}" stroke-width="${on ? 2 : 1}" stroke-opacity=".9"/>`;
const rjTwo = t => { const l = wrapWords(t, 27); return [l[0], l.slice(1).join(' ')]; };
const rjHead = (x, y, s, id) => txt(x, y, 'Your game is still running', { s, w: 700, f: RJC }) + txt(x + mw('Your game is still running', s, 700) + 9, y, rjPlayed(), { s, w: 700, f: RJC, id });
function rjCard(K, M, x, y, w, h) {
  const g = rjG(), [seat, sc] = rjSeat(), ps = h - 28, tx = x + ps + 28, [a, b] = rjTwo(seat);
  return btn('rj_sel', '', rjLit(M, x, y, w, h, RJ.sel, 12) + rjThumb(g, x + 14, y + 14, ps, M) + rjHead(tx, y + 26, 12, 'rjc_strip') + txt(tx, y + 48, fitW(g.t, x + w - 14 - tx, 16, 700), { s: 16, w: 700, f: '#f4fbfc' }) +
    txt(tx, y + 72, a, { s: 13.5, w: 600, f: sc, id: 'rjs_strip' }) + txt(tx, y + 90, b, { s: 13.5, w: 600, f: sc, id: 'rjs_strip2' })) + K.go('rj_go', x + w - 14 - 110, y + h - 14 - 36, 110, 36, 'Return', rjOut());
}
function rjRow(K, M, x, y, w, h, xs, gw) {
  const g = rjG(), [seat, sc] = rjSeat(), srv = g.k === 'server';
  return btn('rj_sel', '', rjLit(M, x, y, w, h, RJ.sel, 8) + lic(srv ? 'server' : 'net', xs[0] + 8, y + 15, 20, srv ? T.glow : SUB) + rjThumb(g, xs[1] + 4, y + 7, 36, M) + txt(xs[1] + 50, y + 22, fitW(g.t, gw - 60, 14.5, 700), { s: 14.5, w: 700, f: '#f4fbfc' }) + rjHead(xs[1] + 50, y + 40, 12, 'rjc_strip') +
    txt(xs[2] + 6, y + 30, seat, { s: 13.5, w: 600, f: sc, id: 'rjs_row' })) + K.go('rj_go', x + w - 6 - 110, y + 9, 110, 32, 'Return', rjOut());
}
const rjHide = f => { const q = LN.sel; if (RJ.sel) LN.sel = -1; try { return f(); } finally { LN.sel = q; } };
const rjCards0 = lnCards, rjRows0 = lnRows;
lnCards = function (...a) { return rjOn() ? rjHide(() => rjCards0(...a)) : rjCards0(...a); };
lnRows = function (...a) { return rjOn() ? rjHide(() => rjRows0(...a)) : rjRows0(...a); };

// the right side for that match: who still plays, and what a return does
const rjDetail0 = lnDetail; lnDetail = function (K, M, DX, dy, DW, ay1) {
  if (!rjOn() || !RJ.sel) return rjDetail0(K, M, DX, dy, DW, ay1);
  const g = rjG(), srv = g.k === 'server', ms = 156, R2 = DX + DW - 18, [seat, sc] = rjSeat(); let s = K.big(DX, dy, DW, ay1 - dy) + rjThumb(g, DX + 18, dy + 18, ms, M);
  const ix = DX + ms + 34; s += K.title(ix, dy + 42, fitW(LNMAP[g.m][0], R2 - ix, M ? 21 : 19, 700), 21) + txt(ix, dy + 66, `${LNMAP[g.m][1]} x ${LNMAP[g.m][1]} km`, { s: 13, f: SUB });
  [['Game time', rjPlayed(), 'rjc_det'], ['Players', String(g.teams.flat().length)], ['Featured mod', 'FAF'], ...(srv ? [['Server', `${g.srv.id}, ${g.srv.city}`]] : [])].forEach(([k, v, id], j) => { s += txt(ix, dy + 95 + j * 22, k, { s: 13, f: SUB }) + txt(R2, dy + 95 + j * 22, v, { s: 13.5, w: 600, a: 'end', f: TXT, id }); });
  let y = dy + ms + 46; s += txt(DX + 18, y, fitW(g.t, DW - 136, 17, 700), { s: 17, w: 700, f: '#f4fbfc' }) + lnBadge(M, R2, y - 16, g) + txt(DX + 18, y + 24, 'Your game is still running', { s: 13.5, f: SUB }); y += 42;
  const jy = ay1 - (M ? 72 : 60), rp = 34, rh = rp - 4;
  g.teams.flat().forEach(p => { const P = LNPL[p], me = p === ME, my = y + rh / 2 + 5; s += K.row(DX + 18, y, DW - 36, rh, false) + lbNameTxt(DX + 30, my, P[0], P[4], roleOf(p), 14, 230)[0] + txt(R2 - 12, my, me ? 'You dropped' : 'Playing', { s: 13.5, w: 600, a: 'end', f: me ? RJC : TXT }); y += rp; });
  const about = rjAbout(srv).flatMap(l => wrapWords(l, 62)); about.forEach((l, i) => { s += txt(DX + 18, jy - 42 - (about.length - 1 - i) * 19, l, { s: 13, f: SUB }); });
  s += txt(DX + 18, jy - 12, seat, { s: 13, w: 700, f: sc, id: 'rjs_det' }) + K.go('rj_go', DX + 18, jy, DW - 36 - 142, M ? 52 : 46, 'Return', rjOut());
  return s + K.but('rj_drop', R2 - 134, jy + (M ? 3 : 0), 134, 46, 'Give up seat');
};

// the window: the question, the way back, and the match that went on without the player
function rjWindow(K, M) {
  const g = rjG(), srv = g.k === 'server', st = RJ.st === 'ask' && rjOut() ? 'out' : RJ.st, w = 720, h = 344, x = 960 - w / 2, y = 540 - h / 2, R = x + w - 26, tx = x + 146, by = y + h - 24 - 46, [seat, sc] = rjSeat();
  let s = `<rect width="1920" height="1080" fill="#020507" opacity=".6"/><rect class="b" width="1920" height="1080" fill="transparent"/>`;
  // the mock-up's own switch, over the window
  const sw = [['server', 'Our server'], ['p2p', 'Between players'], ['back', 'Returning'], ['late', 'It ended'], ['out', 'Time ran out'], ['cant', 'Can’t return']], q = 132, sW = sw.length * (q + 8) + 12;
  s += `<rect x="${960 - sW / 2}" y="${y - 62}" width="${sW}" height="48" rx="9" fill="#0b0d0e"/>`; let cx = 960 - sW / 2 + 10;
  for (const [k, t] of sw) { const on = st === 'ask' ? k === RJ.kind : k === st; s += btn('rj_v_' + k, 'The mock-up’s switch between the cases', `<rect class="rim" x="${cx}" y="${y - 52}" width="${q}" height="28" rx="6" fill="${on ? '#e8ecec' : '#16191b'}" stroke="#000" stroke-opacity=".6"/>` + txt(cx + q / 2, y - 33, t, { s: 12.5, w: 700, a: 'middle', f: on ? '#101314' : '#a9b2b5' })); cx += q + 8; }
  const W = { ask: ['The game crashed. Your match is still running.', ['You can go back to your seat and play on.']], back: ['Returning to the game', rjAbout(srv)],
    late: ['The match went on without you', ['It ended while you were away.']], out: ['The match went on without you', ['The time to return has run out']],
    cant: ['This match can’t take you back', wrapWords('You can’t come back to this match: a player has the original game or another version, or the match hadn’t started for everyone yet.', 92)] }[st];
  s += K.pop(x, y, w, h) + K.title(x + 26, y + 42, W[0], 23) + W[1].map((l, i) => txt(x + 26, y + 66 + i * 18, l, { s: 14, f: SUB })).join('') + rjThumb(g, x + 26, y + 100, 104, M);
  s += txt(tx, y + 117, fitW(g.t, R - tx, 17, 700), { s: 17, w: 700, f: '#f4fbfc' }) + txt(tx, y + 142, `${LNMAP[g.m][0]}  -  ${srv ? `${g.srv.id}, ${g.srv.city}` : 'P2P game'}`, { s: 14, f: SUB });
  const main = (id, t) => K.go(id, x + 26, by, 320, 46, t), side = (id, t, xx = x + 358, ww = 140) => K.but(id, xx, by, ww, 46, t);
  if (st === 'ask' || st === 'back') { const c = 'Game time ', cw = mw(c, 14) + 4; s += txt(tx, y + 165, c, { s: 14, f: TXT }) + txt(tx + cw, y + 165, rjPlayed(), { s: 14, f: TXT, id: 'rjc_win' }) + txt(tx + cw + mw('88:88', 14) + 8, y + 165, `-  ${rjOthers(g)} other players still in the game`, { s: 14, f: TXT }); }
  if (st === 'ask') { const on = RJ.report ?? true; s += txt(tx, y + 192, seat, { s: 15.5, w: 700, f: sc, id: 'rjs_win' });
    s += btn('rj_rep', '', `<rect x="${x + 26}" y="${y + 224}" width="440" height="26" fill="transparent"/><rect class="rim" x="${x + 26}" y="${y + 227}" width="18" height="18" rx="4" fill="${on ? T.glow : '#04080a'}" stroke="${T.glow}"/>` + (on ? lic('check', x + 28, y + 229, 14, '#061014', 3.2) : '') + txt(x + 56, y + 241, 'Send the crash report while I play', { s: 14, f: TXT }));
    s += main('rj_go', 'Return to the game') + side('rj_later', 'Not now') + side('rj_drop', 'Give up seat', R - 170, 170);
  } else if (st === 'back') {
    s += txt(tx, y + 192, 'Coming back to the match', { s: 15.5, w: 700, f: T.glow }) + txt(x + 26, y + 236, srv ? 'The others play on meanwhile.' : 'The others see your progress and can still eject you.', { s: 14, f: SUB });
    s += [0, 1, 2].map(i => `<circle class="pulse" style="animation-delay:${i * .2}s" cx="${x + 36 + i * 18}" cy="${by + 23}" r="5" fill="${T.glow}"/>`).join('') + side('rj_hide', 'Hide', R - 140);
  } else if (st === 'late') s += main('rj_watch', 'Open replays') + side('rj_close', 'Close');
  else if (st === 'out') s += side('rj_close', 'Close', R - 140);
  else s += txt(x + 26, y + 236, 'Returning works on our servers, and when all players use the same version of this engine.', { s: 14, f: SUB }) + main('rj_watch', 'Watch live') + side('rj_close', 'Close');
  return s;
}
// the screen between the launcher and the loading map: the faction's picture, darkened, and one glass panel
function rjGlass() {
  const x = 580, y = 445, w = 760, h = 190, d = box(x, y, w, h, 10), ask = RJ.step === 1, p = RJ.prog, a = ask ? .85 * (.5 - .5 * Math.cos(p * 6.3)) : 0, l = ask ? .15 : Math.min(1, p);
  return `<image href="${IMG.world_blur}" width="1920" height="1080"/><rect width="1920" height="1080" fill="#020507" opacity=".62"/><rect class="b" width="1920" height="1080" fill="transparent"/>` + glass(d, { a: .92 }) + coat(d, .42) + wash(d, 18, .18) + tube(d, 1.3, .8) + bracket(x - 6, y + 14, h - 28, -1, 8) + bracket(x + w + 6, y + 14, h - 28, 1, 8) +
    txt(960, y + 62, 'Going back to your match', { s: 24, t: 1, w: 400, a: 'middle', f: '#f4fbfc' }) + `<rect x="${x + 50}" y="${y + 104.5}" width="660" height="3" fill="${T.dim}" opacity=".45"/><rect x="${n(x + 50 + a * 660)}" y="${y + 103}" width="${n(Math.max(1, l * 660))}" height="6" fill="${T.glow}"/>` +
    txt(960, y + 148, ask ? 'Asking the other players for your seat' : `Step 1 of 2: receiving the game, ${Math.floor(p * 100)}%`, { s: 19, a: 'middle', f: T.soft });
}
const rjLauncher0 = launcher; launcher = function () { if (RJ.st === 'back' && RJ.step) { sbClear(); return rjGlass(); } const s = rjLauncher0(); if (!RJ.st || RJ.st === 'kept' || RJ.st === 'back' && RJ.hidden) return s; sbClear(); return s + rjWindow(LN.K, LN.M); };

// ---- the FAF client (pull request 3638): its dialog when the game ends with a crash, then a card over the custom games ----
function fafReturn() {
  const B = '#212121', A = '#2b71d9', C = '#424242', X = '#DCDCDC', S2 = '#a5a5a5', st = RJ.ff, g = RJG.p2p, W = '#ff9800';
  const b2 = (id, x, y, w, t, main) => btn(id, '', `<rect class="rim" x="${x}" y="${y}" width="${w}" height="42" fill="${main ? A : '#3c3f41'}" stroke="#000" stroke-opacity=".3"/><rect class="lit" x="${x}" y="${y}" width="${w}" height="42" fill="#fff"/>` + txt(x + w / 2, y + 27, t, { s: 15.5, w: 600, a: 'middle', f: '#fff' }));
  let s = `<rect width="1920" height="1080" fill="${B}"/><rect width="1920" height="56" fill="#181818"/>` + txt(28, 36, 'FAF', { s: 20, w: 700, f: '#fff' });
  ['News', 'Chat', 'Play', 'Replays', 'Maps', 'Mods', 'Leaderboards', 'Units'].reduce((x, t) => { const on = t === 'Play', w = mw(t, 15, 600) + 36; s += txt(x + 18, 35, t, { s: 15, w: 600, f: on ? '#fff' : S2 }) + (on ? `<rect x="${x}" y="53" width="${w}" height="3" fill="${A}"/>` : ''); return x + w; }, 110);
  s += txt(1890, 35, LNPL[ME][0], { s: 15, w: 600, a: 'end', f: X });
  ['Matchmaking', 'Custom Games', 'Co-op'].reduce((x, t, i) => { const w = mw(t, 15, 600) + 40; s += txt(x + 20, 88, t, { s: 15, w: 600, f: i === 1 ? '#fff' : S2 }) + (i === 1 ? `<rect x="${x}" y="101" width="${w}" height="3" fill="${A}"/>` : ''); return x + w; }, 20);
  let top = 124; const kept = st === 'kept' || st === 'back', left = Math.max(0, rjLeft());
  if (kept) { const hd = 'Your match is still running'; s += `<rect x="24" y="${top}" width="1872" height="74" fill="${C}"/><rect x="24" y="${top}" width="4" height="74" fill="${W}"/>` + rjThumb(g, 40, top + 10, 54, false) + txt(108, top + 32, hd, { s: 17, w: 700, f: '#fff' });
    if (st === 'kept') s += txt(108 + mw(hd, 17, 700) + 18, top + 32, `${Math.floor(left / 60)}min ${Math.floor(left % 60)}s left to return`, { s: 14, f: X, id: 'rjs_ff' });
    let x = 108; for (const t of [g.t, LNMAP[g.m][0], '8 / 8']) { s += txt(x, top + 56, t, { s: 14, f: S2 }); x += mw(t, 14) + 20; }
    s += st === 'back' ? txt(1868, top + 43, 'The game is starting…', { s: 15, w: 600, a: 'end', f: X }) : b2('ff_go', 1612, top + 16, 130, 'Return', 1) + b2('ff_drop', 1752, top + 16, 130, 'Give up', 0); top += 98; }
  LNG.filter(q => q.k === 'p2p' && q.t !== g.t).slice(0, kept ? 18 : 21).forEach((q, i) => { const w = 254, h = 268, x = 24 + (i % 7) * (w + 15.7), y = top + Math.floor(i / 7) * (h + 14); if (y > 1000) return; s += `<rect x="${n(x)}" y="${y}" width="${w}" height="${h}" fill="${C}" fill-opacity=".8"/>` + rjThumb(q, n(x + 47), y + 12, 160, false) + txt(n(x + 12), y + 196, fitW(q.t, w - 24, 15, 700), { s: 15, w: 700, f: '#fff' }) + txt(n(x + 12), y + 218, fitW(LNMAP[q.m][0], w - 24, 13), { s: 13, f: S2 }) + txt(n(x + 12), y + 244, `${gFilled(q).length} / ${gSeats(q).length}`, { s: 13.5, w: 600, f: X }) + txt(n(x + w - 12), y + 244, LNPL[q.h][0], { s: 13, a: 'end', f: S2 }); });
  if (st === 'ask') { const w = 640, h = 224, x = 640, y = 420, u = new Date(Date.now() + left * 1000), at = `${String(u.getHours()).padStart(2, '0')}:${String(u.getMinutes()).padStart(2, '0')}`; s += `<rect width="1920" height="1080" fill="${B}" fill-opacity=".6"/><rect x="${x}" y="${y}" width="${w}" height="${h}" fill="#2d2d2d" stroke="#000" stroke-opacity=".5"/>` + txt(x + 28, y + 44, 'The game crashed', { s: 22, w: 700, f: '#fff' }) + wrapWords(`Your match is still running. The game waits for you until ${at}, unless the other players go on without you.`, 74).map((l, i) => txt(x + 28, y + 82 + i * 25, l, { s: 16, f: X })).join('') + b2('ff_go', x + w - 28 - 130 * 3 - 20, y + h - 64, 130, 'Return', 1) + b2('ff_later', x + w - 28 - 130 * 2 - 10, y + h - 64, 130, 'Not now', 0) + b2('ff_drop', x + w - 28 - 130, y + h - 64, 130, 'Give up', 0); }
  return s;
}

function rjStart(st, kind) { RJ.st = st; if (kind) RJ.kind = kind; RJ.t0 = Date.now() - 38e3; RJ.sel = true; RJ.step = 0; RJ.prog = 0; RJ.hidden = false; LN.page = 'custom'; LN.menu = null; LN.fopen = false; LN.hostOpen = false; LN.lobby = null; }
function rjClick(id) {
  if (/^ff_/.test(id)) { if (id === 'ff_go') { RJ.ff = 'back'; setTimeout(() => { if (V.scr === 'fafreturn' && RJ.ff === 'back') { RJ.ff = 'ask'; rjStart('back', 'p2p'); RJ.step = 1; go('launcher'); } }, 1600); } else RJ.ff = id === 'ff_later' ? 'kept' : 'none'; render(); return true; }
  if (!/^rj_/.test(id)) { if (/^ln_g\d/.test(id)) RJ.sel = false; return false; }
  if (id === 'rj_go') { if (rjOut()) return true; RJ.st = 'back'; RJ.step = 0; RJ.prog = 0; RJ.hidden = false; }
  else if (id === 'rj_later') { RJ.st = 'kept'; RJ.sel = true; LN.page = 'custom'; }
  else if (id === 'rj_hide') RJ.hidden = true;
  else if (id === 'rj_drop') { const was = RJ.st; ask('Give up your seat', 'You can’t come back into this game after that. The others play on without you.', ['Give up', 'Keep it'], [() => { RJ.st = ''; FL.ask = null; go('launcher'); }, () => { RJ.st = was; FL.ask = null; go('launcher'); }]); return true; }
  else if (id === 'rj_sel') RJ.sel = true; else if (id === 'rj_rep') RJ.report = !(RJ.report ?? true); else if (id === 'rj_close') RJ.st = '';
  else if (id === 'rj_watch') { const live = RJ.st === 'cant'; RJ.st = ''; if (live) play('replay'); else { LN.page = 'rp'; go('launcher'); } return true; }
  else if (/^rj_v_/.test(id)) { const k = id.slice(5); if (k === 'server' || k === 'p2p') rjStart('ask', k); else { if (k === 'cant') RJ.kind = 'p2p'; RJ.st = k === 'out' ? 'ask' : k; RJ.step = 0; RJ.prog = 0; RJ.hidden = false; RJ.t0 = Date.now() - (k === 'out' ? RJKEEP + 5 : 38) * 1000; } }
  render(); return true;
}
const rjFlow0 = flowClick; flowClick = id => rjClick(id) || rjFlow0(id);
// the clocks run in place (a whole redraw each second would eat hovers); the return moves on by itself
let rjWas = false;
setInterval(() => { if (document.hidden || !BASE[V.scr]) return; const set = (id, t, c) => { const e = document.getElementById(id); if (e) { e.textContent = t; if (c) e.setAttribute('fill', c); } };
  if (V.scr === 'fafreturn') { const l = Math.max(0, rjLeft()); set('rjs_ff', `${Math.floor(l / 60)}min ${Math.floor(l % 60)}s left to return`); return; } if (!rjOn()) return;
  if (rjOut() !== rjWas) { rjWas = rjOut(); render(); return; } const [seat, sc] = rjSeat(), [a, b] = rjTwo(seat);
  for (const k of ['dock', 'strip', 'det', 'win']) set('rjc_' + k, rjPlayed()); for (const k of ['det', 'win', 'row']) set('rjs_' + k, seat, sc); set('rjs_strip', a, sc); set('rjs_strip2', b, sc); }, 1000);
setInterval(() => { if (document.hidden || RJ.st !== 'back' || RJ.hold || !(V.scr === 'launcher' || V.scr === 'rejoin')) return; RJ.prog += RJ.step ? .06 : .09; if (RJ.prog >= 1) { RJ.prog = 0; RJ.step++; }
  if (RJ.step > 2) { RJ.st = ''; RJ.step = 0; play('mp'); return; } if (RJ.step || !RJ.prog) render(); }, 160);

SCR.launcher.draw = () => launcher(); // the table holds the function from before the window was added
BASE.rejoin = () => launcher(); FRONT.push('rejoin', 'fafreturn');
SCR.rejoin = { vb: [0, 0, 1920, 1080], draw: () => launcher(), note: 'Back into a match after a crash, as the game has it. At the next start one window asks, and sends the crash report along. After Not now the match stays in the top bar and as the first entry of the games list, whatever the sorting and the filters say, with how long it still waits: five minutes in all, or what the lobby\u2019s option Wait for a Lost Player says. Return goes through one panel (the seat, then the game so far) to the loading screen. The cases over the window: our server, between players, returning, it ended, time ran out, can\u2019t return. Names, games and times are made up.' };
SCR.fafreturn = { vb: [0, 0, 1920, 1080], draw: () => fafReturn(), note: 'The same in the FAF client: its dialog when the game ends with a crash, then a card over the custom games until the player returns or gives up. The words are those of its pull request 3638, which waits for review; the drawing is a sketch in the client\u2019s colours, not a capture.' };
const rjJump0 = jump; jump = k => { if (k === 'rejoin' || k === 'rejoinkept') { FL.ask = null; FL.game = null; rjStart(k === 'rejoin' ? 'ask' : 'kept', RJ.kind); go('launcher'); return; } if (k === 'fafreturn') { RJ.ff = 'ask'; RJ.t0 = Date.now() - 38e3; go(k); return; } RJ.st = ''; rjJump0(k); };
LISTG[0][1].push(['rejoin', 'Back after a crash: the question', 1], ['rejoinkept', 'Back after a crash: the match that waits', 1], ['fafreturn', 'Back after a crash, in the FAF client', 3]);
// Words of the address: #rejoin/<faction>/ then p2p, kept, back1..3, late, out, cant; fafreturn then ffkept
{ const r = location.hash.slice(1).split('/'); if (r[0] === 'rejoin') { rjStart(r.includes('kept') ? 'kept' : r.includes('late') ? 'late' : r.includes('cant') ? 'cant' : 'ask', r.includes('p2p') || r.includes('cant') ? 'p2p' : 'server'); if (r.includes('out')) RJ.t0 = Date.now() - (RJKEEP + 5) * 1000; const q = r.find(q => /^back[123]$/.test(q)); if (q) { RJ.st = 'back'; RJ.step = +q[4] - 1; RJ.prog = .62; RJ.hold = 1; } } if (r.includes('ffkept')) RJ.ff = 'kept'; }
