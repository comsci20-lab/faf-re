// ---- Dialogs that stop the game: desync, connection interrupted. ----
const flag = (f, c, x, y, s = 16) => `<mask id="dfm${++uid}"><image href="${IMG['w_' + f]}" x="${x}" y="${y}" width="${s}" height="${s}"/></mask><rect x="${x}" y="${y}" width="${s}" height="${s}" fill="${c}" mask="url(#dfm${uid})"/>`;
const secHead = (x0, x1, y, t) => txt(x0, y, t, { s: 14, w: 700, f: T.glow }) + hair(x0 + t.length * 7.6 + 14, y - 4.5, x1, y - 4.5, .55);
const mmssS = s => `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`;
const skullG = (x, y, c) => `<g transform="translate(${x} ${y})" fill="${c}"><path d="M0 -7a6.500 6 0 0 0 -6.500 6c0 2.300 1.200 3.700 2.600 4.500V6h7.800V3.500C5.300 2.700 6.500 1.300 6.500 -1A6.500 6 0 0 0 0 -7z"/><circle cx="-2.400" cy="-1" r="1.700" fill="#05090b"/><circle cx="2.400" cy="-1" r="1.700" fill="#05090b"/></g>`;
const DLG = { ej: new Set(), copied: 0, focus: null, mine: new Set() };

// A checkbox on the dialogs: a lit square when on.
function chk(id, x, y, label) {
  const on = S.sel.has(id);
  return btn(id, '', `<rect x="${x - 4}" y="${y - 15}" width="${label.length * 8.2 + 40}" height="26" fill="transparent"/><path class="rim" d="${box(x, y - 10, 18, 18, 3)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .9 : .6}" stroke="${on ? T.core : T.dim}"/>` + (on ? `<path d="M${x + 4} ${y - 1}l4 4l7 -9" fill="none" stroke="#04090b" stroke-width="2.400"/>` : '') + `<g class="ic">${txt(x + 28, y + 4, label, { s: 15, f: T.text })}</g>`);
}

