// ---- Settings, hosting (dialog, lobby dock, join notices) and the Vault. ----
const lnWrap = (t, w, s, wt = 500) => { const o = []; let l = ''; for (const x of t.split(' ')) { const c = l ? l + ' ' + x : x; if (l && mw(c, s, wt) > w) { o.push(l); l = x; } else l = c; } return l ? o.concat(l) : o; };
// controls: a switch, a segmented choice, a slider in steps, a read-only field, a folder with Browse
function lnToggle(id, x, y, on, tip = '') { const M = LN.M;
  return btn(id, tip, `<rect class="rim" x="${x}" y="${y}" width="46" height="26" rx="13" fill="${on ? T.glow : '#fff'}" fill-opacity="${on ? (M ? .8 : .95) : .1}" stroke="${on ? T.core : '#fff'}" stroke-opacity="${on ? (M ? .9 : 0) : .2}"/>` +
    `<circle cx="${on ? x + 33 : x + 13}" cy="${y + 13}" r="9.5" fill="${on ? '#061014' : '#c9d3d6'}"/>` + (on ? lic('check', x + 27.5, y + 7.5, 11, T.glow, 3.4) : '')); }
function lnSeg(id, x, y, opts, cur, o = {}) { const M = LN.M, h = o.h ?? 30, ws = opts.map(t => mw(t, 13, 600) + 26 + (o.dots ? 14 : 0)), w = ws.reduce((a, v) => a + v, 0) + 4;
  let s = M ? `<path d="${box(x, y, w, h, 6)}" fill="#04080a" fill-opacity=".75" stroke="${T.dim}"/>` : `<rect x="${x}" y="${y}" width="${n(w)}" height="${h}" rx="${h / 2}" fill="#fff" fill-opacity=".06" stroke="#fff" stroke-opacity=".1"/>`, xx = x + 2;
  opts.forEach((t, k) => { const on = k === cur, sw = ws[k];
    s += btn(`${id}_${k}`, o.tips?.[k] ?? '', (on ? (M ? `<path d="${box(xx, y + 2, sw, h - 4, 5)}" fill="${T.glow}" fill-opacity=".85" stroke="${T.core}"/>` : `<rect x="${n(xx)}" y="${y + 2}" width="${n(sw)}" height="${h - 4}" rx="${(h - 4) / 2}" fill="${T.glow}"/>`) : `<rect class="lit" x="${n(xx)}" y="${y + 2}" width="${n(sw)}" height="${h - 4}" rx="${M ? 5 : (h - 4) / 2}" fill="#fff"/>`) +
      (o.dots ? `<circle cx="${n(xx + 15)}" cy="${y + h / 2}" r="5" fill="${o.dots[k]}" stroke="#061014" stroke-opacity=".6"/>` : '') + txt(n(xx + sw / 2 + (o.dots ? 7 : 0)), y + h / 2 + 4.5, t, { s: 13, w: on ? 700 : 600, a: 'middle', f: on ? '#061014' : TXT })); xx += sw; });
  return [s, w]; }
function lnSlider(id, x, y, w, [lo, hi, v, unit]) { const st = 10, f = (v - lo) / (hi - lo), kx = n(x + w * f);
  let s = `<rect x="${x}" y="${y - 3}" width="${w}" height="6" rx="3" fill="#fff" fill-opacity=".12"/><rect x="${x}" y="${y - 3}" width="${n(w * f)}" height="6" rx="3" fill="${T.glow}"/><circle cx="${kx}" cy="${y}" r="9" fill="#e9f1f3" stroke="${T.glow}" stroke-width="2.4"/>`;
  for (let k = 0; k <= st; k++) s += btn(`${id}_s${k}`, `${Math.round(lo + (hi - lo) * k / st)}${unit}`, `<rect x="${n(x + w * k / st - w / st / 2)}" y="${y - 14}" width="${n(w / st)}" height="28" fill="transparent"/>`);
  return s + txt(x - 14, y + 5, v === 0 && /MB/.test(unit) ? 'No limit' : v + unit, { s: 14, w: 700, a: 'end', f: TXT }); }
const lnField = (x, y, w, t, o = {}) => LN.K.field(x, y, w, 36, o.focus) + (o.mono ? `<text x="${x + 14}" y="${y + 23}" font-size="13" fill="${TXT}" style="font-family:Consolas, ui-monospace, monospace">${fitW(t, w - 28, 13)}</text>` : txt(x + 14, y + 23, fitW(t, w - 40, 14, 600), { s: 14, w: 600, f: TXT })) +
  (o.chev ? lic('chev', x + w - 26, y + 12, 12, SUB, 2.4) : '') + (o.focus ? `<path d="M${n(x + 15 + mw(t, 14, 600))} ${y + 10}v16" stroke="${T.glow}" stroke-width="1.6"><animate attributeName="opacity" values="1;0;1" dur="1s" repeatCount="indefinite"/></path>` : '');

// ---- Settings: categories on the left, each one's settings as rows with their control on the right; changes save as you go
const LNFAC = ['uef', 'cybran', 'aeon', 'seraphim'];
const LNSET = [
  ['general', 'gear', 'General', 'How the launcher starts and keeps itself up to date', [
    ['seg', 'start', 'Start page', 'What the launcher opens on', ['Play', 'Chat', 'Replays']],
    ['seg', 'after', 'When a game starts', 'The launcher can wait behind the game for the next one', ['Hide launcher', 'Keep it open']],
    ['sel', 'lang', 'Language', 'The launcher’s and the game’s text', 'English'],
    ['tog', 'spoil', 'Hide replay results', 'Who won and rating changes stay hidden until you show them, for watching on stream'],
    ['tog', 'upd', 'Check for engine updates', 'You have the newest build, 2026.12.004'],
    ['tog', 'crash', 'Send crash reports', 'A crash sends its stack and build number, nothing personal']]],
  ['look', 'eye', 'Appearance', 'The launcher’s look; the game has its own in its options', [
    ['seg', 'look', 'Look', 'Metal frames and light, or flat panels', ['Metal', 'Modern']],
    ['seg', 'fac', 'Accent colour', 'Follows your faction in games', ['UEF', 'Cybran', 'Aeon', 'Seraphim']],
    ['sld', 'scale', 'Interface scale', 'Follows the display; this one asks for 125 %', [100, 150, 125, ' %']],
    ['tog', 'bgb', 'Battle in the background', 'A replay plays behind the launcher, blurred'],
    ['tog', 'motion', 'Reduce motion', 'Fewer animations, no light sweeps']]],
  ['game', 'play', 'Game', 'Where the game lives and how it opens', [
    ['path', 'gdir', 'Game folder', 'The engine and the game’s files', 'C:\\ProgramData\\FAForever\\bin_x64'],
    ['path', 'vdir', 'Maps and mods folder', 'The Vault downloads here', 'C:\\Users\\Player\\Documents\\My Games\\Gas Powered Games\\Supreme Commander Forged Alliance'],
    ['seg', 'disp', 'Window', 'How the game’s window opens', ['Windowed', 'Borderless', 'Full screen']],
    ['seg', 'rend', 'Renderer', 'D3D12 unless your card does better with Vulkan', ['D3D12', 'Vulkan']],
    ['tog', 'fps', 'Show FPS and sim speed in games', 'The small meter under the scoreboard']]],
  ['host', 'server', 'Hosting', 'Defaults for the games you host', [
    ['seg', 'hkind', 'Where my games run', 'In client-server games nobody waits for a slow PC', ['P2P (ICE)', 'P2P (Steam)', 'Client-server']],
    ['sel', 'hsrv', 'Server', 'The nearest one that answers', 'Nearest: ru-1 Moscow, 38 ms'],
    ['tog', 'hkeep', 'Keep my lobby open while I browse', 'Come back to it from the bar at the top'],
    ['tog', 'hjoin', 'Tell me when a player joins', 'A notice and a sound, also over other pages'],
    ['tog', 'hbal', 'Balance teams by game quality when all seats are taken', 'You can still move players yourself']]],
  ['net', 'net', 'Network', 'How you link to other players', [
    ['fld', 'port', 'Game port', 'UDP; 0 lets the game pick a free one', '6112'],
    ['tog', 'upnp', 'Open the port on my router (UPnP)', 'Helps players link to you directly'],
    ['tog', 'relay', 'Relay through our servers when a direct link fails', 'A little slower, but the game still starts'],
    ['tog', 'ipv6', 'Use IPv6 when both sides have it', 'Skips the router for many players']]],
  ['notes', 'bell', 'Notifications', 'What may call for you, and how loud', [
    ['sld', 'vol', 'Sound volume', 'For notices only', [0, 100, 70, ' %']],
    ['tog', 'nfr', 'A friend comes online', ''],
    ['tog', 'nfg', 'A friend starts a game', 'With a Watch button'],
    ['tog', 'nmm', 'Matchmaking finds a game', 'Also flashes the taskbar'],
    ['tog', 'nmin', 'Show notices while a game runs', 'In the game’s corner, never over the battle']]],
  ['chat', 'chat', 'Chat', 'Channels and what you see in them', [
    ['tog', 'ts', 'Timestamps', ''],
    ['tog', 'foe', 'Hide messages from foes', 'Their profile still shows them'],
    ['fld', 'chans', 'Channels to join', 'Joined when you sign in', '#aeolus, #newbie, #clan-SNF'],
    ['seg', 'fs', 'Text size', '', ['Small', 'Medium', 'Large']]]],
  ['dl', 'download', 'Downloads', 'Maps and mods from the Vault', [
    ['tog', 'auto', 'Download what a game needs when I open it', 'So Join works at once'],
    ['sld', 'lim', 'Download limit', '', [0, 50, 0, ' MB/s']],
    ['btnv', 'cache', 'Maps and mods on this PC', '412 maps and 37 mods: 3.2 GB', 'Clear unused']]],
  ['acct', 'user', 'Account', 'Your FAF account and who sees what', [
    ['btnv', 'faf', 'FAF account', 'Draiget, signed in', 'Sign out'],
    ['btnv', 'steam', 'Steam', 'Linked: owns Forged Alliance', 'Unlink'],
    ['seg', 'priv', 'Who can see my games', '', ['Everyone', 'Friends', 'Nobody']]]],
  ['about', 'shield', 'About', 'This build and where it comes from', [
    ['info', 'ver', 'Engine', 'Engine by Draiget & contributors', '2026.12.004'],
    ['info', 'fa', 'Game files', 'FAF’s Forged Alliance', 'FA 3841'],
    ['btnv', 'logs', 'Logs', 'For bug reports: the game’s log and crash files', 'Open folder']]]];