// Desync: what happened in plain words, which players' games went apart and when, a copy for a report. In a game the
// match is likely to end; in a replay the playback no longer follows the match, and Go back returns to before it.
const DESYNC = { beat: 3453, mode: 'game', players: [['Tuskhorn', 'cybran', '#ff7847'], ['Petrichor', 'aeon', '#39c8ff']] };
function desync() {
  const game = DESYNC.mode === 'game', W = 680, H = game ? 560 : 600, X = 960 - W / 2, Y = 540 - H / 2, L = X + 44, Rr = X + W - 44;
  let s = dimWorld(.35);
  // the book's own switch between the two cases, above the dialog
  s += [['game', 'In a game'], ['replay', 'In a replay']].map(([m, t], i) => { const on = DESYNC.mode === m, x = 960 - 150 + i * 150;
    return btn('ds_m_' + m, '', `<path class="rim" d="${box(x, Y - 58, 146, 30, 6)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .85 : .7}" stroke="${on ? T.core : T.dim}"/>` + txt(x + 73, Y - 38, t, { s: 14, w: 700, a: 'middle', f: on ? '#04090b' : T.soft })); }).join('');
  s += holoWin(X, Y, W, H, 150) + holoTitle(960, Y + 47, 560, game ? 'Desync Detected' : 'Replay Out of Step', 27);
  const head = game ? 'The players\u2019 games no longer agree.' : 'This replay no longer matches the recorded game.';
  const lines = game ? ['From this point each player may see a different battle.', 'The game will most likely end on its own soon.', 'The replay keeps the moment it happened: its ID is below for a report.']
    : ['From here the playback may show things that did not happen.', 'It usually means a different game version or mods than the match.', 'Go back to watch the match up to that point again.'];
  s += `<path d="${box(L, Y + 82, W - 88, 34, 5)}" fill="#ff5a4a" fill-opacity=".12" stroke="#ff5a4a" stroke-opacity=".55"/><g transform="translate(${L + 12} ${Y + 90})" fill="none" stroke="#ff8a7c" stroke-width="2"><path d="M9 1L18 17H0Z" stroke-linejoin="round"/><path d="M9 7v5M9 14v1"/></g>` + txt(L + 40, Y + 104, head, { s: 16, w: 700, f: '#ffd2cb' });
  lines.forEach((t, i) => s += txt(L, Y + 148 + i * 24, t, { s: 16, f: '#e6f0f2' }));
  s += secHead(L, Rr, Y + 244, 'Diagnostic info');
  const by = Y + 258, bh = 160, t = Math.round(DESYNC.beat / 10);
  s += `<path d="${box(L, by, W - 88, bh, 6)}" fill="#04080a" fill-opacity=".66" stroke="${T.dim}" stroke-opacity=".45"/>`;
  if (game) s += txt(L + 18, by + 32, 'Out of step', { s: 14, f: T.soft }) + DESYNC.players.map(([p, f, c], i) => flag(f, c, L + 150, by + 18 + i * 26) + txt(L + 174, by + 32 + i * 26, p, { s: 16, w: 700, f: '#f1f6f7' })).join('');
  else s += txt(L + 18, by + 32, 'Recorded with', { s: 14, f: T.soft }) + txt(L + 150, by + 32, 'game version 3839, 2 mods', { s: 16, w: 700, f: '#f1f6f7' }) + txt(L + 18, by + 58, 'Playing with', { s: 14, f: T.soft }) + txt(L + 150, by + 58, 'game version 3841, 2 mods', { s: 16, w: 700, f: '#ffd2cb' });
  s += txt(L + 18, by + 102, 'At', { s: 14, f: T.soft }) + txt(L + 150, by + 102, `Beat ${DESYNC.beat}`, { s: 16, w: 700, f: '#f1f6f7' }) + txt(L + 262, by + 102, `game time ${mmssS(t)}`, { s: 15, f: T.soft });
  s += txt(L + 18, by + 130, 'Replay', { s: 14, f: T.soft }) + txt(L + 150, by + 130, '26928802', { s: 16, w: 700, f: '#f1f6f7' });
  s += btn('ds_copy', 'Copy the diagnostic info for a report', `<path class="rim" d="${box(Rr - 104, by + 14, 90, 28, 5)}" fill="#04080a" fill-opacity=".7" stroke="${T.dim}"/><path class="lit" d="${box(Rr - 104, by + 14, 90, 28, 5)}" fill="${T.glow}"/><g class="ic">${txt(Rr - 59, by + 33, DLG.copied ? 'Copied' : 'Copy', { s: 14, w: 700, a: 'middle', f: T.core })}</g>`);
  s += chk('ds_quiet', L, game ? Y + H - 52 : Y + H - 104, game ? 'Don\u2019t tell me any more' : 'Don\u2019t tell me again for this replay');
  if (game) return s + hbtn('ds_ok', Rr - 220, Y + H - 82, 220, 50, 'Keep Playing', { s: 19, in: 7, c: 9, f: '#eef8fa' });
  return s + hbtn('ds_back', Rr - 440, Y + H - 82, 206, 50, `Go Back to ${mmssS(Math.max(0, t - 30))}`, { s: 18, in: 7, c: 9, f: '#eef8fa' }) + hbtn('ds_ok', Rr - 220, Y + H - 82, 220, 50, 'Keep Watching', { s: 19, in: 7, c: 9, f: '#eef8fa' });
}