LN.scat = 0; LN.st = { start: 0, after: 0, disp: 0, rend: 0, hkind: 0, priv: 0, fs: 1, hbal: false, motion: false, scale: 125, vol: 70, lim: 0 };
const lnSt = k => k === 'look' ? +(LN.look === 'modern') : k === 'fac' ? Math.max(0, LNFAC.indexOf(V.fac)) : LN.st[k] ?? true;
function lnSettings(K, M, L, R, ay0, ay1) {
  const top = ay0 + 22, LW = 260; let s = K.title(L, top + 12, 'Settings', 24) + lic('check', R - 190, top - 2, 16, '#7fe08a', 2.6) + txt(R, top + 12, 'Changes save as you go', { s: 13, w: 600, a: 'end', f: SUB });
  // categories, with search on top
  const ly = top + 40; s += K.field(L, ly, LW, 36, false) + lic('search', L + 13, ly + 10, 16, SUB) + txt(L + 38, ly + 23, 'Search settings', { s: 13.5, f: DIM });
  LNSET.forEach(([, ic, t], i) => { const y = ly + 52 + i * 44, on = LN.scat === i;
    s += btn('ln_sc' + i, '', K.row(L, y, LW, 38, on) + `<rect class="hov" x="${L}" y="${y}" width="${LW}" height="38" rx="8" fill="#fff"/>` + lic(ic, L + 14, y + 10, 18, on ? T.glow : SUB) + txt(L + 44, y + 24, t, { s: 14.5, w: on ? 700 : 600, f: on ? '#f4fbfc' : TXT })); });
  // the category's rows
  const [ck, , ct, cd, rows] = LNSET[LN.scat], px = L + LW + 24, pw = Math.min(1000, R - px - 340), py = ly, ph = ay1 - py; s += K.big(px, py, pw, ph) + lnSetSide(K, M, px + pw + 24, py, R - px - pw - 24, ph, ct);
  s += K.title(px + 28, py + 42, ct, 21) + txt(px + 28, py + 66, cd, { s: 13.5, f: SUB });
  const RX = px + pw - 28; let y = py + 88;
  rows.forEach(([ty, k, lab, hint, v]) => { const cy = y + 33;
    s += txt(px + 28, hint ? y + 28 : y + 38, lab, { s: 15, w: 700, f: TXT }) + (hint ? txt(px + 28, y + 49, hint, { s: 13, f: SUB }) : '');
    if (ty === 'tog') s += lnToggle('ln_sx_' + k, RX - 46, cy - 13, lnSt(k));
    else if (ty === 'seg') { const [c0, w0] = lnSeg('ln_sx_' + k, 0, 0, v, lnSt(k), k === 'fac' ? { dots: LNFAC.map(f => F[f].glow) } : {}); s += `<g transform="translate(${n(RX - w0)} ${cy - 15})">${c0}</g>`; }
    else if (ty === 'sld') s += lnSlider('ln_sx_' + k, RX - 300, cy, 300, [v[0], v[1], LN.st[k] ?? v[2], v[3]]);
    else if (ty === 'sel') s += btn('ln_sx_' + k, 'Choose', lnField(RX - 320, cy - 18, 320, v, { chev: 1 }));
    else if (ty === 'fld') s += lnField(RX - 320, cy - 18, 320, v);
    else if (ty === 'path') { s += lnField(RX - 560, cy - 18, 460, v, { mono: 1 }) + K.chip('ln_sx_' + k, RX - 90, cy - 15, 'Browse', false, { w: mw('Browse', 13.5, 700) })[0]; }
    else if (ty === 'btnv') { const bw = mw(v, 13.5, M ? 700 : 600) + (M ? 26 : 30); s += K.chip('ln_sx_' + k, RX - bw, cy - 15, v, false)[0]; }
    else if (ty === 'info') { LNCTX.font = '500 13px Consolas, ui-monospace, monospace'; const w = LNCTX.measureText(v).width + 18; s += `<rect x="${n(RX - w)}" y="${cy - 13}" width="${n(w)}" height="26" rx="5" fill="#fff" fill-opacity=".08" stroke="#fff" stroke-opacity=".16"/><text x="${n(RX - w + 9)}" y="${cy + 5}" font-size="13" fill="${TXT}" style="font-family:Consolas, ui-monospace, monospace">${v}</text>`; }
    y += 66; s += M ? hair(px + 20, y, px + pw - 20, y, .25) : `<path d="M${px + 20} ${y + .5}H${px + pw - 20}" stroke="#fff" stroke-opacity=".06"/>`; });
  if (LNSET[LN.scat][0] === 'host') s += txt(px + 28, y + 34, 'Your lobby stays open while you browse the launcher: its bar at the top shows who joined, and Return takes you back.', { s: 13, f: DIM });
  return s;
}

function lnSetSide(K, M, x, y, w, h, ct) { let s = K.big(x, y, w, h), yy = y + 40;
  s += K.head(x + 22, yy, 'On this PC') ; yy += 26; s += txt(x + 22, yy, 'Saved in', { s: 13, f: SUB }); yy += 10;
  s += lnField(x + 22, yy, w - 44, 'C:\\Users\\Player\\AppData\\Local\\scfa-re\\launcher.prefs', { mono: 1 }); yy += 52;
  s += txt(x + 22, yy, 'Your account keeps friends, foes and ratings;', { s: 13, f: SUB }) + txt(x + 22, yy + 19, 'these settings stay on this PC.', { s: 13, f: SUB }); yy += 50;
  s += K.chip('ln_sreset', x + 22, yy, `Reset ${ct} to defaults`, false, { ic: 'swap', w: mw(`Reset ${ct} to defaults`, 13.5, 700) })[0]; yy += 64;
  s += K.head(x + 22, yy, 'Also here'); yy += 16;
  for (const [ic, t, tip] of [['grid', 'Key bindings', 'Opens the game’s key bindings'], ['cpu', 'Performance switches', 'The engine’s speed switches and what each one does'], ['eye', 'Game options', 'Graphics, sound and interface inside the game']]) { s += btn('ln_sl_' + ic, tip, K.row(x + 22, yy, w - 44, 40, false) + `<rect class="hov" x="${x + 22}" y="${yy}" width="${w - 44}" height="40" rx="8" fill="#fff"/>` + lic(ic, x + 34, yy + 11, 18, T.glow) + txt(x + 62, yy + 25, t, { s: 14, w: 600, f: TXT }) + lic('next', x + w - 48, yy + 12, 16, SUB, 2.4)); yy += 46; }
  return s; }
// ---- Hosting: the dialog, the lobby it opens, the bar that brings you back, and a notice when someone joins
const LNPLY = Object.fromEntries(Object.keys(LNMAP).map(k => [k, MAPD[k][2]]));
// where a game runs, by kind (0 peer to peer, 1 client-server, 2 through Steam), and the order the dialog offers them in
const LNKINDS = [['P2P (ICE)', 'Players link to each other; the game runs as fast as the slowest PC'], ['Client-server  ·  ru-1  ·  38 ms', 'The server runs the game: nobody waits for a slow PC, and anyone can rejoin'], ['P2P (Steam)', 'Players link through Steam and see each other’s account there; without Steam, directly']], LNHK = [0, 2, 1];
LN.hd = { t: '4v4 Seton’s, 1200+ please', m: 'scmp_009', kind: 0, vis: 0, rr: 2, mod: 0, rated: true, obs: true }; LN.hostOpen = false; LN.lobby = null; LN.toast = null; LN.bellN = 2;
const LNRRH = ['Any', '800+', '1200+', '1000–1500'];
function lnHostDlg(K, M) {
  const d = LN.hd, w = 780, h = 640, x = 960 - w / 2, y = 540 - h / 2 + (M ? 10 : 0), LX = x + 32, CX = x + 200;
  let s = `<rect width="1920" height="1080" fill="#000" opacity=".55"/>` + btn('ln_hclose', '', `<rect width="1920" height="1080" fill="transparent"/>`) + K.pop(x, y, w, h);
  s += K.title(LX, y + 44, 'Host a game', 22) + btn('ln_hclose', 'Close (Esc)', `<rect x="${x + w - 52}" y="${y + 20}" width="32" height="32" fill="transparent"/>` + lic('x', x + w - 46, y + 26, 20, SUB, 2.4));
  const lab = (yy, t) => txt(LX, yy, t, { s: 14, w: 700, f: SUB }); let yy = y + 78;
  s += lab(yy + 24, 'Title') + lnField(CX, yy, w - 232, d.t, { focus: 1 }); yy += 58;
  // the map, with a way to change it here or in the Vault
  s += lab(yy + 24, 'Map') + `<image href="${IMG['mp_' + d.m]}" x="${CX}" y="${yy}" width="92" height="92"/>` + (M ? `<path d="${box(CX, yy, 92, 92, 5)}" fill="none" stroke="${T.dim}"/>` : '');
  s += txt(CX + 110, yy + 24, LNMAP[d.m][0], { s: 17, w: 700, f: '#f4fbfc' }) + txt(CX + 110, yy + 46, `${LNMAP[d.m][1]} x ${LNMAP[d.m][1]} km  ·  ${LNPLY[d.m]} players  ·  installed`, { s: 13, f: SUB });
  { const [a, aw] = K.chip('ln_hmap', CX + 110, yy + 58, 'Next map', false, { ic: 'swap', w: mw('Next map', 13.5, 700) }); s += a + K.chip('ln_hvault', CX + 118 + aw, yy + 58, 'Choose in the Vault', false, { ic: 'vault', w: mw('Choose in the Vault', 13.5, 700) })[0]; } yy += 112;
  const row = (t, id, opts, cur, hint, o) => { const [c] = lnSeg(id, CX, yy, opts, cur, o); s += lab(yy + 20, t) + c + (hint ? txt(CX, yy + 50, hint, { s: 12.5, f: DIM }) : ''); yy += hint ? 70 : 52; };
  row('Runs on', 'ln_hk', LNHK.map(k => LNKINDS[k][0]), LNHK.indexOf(d.kind), LNKINDS[d.kind][1]);
  row('Who can join', 'ln_hv', ['Everyone', 'Friends', 'With a password'], d.vis, d.vis === 1 ? 'Friends see it first; others can join when you open it' : d.vis === 2 ? 'Join asks for the password you set in the lobby' : '');
  row('Rating', 'ln_hr', LNRRH, d.rr, 'Players outside it see why they can’t join');
  row('Featured mod', 'ln_hm', ['FAF', 'FAF Develop', 'Nomads'], d.mod, '');
  s += lab(yy + 20, 'Options') + lnToggle('ln_hrated', CX, yy + 2, d.rated) + txt(CX + 58, yy + 20, 'Rated', { s: 14, w: 600, f: TXT }) + lnToggle('ln_hobs', CX + 150, yy + 2, d.obs) + txt(CX + 208, yy + 20, 'Let players watch', { s: 14, w: 600, f: TXT });
  const fy = y + h - 74; s += M ? hair(x + 20, fy - 14, x + w - 20, fy - 14, .35) : `<path d="M${x + 20} ${fy - 13.5}H${x + w - 20}" stroke="#fff" stroke-opacity=".08"/>`;
  s += lic('eye', LX, fy + 14, 16, DIM) + txt(LX + 24, fy + 28, 'It stays open while you browse', { s: 12.5, f: DIM });
  s += K.chip('ln_hclose', x + w - 32 - 240 - 12 - (mw('Cancel', 13.5, 700) + 26), fy + 8, 'Cancel', false)[0] + K.go('ln_hcreate', x + w - 32 - 240, fy, 240, M ? 48 : 44, 'Create lobby');
  return s;
}
function lnHost() { const d = LN.hd; enterRoom(true, { t: d.t, m: d.m, kind: d.kind, empty: 1 }); LN.hostOpen = false; LN.toast = { t: 'Your lobby is open', sub: 'Players can join now. It stays open while you browse.', at: Date.now() }; }
function lnJoin() { const lb = LN.lobby; if (!lb || !lb.q.length || lb.joined.length >= lb.seats) return false; const p = lb.q.shift(), i = LBP.indexOf(null); if (i < 0) return false; // takes a seat in the room itself
  const u = LNPL[p]; LBP[i] = [u[0], u[1], u[2], u[3], LBCOL.find(c => !LBP.some(q => q?.[4] === c)) ?? LBCOL[0], 'random', 1 + i % 2, 160, 58, 50, 0, u[4], u[5]]; if (i > 1) LB.ready.add(i - 1); syncRoom();
  LN.bellN++; LN.toast = { p, t: `${LNPL[p][0]} joined ${lb.host ? 'your' : 'the'} lobby`, sub: `${lb.joined.length} of ${lb.seats} seated  ·  ${lb.ready} ready`, at: Date.now() }; return true; }