// Connection interrupted: every player in one list that fits 16 in two columns, the quiet ones on top of their
// column, a vote meter in place of the list of numbers, and eject only where it can be used.
const CN = { unlock: 90, auto: 175, me: 0, players: [
  ['Draiget', 'uef', '#ff2a22', 38, 0, []], ['Kazbek_77', 'cybran', '#ff7847', 61, 0, []], ['Sorvel', 'aeon', '#ffee2e', 92, 0, []],
  ['Tuskhorn', 'seraphim', '#ff9a2e', null, 94, [1, 2, 4, 6, 8, 9, 11, 12, 14]], ['Ivar Mak', 'aeon', '#39c8ff', 55, 0, []],
  ['Petrichor', 'uef', '#4a6cff', 140, 0, [], 1], ['Lyle.N', 'seraphim', '#9be52e', 47, 0, []], ['Ostrava', 'cybran', '#2fae4e', 83, 0, []],
  ['greyhawk', 'uef', '#c84aff', 66, 0, []], ['Quorra', 'aeon', '#ff4ab0', 71, 0, []], ['Brann_FAF', 'cybran', '#e8e8e8', null, 31, [1, 8, 13]],
  ['Mireille', 'seraphim', '#7a5a3a', 102, 0, []], ['Hodges', 'uef', '#5ae0c8', 59, 0, []], ['Zenka', 'cybran', '#b0b04a', 44, 0, []],
  ['Varro', 'aeon', '#8a8a8a', 88, 0, [], 1], ['Telmar', 'seraphim', '#4a9a4a', 77, 0, []],
] };
function connection() {
  const W = 1240, H = 806, X = 960 - W / 2, Y = 540 - H / 2, L = X + 36, Rr = X + W - 36, P = CN.players;
  const quiet = P.map((p, i) => i).filter(i => P[i][3] == null && !DLG.ej.has(i)), inGame = P.filter((p, i) => !p[6] && !DLG.ej.has(i)).length;
  const voters = t => [...P[t][5], ...(DLG.mine.has(t) ? [CN.me] : [])], votedBy = v => quiet.filter(t => voters(t).includes(v));
  let s = dimWorld(.42) + holoWin(X, Y, W, H, 240) + holoTitle(960, Y + 47, 1000, 'Connection Interrupted', 27);
  const head = quiet.length ? `Waiting for ${quiet.map(i => P[i][0]).join(' and ')}.` : 'Every player is back. The game goes on.';
  const sub = quiet.length ? `Eject unlocks after ${mmssS(CN.unlock)} without contact; after ${mmssS(CN.auto)} the game ejects the player itself.` : '';
  s += txt(960, Y + 96, head, { s: 18, w: 700, a: 'middle', f: quiet.length ? '#ffd2cb' : '#d8f4d0' }) + txt(960, Y + 120, sub, { s: 15, a: 'middle', f: T.soft });
  // the list: quiet players first, then by slot, eight to a column
  const order = [...quiet, ...P.map((p, i) => i).filter(i => !quiet.includes(i))], per = 8, gap = 26, cw = (Rr - L - gap) / 2, top = Y + 146, rh = 66;
  s += `<path d="M${n(L + cw + gap / 2)} ${top + 6}V${top + per * rh - 6}" stroke="${T.dim}" opacity=".35"/>`;
  order.forEach((i, k) => {
    const [name, f, c, ping, q, votes, dead] = P[i], x = n(L + Math.floor(k / per) * (cw + gap)), y = top + (k % per) * rh, out = dead || DLG.ej.has(i), isQ = ping == null && !out, me = i === CN.me;
    const lit = DLG.focus != null && voters(DLG.focus).includes(i);
    s += `<path d="${box(x, y + 3, cw, rh - 8, 6)}" fill="${isQ ? '#ff5a4a' : lit ? '#ff8a7c' : '#04080a'}" fill-opacity="${isQ ? .1 : lit ? .16 : .5}" stroke="${isQ || lit ? '#ff5a4a' : T.dim}" stroke-opacity="${isQ ? .6 : lit ? .9 : .3}"/>`;
    // slot number in its own cell, wide enough for two digits
    s += `<path d="${box(x + 8, y + 12, 34, 34, 4)}" fill="#0b1214" stroke="${T.dim}" stroke-opacity=".5"/>` + txt(x + 25, y + 35, i + 1, { s: 16, w: 700, a: 'middle', f: out ? T.dim : '#f1f6f7' });
    s += flag(f, out ? '#5a6468' : c, x + 54, y + 13, 18) + txt(x + 80, y + 28, name + (me ? '  (you)' : ''), { s: 17, w: 700, f: out ? '#7d8a8e' : '#f1f6f7' });
    let st;
    if (DLG.ej.has(i)) st = txt(x + 54, y + 50, 'Ejected', { s: 14, f: '#ff8a7c' });
    else if (dead) st = skullG(x + 61, y + 45, '#8a9599') + txt(x + 74, y + 50, 'Defeated, watching', { s: 14, f: '#8a9599' });
    else if (isQ) { const left = Math.max(0, CN.auto - q), fr = Math.min(1, q / CN.auto);
      st = txt(x + 54, y + 50, `No contact for ${mmssS(q)}`, { s: 14, w: 700, f: '#ff8a7c' }) + txt(x + 204, y + 50, left ? `auto eject in ${mmssS(left)}` : 'auto eject now', { s: 13, f: '#ffb0a6' }) + `<rect x="${x + 8}" y="${y + rh - 9}" width="${n(cw - 16)}" height="3" fill="#ff5a4a" opacity=".18"/><rect x="${x + 8}" y="${y + rh - 9}" width="${n((cw - 16) * fr)}" height="3" fill="#ff5a4a"/>`; }
    else { const bars = ping < 80 ? 4 : ping < 150 ? 3 : ping < 300 ? 2 : 1, pc = ping < 150 ? '#8fe06a' : ping < 300 ? '#ffc04a' : '#ff5a4a';
      st = [0, 1, 2, 3].map(j => `<rect x="${x + 54 + j * 5}" y="${y + 50 - 3 - j * 3}" width="3" height="${3 + j * 3}" fill="${j < bars ? pc : T.dim}" opacity="${j < bars ? 1 : .5}"/>`).join('') + txt(x + 80, y + 50, `${ping} ms`, { s: 14, f: T.soft }); }
    s += st;
    // votes to eject: on a quiet player's row a meter of the players still in the game (click it to light up who
    // voted); on each voter's own row whom they voted to eject, one tag per player
    const vs = voters(i);
    if (vs.length && !out) { const vx = x + cw - 240, vw = 112, frac = vs.length / inGame, on = DLG.focus === i;
      s += btn('cn_vf' + i, 'Show who voted', `<rect x="${vx - 6}" y="${y + 8}" width="${vw + 16}" height="42" fill="transparent"/>` + txt(vx, y + 25, on ? 'Voters lit' : 'Votes', { s: 12, f: on ? '#ffd2cb' : T.soft }) + txt(vx + vw + 4, y + 25, `${vs.length} of ${inGame}`, { s: 13, w: 700, a: 'end', f: '#ffd2cb' }) + `<rect x="${vx}" y="${y + 33}" width="${vw}" height="5" fill="${T.dim}" opacity=".35"/><rect x="${vx}" y="${y + 33}" width="${n(vw * frac)}" height="5" fill="#ff8a7c"/>`); }
    const by = out ? [] : votedBy(i);
    if (by.length && !isQ) { let tx = x + cw - 12 - by.length * 52;
      s += txt(tx - 8, y + 35, i === CN.me ? 'You voted to eject' : 'Voted to eject', { s: 12.5, a: 'end', f: '#ffb0a6' });
      by.forEach(t => { const [, f, c] = P[t]; s += `<path d="${box(tx, y + 19, 46, 24, 4)}" fill="#04080a" fill-opacity=".7" stroke="#ff5a4a" stroke-opacity="${DLG.focus === t ? 1 : .5}"/>` + flag(f, c, tx + 5, y + 23, 16) + txt(tx + 35, y + 36, t + 1, { s: 13, w: 700, a: 'middle', f: '#f1f6f7' }); tx += 52; }); }
    if (isQ) { const ok = q >= CN.unlock && !me;
      s += ok && DLG.mine.has(i) ? `<path d="${box(x + cw - 106, y + 12, 96, 36, 6)}" fill="#ff5a4a" fill-opacity=".18" stroke="#ff5a4a" stroke-opacity=".7"/>` + txt(x + cw - 58, y + 35, 'Voted', { s: 14, w: 700, a: 'middle', f: '#ffd2cb' }) : ok ? hbtn('cn_ej' + i, x + cw - 106, y + 12, 96, 36, 'Eject', { s: 15, in: 6, c: 7, rim: '#ff5a4a', f: '#ffd2cb' }) : `<path d="${box(x + cw - 106, y + 12, 96, 36, 6)}" fill="#04080a" fill-opacity=".5" stroke="${T.dim}" stroke-opacity=".4"/>` + txt(x + cw - 58, y + 35, `in ${mmssS(CN.unlock - q)}`, { s: 13, a: 'middle', f: T.dim });
    }
  });
  const fy = top + per * rh + 10;
  s += hair(L + 8, fy, Rr - 8, fy, .35) + txt(L + 12, fy + 26, 'The game is paused for everyone until each player is back or ejected. Each row says whom that player voted to eject; click Votes to light up the voters.', { s: 14.5, f: T.soft });
  return s + hbtn('cn_quit', Rr - 236, Y + H - 72, 236, 46, 'Leave the Game', { s: 17, in: 7, c: 9, rim: '#ff5a4a', f: '#ffd2cb' });
}
function dlgClick(id) {
  if (id === 'ds_ok') { go('hud'); return true; }
  if (/^ds_m_/.test(id)) { DESYNC.mode = id.slice(5); render(); return true; }
  if (id === 'ds_back') { go('replay'); return true; }
  if (id === 'ds_copy') { navigator.clipboard?.writeText(`Desync at beat ${DESYNC.beat}; out of step: ${DESYNC.players.map(p => p[0]).join(', ')}; replay 26928802`); DLG.copied = 1; setTimeout(() => { DLG.copied = 0; render(); }, 1400); render(); return true; }
  if (/^cn_ej/.test(id)) { DLG.mine.add(+id.slice(5)); render(); return true; }
  if (/^cn_vf/.test(id)) { const t = +id.slice(5); DLG.focus = DLG.focus === t ? null : t; render(); return true; }
  if (id === 'cn_quit') { DLG.ej.clear(); DLG.mine.clear(); DLG.focus = null; go('hud'); return true; }
  return false;
}