// the bar in the top bar while a lobby is open: who is in, and Return
function lnDock(K, M, x, cy, w) { const lb = LN.lobby, y = cy - 26, h = 52, d = box(x, y, w, h, 8), nm = lb.host ? 'Your lobby' : 'In a lobby', NM = M ? nm.toUpperCase() : nm;
  let s = btn('ln_lret', 'Back to the lobby (Esc or Ctrl+L)', (M ? `<path class="rim" d="${d}" fill="#04080a" fill-opacity=".8" stroke="${T.core}" stroke-opacity=".85"/>` + wash(d, 14, .3) : `<rect class="rim" x="${x}" y="${y}" width="${w}" height="${h}" rx="12" fill="${T.glow}" fill-opacity=".1" stroke="${T.glow}" stroke-opacity=".55"/><rect class="lit" x="${x}" y="${y}" width="${w}" height="${h}" rx="12" fill="#fff"/>`) +
    `<circle cx="${x + 18}" cy="${cy}" r="5" fill="#7fe08a"><animate attributeName="opacity" values="1;.35;1" dur="1.6s" repeatCount="indefinite"/></circle>` +
    txt(x + 32, cy - 4, NM, { s: 11.5, w: 700, l: M ? 1 : .3, f: T.glow }) + txt(x + 32 + mw(NM, 11.5, 700, 0, M ? 1 : .3) + 10, cy - 4, `${lb.joined.length} / ${lb.seats} seated  ·  ${lb.ready} ready${lb.obs?.length ? `  ·  ${lb.obs.length} watching` : ''}`, { s: 12, w: 600, f: SUB }) +
    txt(x + 32, cy + 16, fitW(lb.t, w - 32 - 140, 14.5, 700), { s: 14.5, w: 700, f: '#f4fbfc' }) +
    (M ? `<path d="${box(x + w - 136, y + 9, 94, 34, 5)}" fill="${T.glow}" fill-opacity=".85" stroke="${T.core}"/>` : `<rect x="${x + w - 136}" y="${y + 9}" width="94" height="34" rx="17" fill="${T.glow}"/>`) + txt(x + w - 89, cy + 5, 'Return', { s: 14, w: 700, a: 'middle', f: '#061014' }));
  return s + btn('ln_lclose', lb.host ? 'Close the lobby: the players in it are told' : 'Leave the lobby', `<rect x="${x + w - 36}" y="${cy - 14}" width="28" height="28" fill="transparent"/>` + lic('x', x + w - 30, cy - 8, 16, SUB, 2.4)); }
function lnToastDraw(K, M, R, ay0) { const t = LN.toast; if (!t || Date.now() - t.at > 5200) return '';  // bottom right, over the status line, as tall as its words
  const w = 440, tl = lnWrap(t.t, w - 190, 15, 700), sl = lnWrap(t.sub, w - 190, 12.5), h = 30 + tl.length * 20 + sl.length * 18, x = R - w, y = (M ? 1036 - WM : 1026) - h - 4;
  let s = K.pop(x, y, w, h) + (t.p != null ? cflag(LNPL[t.p][1], x + 18, y + 22, 22, 15) : lic('check', x + 18, y + 18, 22, '#7fe08a', 2.6));
  s += tl.map((v, i) => txt(x + 52, y + 30 + i * 20, v, { s: 15, w: 700, f: '#f4fbfc' })).join('') + sl.map((v, i) => txt(x + 52, y + 30 + tl.length * 20 + i * 18, v, { s: 12.5, f: SUB })).join('');
  s += btn('ln_tx', 'Close', `<rect x="${x + w - 40}" y="${n(y + h / 2 - 15)}" width="30" height="30" fill="transparent"/><g class="ic">${lic('x', x + w - 33, n(y + h / 2 - 8), 16, SUB, 2.4)}</g>`);
  return s + K.chip('ln_lret', x + w - 126, n(y + h / 2 - 15), 'Return', true, { w: mw('Return', 13.5, 700) })[0]; }
setInterval(() => { if (V.scr !== 'launcher') return; let r = false; if (LN.lobby && !LN.hostOpen && Math.random() < .5) r = lnJoin(); if (LN.toast && Date.now() - LN.toast.at > 5200) { LN.toast = null; r = true; } if (r) render(); }, 2600);

// ---- Vault: maps (cards and the chosen map with Host), mods (list with what is active), and the map generator
const LNMD = { scmp_009: ['A tight 8-player map of shallow straits: navy and hover decide it.', 4.6, 120], scmp_007: ['Open plains around a central oasis; land armies all game.', 4.2, 109], scmp_028: ['A crater lake ringed by expansions; raids along the rim.', 4.6, 98],
  scmp_016: ['A river splits two plateaus; the crossings are everything.', 4.2, 87], scmp_013: ['The classic snowy 1v1: a short rush map with two paths.', 4.6, 76], scmp_040: ['Two long ditches funnel the armies; artillery heaven.', 4.2, 65], scmp_001: ['Old burial mounds and narrow passes; good for co-op.', 4.6, 54], scmp_026: ['A volcanic protectorate; hot reclaim, cold front lines.', 4.2, 43] };
for (const [i, k] of Object.keys(LNMAP).entries()) LNMD[k] ??= [MAPD[k][3] || 'A map of the original game.', 3.6 + (i * 7 % 13) / 10, 40 - i % 37];
const LNMODS = [['BlackOps Unleashed', 'Lt_hawkeye', 'Sim', '14.2', '412k', 4.5, 1, 'New experimentals and support units for every faction.'], ['Supreme Score Board', 'Speed2', 'UI', '3.1', '298k', 4.8, 1, 'A score board with income, army value and kills.'],
  ['Nomads', 'Nomads team', 'Sim', '0.94', '187k', 4.4, 0, 'A fifth faction with its own tech tree and units.'], ['Hotbuild extras', 'Washy', 'UI', '2.0', '96k', 4.3, 1, 'More hotbuild keys and a cycle for factories.'],
  ['Total Mayhem', 'Ghaleon', 'Sim', '1.6', '71k', 4.1, 0, 'Hundreds of extra units across tech levels.'], ['Idle engineer light', 'Myxir', 'UI', '1.2', '58k', 4.6, 1, 'Marks idle engineers on screen and in the strategic view.'],
  ...[['Advanced target priorities', 'Sim', 'Tell any unit what to shoot first.'], ['Eco manager', 'UI', 'Pauses assisting engineers when mass runs dry.'], ['Reclaim labels plus', 'UI', 'Sums the reclaim of each field on the map.'], ['Survival waves', 'Sim', 'Hold a base against waves that keep growing.'], ['Big explosions', 'UI', 'Larger debris and longer smoke, for your eyes only.'], ['Mini-map overlay', 'UI', 'A second map that follows the pointer.'], ['Marlo UI tools', 'UI', 'Small panels for shields, silos and transports.'], ['Unlimited veterancy', 'Sim', 'Levels go on past five.'], ['Phantom game', 'Sim', 'One player works against all, and nobody knows who.'], ['Ringed extractors', 'UI', 'Places storages around an extractor in one click.'], ['Loud AI extras', 'Sim', 'More plans for the computer players.'], ['Kill feed', 'UI', 'Who lost what, in the corner of the screen.']].map(([t, k, d], i) => [t, LNPL[16 + i][0], k, `1.${i}`, `${52 - i * 4}k`, n(4.7 - i * .08), i % 4 === 1 ? 1 : 0, d])];
LN.vsel = 0; LN.msel = 0;
function lnVault(K, M, L, R, ay0, ay1) {
  const y0 = ay0 + 16; let s = lnSubTabs(K, M, L, y0, [['Maps', '9,412'], ['Mods', '1,873'], ['Map generator']], LN.vt, 'ln_vt');
  const top = ay0 + 44, DW = 470, GR = R - DW - 24;
  if (LN.vt === 1) return s + lnVaultMods(K, M, L, R, top, ay1, DW, GR);
  if (LN.vt === 2) return s + lnVaultGen(K, M, L, R, top, ay1, DW, GR);
  s += K.field(L, top, 280, 34, false) + lic('search', L + 13, top + 9, 17, SUB) + txt(L + 40, top + 22, 'Search 9,412 maps', { s: 14, f: DIM });
  { let cx = L + 294; for (const [t, on] of [['2', 0], ['4', 0], ['6', 0], ['8+', 1], ['10 km', 0], ['20 km', 1], ['Installed', 0], ['Ranked', 0]]) { const [c, w] = K.chip('ln_vf' + n(cx), cx, top + 2, t, !!on); s += c; cx += w + 6; } }
  const maps = Object.keys(LNMAP), h0 = s; s = ''; const cols = 3, gap = 14, cw = (GR - L - gap * (cols - 1)) / cols, ch = (ay1 - top - 52 - 2 * gap) / 3;
  maps.forEach((m, i) => { const xx = n(L + (i % cols) * (cw + gap)), yy = n(top + 52 + Math.floor(i / cols) * (ch + gap)), [nm, km] = LNMAP[m], st = i === 2 ? 'dl' : i % 3 === 0 ? 'in' : 'get', [, rt, kp] = LNMD[m], on = LN.vsel === i;
    let c = K.panel(xx, yy, cw, ch, on); const ps = ch - 70, cid = 'lnv' + (++uid);
    c += `<clipPath id="${cid}">${M ? `<path d="${box(xx + 10, yy + 10, cw - 20, ps, 6)}"/>` : `<rect x="${xx + 10}" y="${yy + 10}" width="${n(cw - 20)}" height="${n(ps)}" rx="8"/>`}</clipPath><image href="${IMG['mp_' + m]}" x="${xx + 10}" y="${yy + 10}" width="${n(cw - 20)}" height="${n(ps)}" preserveAspectRatio="xMidYMid slice" clip-path="url(#${cid})"/>`;
    c += `<rect x="${xx + 16}" y="${n(yy + ps - 18)}" width="${n(mw(`${LNPLY[m]} players`, 11.5, 700) + 14)}" height="20" rx="4" fill="#000" opacity=".65"/>` + txt(xx + 23, n(yy + ps - 4), `${LNPLY[m]} players`, { s: 11.5, w: 700, f: '#fff' });
    if (st === 'in') c += `<g>${title('Installed')}<circle cx="${n(xx + cw - 26)}" cy="${yy + 26}" r="12" fill="#0a1a10" fill-opacity=".9" stroke="#8fe06a"/>${lic('check', xx + cw - 33, yy + 19, 14, '#8fe06a', 3)}</g>`;
    c += txt(xx + 14, n(yy + ps + 32), fitW(nm, cw - 70, 15.5, 700), { s: 15.5, w: 700, f: '#f4fbfc' }) + txt(xx + 14, n(yy + ps + 53), `${km} km  ·  ★ ${rt.toFixed(1)}  ·  ${kp}k plays`, { s: 12.5, f: SUB });
    if (st === 'dl') c += `<rect x="${n(xx + cw - 74)}" y="${n(yy + ps + 26)}" width="60" height="6" rx="3" fill="#fff" fill-opacity=".12"/><rect x="${n(xx + cw - 74)}" y="${n(yy + ps + 26)}" width="${n(60 * .64)}" height="6" rx="3" fill="${T.glow}"/>` + txt(n(xx + cw - 14), n(yy + ps + 53), '64 %', { s: 12, w: 700, a: 'end', f: T.glow });
    else if (st === 'get') c += `<g>${title('Download')}${lic('download', xx + cw - 36, yy + ps + 22, 20, T.glow)}</g>`;
    s += btn('ln_vm' + i, '', c); });
  s = h0 + sbox('lnmaps', L - 4, top + 48, GR - L + 22, ay1 - top - 46, Math.ceil(maps.length / cols) * (ch + gap) + 4, s, { bar: 9 });
  // the chosen map
  const m = maps[LN.vsel], [nm, km] = LNMAP[m], [ds, rt, kp] = LNMD[m], px = R - DW, inst = LN.vsel % 3 === 0; s += K.big(px, top - 6, DW, ay1 - top + 6);
  const iw = DW - 36, ih = 250, cid = 'lnvd' + (++uid); s += `<clipPath id="${cid}"><rect x="${px + 18}" y="${top + 12}" width="${iw}" height="${ih}" rx="${M ? 4 : 10}"/></clipPath><image href="${IMG['mp_' + m]}" x="${px + 18}" y="${top + 12}" width="${iw}" height="${ih}" preserveAspectRatio="xMidYMid slice" clip-path="url(#${cid})"/>`;
  let y = top + ih + 46; s += K.title(px + 18, y, nm, 21) + txt(px + 18, y + 24, `By GPG  ·  ${km} x ${km} km  ·  ${LNPLY[m]} players  ·  version 4`, { s: 13, f: SUB });
  lnWrap(ds, iw, 13.5).forEach((l, k) => { s += txt(px + 18, y + 54 + k * 20, l, { s: 13.5, f: TXT }); }); y += 96;
  const tw = (iw - 16) / 3; [['star', 'Rating', `${rt.toFixed(1)} of 5`, '2,310 reviews'], ['play', 'Played', `${kp},000 times`, 'In the last year'], ['trophy', 'Ladder', m === 'scmp_013' ? '1v1 pool' : 'Not ranked', m === 'scmp_013' ? 'This month’s map pool' : 'Custom games only']].forEach(([ic, k, v, tip], j) => { const x = n(px + 18 + j * (tw + 8));
    s += `<g>${title(tip)}${K.row(x, y, tw, 48, false)}${lic(ic, x + 10, y + 16, 16, T.glow)}${txt(x + 34, y + 20, k, { s: 11.5, w: 600, f: DIM })}${txt(x + 34, y + 38, fitW(v, tw - 40, 13.5, 700), { s: 13.5, w: 700, f: TXT })}</g>`; });
  y += 70; s += txt(px + 18, y + 22, 'Version', { s: 13.5, w: 700, f: SUB }) + btn('ln_vver', 'Older versions stay playable in replays', lnField(px + 110, y, DW - 128, 'Version 4 (newest)  ·  3 older', { chev: 1 }));
  y += 56; s += K.row(px + 18, y, iw, 86, false); for (let k = 0; k < 5; k++) s += lic('star', px + 30 + k * 16, y + 12, 13, '#ffd47a', 2);
  s += txt(px + 118, y + 24, 'Kazbek_77  ·  3 weeks ago', { s: 12.5, w: 600, f: SUB }); lnWrap('“Best team map in the pool: every position has a job, and the navy fights decide it.”', iw - 28, 13.5).forEach((l, k) => { s += txt(px + 30, y + 48 + k * 19, l, { s: 13.5, f: TXT }); });
  const jy = ay1 - (M ? 72 : 60), hosted = !!LN.lobby;
  s += K.go('ln_vhost', px + 18, jy, DW - 36 - 112, M ? 52 : 46, hosted ? 'Use in my lobby' : 'Host with this map');
  s += btn('ln_vget', inst ? 'Installed: click to remove it from this PC' : 'Download', (M ? `<path class="rim" d="${box(px + DW - 122, jy + 3, 48, 46, 6)}" fill="#04080a" fill-opacity=".75" stroke="${T.dim}"/>` : `<rect class="rim" x="${px + DW - 122}" y="${jy}" width="48" height="46" rx="10" fill="#fff" fill-opacity=".07" stroke="#fff" stroke-opacity=".12"/>`) + lic(inst ? 'check' : 'download', px + DW - 109, jy + (M ? 15 : 12), 22, inst ? '#8fe06a' : TXT, inst ? 3 : 2));
  s += btn('ln_vai', 'Play it against the AI (skirmish)', (M ? `<path class="rim" d="${box(px + DW - 68, jy + 3, 48, 46, 6)}" fill="#04080a" fill-opacity=".75" stroke="${T.dim}"/>` : `<rect class="rim" x="${px + DW - 68}" y="${jy}" width="48" height="46" rx="10" fill="#fff" fill-opacity=".07" stroke="#fff" stroke-opacity=".12"/>`) + lic('cpu', px + DW - 55, jy + (M ? 15 : 12), 22, TXT));
  if (hosted) s += txt(px + 18, jy - 12, `Your lobby plays ${LNMAP[LN.lobby.m][0]} now`, { s: 13, w: 600, f: SUB });
  return s;
}
function lnVaultMods(K, M, L, R, top, ay1, DW, GR) {
  let s = K.field(L, top, 280, 34, false) + lic('search', L + 13, top + 9, 17, SUB) + txt(L + 40, top + 22, 'Search 1,873 mods', { s: 14, f: DIM });
  { let cx = L + 294; for (const [t, on] of [['All', 1], ['Sim mods', 0], ['UI mods', 0], ['Installed', 0]]) { const [c, w] = K.chip('ln_vmf' + n(cx), cx, top + 2, t, !!on); s += c; cx += w + 6; } }
  const TW = GR - L; let y = top + 52; const mh0 = s; s = '';
  LNMODS.forEach(([nm, au, kd, ver, dls, rt, inst], i) => { const on = LN.msel === i, RH = 70, ui = kd === 'UI';
    let c = K.row(L, y, TW, RH - 8, on) + `<rect class="hov" x="${L}" y="${y}" width="${TW}" height="${RH - 8}" rx="8" fill="#fff"/>`;
    c += `<rect x="${L + 12}" y="${y + 9}" width="44" height="44" rx="${M ? 5 : 10}" fill="${['#3a6b8a', '#6b4a8a', '#8a6b3a', '#3a8a5e', '#8a3a3a', '#5e6b74'][i % 6]}"/>` + txt(L + 34, y + 38, nm[0], { s: 20, w: 800, a: 'middle', f: '#fff' });
    c += txt(L + 70, y + 27, nm, { s: 15, w: 700, f: '#f4fbfc' }) + txt(L + 70, y + 47, `${au}  ·  version ${ver}  ·  ${dls} downloads  ·  ★ ${rt}`, { s: 12.5, f: SUB });
    const bw = mw(kd + ' mod', 12, 700) + 18, bx = n(L + TW - 210); c += `<rect x="${bx}" y="${y + 19}" width="${n(bw)}" height="22" rx="${M ? 4 : 11}" fill="${ui ? '#5fb8ff' : '#ffa64a'}" fill-opacity=".16" stroke="${ui ? '#5fb8ff' : '#ffa64a'}" stroke-opacity=".6"/>` + txt(n(bx + bw / 2), y + 34.5, kd + ' mod', { s: 12, w: 700, a: 'middle', f: ui ? '#8fd0ff' : '#ffc285' });
    s += btn('ln_md' + i, '', c).replace('class="b"', 'class="row b"');
    s += ui ? lnToggle('ln_mdon' + i, L + TW - 64, y + 18, !!inst, inst ? 'On in my games: click to turn it off' : 'Off: click to turn it on') : txt(L + TW - 18, y + 36, inst ? 'Installed' : '—', { s: 12.5, w: 600, a: 'end', f: inst ? '#8fe06a' : DIM });
    y += RH; });
  s = mh0 + sbox('lnmods', L - 2, top + 50, TW + 18, ay1 - top - 48, LNMODS.length * 70 + 2, s, { bar: 9 });
  const [nm, au, kd, ver, dls, rt, inst, ds] = LNMODS[LN.msel], px = R - DW, ui = kd === 'UI'; s += K.big(px, top - 6, DW, ay1 - top + 6);
  s += `<rect x="${px + 18}" y="${top + 12}" width="96" height="96" rx="${M ? 6 : 16}" fill="${['#3a6b8a', '#6b4a8a', '#8a6b3a', '#3a8a5e', '#8a3a3a', '#5e6b74'][LN.msel % 6]}"/>` + txt(px + 66, top + 76, nm[0], { s: 44, w: 800, a: 'middle', f: '#fff' });
  s += K.title(px + 132, top + 44, fitW(nm, DW - 150, 20, 700), 20) + txt(px + 132, top + 68, `By ${au}  ·  version ${ver}`, { s: 13, f: SUB }) + txt(px + 132, top + 90, `${dls} downloads  ·  ★ ${rt}`, { s: 13, f: SUB });
  let y2 = top + 140; lnWrap(ds, DW - 36, 14).forEach((l, k) => { s += txt(px + 18, y2 + k * 21, l, { s: 14, f: TXT }); }); y2 += 64;
  const note = ui ? 'A UI mod changes only your own screen: other players don’t need it, and it works in any game.' : 'A sim mod changes the game’s rules: every player needs the same version. The lobby downloads it for them when you host with it.';
  s += K.row(px + 18, y2, DW - 36, 74, false) + lic(ui ? 'eye' : 'users', px + 30, y2 + 14, 18, T.glow); lnWrap(note, DW - 100, 13).forEach((l, k) => { s += txt(px + 58, y2 + 27 + k * 19, l, { s: 13, f: SUB }); });
  const jy = ay1 - (M ? 72 : 60); s += K.go('ln_mdgo', px + 18, jy, DW - 36, M ? 52 : 46, ui ? (inst ? 'Turn off' : 'Turn on') : inst ? 'Host a game with it' : 'Install');
  return s;
}
LN.gen = { pl: 1, sz: 1, ter: 0, water: 30, mex: 60 };
function lnVaultGen(K, M, L, R, top, ay1, DW, GR) { const g = LN.gen; let s = K.big(L, top, GR - L, ay1 - top), x = L + 28, y = top + 44;
  s += K.title(x, y, 'Make a new map', 21) + txt(x, y + 24, 'The generator builds a fair map from these settings; every player gets the same one.', { s: 13.5, f: SUB }); y += 62;
  const row = (t, id, opts, cur) => { s += txt(x, y + 20, t, { s: 14.5, w: 700, f: TXT }) + lnSeg(id, x + 200, y, opts, cur)[0]; y += 56; };
  row('Players', 'ln_gp', ['2', '4', '6', '8'], g.pl); row('Size', 'ln_gs', ['5 km', '10 km', '20 km'], g.sz); row('Terrain', 'ln_gt', ['Mixed', 'Mountains', 'Islands', 'Desert', 'Frost'], g.ter);
  s += txt(x, y + 20, 'Water', { s: 14.5, w: 700, f: TXT }) + lnSlider('ln_gw', x + 300, y + 15, 300, [0, 100, g.water, ' %']); y += 56;
  s += txt(x, y + 20, 'Mass points', { s: 14.5, w: 700, f: TXT }) + lnSlider('ln_gm', x + 300, y + 15, 300, [0, 100, g.mex, ' %']); y += 56;
  s += txt(x, y + 20, 'Seed', { s: 14.5, w: 700, f: TXT }) + lnField(x + 200, y, 220, 'neroxis_map_7f3a9c', { mono: 1 }) + K.chip('ln_gseed', x + 432, y + 3, 'New seed', false, { ic: 'swap', w: mw('New seed', 13.5, 700) })[0];
  y += 74; s += K.row(x, y, 640, 64, false) + lic('users', x + 14, y + 22, 18, T.glow) + txt(x + 44, y + 27, 'Other players download nothing: the game builds the same map from its name and seed.', { s: 13, f: SUB }) + txt(x + 44, y + 46, 'A replay of it plays back the same way.', { s: 13, f: SUB });
  const px = R - DW, m = Object.keys(LNMAP)[(g.pl * 3 + g.sz + g.ter) % 8]; s += K.big(px, top - 6, DW, ay1 - top + 6);
  s += `<image href="${IMG['mp_' + m]}" x="${px + 18}" y="${top + 12}" width="${DW - 36}" height="${DW - 36}" preserveAspectRatio="xMidYMid slice"/>` + `<rect x="${px + 18}" y="${top + DW - 58}" width="${DW - 36}" height="34" fill="#000" opacity=".6"/>` + txt(px + 30, top + DW - 36, `Preview  ·  ${['2', '4', '6', '8'][g.pl]} players  ·  ${['5', '10', '20'][g.sz]} km`, { s: 13, w: 700, f: '#fff' });
  const jy = ay1 - (M ? 72 : 60); s += K.go('ln_vhost', px + 18, jy, DW - 36, M ? 52 : 46, LN.lobby?.host ? 'Use in my lobby' : 'Host with this map');
  return s; }
// ---- Engine changelog: our builds' player notes (the Player-Note lines of the commits in each build), New / Fixed / Faster
const LNCL = [["2026-12-21", "fix", "In a lobby's main menu, Esc and Leave work again, and options that need a restart ask again."], ["2026-12-21", "feat", "Shift+F11 (or net_Graph 1 to 3 in the console) shows a net graph: frame times, beats in hand, who the game waits for, and pings."], ["2026-12-21", "feat", "Share log now includes frame and simulation times to help diagnose stutter."], ["2026-12-21", "fix", "Client-server games no longer crash when the game server updates a unit the game has already removed."], ["2026-12-21", "fix", "In games on our servers, the picture no longer lags in big late games; network stats show each connection."], ["2026-12-21", "fix", "In games on our servers, one frozen connection no longer slows everyone, and full speed returns sooner."], ["2026-12-21", "fix", "In games on our servers, orders you give after your game reconnects or restarts are no longer ignored."], ["2026-12-20", "fix", "Ships, UEF frigates included, leave wakes at any zoom without first having to zoom in on them."], ["2026-12-21", "feat", "With the updated UI visuals, health and shield values are easier to read on flat bars."], ["2026-12-21", "fix", "In the updated UI visuals, numbers such as mass and energy income are vertically centred again."], ["2026-12-21", "feat", "Hosts and guests can open the main menu from a FAF room and return using its player count."], ["2026-12-21", "fix", "The game no longer crashes while drawing queued build orders in a server-hosted game."], ["2026-12-21", "fix", "Maps that draw their own 3D ground, such as Tournament Dome with Marlo's 3D maps, no longer crash when the game starts."], ["2026-12-20", "fix", "Foam on the water no longer looks like a grid of cells or coarse static, and big ships leave a lighter wake."], ["2026-12-20", "feat", "Video options can now turn off the extra water foam and ship wakes separately while keeping the moving water."], ["2026-12-21", "perf", "The first seconds of a game stutter less, as the battle interface's images are prepared while the map loads."], ["2026-12-21", "perf", "The interface takes less time to draw each frame."], ["2026-12-21", "perf", "The interface with the updated visuals takes less time to draw each frame."], ["2026-12-21", "perf", "The interface takes less time to draw each frame."], ["2026-12-20", "feat", "The lobby's sim speed column shows the speed range a game is expected to run at, such as -1..+0, and its tooltip says how likely a slowdown is and when in the game it happens."], ["2026-12-20", "perf", "The unit panel takes less time to update each frame while a unit is selected."], ["2026-12-20", "fix", "With the updated UI visuals on, an engineer's reclaimed mass and energy numbers no longer touch the bottom edge of the unit panel."], ["2026-12-20", "fix", "Players who join a lobby while their PC is still being measured see everyone else's sim speed at once."], ["2026-12-20", "fix", "Players who join or rejoin a lobby see everyone's sim speed instead of \"?\"."], ["2026-12-20", "fix", "The lobby no longer stutters while it works out the sim speed, and the first measurement now runs on first launch even with the menu battle on."], ["2026-12-20", "feat", "The lobby shows how often games like the one being set up slow down on each player's PC, measured on that PC, instead of the old CPU score."], ["2026-12-20", "perf", "With the updated UI visuals on, the blurred glass behind the panels takes less time to draw each frame."], ["2026-12-20", "perf", "The updated UI visuals cost less time each frame."], ["2026-12-20", "feat", "The lobby lists each player's rating and games before the name, with colour, faction and team after it."], ["2026-12-20", "feat", "With \"Updated UI visuals\" on, the lobby's buttons are glass and light up under the mouse."], ["2026-12-20", "feat", "With \"Updated UI visuals\" on, the lobby takes the new glass look."], ["2026-12-21", "fix", "Sorting a large local replay list stays responsive when some replay details are already cached."], ["2026-12-20", "feat", "The lobby is rearranged: the map sits beside the players, with chat, mods and options below them."], ["2026-12-20", "feat", "Co-op missions without a picture show their planet as a hologram in the faction's colours."], ["2026-12-20", "fix", "The Co-op page says \"not hosted\" again when a game starts while a mission's map downloads."], ["2026-12-20", "feat", "The Co-op page can start a mission alone and offline with the faction and difficulty you picked."], ["2026-12-20", "feat", "The Co-op page lets you pick Easy, Medium or Hard before hosting a mission."], ["2026-12-20", "feat", "The Co-op page lets you choose your faction before hosting and shows the fastest clears for a given number of players."], ["2026-12-20", "feat", "The launcher's changelog shows each changed unit as a card with its old and new values, coloured up or down."], ["2026-12-20", "feat", "While the game is stalled, a small box under the Diplomacy button now says it is catching up."], ["2026-12-20", "fix", "Text typed into the marker name box and other input boxes now grows with the UI scale."], ["2026-12-20", "feat", "In the remastered look, mission transmissions appear in a glass panel under the minimap, with an enlarge button."], ["2026-12-20", "fix", "The game no longer crashes after the connection to a game server is lost while you wait in its lobby."], ["2026-12-20", "feat", "A small spinner now shows in the middle of the screen while the game is stalled loading, so it no longer looks frozen."], ["2026-12-20", "fix", "Jumping to another point in a replay pauses the window for a moment less."], ["2026-12-20", "fix", "Jumping to another point in a replay freezes the window for less time."], ["2026-12-20", "feat", "The game menu now fades out when closed instead of disappearing at once."], ["2026-12-20", "perf", "The updated interface's panels and windows open more quickly."], ["2026-12-20", "feat", "In the updated interface, panel frames and other drawn pictures stay sharp at any size and take less time to draw."], ["2026-12-20", "feat", "In the updated interface, order buttons and other design pictures are drawn sharp at any interface size."], ["2026-12-20", "fix", "In the updated interface, the edge lines beside the economy and ping panels now start at the right height."], ["2026-12-20", "perf", "The remastered interface's glass panels take less GPU time each frame."], ["2026-12-19", "perf", "The remastered interface takes a little less CPU time each frame."], ["2026-12-19", "perf", "The remastered interface takes less CPU time each frame."], ["2026-12-19", "perf", "The remastered interface takes less GPU time on Direct3D 11."], ["2026-12-19", "perf", "The remastered interface takes far less GPU time each frame, and launcher icons are drawn sharp by the GPU."], ["2026-12-19", "fix", "An order button's tooltip no longer stays on screen after selecting units that can't use that order."], ["2026-12-19", "feat", "Lists in the launcher and the lobby now scroll smoothly instead of jumping a row at a time."], ["2026-12-19", "fix", "Hotkey labels on the order buttons and the build menu follow a changed key binding and the hotkey label option again."], ["2026-12-19", "fix", "In games on our servers you play under your own name, only the players who joined get armies, a kicked player can rejoin, and End Game and Exit to Windows work."], ["2026-12-19", "fix", "With Water Simulation off, the game now uses the original water shader from the start and starts faster on DirectX 11."], ["2026-12-19", "perf", "On Direct3D 12 the remastered interface costs much less frame time, and long map names no longer run under the FPS meter."], ["2026-12-19", "fix", "The score panel no longer fills the log with layout errors after hiding it in a replay, and the options open again after a match ended while they were open."], ["2026-12-19", "feat", "Games and replays started from the FAF client show FAF's own menus and no target priority panel unless you turn them on, and the updated interface look is now off by default."], ["2026-12-19", "fix", "A game on our servers starts when fewer players join than it has seats, as long as the minimum is met."]];
const LNBLD = [['2026.12.004', '2026-12-21', 'Today'], ['2026.12.003', '2026-12-20', 'Yesterday'], ['2026.12.002', '2026-12-19', '19 Dec']];
LN.cl = null; LN.clS = 0;
function lnChangelog(K, M) {
  const w = 1060, h = 800, x = 960 - w / 2, y = 540 - h / 2 + (M ? 12 : 4), LWc = 250, [ver, day, when] = LNBLD[LN.cl];
  let s = `<rect width="1920" height="1080" fill="#000" opacity=".55"/>` + btn('ln_clx', '', `<rect width="1920" height="1080" fill="transparent"/>`) + K.pop(x, y, w, h);
  s += K.title(x + 28, y + 44, 'What’s new in the engine', 22) + btn('ln_clx', 'Close (Esc)', `<rect x="${x + w - 52}" y="${y + 20}" width="32" height="32" fill="transparent"/>` + lic('x', x + w - 46, y + 26, 20, SUB, 2.4));
  // builds on the left
  let ly = y + 76; LNBLD.forEach(([v, d, t], i) => { const on = LN.cl === i, n0 = LNCL.filter(r => r[0] === d).length;
    s += btn('ln_clv' + i, '', K.row(x + 20, ly, LWc - 20, 54, on) + `<rect class="hov" x="${x + 20}" y="${ly}" width="${LWc - 20}" height="54" rx="8" fill="#fff"/>` + `<text x="${x + 36}" y="${ly + 24}" font-size="14" font-weight="600" fill="${on ? '#f4fbfc' : TXT}" style="font-family:Consolas, ui-monospace, monospace">${v}</text>` +
      txt(x + 36, ly + 43, `${t}  ·  ${n0} changes`, { s: 12.5, f: SUB }) + (i === 0 ? `<rect x="${x + LWc - 70}" y="${ly + 10}" width="44" height="18" rx="${M ? 3 : 9}" fill="#7fe08a" fill-opacity=".18" stroke="#7fe08a" stroke-opacity=".6"/>` + txt(x + LWc - 48, ly + 23, 'yours', { s: 11, w: 700, a: 'middle', f: '#9fe8a8' }) : '')); ly += 60; });
  s += txt(x + 20, ly + 18, 'Older builds: on GitHub', { s: 12.5, f: DIM });
  // the chosen build's notes, by kind
  const cx = x + LWc + 24, cw = x + w - 28 - cx, rows = LNCL.filter(r => r[0] === day), K3 = [['feat', 'New', 'star', '#7fe08a'], ['fix', 'Fixed', 'check', '#5fb8ff'], ['perf', 'Faster', 'chart', '#ffcf3a']];
  s += `<text x="${cx}" y="${y + 92}" font-size="20" font-weight="600" fill="#f4fbfc" style="font-family:Consolas, ui-monospace, monospace">${ver}</text>` + txt(cx + 150, y + 91, `${when}  ·  ${K3.map(([k, t]) => rows.filter(r => r[1] === k).length + ' ' + t.toLowerCase()).join('  ·  ')}`, { s: 13, f: SUB });
  const top = y + 112, bot = y + h - 84, cid = 'lncl' + (++uid); let yy = top + 14 - LN.clS, body = '';
  for (const [k, t, ic, c] of K3) { const rs = rows.filter(r => r[1] === k); if (!rs.length) continue;
    body += lic(ic, cx, yy + 4, 16, c, 2.4) + txt(cx + 24, yy + 18, `${t}  ·  ${rs.length}`, { s: 14, w: 700, f: c }); yy += 34;
    rs.forEach(r => { const ls = lnWrap(r[2], cw - 30, 14); body += `<circle cx="${cx + 7}" cy="${yy + 1}" r="2.6" fill="${c}"/>` + ls.map((l, j) => txt(cx + 22, yy + 6 + j * 21, l.replace(/&/g, '&amp;'), { s: 14, f: TXT })).join(''); yy += ls.length * 21 + 12; }); yy += 14; }
  LN.clMax = Math.max(0, yy + LN.clS - bot);
  s += `<clipPath id="${cid}"><rect x="${cx - 4}" y="${top}" width="${cw + 8}" height="${bot - top}"/></clipPath><g clip-path="url(#${cid})">${body}</g>`;
  if (LN.clMax > 0) { const th = (bot - top) * (bot - top) / (bot - top + LN.clMax), ty = top + (bot - top - th) * LN.clS / LN.clMax; s += `<rect x="${x + w - 18}" y="${top}" width="4" height="${bot - top}" rx="2" fill="#fff" fill-opacity=".08"/><rect x="${x + w - 18}" y="${n(ty)}" width="4" height="${n(th)}" rx="2" fill="${T.glow}" fill-opacity=".7"/>`; }
  // footer: the game's own changelog, and the build line for bug reports
  const fy = y + h - 62; s += M ? hair(x + 20, fy - 10, x + w - 20, fy - 10, .35) : `<path d="M${x + 20} ${fy - 9.5}H${x + w - 20}" stroke="#fff" stroke-opacity=".08"/>`;
  { const [a, aw] = K.chip('ln_clfa', x + 28, fy + 6, 'Game changes: FA 3841', false, { ic: 'news', w: mw('Game changes: FA 3841', 13.5, 700) }); s += a + K.chip('ln_clcopy', x + 36 + aw, fy + 6, 'Copy build line', false, { ic: 'link', w: mw('Copy build line', 13.5, 700), tip: 'Copies “scfa-re 2026.12.004 x64 6b48060” for a bug report' })[0]; }
  s += txt(x + w - 28, fy + 26, 'Each line is a change’s note for players', { s: 12.5, a: 'end', f: DIM });
  return s; }
addEventListener('wheel', e => { if (V.scr !== 'launcher' || LN.cl == null) return; e.preventDefault(); LN.clS = Math.max(0, Math.min(LN.clMax || 0, LN.clS + e.deltaY * .6)); render(); }, { passive: false });
// Words of the address: set, set<n> (category), host (the dialog), hosted (a lobby with joins and a notice), vt1 vt2 (Vault tabs), v<n> (chosen map)
{ const r = location.hash.slice(1).split('/'); const c = r.find(q => /^set\d?$/.test(q)); if (c) { LN.page = 'set'; LN.scat = +(c[3] ?? 0); }
  if (r.includes('results')) LN.st.spoil = false;
  if (r.includes('host')) LN.hostOpen = true; if (r.includes('hoststeam')) { LN.hostOpen = true; LN.hd.kind = 2; }
  const cl = r.find(q => /^cl\d$/.test(q)); if (cl) LN.cl = +cl[2]; const vt = r.find(q => /^vt\d$/.test(q)); if (vt) LN.vt = +vt[2]; const v = r.find(q => /^v\d$/.test(q)); if (v) LN.vsel = +v[1]; }
