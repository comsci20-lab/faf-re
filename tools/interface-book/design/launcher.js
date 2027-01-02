// ---- In-game launcher, in two looks (switched at the bottom): Metal (the lobby's window, glass, light tubes) and
// Modern (frameless, translucent over the background battle, rounded, one accent). Pages: Play > Custom games
// (cards or list, filters, hover card with the teams, the chosen game's seats), Play > Matchmaking, Chat,
// Leaderboards, Replays, Vault; menus: account (with the FAF server and the way to it), servers, notifications, sort, filters. Widths are measured from the real
// fonts, so underlines and pills fit their words. Names, games and numbers are made up; map previews are the stock
// maps' own; the mark is the repo's logo. The original side is today's launcher, captured signed out (2026-12-21).
const LN = { peek: new Set(), look: 'metal', page: 'custom', sel: 0, view: 'cards', hov: null, sort: 'kind', menu: null, fopen: false, mmq: 0, lbq: 0, rsel: 0, chan: 0, vt: 0, rt: 0, pos: {},
  f: { kind: 'all', fits: false, pw: false, full: true, friends: false, foes: false, sizes: new Set(), maps: new Set(), mods: new Set(), rr: 'any' } };
const MAPD = MAP_DATA, LNMAP = {}; // the game's own maps: name, km, players, words
for (const k of ['scmp_009', 'scmp_007', 'scmp_028', 'scmp_024', 'scmp_013', 'scmp_040', 'scmp_001', 'scmp_026', ...Object.keys(MAPD).filter(k => !k.startsWith('x1ca'))]) LNMAP[k] = [MAPD[k][0], MAPD[k][1]];
// name, country, rating, games, clan, relation, sim speed (#779), what they are doing
const LNPL = [['Draiget', 'DE', 1240, 812, '', '', '+0', 'Online'], ['Kazbek_77', 'RU', 1612, 2306, 'SNF', 'friend', '+0', 'In game · Seton’s Clutch · 12:40'], ['Sorvel', 'SE', 987, 141, '', '', '-1..+0', 'In lobby'],
  ['Tuskhorn', 'US', 1433, 960, '', 'foe', '-1..+0', 'Online'], ['Ivar Mak', 'PL', 1508, 1520, 'KZ', '', '+0', 'In lobby'], ['Petrichor', 'GB', 1120, 388, '', '', '-2..-1', 'Idle 12 min'],
  ['Lyle.N', 'FR', 1705, 3120, '', '', '?', 'Watching a replay'], ['greyhawk', 'NL', 1105, 74, '', 'friend', '+0', 'In lobby'], ['Quorra', 'CZ', 1388, 520, 'PWN', '', '+0', 'Online'],
  ['Nadir', 'RU', 1290, 1730, 'SNF', '', '+0', 'In game · The Ditch · 31:02'], ['Mireille', 'FR', 1822, 4410, 'AEO', '', '+0', 'Online'], ['tank_kid', 'US', 640, 35, '', '', '-1..+0', 'In lobby'],
  ['Brynja', 'SE', 1544, 980, '', 'foe', '+0', 'Online'], ['Okonkwo', 'GB', 1366, 701, 'KZ', '', '+0', 'In lobby'], ['Valk', 'DE', 1950, 5120, 'TOP', '', '+0', 'Online · moderator'], ['Ptero', 'PL', 1180, 260, '', '', '+0', 'Online']];
// more players, so the lists are as long as they really are
{ const A = ['Ash', 'Bor', 'Cald', 'Dra', 'Eri', 'Fen', 'Gor', 'Hel', 'Ist', 'Jor', 'Kel', 'Lum', 'Mor', 'Nev', 'Orr', 'Pell', 'Quin', 'Ryn', 'Sol', 'Tov'], B = ['ven', 'wick', 'dan', '_x', 'mar', '42', 'rik', 'ion', '_pl', 'gard'], C = ['DE', 'RU', 'US', 'FR', 'PL', 'GB', 'SE', 'NL', 'CZ']; for (let i = 0; i < 64; i++) LNPL.push([A[i % 20] + B[(i * 7 + 3) % 10], C[(i * 5) % 9], 700 + (i * 317) % 1300, 40 + (i * 911) % 3900, i % 7 ? '' : 'KZ', '', i % 5 ? '+0' : '-1..+0', ['Online', 'In lobby', 'In game · Open Palms · 08:14', 'Idle 5 min', 'Watching a replay'][i % 5]]); }
const ME = 0, MYR = LNPL[ME][2];
// k, title, map, host, teams (player numbers, null = open seat), rating range, featured mod, password, server, minutes open, FFA, observers
const LNG = [
  { k: 'server', t: '2v2 on our server, all welcome', m: 'scmp_009', h: 0, teams: [[0, 1], [2, null]], r: [800, null], mod: 'FAF', srv: { id: 'ru-1', city: 'Moscow', cc: 'RU', ping: 38, load: '3 of 12 games' }, open: 3, obs: ['greyhawk'] },
  { k: 'server', t: 'Prediction test 1v1', m: 'scmp_013', h: 1, teams: [[1], [null]], r: null, mod: 'FAF Develop', srv: { id: 'eu-1', city: 'Frankfurt', cc: 'DE', ping: 61, load: '1 of 8 games' }, open: 1, obs: [] },
  { k: 'p2p', t: '4v4 Seton’s, 1200+ please', m: 'scmp_009', h: 14, teams: [[14, 4, 9, null], [10, 8, 13, null]], r: [1200, null], mod: 'FAF', open: 4, obs: ['Ptero', 'Quorra'] },
  { k: 'p2p', t: 'Crossfire 3v3, new players welcome', m: 'scmp_024', h: 2, teams: [[2, 11, null], [15, 5, null]], r: [null, 1000], mod: 'FAF', open: 7, obs: [] },
  { k: 'p2p', t: 'Hanna Oasis FFA', m: 'scmp_028', h: 3, teams: [[3, 4, 5, 6, 7, null, null, null]], ffa: 1, r: null, mod: 'FAF', open: 22, obs: [] },
  { k: 'p2p', t: 'Open Palms 3v3 clan practice', m: 'scmp_007', h: 4, teams: [[4, 13, null], [null, null, null]], r: [1400, null], mod: 'FAF', pw: 1, open: 3, obs: [] },
  { k: 'p2p', t: 'The Ditch 1v1, ladder warm-up', m: 'scmp_040', h: 5, teams: [[5], [null]], r: [1000, 1600], mod: 'FAF', open: 1, obs: [] },
  { k: 'p2p', t: 'Burial Mounds co-op vs AI', m: 'scmp_001', h: 6, teams: [[6, 7, null, null]], coop: 1, r: null, mod: 'Nomads', open: 9, obs: [] },
  { k: 'p2p', t: 'Vya-3 2v2, no rush 10', m: 'scmp_026', h: 7, teams: [[7, 12], [1, null]], r: null, mod: 'FAF', open: 12, obs: ['Nadir'] },
  { k: 'p2p', t: 'Winter Duel 1v1 rematch', m: 'scmp_013', h: 12, teams: [[12], [3]], r: null, mod: 'FAF', open: 2, obs: [] }];
{ const M9 = ['scmp_015', 'scmp_022', 'scmp_019', 'scmp_008', 'scmp_031', 'scmp_012', 'scmp_033', 'scmp_020', 'x1mp_006', 'scmp_027', 'scmp_039', 'scmp_014', 'x1mp_008', 'scmp_006', 'x1mp_002', 'scmp_035', 'scmp_032', 'x1mp_005'], TT = ['all welcome', 'no rush 5', '1000+', 'chill', 'fast game', 'rematch', 'clan only', 'learning', 'full share'];
  M9.forEach((m, i) => { const h = 16 + i * 3, half = MAPD[m][2] / 2, tm = k => Array.from({ length: Math.ceil(half) }, (_, j) => (i * 3 + j * 2 + k) % 5 < 3 || (!k && !j) ? 16 + (i * 3 + j * 2 + k) % 64 : null); const a = tm(0); a[0] = h; LNG.push({ k: i % 6 === 5 ? 'server' : 'p2p', t: `${MAPD[m][0]} ${half}v${half}, ${TT[i % 9]}`, m, h, teams: [a, tm(1).map(p => p === h ? null : p)], r: i % 4 === 1 ? [1000, null] : null, mod: 'FAF', open: 3 + i * 2, obs: [], pw: i % 9 === 6 ? 1 : 0, ...(i % 6 === 5 ? { srv: { id: 'eu-1', city: 'Frankfurt', cc: 'DE', ping: 61, load: '2 of 8 games' } } : {}) }); }); }
// Lucide-style strokes on a 24 box
const LCI = { play: '<circle cx="12" cy="12" r="10"/><path d="M10 8l6 4-6 4z"/>', chat: '<path d="M21 15a2 2 0 0 1-2 2H7l-4 4V5a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2z"/>', chart: '<path d="M12 20V10M18 20V4M6 20v-4"/>',
  replay: '<path d="M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8"/><path d="M3 3v5h5M12 7v5l4 2"/>', vault: '<path d="M4 20h16a2 2 0 0 0 2-2V8a2 2 0 0 0-2-2h-7.9a2 2 0 0 1-1.7-.9l-.8-1.2A2 2 0 0 0 7.9 3H4a2 2 0 0 0-2 2v13a2 2 0 0 0 2 2z"/>',
  units: '<path d="M21 8a2 2 0 0 0-1-1.7l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.7l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16z"/><path d="M3.3 7L12 12l8.7-5M12 22V12"/>',
  book: '<path d="M4 19.500A2.500 2.500 0 0 1 6.500 17H20V2H6.500A2.500 2.500 0 0 0 4 4.500z"/><path d="M4 19.500A2.500 2.500 0 0 0 6.500 22H20v-5"/>', bug: '<rect x="7" y="8" width="10" height="12" rx="5"/><path d="M9 8a3 3 0 0 1 6 0M12 12v8M7 12H3M17 12h4M7 16H4M17 16h3M8 9 5 6M16 9l3-3"/>',
  bell: '<path d="M6 8a6 6 0 0 1 12 0c0 7 3 9 3 9H3s3-2 3-9M10.3 21a1.9 1.9 0 0 0 3.4 0"/>', news: '<path d="M4 4h16v16H4z"/><path d="M8 8h8M8 12h8M8 16h5"/>',
  gear: '<path d="M12.2 2h-.4a2 2 0 0 0-2 2v.2a2 2 0 0 1-1 1.7l-.4.3a2 2 0 0 1-2 0l-.2-.1a2 2 0 0 0-2.7.7l-.2.4a2 2 0 0 0 .7 2.7l.2.1a2 2 0 0 1 1 1.7v.5a2 2 0 0 1-1 1.7l-.2.1a2 2 0 0 0-.7 2.7l.2.4a2 2 0 0 0 2.7.7l.2-.1a2 2 0 0 1 2 0l.4.3a2 2 0 0 1 1 1.7v.2a2 2 0 0 0 2 2h.4a2 2 0 0 0 2-2v-.2a2 2 0 0 1 1-1.7l.4-.3a2 2 0 0 1 2 0l.2.1a2 2 0 0 0 2.7-.7l.2-.4a2 2 0 0 0-.7-2.7l-.2-.1a2 2 0 0 1-1-1.7v-.5a2 2 0 0 1 1-1.7l.2-.1a2 2 0 0 0 .7-2.7l-.2-.4a2 2 0 0 0-2.7-.7l-.2.1a2 2 0 0 1-2 0l-.4-.3a2 2 0 0 1-1-1.7V4a2 2 0 0 0-2-2z"/><circle cx="12" cy="12" r="3"/>',
  power: '<path d="M12 2v10"/><path d="M18.4 6.6a9 9 0 1 1-12.8 0"/>', search: '<circle cx="11" cy="11" r="7"/><path d="m21 21-4.3-4.3"/>', lock: '<rect x="4" y="11" width="16" height="10" rx="2"/><path d="M8 11V7a4 4 0 0 1 8 0v4"/>',
  users: '<path d="M16 21v-2a4 4 0 0 0-4-4H6a4 4 0 0 0-4 4v2"/><circle cx="9" cy="7" r="4"/><path d="M22 21v-2a4 4 0 0 0-3-3.9M16 3.1a4 4 0 0 1 0 7.8"/>',
  server: '<rect x="3" y="3" width="18" height="7" rx="2"/><rect x="3" y="14" width="18" height="7" rx="2"/><path d="M7 6.5h.01M7 17.5h.01"/>', net: '<circle cx="5" cy="12" r="2.5"/><circle cx="19" cy="5" r="2.5"/><circle cx="19" cy="19" r="2.5"/><path d="M7.3 11 16.7 6M7.3 13l9.4 5"/>',
  plus: '<path d="M12 5v14M5 12h14"/>', grid: '<rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/>',
  list: '<path d="M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01"/>', filter: '<path d="M22 3H2l8 9.5V19l4 2v-8.5z"/>', sort: '<path d="m3 16 4 4 4-4M7 20V4M21 8l-4-4-4 4M17 4v16"/>',
  chev: '<path d="m6 9 6 6 6-6"/>', x: '<path d="M18 6 6 18M6 6l12 12"/>', check: '<path d="M20 6 9 17l-5-5"/>', clock: '<circle cx="12" cy="12" r="10"/><path d="M12 6v6l4 2"/>',
  trophy: '<path d="M6 9H4.5a2.5 2.5 0 0 1 0-5H6M18 9h1.5a2.5 2.5 0 0 0 0-5H18M4 22h16M10 14.7V17c0 .6-.5 1-1 1.2C7.9 18.8 7 20.2 7 22M14 14.7V17c0 .6.5 1 1 1.2 1.1.6 2 2 2 3.8M18 2H6v7a6 6 0 0 0 12 0z"/>',
  eye: '<path d="M2 12s3-7 10-7 10 7 10 7-3 7-10 7S2 12 2 12z"/><circle cx="12" cy="12" r="3"/>', download: '<path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4M7 10l5 5 5-5M12 15V3"/>',
  star: '<path d="m12 2 3.1 6.3 6.9 1-5 4.9 1.2 6.8L12 17.8 5.8 21l1.2-6.8-5-4.9 6.9-1z"/>', link: '<path d="M10 13a5 5 0 0 0 7.5.5l3-3a5 5 0 0 0-7-7l-1.7 1.7M14 11a5 5 0 0 0-7.5-.5l-3 3a5 5 0 0 0 7 7l1.7-1.7"/>',
  user: '<circle cx="12" cy="8" r="4"/><path d="M4 21v-1a6 6 0 0 1 6-6h4a6 6 0 0 1 6 6v1"/>', logout: '<path d="M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4M16 17l5-5-5-5M21 12H9"/>',
  refresh: '<path d="M3 12a9 9 0 0 1 9-9 9.75 9.75 0 0 1 6.74 2.74L21 8" /><path d="M21 3v5h-5" /><path d="M21 12a9 9 0 0 1-9 9 9.75 9.75 0 0 1-6.74-2.74L3 16" /><path d="M8 16H3v5" />',
  globe: '<circle cx="12" cy="12" r="10"/><path d="M2 12h20M12 2a15 15 0 0 1 4 10 15 15 0 0 1-4 10 15 15 0 0 1-4-10 15 15 0 0 1 4-10z"/>',
  cpu: '<rect x="5" y="5" width="14" height="14" rx="2"/><rect x="9" y="9" width="6" height="6"/><path d="M9 2v3M15 2v3M9 19v3M15 19v3M2 9h3M2 15h3M19 9h3M19 15h3"/>', send: '<path d="m22 2-7 20-4-9-9-4z"/><path d="M22 2 11 13"/>',
  hash: '<path d="M4 9h16M4 15h16M10 3 8 21M16 3l-2 18"/>', shield: '<path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/>', calendar: '<rect x="3" y="4" width="18" height="18" rx="2"/><path d="M16 2v4M8 2v4M3 10h18"/>', timer: '<path d="M10 2h4M12 14l3-3"/><circle cx="12" cy="14" r="8"/>',
  blocks: '<rect x="14" y="3" width="7" height="7" rx="1"/><path d="M10 21V8a1 1 0 0 0-1-1H4a1 1 0 0 0-1 1v12a1 1 0 0 0 1 1h12a1 1 0 0 0 1-1v-5a1 1 0 0 0-1-1H3"/>', tag: '<path d="M12.6 2.6A2 2 0 0 0 11.2 2H4a2 2 0 0 0-2 2v7.2a2 2 0 0 0 .6 1.4l8.7 8.7a2.4 2.4 0 0 0 3.4 0l6.6-6.6a2.4 2.4 0 0 0 0-3.4z"/><circle cx="7.5" cy="7.5" r="1"/>', next: '<path d="M9 6l6 6-6 6"/>', eyeoff: '<path d="M9.9 4.2A10 10 0 0 1 12 4c7 0 10 8 10 8a13 13 0 0 1-1.7 2.7M6.6 6.6A13 13 0 0 0 2 12s3 8 10 8a10 10 0 0 0 5.4-1.6"/><path d="M14.1 14.1a3 3 0 1 1-4.2-4.2M2 2l20 20"/>', crown: '<path d="m2 18 3-11 5 5 2-7 2 7 5-5 3 11z"/>', swap: '<path d="M16 3h5v5M4 20 21 3M21 16v5h-5M15 15l6 6M4 4l5 5"/>' };
const lic = (k, x, y, s, c, w = 2) => `<g transform="translate(${n(x)} ${n(y)}) scale(${n(s / 24)})" fill="none" stroke="${c}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round">${LCI[k]}</g>`;
// widths from the page's own fonts, so underlines and pills fit their words
const LNCTX = document.createElement('canvas').getContext('2d');
function mw(t, s, w = 500, ttl = 0, l = 0) { t = String(t); LNCTX.font = `${w} ${s}px ${ttl ? 'Zeroes, "Exo 2"' : '"Exo 2"'}`; return LNCTX.measureText(t).width + l * Math.max(0, t.length - 1); }
const fitW = (t, px, s, w = 500) => { if (mw(t, s, w) <= px) return t; let k = t.length; while (k > 1 && mw(t.slice(0, k) + '…', s, w) > px) k--; return t.slice(0, k) + '…'; };
document.fonts && document.fonts.ready.then(() => { if (typeof V !== 'undefined' && V.scr === 'launcher') render(); });
const TXT = '#e9f1f3', SUB = '#b3c2c6', DIM = '#8fa0a5'; // text tiers, readable over glass in every faction
const simC = v => v === '?' ? DIM : v === '+0' ? '#8fe06a' : /^-[2-9]|\.\.-/.test(v) ? '#ff5a4a' : '#ffc04a';
const roleOf = p => p === ME ? 'you' : LNPL[p][5] || 'player';
const gSeats = g => g.teams.flat(), gFilled = g => gSeats(g).filter(p => p != null);
const gFits = g => !g.r || ((g.r[0] == null || MYR >= g.r[0]) && (g.r[1] == null || MYR <= g.r[1]));
const gRate = g => !g.r ? 'Any rating' : g.r[1] == null ? g.r[0] + '+' : g.r[0] == null ? 'under ' + g.r[1] : g.r[0] + '–' + g.r[1];
const gSize = g => g.sv ? 'Survival' : g.ffa ? 'FFA' : g.coop ? 'Co-op' : g.teams.map(t => t.length).join('v');
const gFull = g => gFilled(g).length === gSeats(g).length;
const gRel = (g, r) => gFilled(g).filter(p => LNPL[p][5] === r);
const LNRR = { any: [0, 2500, 'Any'], low: [0, 1000, 'Under 1000'], mid: [1000, 1500, '1000–1500'], high: [1500, 2500, '1500+'] };
function lnList() {
  const f = LN.f, [a, b] = LNRR[f.rr];
  let v = LNG.map((g, i) => [g, i]).filter(([g]) => (!LN.paused || g.k === 'server') && (f.kind === 'all' || g.k === f.kind) && (!f.fits || gFits(g)) && (!f.pw || !g.pw) && (!f.full || !gFull(g)) && (!f.friends || gRel(g, 'friend').length) && (!f.foes || !gRel(g, 'foe').length)
    && (!f.sizes.size || f.sizes.has(g.ffa ? 'FFA' : g.coop ? 'Co-op' : g.teams[0].length + 'v' + g.teams[0].length)) && (!f.maps.size || f.maps.has(LNMAP[g.m][1])) && (!f.mods.size || f.mods.has(g.mod))
    && (!g.r || ((g.r[1] ?? 9999) >= a && (g.r[0] ?? 0) <= b)));
  const key = { kind: ([g, i]) => (g.k === 'server' ? 0 : 100) + i, new: ([g]) => g.open, players: ([g]) => -gFilled(g).length, seats: ([g]) => gSeats(g).length - gFilled(g).length, rating: ([g]) => -(g.r ? g.r[0] ?? 0 : -1), size: ([g]) => -LNMAP[g.m][1] }[LN.sort];
  return v.sort((x, y) => key(x) - key(y));
}
function lnActive() { // the filters that hide something, as chips
  const f = LN.f, a = [];
  if (f.rr !== 'any') a.push(['rr', 'Rating ' + LNRR[f.rr][2]]); if (f.fits) a.push(['fits', 'My rating fits']);
  for (const s of f.sizes) a.push(['sz_' + s, s]); for (const m of f.maps) a.push(['mp_' + m, m + ' km']); for (const m of f.mods) a.push(['md_' + m, m]);
  if (f.pw) a.push(['pw', 'No private']); if (f.full) a.push(['full', 'Hide full']); if (f.friends) a.push(['friends', 'With friends']); if (f.foes) a.push(['foes', 'No foes']);
  return a;
}

// ---- the two looks' parts ----
function lnKit(M) {
  const A = T.glow;
  return M ? {
    bg: () => lnBattle(true),
    panel: (x, y, w, h, on, full) => { const d = box(x, y, w, h, 9); return `<path class="rim" d="${d}" fill="#04080a" fill-opacity="${full ? .52 : .7}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .78 : full ? .18 : .32}"/>` + (on ? wash(d, 8, .14) + tube(d, 1, .35) : ''); },
    big: (x, y, w, h) => { const d = box(x, y, w, h, 12); return `<path d="${d}" fill="#04080a" fill-opacity=".7" stroke="${T.dim}" stroke-opacity=".62"/>`; },
    back: (x, y, w, h) => `<path d="${box(x, y, w, h, 9)}" fill="#04080a" fill-opacity=".56"/>`,
    pop: (x, y, w, h) => { const d = box(x, y, w, h, 10); return `<path d="${d}" fill="#000" opacity=".55" filter="url(#sh)"/><path d="${d}" fill="#060b0e"/>` + tube(d, 1, .35); },
    chip: (id, x, y, t, on, o = {}) => { const w = (o.w ?? mw(t, 13.5, 700)) + 26 + (o.ic ? 20 : 0) + (o.x ? 18 : 0), tx = x + 13 + (o.ic ? 20 : 0);
      return [btn(id, o.tip ?? '', `<path class="rim" d="${box(x, y, w, 30, 6)}" fill="${on ? A : '#04080a'}" fill-opacity="${on ? .85 : o.flat ? 0 : .74}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? 1 : o.flat ? 0 : .62}"/>` + (o.ic ? lic(o.ic, x + 11, y + 7, 16, on ? '#04090b' : SUB) : '') + txt(tx, y + 20, t, { s: 13.5, w: 700, f: on ? '#04090b' : TXT }) + (o.x ? lic('x', x + w - 26, y + 9, 12, on ? '#04090b' : SUB, 2.6) : '')), w]; },
    field: (x, y, w, h, focus) => `<path d="${box(x, y, w, h, 6)}" fill="#04080a" fill-opacity=".8" stroke="${focus ? T.core : T.dim}" stroke-opacity="${focus ? .78 : .62}"/>` + (focus ? wash(box(x, y, w, h, 6), 8, .14) : ''),
    go: (id, x, y, w, h, t, dis) => dis ? `<path d="${box(x, y, w, h, 9)}" fill="#04080a" fill-opacity=".62" stroke="${T.dim}" stroke-opacity=".32"/>` + txt(x + w / 2, y + h / 2 + 7, t, { s: 19, t: 1, w: 400, a: 'middle', f: DIM }) : hbtn(id, x, y, w, h, t, { s: h < 44 ? 17 : 20, in: 6, c: 9, f: '#f6f07c' }),
    sec: (x, y, w, h) => `<path d="${box(x, y, w, h, 6)}" fill="#04080a" fill-opacity=".74" stroke="${T.dim}" stroke-opacity=".62"/>`,
    but: (id, x, y, w, h, t, dis) => { const d = box(x, y, w, h, 7), b = `<path class="rim" d="${d}" fill="#04080a" fill-opacity="${dis ? .5 : .74}" stroke="${T.dim}" stroke-opacity="${dis ? .32 : .62}"/><path class="lit" d="${d}" fill="${A}"/>` + txt(x + w / 2, y + h / 2 + 5.5, t, { s: 15.5, w: 700, a: 'middle', f: dis ? DIM : TXT }); return dis ? b : btn(id, '', b); },
    row: (x, y, w, h, on) => `<path class="rim" d="${box(x, y, w, h, 5)}" fill="${on ? A : '#04080a'}" fill-opacity="${on ? .16 : .5}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .9 : .3}"/>`,
    title: (x, y, t, s, o = {}) => txt(x, y, t, { s, t: 1, w: 400, f: '#f4fbfc', ...o }),
    head: (x, y, t, a = 'start') => txt(x, y, t.toUpperCase(), { s: 12, t: 1, w: 400, l: 1, a, f: A }),
    ul: (x, y, w) => tube(`M${n(x)} ${y}H${n(x + w)}`, 1.4, 1),
    tabT: (x, y, t, on, id) => txt(x, y, t.toUpperCase(), { s: 15, t: 1, w: 400, l: 1, f: on ? T.core : '#c3ced1', id }), tabW: t => mw(t.toUpperCase(), 15, 400, 1, 1),
    navC: on => on ? T.core : '#d5dee0',
  } : {
    bg: () => lnBattle(false),
    back: (x, y, w, h) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="12" fill="#0a1015" fill-opacity=".56"/>`,
    but: (id, x, y, w, h, t, dis) => { const b = `<rect class="rim" x="${x}" y="${y}" width="${w}" height="${h}" rx="10" fill="#20262a" fill-opacity="${dis ? .5 : .84}" stroke="#fff" stroke-opacity="${dis ? .05 : .12}"/><rect class="lit" x="${x}" y="${y}" width="${w}" height="${h}" rx="10" fill="#fff"/>` + txt(x + w / 2, y + h / 2 + 5.5, t, { s: 15.5, w: 700, a: 'middle', f: dis ? DIM : TXT }); return dis ? b : btn(id, '', b); },
    panel: (x, y, w, h, on, full) => `<rect class="rim" x="${x}" y="${y}" width="${w}" height="${h}" rx="12" fill="#0a1015" fill-opacity="${full ? .6 : .84}" stroke="${on ? A : '#ffffff'}" stroke-opacity="${on ? .95 : full ? .05 : .09}" stroke-width="${on ? 2 : 1}"/>` + (on ? `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="12" fill="${A}" opacity=".07"/>` : ''),
    big: (x, y, w, h) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="14" fill="#091015" fill-opacity=".88" stroke="#ffffff" stroke-opacity=".08"/>`,
    pop: (x, y, w, h) => `<rect x="${x}" y="${y + 6}" width="${w}" height="${h}" rx="14" fill="#000" opacity=".45" filter="url(#bl4)"/><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="14" fill="#0c1318" fill-opacity=".98" stroke="#fff" stroke-opacity=".12"/>`,
    chip: (id, x, y, t, on, o = {}) => { const w = (o.w ?? mw(t, 13.5, 600)) + 30 + (o.ic ? 20 : 0) + (o.x ? 18 : 0), tx = x + 15 + (o.ic ? 20 : 0);
      return [btn(id, o.tip ?? '', `<rect class="rim" x="${x}" y="${y}" width="${w}" height="30" rx="15" fill="${on ? A : '#20262a'}" fill-opacity="${on ? .95 : o.flat ? 0 : .72}" stroke="#ffffff" stroke-opacity="${on || o.flat ? 0 : .12}"/><rect class="lit" x="${x}" y="${y}" width="${w}" height="30" rx="15" fill="#fff"/>` + (o.ic ? lic(o.ic, x + 13, y + 7, 16, on ? '#061014' : SUB) : '') + txt(tx, y + 20, t, { s: 13.5, w: 600, f: on ? '#061014' : TXT }) + (o.x ? lic('x', x + w - 26, y + 9, 12, on ? '#061014' : SUB, 2.6) : '')), w]; },
    field: (x, y, w, h, focus) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${h / 2}" fill="#1e2328" fill-opacity=".72" stroke="${focus ? A : '#fff'}" stroke-opacity="${focus ? 1 : .12}" stroke-width="${focus ? 2 : 1}"/>`,
    go: (id, x, y, w, h, t, dis) => dis ? `<g><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="10" fill="#fff" fill-opacity=".08"/>` + txt(x + w / 2, y + h / 2 + 6.5, t, { s: 17, w: 700, a: 'middle', f: DIM }) + '</g>'
      : btn(id, '', `<rect class="rim" x="${x}" y="${y}" width="${w}" height="${h}" rx="10" fill="${A === F.uef.glow ? '#6cb4c2' : A}"/><rect class="lit" x="${x}" y="${y}" width="${w}" height="${h}" rx="10" fill="#fff"/>` + txt(x + w / 2, y + h / 2 + 6.5, t, { s: 17, w: 700, a: 'middle', f: '#061014' })),
    sec: (x, y, w, h) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${h / 2}" fill="#20262a" fill-opacity=".72" stroke="#fff" stroke-opacity=".1"/>`,
    row: (x, y, w, h, on) => `<rect class="rim" x="${x}" y="${y}" width="${w}" height="${h}" rx="8" fill="${on ? A : '#fff'}" fill-opacity="${on ? .14 : .035}" stroke="${on ? A : '#fff'}" stroke-opacity="${on ? .8 : 0}"/>`,
    title: (x, y, t, s, o = {}) => txt(x, y, t, { s: s * .9, w: 700, f: '#f4fbfc', ...o }),
    head: (x, y, t, a = 'start') => txt(x, y, t, { s: 12.5, w: 700, a, f: SUB, l: .4 }),
    ul: (x, y, w) => `<rect x="${n(x)}" y="${y - 1.5}" width="${n(w)}" height="3" rx="1.5" fill="${A}"/>`,
    tabT: (x, y, t, on, id) => txt(x, y, t, { s: 15, w: 600, f: on ? '#f4fbfc' : '#c3ced1', id }), tabW: t => mw(t, 15, 600),
    navC: on => on ? A : '#d5dee0',
  };
}

// what lies behind the pages: the battle, only softened a little, with a dark strip under the bar and the tabs for their words.
// Metal: inside the window; the cut corners outside it stay dark. Modern: the whole screen.
function lnBattle(M) {
  const id = 'lnb' + (++uid), W = 1920 - 2 * WM, H = 1080 - 2 * WM, d = M ? notched(WM, WM, W, H, 23, 300, 7) : 'M0 0H1920V1080H0Z';
  return `<filter id="${id}f" x="0" y="0" width="1" height="1"><feGaussianBlur stdDeviation="3" edgeMode="duplicate"/></filter><rect width="1920" height="1080" fill="#030608"/><clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})"><image href="${IMG.world}" width="1920" height="1080" preserveAspectRatio="xMidYMid slice" filter="url(#${id}f)"/><rect width="1920" height="1080" fill="#03060a" opacity=".14"/>` +
    (M ? `<rect width="1920" height="100" fill="#04080a" opacity=".62"/><rect y="100" width="1920" height="52" fill="#04080a" opacity=".42"/><rect y="1034" width="1920" height="46" fill="#04080a" opacity=".62"/></g>` + holoWin(WM, WM, W, H, 300, true, true) : `<rect y="84" width="1920" height="56" fill="#04080a" opacity=".42"/></g>`);
}
// Watch the battle: the launcher steps aside until a click or Esc
const lnWatching = () => `<image href="${IMG.world}" width="1920" height="1080" preserveAspectRatio="xMidYMid slice"/>` + btn('ln_unwatch', 'Click or Esc: back to the launcher', '<rect width="1920" height="1080" fill="transparent"/>');

// ---- the screen ----
function launcher() {
  if (LN.watch) { sbClear(); return lnWatching(); }
  const M = LN.look === 'metal', K = lnKit(M); LN.K = K; LN.M = M; LN.pos = {};
  const L = M ? WM + 48 : 40, R = 1920 - L, ty = M ? WM + 14 : 0, ay0 = M ? WM + 112 : 104, ay1 = M ? 1036 - WM : 1026;
  let s = K.bg() + lnTop(K, M, L, R, ty);
  const P = { custom: lnCustom, mm: lnMM, chat: lnChat, lb: lnBoards, rp: lnReplays, vault: lnVault, set: lnSettings, tr: lnTraining, camp: lnCamp, lan: lnLan, units: lnUnits }[LN.page];
  s += P(K, M, L, R, ay0, ay1);
  s += lnStatus(K, M, L, R);
  if (LN.menu || LN.fopen || LN.hostOpen || LN.cl != null) sbClear();
  if (LN.menu || LN.fopen) s += btn('ln_close', '', `<rect width="1920" height="1080" fill="transparent"/>`);
  if (LN.fopen) s += lnFilters(K, M); if (LN.menu === 'sort') s += lnSortMenu(K); if (LN.menu === 'acct') s += lnAcct(K, R, ty); if (LN.menu === 'srv') s += lnServers(K); if (LN.menu === 'bell') s += lnBell(K, R, ty);
  if (LN.lobby) s += lnToastDraw(K, M, R, ay0);
  if (LN.hostOpen) s += lnHostDlg(K, M);
  if (LN.cl != null) s += lnChangelog(K, M);
  return s + `<g id="lnpop" pointer-events="none">${LN.hov != null ? lnPop(LN.hov) : ''}</g>`;
}

// top bar: the repo's mark and the name, six sections, notices, news, settings, the account, exit
function lnTop(K, M, L, R, ty) {
  let s = M ? '' : `<rect width="1920" height="84" fill="#05080b" fill-opacity=".82"/><path d="M0 84.5H1920" stroke="#fff" stroke-opacity=".09"/>`;
  const cy = ty + 42;
  s += `<image href="${IMG.repo_logo}" x="${L}" y="${cy - 26}" width="52" height="52"/>`;
  if (LN.lobby) s += lnDock(K, M, L + 64, cy, M ? 430 : 470); else s += (M ? txt(L + 64, cy - 4, 'FORGED ALLIANCE', { s: 19, t: 1, w: 400, l: 3, f: '#f4fbfc' }) : txt(L + 64, cy - 4, 'FORGED ALLIANCE', { s: 17, w: 700, l: 3.5, f: '#f4fbfc' })) + txt(L + 64, cy + 18, 'Reconstructed Engine  ·  3841', { s: 13.5, w: 600, f: SUB });
  const nav = [['custom', 'play', 'Play'], ['chat', 'chat', 'Chat'], ['lb', 'chart', 'Leaderboards'], ['rp', 'replay', 'Replays'], ['vault', 'vault', 'Vault'], ['units', 'units', 'Units']];
  const ws = nav.map(([, , t]) => 30 + mw(t, 15.5, 600) + 32), tot = ws.reduce((a, v) => a + v, 0);
  const nm = 'Draiget', sub = LN.paused ? 'Not connected' : '', nw = Math.max(mw(nm, 16, 700), mw(sub, 12.5, 600)), rx0 = R - 58 - nw - 100;
  let x = Math.min(960 - tot / 2 + (M ? 0 : 30), rx0 - 6 * 46 - 3 * 15 - 14 - tot); // centred, or further left when the icons need the room
  const cur = ['mm', 'camp', 'tr', 'lan'].includes(LN.page) ? 'custom' : LN.page;
  nav.forEach(([p, ic, t], i) => { const on = p === cur, c = K.navC(on);
    s += btn('ln_nav_' + p, t, `<rect x="${x}" y="${cy - 26}" width="${ws[i]}" height="52" fill="transparent"/>` + lic(ic, x + 16, cy - 11, 22, c) + txt(x + 46, cy + 6, t, { s: 15.5, w: 600, f: c }));
    if (on) s += K.ul(x + 12, M ? cy + 25 : 82.5, ws[i] - 24); x += ws[i]; });
  // right side, from the edge inward
  let rx = R; s += btn('ln_quit', 'Quit to desktop', `<rect x="${rx - 34}" y="${cy - 18}" width="36" height="36" fill="transparent"/>` + lic('power', rx - 30, cy - 11, 22, '#d5dee0')); rx -= 58;
  s += btn('ln_acct', 'Account: your FAF profile, the server and the way to it, game profiles, sign out', `<rect x="${rx - nw - 74}" y="${cy - 24}" width="${nw + 76}" height="48" rx="8" fill="${LN.menu === 'acct' ? '#fff' : 'transparent'}" fill-opacity=".06"/>` +
    `<circle cx="${rx - 22}" cy="${cy}" r="20" fill="${M ? '#04080a' : T.glow}" fill-opacity="${M ? .85 : .22}" stroke="${T.glow}" stroke-width="1.6"/>` + txt(rx - 22, cy + 7, 'D', { s: 18, w: 700, a: 'middle', f: '#f4fbfc' }) +
    txt(rx - 52, cy + (sub ? -3 : 6), nm, { s: 16, w: 700, a: 'end', f: '#f4fbfc' }) + (sub ? txt(rx - 52, cy + 16, sub, { s: 12.5, w: 600, a: 'end', f: '#ffd98a' }) : '') + lic('chev', rx - 70 - nw, cy - 6, 12, SUB, 2.4));
  rx -= nw + 100;
  // from the account inward, in groups parted by thin lines: settings | report, changelog, news, notifications | the battle
  const IX = {}, part = () => { s += `<path d="M${n(rx - 5) + .5} ${cy - 13}V${cy + 13}" stroke="${M ? T.glow : '#fff'}" stroke-opacity="${M ? .3 : .14}"/>`; rx -= 15; }; part();
  [['gear', 'Settings', 'ln_set'], 0, ['bug', 'Report a bug: sends the logs and the last crashes (not in this mock-up)', 'ln_bug'], ['book', 'Changelog: what’s new in 2026.12.004', 'ln_book'], ['news', 'News: FAF’s news page (not in this mock-up)', 'ln_news'], ['bell', `Notifications: ${LN.bellN} new`, 'ln_bell'], 0, ['eye', 'Watch the battle: the launcher steps aside until a click or Esc', 'ln_eye']].forEach(q => { if (!q) return part(); const [k, tip, id] = q; IX[k] = rx;
    s += btn(id, tip, `<rect x="${rx - 40}" y="${cy - 20}" width="40" height="40" rx="8" fill="${(id === 'ln_bell' && LN.menu === 'bell') || (id === 'ln_set' && LN.page === 'set') ? '#fff' : 'transparent'}" fill-opacity=".08"/>` + lic(k, rx - 31, cy - 11, 22, '#d5dee0')); rx -= 46; });
  s += `<circle cx="${n(IX.bell - 12)}" cy="${cy - 10}" r="8" fill="#ff5a4a" stroke="#05080b" stroke-width="2"/>` + txt(IX.bell - 12, cy - 6, String(LN.bellN), { s: 10.5, w: 700, a: 'middle', f: '#fff' }) + `<g>${title('New in 2026.12.004')}<circle cx="${n(IX.book - 11)}" cy="${cy - 11}" r="4" fill="${T.glow}"/></g>`;
  if (M) s += hair(L - 10, ty + 82, R + 10, ty + 82, .5);
  return s;
}

// status line: build, FAF's lobby, our master server and game server, a download; the look switch in the middle
function lnStatus(K, M, L, R) {
  // Metal: three glass tabs grow out of the frame's bottom edge (its light runs along their tops) and the frame's middle step
  // is the download's progress; Modern: the same groups flat in the bar, split by hairlines, progress along the bar's top edge
  const B = 1080 - WM, y = M ? B - 22 : 1060, top = B - 39, st0 = B - 7, dy = M ? (top + st0) / 2 : 1060, MONO = 'Consolas, ui-monospace, monospace', pc = .64;
  const tab = (x0, x1, base) => { const o = `M${n(x0)} ${base}L${n(x0 + 16)} ${top}H${n(x1 - 16)}L${n(x1)} ${base}`; return glass(o + 'Z', { a: .8, shadow: 0 }) + `<path d="${o}Z" fill="#03070a" opacity=".3"/>` + tube(o, 1.1, .75); };
  const sep = x => M ? `<path d="M${n(x)} ${y - 9}V${y + 9}" stroke="${T.glow}" stroke-opacity=".35"/>` : `<path d="M${n(x) + .5} ${y - 10}V${y + 10}" stroke="#fff" stroke-opacity=".1"/>`;
  const led = (x, c) => `<circle cx="${n(x)}" cy="${y}" r="7" fill="${c}" opacity=".45" filter="url(#bl4)"/><circle cx="${n(x)}" cy="${y}" r="3.6" fill="${c}"/><circle cx="${n(x - 1)}" cy="${y - 1}" r="1.2" fill="#fff" opacity=".8"/>`;
  let s = M ? '' : `<rect y="1040" width="1920" height="40" fill="#05080b" fill-opacity=".9"/><path d="M0 1039.5H1920" stroke="#fff" stroke-opacity=".09"/>`;
  // left: who made the engine, our build as a code chip (click copies it), the game's own version
  const by = 'Engine by Draiget & contributors', BV = '2026.12.004'; LNCTX.font = `500 12.5px ${MONO}`; const cw = LNCTX.measureText(BV).width + 16;
  const lw = mw(by, 13, 600) + 10 + cw + 12 + mw('FA 3841', 13, 600); let sx = L;
  s += txt(sx, y + 5, by.replace('&', '&amp;'), { s: 13, w: 600, f: TXT }); sx += mw(by, 13, 600) + 10;
  s += btn('ln_ver', 'Engine build 2026.12.004 (x64, commit 6b48060): click for what’s new', `<rect class="rim" x="${n(sx)}" y="${y - 11}" width="${n(cw)}" height="22" rx="4" fill="#fff" fill-opacity=".08" stroke="#fff" stroke-opacity=".16"/><text x="${n(sx + 8)}" y="${y + 4.5}" font-size="12.5" font-weight="500" fill="${TXT}" style="font-family:${MONO}">${BV}</text>`); sx += cw + 12;
  s += btn('ln_fa', 'The game’s own files, FAF’s Forged Alliance 3841: click for its patch notes', `<rect x="${n(sx - 4)}" y="${y - 12}" width="${n(mw('FA 3841', 13, 600) + 8)}" height="24" fill="transparent"/>` + txt(sx, y + 5, 'FA 3841', { s: 13, w: 600, f: SUB, x: 'text-decoration="underline" text-decoration-style="dotted"' }));
  // middle: the download fills the frame's step (Metal) or the bar's top edge (Modern)
  { const x0 = 660, x1 = 1260, fx = x0 + (x1 - x0) * pc, ly = M ? st0 : 1040;
    if (M) s += tab(x0 + 12, x1 - 12, st0) + `<path d="M${n(fx)} ${ly}H${x1}" stroke="#04080a" stroke-width="5" opacity=".8"/><path d="M${n(fx)} ${ly}H${x1}" stroke="${T.glow}" stroke-opacity=".3" stroke-dasharray="3 5"/>` + tube(`M${x0} ${ly}H${n(fx)}`, 2.6, 1.4) + `<circle cx="${n(fx)}" cy="${ly}" r="9" fill="${T.core}" opacity=".55" filter="url(#bl4)"/><circle cx="${n(fx)}" cy="${ly}" r="2.6" fill="#fff"/>`;
    else s += `<rect x="${x0}" y="${ly - 1}" width="${x1 - x0}" height="2" fill="#fff" fill-opacity=".08"/><rect x="${x0}" y="${ly - 1}" width="${n(fx - x0)}" height="2" fill="${T.glow}"/><rect x="${x0}" y="${ly - 3}" width="${n(fx - x0)}" height="6" fill="${T.glow}" opacity=".35" filter="url(#bl4)"/>`;
    const a = 'Hanna Oasis', b = '64 %', c = '3.1 MB/s  ·  1 s left', tw = 26 + mw(a, 13.5, 700) + 14 + mw(b, 13.5, 700) + 12 + mw(c, 12.5), tx = 960 - tw / 2;
    s += btn('ln_dl', 'Map download for the game you looked at: 2.6 of 4.1 MB. Click for all downloads', `<rect x="${x0 + 30}" y="${dy - 16}" width="${x1 - x0 - 60}" height="32" fill="transparent"/>` + lic('download', tx, dy - 8, 16, T.glow, 2.4) +
      txt(n(tx + 26), dy + 4.5, a, { s: 13.5, w: 700, f: TXT }) + txt(n(tx + 40 + mw(a, 13.5, 700)), dy + 4.5, b, { s: 13.5, w: 700, f: T.glow }) + txt(n(tx + 52 + mw(a, 13.5, 700) + mw(b, 13.5, 700)), dy + 4.5, c, { s: 12.5, f: SUB })); }
  // right: the two services as lights in one group
  const st = [LN.paused ? [lnShort() + ' not connected', '', '#ffc04a', 'You left FAF’s lobby and are still signed in. Click to reconnect'] : [lnShort() + ' connected', LN.way ? '63 ms' : '41 ms', '#7fe08a', 'FAF’s lobby server: games, chat, matchmaking. Click for the server and the way to it'], ['Client-server', 'ru-1  ·  38 ms', '#7fe08a', 'Our game servers for client-server games: 3 answer (ru-1, eu-1, us-1); the nearest is ru-1, 38 ms away']];
  const iw = st.map(([k, d], i) => 20 + mw(k, 13, 700) + 8 + mw(d, 12.5) + (i ? 0 : 24)), gw = iw.reduce((a, v) => a + v, 0) + 33; let x = R - gw;
  st.forEach(([k, d, c, tip], i) => { if (i) { s += sep(x + 4); x += 33 - 25; }
    s += btn('ln_st' + i, tip, `<rect x="${n(x)}" y="${y - 14}" width="${n(iw[i])}" height="28" fill="transparent"/>` + led(x + 5, c) + txt(n(x + 20), y + 5, k, { s: 13, w: 700, f: TXT }) + txt(n(x + 28 + mw(k, 13, 700)), y + 5, d, { s: 12.5, f: SUB }) + (i ? '' : `<path d="M${n(x + iw[0] - 13)} ${y + 2}l5 -5l5 5" fill="none" stroke="${SUB}" stroke-width="1.8"/>`)); if (!i) LN.pos.faf = [n(x - 8), y - 14]; x += iw[i] + 25; });
  let lx = 438; for (const [k, t] of [['metal', 'Look: Metal'], ['modern', 'Look: Modern']]) { const on = LN.look === k, w = 100, y0 = y - 13;
    s += btn('ln_l_' + k, 'The mock-up’s switch between the two looks', `<rect class="rim" x="${lx}" y="${y0}" width="${w}" height="26" rx="6" fill="${on ? '#e8ecec' : '#16191b'}" stroke="#000" stroke-opacity=".6"/>` + txt(lx + w / 2, y0 + 17.5, t, { s: 12.5, w: 700, a: 'middle', f: on ? '#101314' : '#a9b2b5' })); lx += w + 8; }
  return s;
}

// Play's tabs, with counts; underlines measured to their words
function lnPlayTabs(K, M, L, y) {
  const tabs = [['custom', 'Custom games', String(lnList().length)], ['mm', 'Matchmaking', '412'], ['camp', 'Campaign', String(CMG.length)], ['tr', 'Training', ''], ['sk', 'Skirmish', ''], ['lan', 'LAN', '']];
  let s = '', x = L;
  if (!M) { const tw = tabs.reduce((a, [, t, c]) => a + K.tabW(t) + 36 + (c ? mw(c, 11.5, 700) + 16 : 0), 0); s += `<rect x="${x - 4}" y="${y - 25}" width="${tw + 8}" height="42" rx="21" fill="#fff" fill-opacity=".05" stroke="#fff" stroke-opacity=".09"/>`; }
  tabs.forEach(([p, t, c]) => { const on = p === LN.page, tw = K.tabW(t), cw = c ? mw(c, 11.5, 700) + 16 : 0, w = tw + 36 + cw;
    const pill = !M && on ? `<rect x="${x}" y="${y - 21}" width="${w}" height="34" rx="17" fill="${T.glow}"/>` : '';
    const lab = M ? K.tabT(x + 2, y, t, on) : txt(x + 18, y + 1, t, { s: 15, w: 600, f: on ? '#061014' : '#c3ced1' });
    const cnt = c ? (M ? `<path d="${box(x + 10 + tw, y - 13, cw - 4, 18, 4)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .9 : .7}" stroke="${T.dim}" stroke-opacity=".6"/>` + txt(x + 8 + tw + cw / 2, y + 0.5, c, { s: 11.5, w: 700, a: 'middle', f: on ? '#04090b' : SUB })
      : `<rect x="${x + 24 + tw}" y="${y - 12}" width="${cw - 4}" height="18" rx="9" fill="${on ? '#061014' : '#fff'}" fill-opacity="${on ? .25 : .1}"/>` + txt(x + 22 + tw + cw / 2, y + 1.5, c, { s: 11.5, w: 700, a: 'middle', f: on ? '#061014' : SUB })) : '';
    const real = true;
    s += btn('ln_tab_' + p, real ? '' : t + ': not in this mock-up', `<rect x="${x}" y="${y - 22}" width="${w}" height="36" fill="transparent"/>` + pill + lab + cnt) + (M && on ? K.ul(x + 2, y + 11, tw) : '');
    x += w; });
  return s;
}

// ---- Play > Custom games ----
function lnCustom(K, M, L, R, ay0, ay1) {
  let s = lnPlayTabs(K, M, L, ay0 + 16);
  const DW = Math.round(Math.min(460, (R - L) * .27)), GX = L, GW = R - L - DW - 24, DX = R - DW, ty = ay0 + 44, list = lnList(), act = lnActive(), pool = LNG.filter(g => !LN.paused || g.k === 'server');
  // toolbar: search, kind, filters, count, sort, view, host
  s += K.field(GX, ty, 224, 34, true) + lic('search', GX + 13, ty + 9, 17, SUB) + txt(GX + 38, ty + 22, 'Games, maps, players', { s: 13.5, f: DIM }) + `<rect x="${GX + 36}" y="${ty + 9}" width="1.5" height="17" fill="${T.core}"/>`;
  s += `<rect x="${GX + 177}" y="${ty + 8}" width="40" height="18" rx="4" fill="#fff" fill-opacity=".08" stroke="#fff" stroke-opacity=".18"/>` + txt(GX + 197, ty + 21, 'Ctrl F', { s: 10.5, w: 700, a: 'middle', f: SUB });
  let x = GX + 232;
  const cnt = k => pool.filter(g => k === 'all' || g.k === k).length;
  const kx = x; let seg = ''; // the kinds are one framed group
  for (const [k, t, ic] of [['all', 'All', ''], ['p2p', 'P2P', 'net'], ['server', 'Client-server', 'server']]) { const [c, w] = K.chip('ln_k_' + k, x + 2, ty + 2, `${t}  ${cnt(k)}`, LN.f.kind === k, { ic: ic || undefined, flat: 1 }); seg += c; x += w + 2; }
  s += K.sec(kx, ty, x + 2 - kx, 34) + seg; x += 10; { const nA = act.length, [c, w] = K.chip('ln_fo', x, ty + 2, 'Filters', LN.fopen, { ic: 'filter', tip: 'Rating, team size, map size, mods, private and full games' }); s += c; LN.pos.fo = [x, ty + 2, w];
    if (nA) s += `<circle cx="${x + w - 4}" cy="${ty + 3}" r="9" fill="${T.glow}" stroke="#05080b" stroke-width="2"/>` + txt(x + w - 4, ty + 7, nA, { s: 11, w: 700, a: 'middle', f: '#061014' }); x += w + 10; }
  const hw = 180; s += LN.lobby ? K.go('ln_lret', GX + GW - hw, ty - (M ? 6 : 1), hw, M ? 46 : 36, 'To the lobby') : K.go('ln_host', GX + GW - hw, ty - (M ? 6 : 1), hw, M ? 46 : 36, 'Host game');
  let rx = GX + GW - hw - 8;
  for (const [v, ic, tip] of [['list', 'list', 'List view'], ['cards', 'grid', 'Card view']]) { const on = LN.view === v; rx -= 36;
    s += btn('ln_v_' + v, tip, (M ? `<path class="rim" d="${box(rx, ty + 2, 34, 30, 5)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .85 : .7}" stroke="${on ? T.core : T.dim}"/>` : `<rect class="rim" x="${rx}" y="${ty + 2}" width="34" height="30" rx="8" fill="${on ? T.glow : '#fff'}" fill-opacity="${on ? .95 : .06}"/>`) + lic(ic, rx + 8, ty + 8, 18, on ? '#061014' : SUB)); }
  const so = { kind: 'Client-server first', new: 'Newest', players: 'Most players', seats: 'Fewest open seats', rating: 'Highest rating', size: 'Largest map' }[LN.sort], sl = so, sw = mw(sl, 13.5, M ? 700 : 600) + 4 + (M ? 26 : 30) + 20 + 18; rx -= sw + 6;
  { const [c] = K.chip('ln_sort', rx, ty + 2, sl, LN.menu === 'sort', { ic: 'sort', w: mw(sl, 13.5, M ? 700 : 600) + 22, tip: 'Sort the games' }); s += c + lic('chev', rx + sw - 26, ty + 11, 12, LN.menu === 'sort' ? '#061014' : SUB, 2.4); LN.pos.sort = [rx, ty + 34]; }
  // active filters
  const cy = ty + 46; x = GX;
  if (act.length) { s += txt(x, cy + 19, 'Showing:', { s: 13, w: 600, f: SUB }); x += mw('Showing:', 13, 600) + 10;
    for (const [k, t] of act) { const [c, w] = K.chip('ln_fx_' + k, x, cy + 1, t, false, { x: 1, tip: 'Remove this filter' }); s += c; x += w + 6; }
    s += btn('ln_fclear', 'Remove every filter', `<rect x="${x + 4}" y="${cy + 2}" width="80" height="28" fill="transparent"/>` + txt(x + 10, cy + 20, 'Clear all', { s: 13.5, w: 700, f: T.glow }) + `<path d="M${x + 10} ${cy + 23.5}H${n(x + 10 + mw('Clear all', 13.5, 700))}" stroke="${T.glow}" opacity=".6"/>`);
  }
  s += txt(GX + GW, cy + 19, `${list.length} of ${pool.length} games`, { s: 13.5, w: 700, a: 'end', f: SUB });
  // the games
  const top = cy + 44, off = LN.paused && list.length ? 46 : 0; LN.pos.list = [GX, top, GW, ay1 - off - top];
  if (off) { const y = ay1 - 34; s += K.sec(GX, y, GW, 34) + lic('power', GX + 13, y + 9, 16, '#ffd98a') + txt(GX + 40, y + 22, LNOFF[0], { s: 13.5, w: 600, f: '#ffd98a' }) + K.chip('ln_rc', GX + GW - 2 - mw('Reconnect now', 13.5, M ? 700 : 600) - (M ? 26 : 30), y + 2, 'Reconnect now', true)[0]; }
  if (LN.paused && !list.length && !act.length) s += lnOff(K, GX, top, GW);
  else if (!list.length) s += K.panel(GX, top, GW, 220, false) + lic('filter', GX + GW / 2 - 18, top + 46, 36, SUB) + txt(GX + GW / 2, top + 120, 'No game matches these filters', { s: 18, w: 700, a: 'middle', f: TXT }) + txt(GX + GW / 2, top + 146, 'Loosen a filter, or host a game with these settings.', { s: 14, a: 'middle', f: SUB }) + K.chip('ln_fclear', GX + GW / 2 - 50, top + 164, 'Clear filters', true)[0];
  else s += LN.view === 'cards' ? lnCards(K, M, list, GX, top, GW, ay1 - off) : lnRows(K, M, list, GX, top, GW, ay1 - off);
  s += LN.paused && !list.length ? K.big(DX, ay0 + 44, DW, ay1 - ay0 - 44) + txt(DX + DW / 2, ay0 + 200, 'Pick a game to see its players.', { s: 14, a: 'middle', f: SUB }) : lnDetail(K, M, DX, ay0 + 44, DW, ay1);
  return s;
}
function lnBadge(M, x, y, g) { const srv = g.k === 'server', t = srv ? 'SERVER' : 'P2P', w = mw(t, 11, 700) + 30;
  return (M ? `<path d="${box(x - w, y, w, 22, 4)}" fill="${srv ? T.glow : '#04080a'}" fill-opacity="${srv ? .85 : .72}" stroke="${srv ? T.core : T.dim}"/>` : `<rect x="${n(x - w)}" y="${y}" width="${n(w)}" height="22" rx="11" fill="${srv ? T.glow : '#fff'}" fill-opacity="${srv ? .95 : .1}"/>`) +
    lic(srv ? 'server' : 'net', x - w + 7, y + 4, 14, srv ? '#061014' : TXT, 2.4) + txt(n(x - w + 24), y + 15.5, t, { s: 11, w: 700, f: srv ? '#061014' : TXT }); }
// a server as a badge: its flag, name and city, round trip bars
function lnSrv(M, x, y, sv) { const t = `${sv.id}  ·  ${sv.city}`, w = n(30 + 26 + mw(t, 13, 700) + 14 + 74);
  return [(M ? `<path d="${box(x, y, w, 26, 5)}" fill="#04080a" fill-opacity=".8" stroke="${T.glow}" stroke-opacity=".55"/>` : `<rect x="${x}" y="${y}" width="${w}" height="26" rx="13" fill="${T.glow}" fill-opacity=".1" stroke="${T.glow}" stroke-opacity=".45"/>`) +
    lic('server', x + 9, y + 6, 14, T.glow, 2.4) + cflag(sv.cc, x + 30, y + 7, 18, 12) + txt(x + 56, y + 17.5, t, { s: 13, w: 700, f: TXT }) + lbPing(n(x + w - 74), y + 18, sv.ping), w]; }
// a dot per seat: taken in white, friends green, foes red, you ringed in the faction's light, open seats hollow
const LNREL = { friend: '#62d08a', foe: '#ff6a5a' };
function lnSeatDots(g, x, y) { let s = '';
  gSeats(g).forEach((p, k) => { const r = p == null ? '' : p === ME ? 'you' : LNPL[p][5], c = LNREL[r] || '#dfe8ea', cx = x + 6 + k * 15;
    s += `<g>${title(p == null ? 'Open seat' : LNPL[p][0] + (r === 'you' ? ' (you)' : r ? ` (${r})` : ''))}<circle cx="${cx}" cy="${y}" r="5.2" fill="${p != null ? c : 'none'}" stroke="${c}" stroke-opacity="${p != null ? 1 : .5}" stroke-width="1.4"/>` +
      (r === 'you' ? `<circle cx="${cx}" cy="${y}" r="8.2" fill="none" stroke="${T.glow}" stroke-width="1.4"/>` : '') + '</g>'; });
  return s; }
// the card's footer chip: where the game runs (P2P, or the server with its city and round trip)
function lnKind(M, x, y, g) { if (g.k === 'server') { const [b, w] = lnSrv(M, x, y, g.srv); return [`<g>${title('Client-server: the server runs the game, so nobody waits for a slow PC')}${b}</g>`, w]; }
  const t = g.coop ? 'P2P  ·  co-op' : 'P2P', w = n(24 + mw(t, 13, 700));
  return [`<g>${title('Peer to peer: players link to each other, and the game runs as fast as the slowest PC')}<rect x="${x}" y="${y}" width="${w}" height="26" fill="transparent"/>` +
    lic('net', x + 2, y + 6, 14, SUB, 2.4) + txt(x + 24, y + 17.5, t, { s: 13, w: 700, f: TXT }) + '</g>', w]; }
function lnCards(K, M, list, GX, top, GW, ay1) {
  // cards are short enough for four rows: the kind sits in the footer, so the title has the card's whole width
  const gap = 10, CW = (GW - 2 * gap) / 3, CH = 171, shown = list, o = rjOn() ? 1 : 0; let s = o ? rjCard(K, M, GX, top, CW, CH) : '';
  shown.forEach(([g, i], q) => { const j = q + o, x = n(GX + (j % 3) * (CW + gap)), y = top + Math.floor(j / 3) * (CH + gap), ps = 100; LN.pos['g' + i] = [x, y, CW, CH];
    const full = gFull(g); let c = K.panel(x, y, CW, CH, LN.sel === i, full);
    const cid = 'lnc' + (++uid); c += `<clipPath id="${cid}">${M ? `<path d="${box(x + 14, y + 14, ps, ps, 6)}"/>` : `<rect x="${x + 14}" y="${y + 14}" width="${ps}" height="${ps}" rx="8"/>`}</clipPath><g clip-path="url(#${cid})"><image href="${IMG['mp_' + g.m]}" x="${x + 14}" y="${y + 14}" width="${ps}" height="${ps}"/>` +
      `<rect x="${x + 14}" y="${y + ps - 8}" width="${ps}" height="22" fill="#000" opacity=".6"/></g>` + txt(x + 20, y + ps + 9, LNMAP[g.m][1] + ' km', { s: 11.5, w: 700, f: '#fff' }) + txt(x + ps + 8, y + ps + 9, gSize(g), { s: 11.5, w: 700, a: 'end', f: '#fff' });
    if (g.pw) c += `<g>${title('Private: asks for a password')}<rect x="${x + 18}" y="${y + 18}" width="24" height="24" rx="5" fill="#000" opacity=".7"/>` + lic('lock', x + 22, y + 22, 16, '#ffcf3a') + '</g>';
    const tx = x + ps + 26, tw = x + CW - 14 - tx, ft = fitW(g.t, tw, 16, 700);
    c += `<g>${title(ft !== g.t ? g.t : '')}${txt(tx, y + 29, ft, { s: 16, w: 700, f: full ? DIM : '#f4fbfc' })}</g>` + txt(tx, y + 48, fitW(LNMAP[g.m][0], tw, 13), { s: 13, f: SUB });
    const [hn] = lbNameTxt(tx + 24, y + 69, LNPL[g.h][0], LNPL[g.h][4], g.h === ME ? 'you' : LNPL[g.h][5] || 'player', 13.5, tw - 24); c += cflag(LNPL[g.h][1], tx, y + 59, 18, 12) + hn;
    // seats as dots (friends green, foes red), the count, and how many watch
    const seats = gSeats(g), fl = gFilled(g).length, cx = tx + 6 + seats.length * 15, ct = `${fl} / ${seats.length}`;
    c += lnSeatDots(g, tx, y + 86) + txt(cx, y + 91, ct, { s: 13, w: 700, f: gFull(g) ? '#ffcf3a' : '#f4fbfc' });
    if (g.obs.length) { const ex = cx + mw(ct, 13, 700) + 14; c += `<g>${title(g.obs.length + ' watching: ' + g.obs.join(', '))}${lic('eye', ex, y + 79, 14, DIM)}${txt(ex + 18, y + 91, g.obs.length, { s: 12.5, w: 600, f: DIM })}</g>`; }
    // rating range and mod as chips; out of range in red, with why
    const rt = gRate(g), ok = gFits(g), rw = mw(rt, 12.5, 700) + 32, cy = y + 97;
    c += `<g>${title(ok ? 'Rating range: you fit' : `Your rating ${MYR} is outside ${rt}`)}${M ? `<path d="${box(tx, cy, rw, 22, 4)}" fill="#04080a" fill-opacity=".7" stroke="${ok ? T.dim : '#ff7a6a'}"/>` : `<rect x="${tx}" y="${cy}" width="${n(rw)}" height="22" rx="11" fill="${ok ? '#fff' : '#ff5a4a'}" fill-opacity="${ok ? .07 : .16}"/>`}` + lic('trophy', tx + 7, cy + 4, 14, ok ? SUB : '#ff8a7a') + txt(tx + 25, cy + 15.5, rt, { s: 12.5, w: 700, f: ok ? TXT : '#ff8a7a' }) + '</g>';
    if (g.mod !== 'FAF') { const mw2 = mw(g.mod, 12.5, 700) + 30, mx = n(tx + rw + 6); c += (M ? `<path d="${box(mx, cy, mw2, 22, 4)}" fill="#04080a" fill-opacity=".7" stroke="#c9a23a"/>` : `<rect x="${mx}" y="${cy}" width="${n(mw2)}" height="22" rx="11" fill="#ffcf3a" fill-opacity=".14"/>`) + lic('shield', mx + 6, cy + 4, 14, '#ffcf3a') + txt(mx + 24, cy + 15.5, g.mod, { s: 12.5, w: 700, f: '#ffd98a' }); }
    c += M ? hair(x + 14, y + 131, x + CW - 14, y + 131, .4) : `<path d="M${x + 14} ${y + 131.5}H${n(x + CW - 14)}" stroke="#fff" stroke-opacity=".08"/>`;
    // footer: where it runs, and how long it has been open
    c += lnKind(M, x + 14, y + 137, g)[0] + `<g>${title(`Open for ${g.open} min`)}${lic('clock', x + CW - 32 - mw(g.open + ' min', 12.5), y + 144, 13, DIM)}${txt(x + CW - 14, y + 154.5, g.open + ' min', { s: 12.5, a: 'end', f: DIM })}</g>`;
    s += btn('ln_g' + i, '', c, `data-lg="${i}"`); });
  return sbox('games', GX - 4, top - 4, GW + 22, ay1 - top + 6, Math.ceil((shown.length + o) / 3) * (CH + gap) + 4, s, { bar: 9 });
}
function lnRows(K, M, list, GX, top, GW, ay1) {
  const cols = [['', 34], ['Game', 0], ['Host', 170], ['Players', 120], ['Rating', 120], ['Where', 210], ['Open', 64]], fixed = cols.reduce((a, [, w]) => a + w, 0), gw = GW - fixed - 16;
  const sk = { Players: 'players', Rating: 'rating', Open: 'new', Game: 'kind' };
  let s = K.sec(GX, top, GW, 30), x = GX + 8;
  const xs = cols.map(([, w]) => { const x0 = x; x += w || gw; return x0; });
  cols.forEach(([t], k) => { if (!t) return; const on = sk[t] === LN.sort; s += btn(sk[t] ? 'ln_so_' + sk[t] : 'ln_nosort', sk[t] ? 'Sort by ' + t.toLowerCase() : '', `<rect x="${xs[k]}" y="${top}" width="${(cols[k][1] || gw)}" height="30" fill="transparent"/>` + txt(xs[k] + 6, top + 20, t, { s: 12.5, w: 700, f: on ? T.glow : SUB }) + (on ? lic('chev', xs[k] + 10 + mw(t, 12.5, 700), top + 9, 12, T.glow, 2.6) : '')); });
  const RH = 50; let y = top + 38; const y0 = y, hd = s; s = ''; if (rjOn()) { s = rjRow(K, M, GX, y, GW, RH, xs, gw); y += RH + 4; }
  list.forEach(([g, i]) => { const on = LN.sel === i; LN.pos['g' + i] = [GX, y, GW, RH];
    let c = K.row(GX, y, GW, RH, on) + `<rect class="hov" x="${GX}" y="${y}" width="${GW}" height="${RH}" rx="8" fill="#fff"/>`;
    c += lic(g.k === 'server' ? 'server' : 'net', xs[0] + 8, y + 15, 20, g.k === 'server' ? T.glow : SUB);
    const cid = 'lnr' + (++uid); c += `<clipPath id="${cid}"><rect x="${xs[1] + 4}" y="${y + 7}" width="36" height="36" rx="5"/></clipPath><image href="${IMG['mp_' + g.m]}" x="${xs[1] + 4}" y="${y + 7}" width="36" height="36" clip-path="url(#${cid})"/>`;
    c += txt(xs[1] + 50, y + 22, fitW(g.t, gw - 80, 14.5, 700), { s: 14.5, w: 700, f: '#f4fbfc' }) + (g.pw ? lic('lock', xs[1] + gw - 24, y + 9, 14, '#ffcf3a') : '') + txt(xs[1] + 50, y + 40, `${LNMAP[g.m][0]}  ·  ${LNMAP[g.m][1]} km  ·  ${gSize(g)}${g.mod !== 'FAF' ? '  ·  ' + g.mod : ''}`, { s: 12.5, f: SUB });
    c += cflag(LNPL[g.h][1], xs[2] + 6, y + 19, 18, 12) + lbNameTxt(xs[2] + 30, y + 30, LNPL[g.h][0], LNPL[g.h][4], g.h === ME ? 'you' : LNPL[g.h][5] || 'player', 13.5, 136)[0];
    const fl = gFilled(g).length, sn = gSeats(g).length; c += `<rect x="${xs[3] + 6}" y="${y + 22}" width="60" height="6" rx="3" fill="#fff" fill-opacity=".12"/><rect x="${xs[3] + 6}" y="${y + 22}" width="${n(60 * fl / sn)}" height="6" rx="3" fill="${gFull(g) ? '#ffcf3a' : T.glow}"/>` + txt(xs[3] + 74, y + 30, `${fl}/${sn}`, { s: 13.5, w: 700, f: TXT });
    c += txt(xs[4] + 6, y + 30, gRate(g), { s: 13.5, w: 600, f: gFits(g) ? TXT : '#ff8a7a' });
    c += g.k === 'server' ? cflag(g.srv.cc, xs[5] + 6, y + 19, 18, 12) + txt(xs[5] + 30, y + 30, `${g.srv.id} · ${g.srv.city}`, { s: 13, w: 700, f: TXT }) + lbPing(xs[5] + 140, y + 31, g.srv.ping) : txt(xs[5] + 6, y + 30, 'Peer to peer', { s: 13, w: 600, f: SUB });
    c += txt(xs[6] + 6, y + 30, g.open + ' min', { s: 13, f: SUB });
    s += btn('ln_g' + i, '', c, `data-lg="${i}"`).replace('class="b"', 'class="row b"'); y += RH + 4; });
  return hd + sbox('games', GX - 4, y0 - 2, GW + 22, ay1 - y0 + 2, y - y0 + 2, s, { bar: 9 });
}
// the chosen game: map, options, seats (flag, clan, name in its relation's colour, rating, games, CPU), observers, Join
function lnDetail(K, M, DX, dy, DW, ay1) {
  const g = LNG[LN.sel], srv = g.k === 'server', dh = ay1 - dy; let s = K.big(DX, dy, DW, dh);
  const ms = 156; s += `<image href="${IMG['mp_' + g.m]}" x="${DX + 18}" y="${dy + 18}" width="${ms}" height="${ms}"/>` + (M ? `<path d="${box(DX + 18, dy + 18, ms, ms, 6)}" fill="none" stroke="${T.dim}"/>` : `<rect x="${DX + 18}" y="${dy + 18}" width="${ms}" height="${ms}" rx="10" fill="none" stroke="#fff" stroke-opacity=".12" stroke-width="2"/>`);
  const ix = DX + ms + 34, iw = DX + DW - 18 - ix; s += K.title(ix, dy + 42, fitW(LNMAP[g.m][0], iw, M ? 21 : 19, 700), 21) + txt(ix, dy + 66, `${LNMAP[g.m][1]} x ${LNMAP[g.m][1]} km  ·  ${gSeats(g).length} players  ·  v4`, { s: 13, f: SUB });
  [['Share', 'Full share'], ['Unit cap', '1500'], ['Victory', g.coop ? 'Mission' : 'Assassination'], ['Featured mod', g.mod], ['Sim mods', g.mod === 'Nomads' ? '1' : 'None']].forEach(([k, v], j) => { s += txt(ix, dy + 91 + j * 20, k, { s: 13, f: SUB }) + txt(DX + DW - 18, dy + 91 + j * 20, v, { s: 13.5, w: 600, a: 'end', f: TXT }); });
  let y = dy + ms + 46; s += txt(DX + 18, y, fitW(g.t, DW - 36 - 100, 17, 700), { s: 17, w: 700, f: '#f4fbfc' }) + lnBadge(M, DX + DW - 18, y - 16, g); y += 22;
  if (srv) { const [b] = lnSrv(M, DX + 18, y - 4, g.srv); s += b + txt(DX + DW - 18, y + 13, g.srv.load, { s: 12.5, a: 'end', f: SUB }); y += 34; }
  else { s += txt(DX + 18, y + 8, `${g.r ? 'Rating ' + gRate(g) : 'Any rating'}  ·  open ${g.open} min`, { s: 13, f: SUB }); y += 26; }
  { const [b, bh] = lnBal(M, DX + 18, y + 6, DW - 36, g); if (bh) { s += b; y += bh + 14; } }
  // seats
  const C = { name: DX + 52, r: DX + DW - 196, gm: DX + DW - 120, cpu: DX + DW - 30 };
  s += txt(DX + 18, y + 12, 'Player', { s: 12, w: 700, f: DIM }) + txt(C.r, y + 12, 'Rating', { s: 12, w: 700, a: 'end', f: DIM }) + txt(C.gm, y + 12, 'Games', { s: 12, w: 700, a: 'end', f: DIM }) + `<g>${title('CPU: the sim speed this player’s PC can hold here (#779)')}${lic('cpu', C.cpu - 46, y + 1, 14, DIM)}${txt(C.cpu, y + 12, 'CPU', { s: 12, w: 700, a: 'end', f: DIM })}</g>`;
  y += 20; const jy = ay1 - (M ? 72 : 60), open = gSeats(g).length - gFilled(g).length, avail = jy - 64 - (open ? 56 : 0) - y, nrows = gFilled(g).length + g.teams.length, rp = Math.min(32, Math.floor(avail / nrows)), rh = rp - 4, R2 = DX + DW - 18;
  g.teams.forEach((tm0, t) => { const tm = tm0.filter(p => p != null), sum = tm.reduce((a, p) => a + LNPL[p][2], 0); if (!tm.length) return; // a team shows once someone is in it
    s += K.head(DX + 18, y + 14, g.ffa ? 'Free for all' : g.coop ? 'Players' : 'Team ' + (t + 1)); s += txt(R2, y + 14, `avg ${Math.round(sum / tm.length)}   total ${sum}`, { s: 12, a: 'end', f: DIM });
    y += Math.max(20, rp - 8);
    tm.forEach(p => { s += K.row(DX + 18, y, DW - 36, rh, false);
      { const P = LNPL[p]; s += cflag(P[1], DX + 28, y + rh / 2 - 6, 18, 12) + lbNameTxt(C.name, y + rh / 2 + 5, P[0], P[4], p === g.h ? 'host' : roleOf(p), 14, C.r - C.name - 70)[0];
        s += txt(C.r, y + rh / 2 + 5, P[2], { s: 13.5, w: 700, a: 'end', f: TXT }) + txt(C.gm, y + rh / 2 + 5, P[3].toLocaleString('en'), { s: 13, a: 'end', f: SUB }) + txt(C.cpu, y + rh / 2 + 5, P[6], { s: 13.5, w: 700, a: 'end', f: simC(P[6]) }); }
      y += rp; });
    y += 6; });
  // the open seats: how many, and a tile each in one row
  if (open) { s += K.head(DX + 18, y + 14, `${open} open slot${open === 1 ? '' : 's'}`); const fit = Math.floor((DW - 36 + 6) / 34), k = open > fit ? fit - 1 : open;
    for (let j = 0; j < k; j++) { const x = DX + 18 + j * 34; s += (M ? `<path d="${box(x, y + 22, 28, 22, 4)}" fill="#04080a" fill-opacity=".5" stroke="${T.dim}" stroke-opacity=".62"/>` : `<rect x="${x}" y="${y + 22}" width="28" height="22" rx="6" fill="#fff" fill-opacity=".05" stroke="#fff" stroke-opacity=".14"/>`) + lic('plus', x + 8, y + 27, 12, SUB, 2.4); }
    if (open > k) s += txt(DX + 18 + k * 34, y + 38, '+' + (open - k), { s: 13, w: 700, f: SUB }); y += 56; }
  if (g.obs.length) s += lic('eye', DX + 18, y + 2, 16, SUB) + txt(DX + 42, y + 14, `${g.obs.length} watching: ${g.obs.join(', ')}`, { s: 13, f: SUB });
  // join: refused with its reason, else the right word; watch and copy link beside it
  const ok = gFits(g), full = gFull(g), why = !ok ? `Your rating ${MYR} is outside this game’s ${gRate(g)}` : full ? 'Every seat is taken: you can watch' : g.pw ? 'Private game: Join asks for its password' : '', again = g.mod !== 'FAF' && ok && !full; // the loaded files are FAF's
  if (again) s += txt(DX + 18, jy - 12, `Joining starts the game again on ${g.mod}’s files.`, { s: 13, w: 600, f: T.glow });
  else if (why) s += txt(DX + 18, jy - 12, why, { s: 13, w: 600, f: !ok || full ? '#ffb4a8' : '#ffd98a' });
  s += K.go('ln_join', DX + 18, jy, DW - 36 - 188, M ? 52 : 46, srv ? 'Take a seat' : 'Join', !ok || full);
  for (const [k, ic, tip, bw, off] of [['watch', 'eye', 'Join as an observer', 124, 180], ['link', 'link', 'Copy a link to this game', 48, 48]]) { const bx = DX + DW - 18 - off;
    s += btn('ln_' + k, tip, (M ? `<path class="rim" d="${box(bx, jy + 3, bw, 46, 6)}" fill="#04080a" fill-opacity=".74" stroke="${T.dim}" stroke-opacity=".62"/>` : `<rect class="rim" x="${bx}" y="${jy}" width="${bw}" height="46" rx="10" fill="#20262a" fill-opacity=".72" stroke="#fff" stroke-opacity=".12"/>`) + lic(ic, bx + (k === 'watch' ? 16 : 13), jy + (M ? 15 : 12), 22, TXT) + (k === 'watch' ? txt(bx + 47, jy + (M ? 31.5 : 28.5), 'Observe', { s: 14.5, w: 700, f: TXT }) : '')); }
  return s;
}
// FAF lobby's game quality (TrueSkill, beta 250, two teams, the seats taken now) and team 1's chance to win from the same
// means and deviations. The mock-up's players have no deviation, so it follows their games; mean = shown rating + 3 deviations.
const lnDev = p => { const n = LNPL[p][3]; return n >= 1000 ? 65 : n >= 300 ? 80 : n >= 100 ? 110 : 160; };
const lnPhi = x => { const t = 1 / (1 + .3275911 * Math.abs(x) / Math.SQRT2), e = 1 - ((((1.061405429 * t - 1.453152027) * t + 1.421413741) * t - .284496736) * t + .254829592) * t * Math.exp(-x * x / 2); return .5 * (1 + Math.sign(x) * e); };
function lnTS(g) { const t = g.teams.map(t => t.filter(p => p != null)); if (g.teams.length !== 2 || g.ffa || g.coop || !t[0].length || t[0].length !== t[1].length) return null; // equal teams only
  let d = 0, v = 0, n = 0; t.forEach((ps, k) => ps.forEach(p => { const sd = lnDev(p); d += (k ? -1 : 1) * (LNPL[p][2] + 3 * sd); v += sd * sd; n++; }));
  const M = n * 250 * 250 + v; return { q: Math.exp(-d * d / (2 * M)) * Math.sqrt(n * 62500 / M) * 100, p1: lnPhi(d / Math.sqrt(M)), seated: t.map(x => x.length), part: n < gSeats(g).length }; }
// the balance bar, in the details and on the hover card: two rated teams of equal size give each one's chance to win and the
// game quality; else each team's share of the rating. Nothing for one team or a free for all. Returns [svg, height].
const LNTC = ['#5fb8ff', '#ff9a4a', '#8fe06a', '#c78bff'];
function lnBal(M, x, y, w, g, hov) {
  const tot = g.ffa || g.coop ? [] : g.teams.map((t, k) => [k, t.filter(p => p != null).reduce((a, p) => a + LNPL[p][2], 0)]).filter(t => t[1] > 0); if (tot.length < 2) return ['', 0];
  const ts = lnTS(g), all = tot.reduce((a, t) => a + t[1], 0), bh = ts ? (hov ? 8 : 10) : hov ? 18 : 20; let s = '', by = y, cx = x;
  if (ts) { const p = Math.round(ts.p1 * 100), q = Math.round(ts.q), e = hov ? ' to win' : ''; s += txt(x, y + 11, `Team 1: ${p}%${e}`, { s: 12.5, w: 700, f: LNTC[0] }) + txt(x + w / 2, y + 11, `${hov ? 'Game quality' : 'Quality'} ${q}%`, { s: 12.5, w: 700, a: 'middle', f: q >= 80 ? '#7fe08a' : q >= 60 ? '#ffcf3a' : '#ff8a7a' }) + txt(x + w, y + 11, `Team 2: ${100 - p}%${e}`, { s: 12.5, w: 700, a: 'end', f: LNTC[1] }); by += 18; }
  else if (!hov) { s += (M ? txt(x, y + 11, 'SHARE OF TEAM RATING', { s: 12, w: 700, l: .6, f: DIM }) : txt(x, y + 11, 'Share of team rating', { s: 12.5, w: 700, f: DIM })) + txt(x + w, y + 11, `${tot.length} teams`, { s: 12, a: 'end', f: DIM }); by += 18; }
  tot.forEach(([k, v], j) => { const sh = ts ? (j ? 1 - ts.p1 : ts.p1) : v / all, end = j === tot.length - 1, sw2 = end ? x + w - cx : w * sh; s += `<rect x="${n(cx)}" y="${by}" width="${n(Math.max(1, sw2 - (end ? 0 : 2)))}" height="${bh}" ${M ? '' : 'rx="3"'} fill="${LNTC[k % 4]}"/>` + (ts ? '' : txt(cx + 6, by + bh / 2 + 4, `${Math.round(sh * 100)}%`, { s: 11.5, w: 700, f: '#061014' })); cx += sw2; });
  if (hov && ts?.part) { s += txt(x, by + bh + 15, 'Excluding open seats', { s: 11.5, f: DIM }); by += 18; }
  return [`<g>${ts ? title('Game quality, as FAF’s lobby works it out (TrueSkill): near 100 % when the teams are even and the ratings are sure. The ends show each team’s chance to win.' + (ts.part ? ' It counts the players seated now; open seats change it.' : '')) : ''}${s}</g>`, by + bh - y];
}
// the hover card: both teams with flags, clans, ratings, and what a click does; it stays inside the list, and the chosen
// game has none (its details are open)
function lnPop(i) {
  const K = LN.K, M = LN.M, g = LNG[i], at = LN.pos['g' + i], ar = LN.pos.list; if (!at || !K || !ar || i === LN.sel) return '';
  const two = g.teams.length === 2 && !g.ffa, col = two ? g.teams : [g.teams[0].slice(0, Math.ceil(g.teams[0].length / 2)), g.teams[0].slice(Math.ceil(g.teams[0].length / 2))];
  const w = Math.min(540, Math.max(460, at[2])), [bar, bh0] = lnBal(M, 0, 0, w - 36, g, 1), bh = bh0 ? bh0 + 10 : 0, rows = Math.max(...col.map(c => c.length)), h = 108 + bh + rows * 30 + 34;
  // under the card, else over it, else beside it; never over the details
  const cy0 = at[1] - (SBS.games || 0), bot = ar[1] + ar[3], under = cy0 + at[3] + 8, over = cy0 - h - 8, side = under + h > bot && over < ar[1];
  let x = Math.max(ar[0], Math.min(at[0], ar[0] + ar[2] - w)), y = under + h <= bot ? under : over;
  if (side) { x = at[0] + at[2] + 8 + w <= ar[0] + ar[2] ? at[0] + at[2] + 8 : Math.max(ar[0], at[0] - w - 8); y = Math.max(ar[1], Math.min(cy0, bot - h)); }
  let s = K.pop(x, y, w, h) + txt(x + 18, y + 30, fitW(g.t, w - 150, 16, 700), { s: 16, w: 700, f: '#f4fbfc' }) + lnBadge(M, x + w - 16, y + 14, g);
  s += txt(x + 18, y + 52, `${LNMAP[g.m][0]}  ·  ${LNMAP[g.m][1]} km  ·  ${gSize(g)}  ·  ${g.r ? 'rating ' + gRate(g) : 'any rating'}`, { s: 13, f: SUB });
  if (bh) s += `<g transform="translate(${n(x + 18)} ${n(y + 64)})">${bar}</g>`;
  const cw = (w - 36 - 40) / 2, ty = y + bh;
  col.forEach((c, k) => { const cx = x + 18 + k * (cw + 40); s += K.head(cx, ty + 86, two ? 'Team ' + (k + 1) : g.coop ? 'Players' : k ? '' : 'Free for all');
    c.forEach((p, r) => { const yy = ty + 100 + r * 30; s += K.row(cx, yy, cw, 26, false);
      if (p == null) s += txt(cx + 10, yy + 18, 'Open', { s: 13, w: 600, f: T.glow });
      else { const P = LNPL[p]; s += cflag(P[1], cx + 8, yy + 7, 18, 12) + lbNameTxt(cx + 32, yy + 18, P[0], P[4], p === g.h ? 'host' : roleOf(p), 13, cw - 90)[0] + txt(cx + cw - 8, yy + 18, P[2], { s: 13, w: 700, a: 'end', f: TXT }); } }); });
  if (two) s += txt(x + w / 2, ty + 100 + rows * 15 + 6, 'VS', { s: 15, t: M ? 1 : 0, w: M ? 400 : 800, a: 'middle', f: T.glow });
  s += txt(x + 18, y + h - 14, 'Click: seats and options  ·  Double-click or Enter: join', { s: 12, f: DIM });
  return s;
}
function lnHover(e) {
  const c = e.target.closest?.('[data-lg]'), i = c ? +c.dataset.lg : null;
  if (i !== LN.hov) { LN.hov = i; const p = document.querySelector('#lnpop'); if (p) p.innerHTML = i != null ? lnPop(i) : ''; }
}
// menus
function lnCheck(id, x, y, t, on, sub) { return btn(id, '', `<rect x="${x - 4}" y="${y - 4}" width="${n(mw(t, 14, 600) + 40)}" height="26" fill="transparent"/>` + (LN.M ? `<path class="rim" d="${box(x, y, 18, 18, 3)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .9 : .6}" stroke="${on ? T.core : T.dim}"/>` : `<rect class="rim" x="${x}" y="${y}" width="18" height="18" rx="5" fill="${on ? T.glow : '#fff'}" fill-opacity="${on ? 1 : .06}" stroke="#fff" stroke-opacity="${on ? 0 : .25}"/>`) +
  (on ? lic('check', x + 2, y + 2, 14, '#061014', 3) : '') + txt(x + 28, y + 14, t, { s: 14, w: 600, f: TXT }) + (sub ? txt(n(x + 34 + mw(t, 14, 600)), y + 14, sub, { s: 12.5, f: DIM }) : '')); }
function lnFilters(K, M) {
  const [fx, fy] = LN.pos.fo || [600, 260], w = 500, h = 520, x = fx, y = fy + 40, f = LN.f; let s = K.pop(x, y, w, h);
  s += txt(x + 20, y + 32, 'Filters', { s: 17, w: 700, f: '#f4fbfc' }) + txt(x + w - 20, y + 32, `${lnList().length} games match`, { s: 13, w: 600, a: 'end', f: SUB });
  // rating: a track 0-2500, the chosen range lit, your rating marked
  let yy = y + 66; s += K.head(x + 20, yy, 'Rating range');
  const tx = x + 20, tw = w - 40, [a, b] = LNRR[f.rr], X = v => n(tx + v / 2500 * tw);
  s += `<rect x="${tx}" y="${yy + 16}" width="${tw}" height="6" rx="3" fill="#fff" fill-opacity=".12"/><rect x="${X(a)}" y="${yy + 16}" width="${n(X(b) - X(a))}" height="6" rx="3" fill="${T.glow}"/>`;
  for (const v of [a, b]) s += `<circle cx="${X(v)}" cy="${yy + 19}" r="9" fill="#0c1318" stroke="${T.glow}" stroke-width="2.5"/>`;
  s += `<path d="M${X(MYR)} ${yy + 6}V${yy + 32}" stroke="#fff" stroke-width="2"/>` + txt(X(MYR), yy + 46, 'You ' + MYR, { s: 11.5, w: 700, a: 'middle', f: '#fff' }) + [0, 500, 2000, 2500].map(v => txt(X(v), yy + 46, String(v), { s: 10.5, a: 'middle', f: DIM })).join('');
  let cx = x + 20; yy += 60; for (const k of ['any', 'low', 'mid', 'high']) { const [c, cw] = K.chip('ln_fr_' + k, cx, yy, LNRR[k][2], f.rr === k); s += c; cx += cw + 6; }
  yy += 46; s += lnCheck('ln_ft_fits', x + 20, yy, 'Only games my rating fits', f.fits, `(${MYR})`);
  yy += 44; s += K.head(x + 20, yy, 'Team size'); cx = x + 20; yy += 10; for (const k of ['1v1', '2v2', '3v3', '4v4', 'FFA', 'Co-op']) { const [c, cw] = K.chip('ln_fs_' + k, cx, yy, k, f.sizes.has(k)); s += c; cx += cw + 6; }
  yy += 56; s += K.head(x + 20, yy, 'Map size'); cx = x + 20; yy += 10; for (const k of [5, 10, 20, 40]) { const [c, cw] = K.chip('ln_fm_' + k, cx, yy, k + ' km', f.maps.has(k)); s += c; cx += cw + 6; }
  yy += 56; s += K.head(x + 20, yy, 'Featured mod'); cx = x + 20; yy += 10; for (const k of ['FAF', 'FAF Develop', 'Nomads']) { const [c, cw] = K.chip('ln_fd_' + k.replace(' ', '_'), cx, yy, k, f.mods.has(k)); s += c; cx += cw + 6; }
  yy += 50; s += lnCheck('ln_ft_pw', x + 20, yy, 'Hide private', f.pw) + lnCheck('ln_ft_full', x + 250, yy, 'Hide full', f.full);
  yy += 30; s += lnCheck('ln_ft_friends', x + 20, yy, 'Only with friends', f.friends) + lnCheck('ln_ft_foes', x + 250, yy, 'Hide games with foes', f.foes);
  s += btn('ln_fclear', '', `<rect x="${x + 16}" y="${y + h - 50}" width="90" height="34" fill="transparent"/>` + txt(x + 20, y + h - 27, 'Clear all', { s: 14, w: 700, f: T.glow }));
  const dw = mw('Done', 13.5, 700) + 20 + 26; return s + K.chip('ln_fo', x + w - 20 - dw, y + h - 46, 'Done', true, { w: mw('Done', 13.5, 700) + 20 })[0] + txt(x + w - 30 - dw, y + h - 26, 'Esc', { s: 12, a: 'end', f: DIM });
}
function lnSortMenu(K) {
  const [x, y] = LN.pos.sort || [800, 260], opts = [['kind', 'Client-server first'], ['new', 'Newest'], ['players', 'Most players'], ['seats', 'Fewest open seats'], ['rating', 'Highest rating'], ['size', 'Largest map']], w = 240, h = 16 + opts.length * 36;
  let s = K.pop(x, y + 6, w, h); opts.forEach(([k, t], j) => { const yy = y + 14 + j * 36, on = LN.sort === k;
    s += btn('ln_so_' + k, '', `<rect class="lit2" x="${x + 6}" y="${yy}" width="${w - 12}" height="32" rx="6" fill="#fff" opacity="0"/>` + (on ? lic('check', x + 16, yy + 8, 16, T.glow, 2.6) : '') + txt(x + 42, yy + 21, t, { s: 14, w: on ? 700 : 500, f: on ? '#f4fbfc' : TXT })); });
  return s;
}
// FAF's servers and the ways to them, as the game has them (launcher/servers.lua): two servers, each reached directly or
// through FAF's relay in Russia: the same server, account and games. LN.srv: main or test; LN.way: 0 direct, 1 the relay.
const LNSRV = { main: { short: 'FAF', name: 'Main server', kept: 'Draiget' }, test: { short: 'FAF test server', name: 'Test server', kept: '' } };
const LNWAY = ['Direct connection', 'Relay in Russia'];
LN.srv = 'main'; LN.way = 0;
const lnShort = () => LNSRV[LN.srv].short + (LN.way ? ' via Russia' : '');
// both groups, the choice in use ticked; another server names the account it keeps a sign-in for
const lnSrvItems = () => [...Object.entries(LNSRV).map(([k, v]) => ({ id: 'ln_srv_' + k, ic: 'server', on: k === LN.srv, t: v.name + (k !== LN.srv && v.kept ? ` (${v.kept})` : '') })), null, ...LNWAY.map((t, i) => ({ id: 'ln_way' + i, ic: i ? 'globe' : 'net', t, on: i === LN.way }))];
// leave FAF's lobby without signing out, or come back to it: in the account menu and in the server menu, not while in a room
const lnConn = () => LN.lobby ? [] : [null, LN.paused ? { id: 'ln_rc', ic: 'refresh', t: 'Reconnect to FAF lobby', c: T.glow } : { id: 'ln_dc', ic: 'power', t: 'Disconnect from FAF lobby', c: '#ffd98a' }];
const LNOFF = ['Disconnected from the FAF lobby.', 'Press Reconnect to go back online.'];
const lnOff = (K, x, y, w) => K.panel(x, y, w, 220, false) + lic('power', x + w / 2 - 18, y + 42, 36, '#ffd98a') + txt(x + w / 2, y + 116, LNOFF[0], { s: 18, w: 700, a: 'middle', f: TXT }) + txt(x + w / 2, y + 142, LNOFF[1], { s: 14, a: 'middle', f: SUB }) + K.chip('ln_rc', x + w / 2 - 66, y + 162, 'Reconnect now', true)[0];
function lnMenuRows(items, x, y, w) { let s = '', yy = y;
  for (const it of items) { if (!it) { s += `<path d="M${x + 14} ${yy + 4}H${x + w - 14}" stroke="#fff" stroke-opacity=".1"/>`; yy += 10; continue; }
    const c = it.red ? '#ff8a7a' : it.c ?? (it.on ? T.glow : TXT);
    s += btn(it.id, '', `<rect class="lit2" x="${x + 6}" y="${yy}" width="${w - 12}" height="34" rx="6" fill="#fff" opacity="0"/>` + lic(it.ic, x + 18, yy + 8, 18, it.red || it.on || it.c ? c : SUB) + txt(x + 48, yy + 22, it.t, { s: 14, w: 600, f: c }) + (it.on ? lic('check', x + w - 34, yy + 9, 16, T.glow, 2.6) : '')); yy += 36; }
  return s; }
const lnMenuH = items => items.reduce((a, it) => a + (it ? 36 : 10), 0);
// the list over the status line's FAF: the servers with the account each keeps a sign-in for, then the ways
function lnServers(K) { const [x, y] = LN.pos.faf || [1500, 1030];
  const items = [...lnSrvItems(), ...lnConn()];
  const w = 280, h = lnMenuH(items) + 16, px = Math.min(x, 1920 - 52 - w), py = y - h - 8;
  return K.pop(px, py, w, h) + lnMenuRows(items, px, py + 8, w); }
function lnAcct(K, R, ty) {
  const items = [{ id: 'ln_a_user', ic: 'user', t: 'My profile' }, null, ...lnSrvItems(), null,
    { id: 'ln_a_prof', ic: 'users', t: 'Profile: Draiget', on: 1 }, { id: 'ln_a_manage', ic: 'gear', t: 'Manage profiles...' }, ...lnConn(), null, { id: 'ln_a_swap', ic: 'refresh', t: 'Switch account' }, { id: 'ln_a_logout', ic: 'logout', t: 'Sign out', red: 1 }];
  const w = 300, x = R - w, y = ty + 74, h = 114 + lnMenuH(items) + 10;
  let s = K.pop(x, y, w, h) + `<circle cx="${x + 38}" cy="${y + 44}" r="22" fill="${T.glow}" fill-opacity=".22" stroke="${T.glow}" stroke-width="1.6"/>` + txt(x + 38, y + 51, 'D', { s: 19, w: 700, a: 'middle', f: '#fff' });
  s += txt(x + 72, y + 38, 'Draiget', { s: 16, w: 700, f: '#f4fbfc' }) + txt(x + 72, y + 58, LN.paused ? `Not connected to ${lnShort()}  ·  #346886` : `Signed in to ${lnShort()}  ·  #346886`, { s: 12.5, f: LN.paused ? '#ffd98a' : SUB });
  s += txt(x + 20, y + 92, '1v1 1240   ·   2v2 1310   ·   Global 1288', { s: 12.5, w: 600, f: TXT }) + `<path d="M${x + 14} ${y + 106}H${x + w - 14}" stroke="#fff" stroke-opacity=".1"/>`;
  return s + lnMenuRows(items, x, y + 112, w);
}
function lnBell(K, R, ty) {
  const w = 440, x = R - 330 - 110, y = ty + 74, n3 = [['users', 'Kazbek_77 invites you', 'to “2v2 on our server, all welcome” on ru-1', '2 min ago', 1, 1], ['download', 'Update 2026.12.005 is ready', 'Restart to update; your settings stay', '1 h ago', 1, 0], ['check', 'Hanna Oasis downloaded', 'Ready for the game you looked at', 'yesterday', 0, 0]], h = 64 + n3.length * 92 + 36;
  let s = K.pop(x, y, w, h) + txt(x + 20, y + 32, 'Notifications', { s: 16, w: 700, f: '#f4fbfc' }) + btn('ln_b_read', '', `<rect x="${x + w - 120}" y="${y + 14}" width="104" height="26" fill="transparent"/>` + txt(x + w - 20, y + 32, 'Mark all read', { s: 13, w: 700, a: 'end', f: T.glow }));
  n3.forEach(([ic, t, d, when, unread, act], j) => { const yy = y + 52 + j * 92;
    s += `<path d="M${x + 14} ${yy}H${x + w - 14}" stroke="#fff" stroke-opacity=".08"/>` + (unread ? `<circle cx="${x + 18}" cy="${yy + 28}" r="4" fill="${T.glow}"/>` : '') + `<circle cx="${x + 48}" cy="${yy + 30}" r="17" fill="#fff" fill-opacity=".07"/>` + lic(ic, x + 38, yy + 20, 20, unread ? T.glow : SUB);
    s += txt(x + 76, yy + 26, t, { s: 14, w: unread ? 700 : 600, f: '#f4fbfc' }) + txt(x + w - 20, yy + 26, when, { s: 12, a: 'end', f: DIM }) + txt(x + 76, yy + 46, d, { s: 12.5, f: SUB });
    if (act) { const [c1, w1] = K.chip('ln_b_join', x + 76, yy + 56, 'Join', true); s += c1 + K.chip('ln_b_no', x + 76 + w1 + 8, yy + 56, 'Dismiss', false)[0]; }
    else if (ic === 'download') s += btn('ln_b_rs', '', `<rect x="${x + 72}" y="${yy + 58}" width="100" height="22" fill="transparent"/>` + txt(x + 76, yy + 72, 'Restart now', { s: 13, w: 700, f: T.glow })); });
  return s + txt(x + 20, y + h - 14, 'Notification settings', { s: 13, w: 600, f: SUB });
}

// ---- Play > Matchmaking: queues with your rating, who is searching, map pools; the party beside them ----
function lnMM(K, M, L, R, ay0, ay1) {
  let s = lnPlayTabs(K, M, L, ay0 + 16);
  const DW = 460, GW = R - L - DW - 24, top = ay0 + 50, Q = [['1v1 Ladder', '1240', 312, 142, '0:48', ['scmp_013', 'scmp_040', 'scmp_007', 'scmp_016']], ['2v2', '1310', 188, 96, '1:20', ['scmp_026', 'scmp_016', 'scmp_007', 'scmp_001']],
    ['4v4 Full Share', '1288', 64, 131, '2:05', ['scmp_009', 'scmp_028', 'scmp_040', 'scmp_001']], ['3v3 Team Matchmaking', '—', 0, 43, '4:30', ['scmp_007', 'scmp_016', 'scmp_026', 'scmp_028']]];
  const cw = (GW - 16) / 2, ch = (ay1 - top - 16) / 2;
  Q.forEach(([t, r, gms, n0, wait, maps], i) => { const x = n(L + (i % 2) * (cw + 16)), y = n(top + Math.floor(i / 2) * (ch + 16)), on = LN.mmq === i;
    let c = K.panel(x, y, cw, ch, on) + K.title(x + 22, y + 40, t, 21) + txt(x + cw - 22, y + 38, gms ? `Your rating ${r}  ·  ${gms} games` : 'Rating after your first 10 games', { s: 13.5, w: 600, a: 'end', f: SUB });
    c += lic('users', x + 22, y + 58, 18, T.glow) + txt(x + 48, y + 73, `${n0} searching now`, { s: 14.5, w: 700, f: TXT }) + lic('clock', x + 210, y + 58, 18, SUB) + txt(x + 236, y + 73, `usual wait ${wait}`, { s: 14, f: SUB });
    const hx = x + 22, hw = cw - 44, hy = y + 92, hh = 44, bins = [3, 6, 11, 18, 24, 21, 14, 9, 5, 2]; bins.forEach((v, k) => { c += `<rect x="${n(hx + k * hw / 10 + 2)}" y="${n(hy + hh - v / 24 * hh)}" width="${n(hw / 10 - 4)}" height="${n(v / 24 * hh)}" rx="2" fill="${k === 4 ? T.glow : '#fff'}" fill-opacity="${k === 4 ? .9 : .16}"/>`; });
    c += txt(hx, hy + hh + 16, '600', { s: 11, f: DIM }) + txt(hx + hw, hy + hh + 16, '2200', { s: 11, a: 'end', f: DIM }) + txt(n(hx + 4.5 * hw / 10), hy + hh + 16, 'you', { s: 11, w: 700, a: 'middle', f: T.glow }) + txt(n(hx + hw / 2), hy + hh + 16, '', {});
    c += K.head(x + 22, y + 184, 'Map pool  ·  ' + (12 + i * 3) + ' maps'); maps.forEach((m, k) => { const mx = x + 22 + k * 86; c += `<image href="${IMG['mp_' + m]}" x="${mx}" y="${y + 194}" width="78" height="78"/>` + txt(mx, y + 288, fitW(LNMAP[m][0], 78, 11.5), { s: 11.5, f: SUB }); });
    c += txt(x + 22 + 4 * 86 + 4, y + 238, '+' + (8 + i * 3), { s: 15, w: 700, f: SUB });
    s += btn('ln_q' + i, '', c);
    s += on ? K.go('ln_qx', x + cw - 222, y + ch - 66, 200, M ? 48 : 44, 'Cancel  0:42') : K.but('ln_qs' + i, x + cw - 172, y + ch - 62, 150, 40, 'Search');
    if (on) s += txt(x + cw - 240, y + ch - 37, 'Searching', { s: 13.5, w: 700, a: 'end', f: T.glow }) + `<circle cx="${x + cw - 330 - 14}" cy="${y + ch - 42}" r="10" fill="none" stroke="#fff" stroke-opacity=".15" stroke-width="3"/><path d="M${x + cw - 344} ${y + ch - 52}a10 10 0 0 1 10 10" fill="none" stroke="${T.glow}" stroke-width="3" stroke-linecap="round"/>`; });
  // party
  const px = R - DW; s += K.big(px, top, DW, ay1 - top) + K.title(px + 22, top + 40, 'Party', 22) + txt(px + DW - 22, top + 38, '2 of 4', { s: 13.5, a: 'end', f: SUB });
  [[0, 'Leader · ready'], [1, 'Ready'], [7, 'Invited · waiting'], [null]].forEach(([p, st], j) => { const y = top + 62 + j * 52; s += K.row(px + 22, y, DW - 44, 44, false);
    if (p == null) { s += btn('ln_inv', 'Invite a friend to the party', lic('plus', px + 36, y + 13, 18, T.glow) + txt(px + 64, y + 27, 'Invite a friend', { s: 14, w: 700, f: T.glow })); return; }
    const P = LNPL[p]; s += cflag(P[1], px + 34, y + 16, 18, 12) + lbNameTxt(px + 60, y + 27, P[0], P[4], roleOf(p), 14.5, 200)[0] + (j === 0 ? lic('crown', px + DW - 160, y + 12, 18, '#ffd47a') : '') + txt(px + DW - 36, y + 27, st, { s: 12.5, a: 'end', f: /waiting/.test(st) ? '#ffd98a' : '#8fe06a' }); });
  let y = top + 290; s += K.head(px + 22, y, 'Factions for this search');
  ['uef', 'cybran', 'aeon', 'seraphim'].forEach((f, k) => { const on = k !== 2, bx = px + 22 + k * 74; s += btn('ln_ff' + k, FACN[f], (M ? `<path class="rim" d="${box(bx, y + 12, 64, 56, 6)}" fill="${on ? '#04080a' : '#000'}" fill-opacity=".7" stroke="${on ? FACC[f] : T.dim}"/>` : `<rect class="rim" x="${bx}" y="${y + 12}" width="64" height="56" rx="10" fill="#fff" fill-opacity="${on ? .08 : .03}" stroke="${on ? FACC[f] : '#fff'}" stroke-opacity="${on ? .9 : .1}" stroke-width="1.6"/>`) + `<g opacity="${on ? 1 : .35}">${flag(f, FACC[f], bx + 20, y + 20, 24)}</g>` + txt(bx + 32, y + 62, FACN[f], { s: 10.5, w: 700, a: 'middle', f: on ? TXT : DIM })); });
  s += txt(px + 22, y + 92, 'The queue picks one of the lit factions for you.', { s: 13, f: SUB });
  y += 124; s += K.head(px + 22, y, 'Searching, last 24 h'); const hx = px + 22, hw = DW - 44;
  for (let k = 0; k < 24; k++) { const v = .25 + .75 * Math.max(0, Math.sin((k - 8) / 24 * Math.PI * 2) * .5 + .5); s += `<rect x="${n(hx + k * hw / 24 + 1)}" y="${n(y + 82 - v * 60)}" width="${n(hw / 24 - 3)}" height="${n(v * 60)}" rx="2" fill="${k === 19 ? T.glow : '#fff'}" fill-opacity="${k === 19 ? .9 : .16}"/>`; }
  s += txt(hx, y + 100, '00:00', { s: 11, f: DIM }) + txt(hx + hw, y + 100, 'now', { s: 11, a: 'end', f: T.glow }) + txt(px + 22, y + 130, 'Busiest now: queues fill fastest in the evening.', { s: 13, f: SUB });
  s += txt(px + 22, ay1 - 24, 'The whole party queues together and plays on one team.', { s: 13, f: SUB });
  return s;
}

// ---- Chat: channels, the conversation, who is here ----
function lnChat(K, M, L, R, ay0, ay1) {
  const CW = 300, UW = 340, MX = L + CW + 18, MW = R - L - CW - UW - 36, top = ay0 + 6; let s = K.big(L, top, CW, ay1 - top) + K.big(MX, top, MW, ay1 - top) + K.big(R - UW, top, UW, ay1 - top);
  s += K.head(L + 20, top + 34, 'Channels'); const ch = [['hash', '#aeolus', '312', 0], ['hash', '#newbie', '88', 0], ['hash', '#clan-SNF', '12', 3], ['user', 'Kazbek_77', '', 2], ['user', 'Nadir', '', 0]];
  let y = top + 50; ch.forEach(([ic, t, c, un], j) => { if (j === 3) { s += K.head(L + 20, y + 22, 'Private'); y += 34; } const on = LN.chan === j;
    s += btn('ln_ch' + j, '', K.row(L + 12, y, CW - 24, 38, on) + lic(ic, L + 26, y + 10, 18, on ? T.glow : SUB) + txt(L + 54, y + 25, t, { s: 14.5, w: on || un ? 700 : 500, f: on ? '#f4fbfc' : TXT }) + (c ? txt(L + CW - (un ? 62 : 30), y + 25, c, { s: 12, a: 'end', f: DIM }) : '') +
      (un ? `<rect x="${L + CW - 54}" y="${y + 10}" width="24" height="18" rx="9" fill="${T.glow}"/>` + txt(L + CW - 42, y + 23.5, un, { s: 11.5, w: 700, a: 'middle', f: '#061014' }) : '')); y += 44; });
  s += K.field(L + 12, ay1 - 52, CW - 24, 38, false) + lic('plus', L + 26, ay1 - 42, 17, SUB) + txt(L + 52, ay1 - 28, 'Join a channel', { s: 14, f: DIM });
  // the conversation
  s += txt(MX + 22, top + 36, '#aeolus', { s: 18, w: 700, f: '#f4fbfc' }) + txt(n(MX + 22 + mw('#aeolus', 18, 700) + 12), top + 36, '312 here  ·  FAF’s main channel: be kind, no spam', { s: 13, f: SUB });
  s += M ? hair(MX + 14, top + 54, MX + MW - 14, top + 54, .45) : `<path d="M${MX} ${top + 54.5}H${MX + MW}" stroke="#fff" stroke-opacity=".08"/>`;
  const msgs = [['19:02', 14, 'Seton’s tonight at 20:00, casting it on stream'], ['19:03', 7, 'gl! anyone for 2v2 on our server? ru-1 has seats'], ['19:03', 1, 'Draiget: joining yours, give me a sec', 1], ['19:04', 3, 'server games are cheating, p2p or nothing'], ['19:04', 14, 'Tuskhorn, keep it civil please'],
    [null, 'Kazbek_77 invited you to “2v2 on our server, all welcome”'], ['19:05', 10, 'new patch notes are up, the Jester change is big'], ['19:06', 11, 'how do i get the map generator to work?'], ['19:06', 8, 'tank_kid: Vault, then Map generator, it downloads what it needs'], ['19:07', 2, 'brb']];
  { const say = ['anyone up for a 1v1?', 'the new water looks great', 'gg all, close one', 'who hosts dual gap?', 'my rating dropped 40 today, new keyboard', 'watch the replay, minute 14', 'lf2m Open Palms', 'ping is fine here', 'brb food', 'who wants coop, Red Flag hard', 'nice nuke', 'that was my nuke :(']; msgs.unshift(...Array.from({ length: 26 }, (_, i) => [`18:${String(20 + i).padStart(2, '0')}`, 16 + (i * 7) % 40, say[(i * 5) % 12]])); if (LN.said) msgs.push(...LN.said); }
  y = top + 90; const hd = s; s = ''; msgs.forEach(([t, p, m, men]) => { if (t == null) { s += K.row(MX + 16, y - 20, MW - 32, 34, true) + lic('users', MX + 28, y - 12, 16, T.glow) + txt(MX + 52, y + 2, p, { s: 13.5, w: 600, f: TXT }) + K.chip('ln_cj', MX + MW - 100, y - 18, 'Join', true)[0]; y += 46; return; }
    if (men) s += `<rect x="${MX + 14}" y="${y - 19}" width="${MW - 28}" height="28" rx="4" fill="${T.glow}" opacity=".1"/><rect x="${MX + 14}" y="${y - 19}" width="3" height="28" fill="${T.glow}"/>`;
    const P = LNPL[p], mod = p === 14, nx = MX + (mod ? 88 : 70); s += txt(MX + 24, y, t, { s: 12.5, f: DIM }) + (mod ? `<g>${title('Moderator')}${lic('shield', MX + 68, y - 13, 15, '#ffd47a')}</g>` : '');
    const [ng, nw] = lbNameTxt(nx, y, P[0], P[4], mod ? 'host' : roleOf(p), 14, 220); s += ng + txt(n(nx + nw + 10), y, m, { s: 14, f: P[5] === 'foe' ? SUB : TXT }); y += 42; });
  s = hd + sbox('lnchat', MX + 6, top + 58, MW - 10, ay1 - 92 - top - 58, y - top - 78, s, { end: 1 });
  s += txt(MX + 18, ay1 - 70, 'Enter sends  ·  Shift+Enter: new line  ·  /w name: private message', { s: 12, f: DIM });
  s += K.field(MX + 16, ay1 - 56, MW - 32 - 124, 40, true) + txt(MX + 34, ay1 - 30, 'Write to #aeolus', { s: 14, f: DIM }) + `<rect x="${n(MX + 34 + mw('Write to #aeolus', 14) + 4)}" y="${ay1 - 45}" width="1.5" height="18" fill="${T.core}"/>` + K.go('ln_send', MX + MW - 132, ay1 - (M ? 62 : 56), 116, M ? 48 : 40, 'Send');
  // who is here
  const ux = R - UW; y = top + 34; const grp = [['Friends  ·  2 online', [1, 7]], ['Moderators', [14]], ['Players  ·  309', [10, 4, 8, 13, 2, 11, 3, 12, ...Array.from({ length: 40 }, (_, i) => 16 + i)]]], h2 = s, u0 = y - 22; s = '';
  grp.forEach(([h, ps]) => { s += K.head(ux + 20, y, h); y += 14; ps.forEach(p => { const P = LNPL[p], foe = P[5] === 'foe';
    s += `<g opacity="${foe ? .65 : 1}">` + cflag(P[1], ux + 20, y + 8, 18, 12) + lbNameTxt(ux + 46, y + 18, P[0], P[4], p === 14 ? 'host' : roleOf(p), 14, 210)[0] + txt(ux + 46, y + 36, P[7], { s: 12, f: /In game/.test(P[7]) ? '#8fe06a' : DIM }) + txt(ux + UW - 20, y + 18, P[2], { s: 12, a: 'end', f: DIM }) + '</g>'; y += 46; }); y += 16; });
  return h2 + sbox('lnusers', ux + 4, u0, UW - 8, ay1 - u0 - 10, y - u0, s);
}

// shared: sub-tabs for a page (Leaderboards, Replays, Vault), underlined or pill to the measured word
function lnSubTabs(K, M, L, y0, tabs, cur, pre) {
  let s = '', x = L; tabs.forEach(([t, c], i) => { const tw = K.tabW(t), cw = c ? mw(c, 11.5, 700) + 16 : 0, w = tw + 36 + cw, on = cur === i;
    s += btn(pre + i, '', `<rect x="${x}" y="${y0 - 22}" width="${w}" height="36" fill="transparent"/>` + (M ? K.tabT(x + 2, y0, t, on) : (on ? `<rect x="${x}" y="${y0 - 21}" width="${w}" height="34" rx="17" fill="${T.glow}"/>` : '') + txt(x + 18, y0 + 1, t, { s: 15, w: 600, f: on ? '#061014' : '#c3ced1' })) +
      (c ? txt(x + (M ? 12 : 26) + tw, y0 + (M ? 0 : 1), c, { s: 11.5, w: 700, f: on && !M ? '#061014' : SUB }) : '')) + (M && on ? K.ul(x + 2, y0 + 11, tw) : ''); x += w; });
  return s;
}

// ---- Leaderboards: queue tabs, the table with you pinned, your standing ----
function lnBoards(K, M, L, R, ay0, ay1) {
  const y0 = ay0 + 16; let s = lnSubTabs(K, M, L, y0, [['1v1'], ['2v2'], ['4v4 Full Share'], ['Global']], LN.lbq, 'ln_lq');
  s += txt(R, y0, 'Season 2026.4  ·  ends in 9 days', { s: 13.5, w: 600, a: 'end', f: SUB });
  const DW = 460, TW = R - L - DW - 24, top = ay0 + 44;
  s += K.field(L, top, 300, 34, false) + lic('search', L + 13, top + 9, 17, SUB) + txt(L + 40, top + 22, 'Find a player', { s: 14, f: DIM });
  { let cx = L + 316; for (const [k, t] of [['all', 'Everyone'], ['fr', 'Friends'], ['cl', 'My clan'], ['co', 'Germany']]) { const [c, w] = K.chip('ln_lf_' + k, cx, top + 2, t, k === 'all'); s += c; cx += w + 6; } }
  const cols = [['#', 70, 'end'], ['Player', 0, 'start'], ['Rating', 90, 'end'], ['Games', 80, 'end'], ['Win rate', 150, 'start'], ['30 days', 130, 'start'], ['Last game', 110, 'end']];
  const fixed = cols.reduce((a, [, w]) => a + w, 0), pw = TW - fixed - 24; let cx = L + 12; const X = cols.map(([, w]) => { const a = cx; cx += w || pw; return a; });
  s += K.back(L - 8, top + 42, TW + 26, ay1 - top - 42);
  let y = top + 50; s += K.sec(L, y, TW, 30); cols.forEach(([t, w, a], k) => { s += txt(a === 'end' ? X[k] + (w || pw) - 8 : X[k] + 8, y + 20, t, { s: 12.5, w: 700, a, f: t === 'Rating' ? T.glow : SUB }); }); s += lic('chev', n(X[2] + 82 - mw('Rating', 12.5, 700) - 16), y + 9, 12, T.glow, 2.6);
  const rows = [[1, 14, 2210, 5120, 61], [2, 10, 2144, 4410, 58], [3, 6, 2087, 3120, 57], [4, 1, 2031, 2306, 55], [5, 12, 1998, 980, 60], [6, 4, 1972, 1520, 54], [7, 13, 1940, 701, 56], [8, 8, 1921, 520, 53], [9, 9, 1904, 1730, 52], [10, 3, 1888, 960, 51], [11, 15, 1876, 260, 59], [12, 5, 1860, 388, 50], ...Array.from({ length: 48 }, (_, i) => [13 + i, 16 + i, 1856 - i * 7, 200 + (i * 613) % 3000, 46 + (i * 5) % 14])];
  y += 38; const RH = 46;
  const row = ([rk, p, r, gm, wr], yy, me) => { const P = LNPL[p]; let c = K.row(L, yy, TW, RH - 4, me), cy = yy + (RH - 4) / 2 + 5;
    c += rk <= 3 ? lic('trophy', X[0] + 40, cy - 16, 18, ['#ffd47a', '#cfd8db', '#d9955a'][rk - 1]) : txt(X[0] + 62, cy, rk.toLocaleString('en'), { s: 14, w: 700, a: 'end', f: me ? T.glow : TXT });
    c += cflag(P[1], X[1] + 8, cy - 11, 18, 12) + lbNameTxt(X[1] + 34, cy, P[0], P[4], roleOf(p), 14, pw - 40)[0];
    c += txt(X[2] + 82, cy, r, { s: 14, w: 700, a: 'end', f: '#f4fbfc' }) + txt(X[3] + 72, cy, gm.toLocaleString('en'), { s: 13.5, a: 'end', f: SUB });
    c += `<rect x="${X[4] + 8}" y="${cy - 9}" width="90" height="6" rx="3" fill="#fff" fill-opacity=".12"/><rect x="${X[4] + 8}" y="${cy - 9}" width="${n(90 * wr / 100)}" height="6" rx="3" fill="${wr >= 55 ? '#8fe06a' : T.glow}"/>` + txt(X[4] + 106, cy, wr + ' %', { s: 13, w: 600, f: TXT });
    const sp = Array.from({ length: 12 }, (_, k) => r - 60 + Math.sin(k / 2 + p) * 20 + k * (p % 3 ? 4 : -2)), mn = Math.min(...sp), mx2 = Math.max(...sp), up = sp[11] >= sp[0];
    c += `<path d="${sp.map((v, k) => `${k ? 'L' : 'M'}${n(X[5] + 8 + k * 7)} ${n(cy - (v - mn) / (mx2 - mn || 1) * 14)}`).join('')}" fill="none" stroke="${up ? '#8fe06a' : '#ff8a7a'}" stroke-width="1.6"/>` + txt(X[5] + 122, cy, (up ? '+' : '−') + Math.abs(Math.round(sp[11] - sp[0])), { s: 12, w: 700, a: 'end', f: up ? '#8fe06a' : '#ff8a7a' });
    c += txt(X[6] + 102, cy, ['2 h ago', 'today', '1 day ago', '3 h ago', 'today', '5 days ago'][p % 6], { s: 13, a: 'end', f: SUB });
    return c; };
  s += sbox('lnrank' + LN.lbq, L - 2, y - 2, TW + 18, ay1 - y - 56, rows.length * RH + 2, rows.map((r, k) => row(r, y + k * RH, false)).join(''), { bar: 9 }) + (M ? hair(L, ay1 - 51, L + TW, ay1 - 51, .4) : '') + row([4812, 0, 1240, 812, 49], ay1 - 44, true);
  // your standing
  const px = R - DW; s += K.big(px, top, DW, ay1 - top) + K.title(px + 22, top + 40, 'Your standing', 21);
  [['Rank', '4,812'], ['Top', '38 %'], ['Rating', '1240'], ['Best', '1302']].forEach(([k, v], j) => { const bx = px + 22 + j * 104; s += txt(bx, top + 72, k, { s: 12.5, f: SUB }) + txt(bx, top + 100, v, { s: 22, w: 700, f: j === 1 ? T.glow : '#f4fbfc' }); });
  let yy = top + 134; s += K.head(px + 22, yy, 'Rating, last 40 games'); const cw = DW - 44, chh = 120, pts = Array.from({ length: 40 }, (_, k) => 1180 + k * 1.6 + Math.sin(k / 3) * 26 + Math.cos(k / 7) * 14), mn = Math.min(...pts), mx2 = Math.max(...pts);
  const P2 = pts.map((v, k) => `${n(px + 22 + k / 39 * cw)} ${n(yy + 16 + chh - (v - mn) / (mx2 - mn) * chh)}`); s += `<path d="M${P2.join('L')}L${px + 22 + cw} ${yy + 16 + chh}L${px + 22} ${yy + 16 + chh}Z" fill="${T.glow}" opacity=".12"/><path d="M${P2.join('L')}" fill="none" stroke="${T.glow}" stroke-width="2"/>`;
  s += txt(px + 22, yy + chh + 34, Math.round(mn), { s: 11, f: DIM }) + txt(px + 22 + cw, yy + chh + 34, 'now ' + Math.round(pts[39]), { s: 11, w: 700, a: 'end', f: T.glow });
  yy += chh + 66; s += K.head(px + 22, yy, 'Everyone in 1v1, by rating'); const bins = [2, 5, 11, 19, 27, 31, 26, 18, 10, 5, 2, 1];
  bins.forEach((v, k) => { s += `<rect x="${n(px + 22 + k * cw / 12 + 2)}" y="${n(yy + 16 + 100 - v / 31 * 100)}" width="${n(cw / 12 - 4)}" height="${n(v / 31 * 100)}" rx="2" fill="${k === 5 ? T.glow : '#fff'}" fill-opacity="${k === 5 ? .9 : .16}"/>`; });
  s += txt(px + 22, yy + 134, '0', { s: 11, f: DIM }) + txt(px + 22 + cw, yy + 134, '2400', { s: 11, a: 'end', f: DIM }) + txt(n(px + 22 + 5.5 * cw / 12), yy + 134, 'you', { s: 11, w: 700, a: 'middle', f: T.glow });
  return s;
}

// ---- Replays: online vault, local, live; the list with your result; the chosen one's teams and rating change ----
// a hidden length: two pairs of bars and a colon, centred on the clock icon beside it (text dashes sit low)
const lnTimeMask = (x, cy) => [0, 8, 22, 30].map(dx => `<rect x="${x + dx}" y="${cy - 1}" width="6" height="2" rx="1" fill="${DIM}"/>`).join('') + `<circle cx="${x + 17}" cy="${cy - 3}" r="1.3" fill="${DIM}"/><circle cx="${x + 17}" cy="${cy + 3}" r="1.3" fill="${DIM}"/>`;
function lnReplays(K, M, L, R, ay0, ay1) {
  const y0 = ay0 + 16; let s = lnSubTabs(K, M, L, y0, [['Online vault'], ['On this PC', '124'], ['Live games', '6']], LN.rt, 'ln_rt');
  const DW = 500, TW = R - L - DW - 24, top = ay0 + 44;
  s += K.field(L, top, 300, 34, false) + lic('search', L + 13, top + 9, 17, SUB) + txt(L + 40, top + 22, 'Player, map or replay ID', { s: 14, f: DIM });
  { let cx = L + 316; for (const [k, t, on] of [['me', 'My games', 1], ['fr', 'With friends', 0], ['rt', 'Rated', 0], ['wk', 'This week', 0]]) { const [c, w] = K.chip('ln_rf_' + k, cx, top + 2, t, !!on, { x: on ? 1 : 0 }); s += c; cx += w + 6; } }
  const RP = [['scmp_009', '4v4 Seton’s, 1200+ please', [0, 1, 4, 9], [14, 10, 8, 13], 'Win', '42:13', '2 h ago', '+12'], ['scmp_040', 'The Ditch 1v1', [0], [5], 'Loss', '18:40', 'yesterday', '−9'], ['scmp_026', 'Vya-3 2v2, no rush 10', [0, 7], [12, 3], 'Win', '27:55', 'yesterday', '+8'],
    ['scmp_028', 'Hanna Oasis FFA', [0, 3, 4, 5], [6, 7, 11, 2], '3rd', '51:02', '2 days ago', '—'], ['scmp_013', 'Winter Duel 1v1', [0], [11], 'Win', '09:12', '3 days ago', '+3'], ['scmp_024', 'Crossfire Canal 3v3', [0, 2, 15], [5, 11, 8], 'Loss', '33:20', '4 days ago', '−11'], ['scmp_001', 'Burial Mounds co-op', [0, 6], [], 'Done', '48:30', '6 days ago', '—']];
  const RPX = [['47:05', '21 Dec, 16:31', 'Rated · global', [], 'FAF 3841', 14, 28104412], ['19:02', '20 Dec, 22:10', 'Rated · 1v1', [], 'FAF 3841', 3, 28101187], ['31:40', '20 Dec, 19:55', 'Rated · global', [], 'FAF 3840', 6, 28099520],
    ['58:44', '19 Dec, 21:03', 'Unrated', ['BlackOps Unleashed'], 'FAF 3840', 9, 28093011], ['09:30', '18 Dec, 20:12', 'Rated · 1v1', [], 'FAF 3839', 1, 28088456], ['36:18', '17 Dec, 23:40', 'Rated · global', [], 'FAF 3839', 4, 28083390], ['50:02', '15 Dec, 18:05', 'Unrated · co-op', [], 'FAF 3836', 2, 28071942]];
  Object.keys(LNMAP).slice(8, 30).forEach((m, i) => { const w = Math.min(4, Math.ceil(MAPD[m][2] / 2)) || 1, res = i % 3 === 1 ? 'Loss' : 'Win', mm = 12 + (i * 17) % 40, ss = String((i * 23) % 60).padStart(2, '0'); RP.push([m, `${LNMAP[m][0]} ${w}v${w}`, [0, ...Array.from({ length: w - 1 }, (_, j) => 17 + i + j)], Array.from({ length: w }, (_, j) => 40 + (i + j) % 38), res, `${mm}:${ss}`, `${8 + i * 2} days ago`, res === 'Win' ? '+' + (6 + i % 7) : '−' + (5 + i % 8)]); RPX.push([`${mm + 3}:${ss}`, `${1 + (i * 5) % 14} Dec, 20:${10 + i}`, w === 1 ? 'Rated · 1v1' : 'Rated · global', [], 'FAF 3836', 1 + i, 28070000 - i * 3211]); });
  // results stay hidden until asked for (on by default, also in Settings > General), so replays can be watched on stream
  const hid = lnSt('spoil'), seen = i => !hid || LN.peek.has(i);
  { const t = hid ? 'Results hidden' : 'Results shown', w = mw(t, 13.5, M ? 700 : 600) + (M ? 26 : 30) + 20; s += K.chip('ln_spoil', L + TW - w, top + 2, t, hid, { ic: hid ? 'eyeoff' : 'eye', w: mw(t, 13.5, M ? 700 : 600), tip: hid ? 'Who won and the rating changes stay hidden, so you can watch on stream without spoilers. Click to show them' : 'Click to hide who won and the rating changes' })[0]; }
  if (LN.paused && LN.rt === 2) return s + lnOff(K, L, top + 50, TW) + K.big(R - DW, top - 6, DW, ay1 - top + 6); // live games come from FAF's lobby
  s += K.back(L - 8, top + 42, TW + 26, ay1 - top - 42); let y = top + 50; const RH = 66;
  const mask = (x, y, w, id, tip) => btn(id, tip, (M ? `<path class="rim" d="${box(x, y, w, 24, 4)}" fill="#04080a" fill-opacity=".8" stroke="${T.dim}" stroke-dasharray="3 3"/>` : `<rect class="rim" x="${x}" y="${y}" width="${w}" height="24" rx="12" fill="#fff" fill-opacity=".06" stroke="#fff" stroke-opacity=".18" stroke-dasharray="3 3"/>`) + lic('eyeoff', x + 9, y + 5, 14, SUB, 2.2) + txt(x + 29, y + 16.5, 'Hidden', { s: 12, w: 700, f: SUB }));
  const peeks = [], rh0 = s, ry0 = y; s = '';
  RP.forEach(([m, t, a, b, res, len, when, d], i) => { const on = LN.rsel === i, rc = res === 'Win' ? '#8fe06a' : res === 'Loss' ? '#ff8a7a' : SUB;
    let c = K.row(L, y, TW, RH - 6, on) + `<rect class="hov" x="${L}" y="${y}" width="${TW}" height="${RH - 6}" rx="8" fill="#fff"/>` + `<image href="${IMG['mp_' + m]}" x="${L + 10}" y="${y + 7}" width="46" height="46"/>`;
    c += txt(L + 70, y + 25, t, { s: 15, w: 700, f: '#f4fbfc' }) + txt(L + 70, y + 46, fitW(a.map(p => LNPL[p][0]).join(', ') + (b.length ? '   vs   ' + b.map(p => LNPL[p][0]).join(', ') : ''), TW - 400, 12.5), { s: 12.5, f: SUB });
    const rx = L + TW; if (seen(i)) c += (M ? `<path d="${box(rx - 300, y + 17, 56, 24, 4)}" fill="${rc}" fill-opacity=".16" stroke="${rc}" stroke-opacity=".7"/>` : `<rect x="${rx - 300}" y="${y + 17}" width="56" height="24" rx="12" fill="${rc}" fill-opacity=".18"/>`) + txt(rx - 272, y + 34, res, { s: 12.5, w: 700, a: 'middle', f: rc });
    else peeks.push(mask(rx - 310, y + 17, 92, 'ln_peek' + i, 'Show this replay’s result'));
    c += txt(rx - 196, y + 34, seen(i) ? d : '', { s: 14, w: 700, a: 'end', f: d.startsWith('+') ? '#8fe06a' : d.startsWith('−') ? '#ff8a7a' : DIM }) + lic('clock', rx - 180, y + 21, 14, DIM) + (seen(i) ? txt(rx - 160, y + 34, len, { s: 13, f: TXT }) : lnTimeMask(rx - 160, y + 28)) + txt(rx - 14, y + 34, when, { s: 12.5, a: 'end', f: SUB });
    s += btn('ln_rp' + i, '', c).replace('class="b"', 'class="row b"'); y += RH; });
  s += peeks.join(''); s = rh0 + sbox('lnrep', L - 2, ry0 - 2, TW + 18, ay1 - ry0 + 2, y - ry0 + 46, s + `<circle cx="${n(L + TW / 2 - mw('Loading older games…', 13) / 2 - 16)}" cy="${y + 15}" r="6" fill="none" stroke="${T.glow}" stroke-width="2" stroke-dasharray="20 18"/>` + txt(L + TW / 2, y + 20, 'Loading older games…', { s: 13, a: 'middle', f: DIM }), { bar: 9 });
  // the chosen replay: map and result, then its facts as tiles (icon, label, value; the detail in the tooltip), the teams, Watch
  const [m, t, a, b, res, len, when, d] = RP[LN.rsel], [real, played, rated, mods, ver, views, rid] = RPX[LN.rsel], px = R - DW, ms = 132, _ = LN.rid = rid, rc = res === 'Win' ? '#8fe06a' : res === 'Loss' ? '#ff8a7a' : SUB;
  s += K.big(px, top - 6, DW, ay1 - top + 6) + `<image href="${IMG['mp_' + m]}" x="${px + 18}" y="${top + 12}" width="${ms}" height="${ms}"/>` + (M ? `<path d="${box(px + 18, top + 12, ms, ms, 6)}" fill="none" stroke="${T.dim}"/>` : '');
  const hx = px + ms + 34, hw = px + DW - 18 - hx;
  s += K.title(hx, top + 40, fitW(t, hw, 20, 700), 20) + txt(hx, top + 64, fitW(`${LNMAP[m][0]}  ·  ${LNMAP[m][1]} km  ·  ${a.length + b.length} players`, hw, 13), { s: 13, f: SUB });
  if (!seen(LN.rsel)) { s += mask(hx, top + 80, 92, 'ln_peek' + LN.rsel, 'Show this replay’s result') + txt(hx + 104, top + 97, 'Result hidden while you watch', { s: 12.5, f: DIM }) + txt(hx, top + 128, when, { s: 12.5, f: DIM }); }
  else { const rw = mw(res, 12.5, 700) + 28; s += (M ? `<path d="${box(hx, top + 80, rw, 24, 4)}" fill="${rc}" fill-opacity=".16" stroke="${rc}" stroke-opacity=".7"/>` : `<rect x="${hx}" y="${top + 80}" width="${n(rw)}" height="24" rx="12" fill="${rc}" fill-opacity=".18"/>`) + txt(hx + rw / 2, top + 97, res, { s: 12.5, w: 700, a: 'middle', f: rc });
    if (d !== '—') s += txt(hx + rw + 10, top + 97, d + ' rating', { s: 13, w: 700, f: d.startsWith('+') ? '#8fe06a' : '#ff8a7a' });
    s += txt(hx, top + 128, when, { s: 12.5, f: DIM }); }
  const sec = v => v.split(':').reduce((x, y) => x * 60 + +y, 0), slow = sec(real) - sec(len), mm = v => `${Math.floor(v / 60)} min ${v % 60} s`;
  const sh = seen(LN.rsel), hideTip = 'Hidden with the result: a short game gives the ending away';
  const tiles = [['clock', 'Game time', sh ? len : 'Hidden', sh ? 'How long the battle lasted in the game’s own clock' : hideTip],
    ['timer', 'Real time', sh ? real : 'Hidden', !sh ? hideTip : slow > 0 ? `On the wall clock: ${mm(slow)} longer than game time, from slow sim speed and pauses` : 'On the wall clock: the game ran at full speed'],
    ['calendar', 'Played', played, `Started ${played} (your time), ${when}`],
    ['trophy', 'Rating', rated, /^Rated/.test(rated) ? 'Counted for ratings: the changes are beside each player' : 'Not counted for ratings'],
    ['shield', 'Featured mod', /co-op/.test(rated) ? 'Co-op' : 'FAF', 'The game rules the game was played with'],
    ['blocks', 'Sim mods', mods.length ? mods.length + (mods.length > 1 ? ' mods' : ' mod') : 'None', mods.length ? 'Sim mods: ' + mods.join(', ') + ' (downloaded when you watch)' : 'No sim mods: plays with the game’s own rules'],
    ['tag', 'Game version', ver, `Recorded with the game files ${ver}; this build plays it back`],
    ['eye', 'Watched', views + (views === 1 ? ' time' : ' times'), 'How often players have watched it in the vault'],
    ['hash', 'Replay ID', String(rid), 'Click to copy the replay ID']];
  const tg = 8, tw = (DW - 36 - 2 * tg) / 3, th = 46; let ty = top + ms + 26;
  tiles.forEach(([ic, k, v, tip], j) => { const x = n(px + 18 + (j % 3) * (tw + tg)), y = ty + Math.floor(j / 3) * (th + 6);
    s += btn('ln_fact' + j, tip, K.row(x, y, tw, th, false) + lic(ic, x + 10, y + 15, 16, k === 'Rating' && /^Rated/.test(v) ? '#ffcf3a' : T.glow, 2) + txt(x + 34, y + 19, k, { s: 11.5, w: 600, f: DIM }) + txt(x + 34, y + 37, fitW(v, tw - 42, 13.5, 700), { s: 13.5, w: 700, f: TXT }) + (k === 'Real time' && sh && slow > 0 ? txt(x + 40 + mw(v, 13.5, 700), y + 37, `+${Math.floor(slow / 60)}:${String(slow % 60).padStart(2, '0')}`, { s: 12, w: 600, f: '#ffc04a' }) : '')); });
  y = ty + 3 * (th + 6) + 18; [[a, !seen(LN.rsel) ? 'Team 1' : res === 'Win' ? 'Winners' : 'Team 1'], [b, !seen(LN.rsel) ? 'Team 2' : res === 'Win' ? 'Lost' : 'Team 2']].forEach(([ps, h], k) => { if (!ps.length) return; s += K.head(px + 18, y, h); y += 10;
    ps.forEach((p, j) => { const P = LNPL[p], dd = (k === 0) === (res === 'Win') ? 12 - j * 2 : -(9 + j); s += K.row(px + 18, y, DW - 36, 28, false) + cflag(P[1], px + 28, y + 8, 18, 12) + lbNameTxt(px + 54, y + 19, P[0], P[4], roleOf(p), 14, 200)[0] + txt(px + DW - 96, y + 19, P[2], { s: 13, a: 'end', f: SUB }) + (/^Rated/.test(rated) && seen(LN.rsel) ? txt(px + DW - 30, y + 19, (dd > 0 ? '+' : '−') + Math.abs(dd), { s: 13.5, w: 700, a: 'end', f: dd > 0 ? '#8fe06a' : '#ff8a7a' }) : ''); y += 32; }); y += 14; });
  const jy = ay1 - (M ? 72 : 60); s += K.go('ln_watch2', px + 18, jy, DW - 36 - 112, M ? 52 : 46, 'Watch');
  for (const [k, ic, tip] of [['dl', 'download', 'Download the replay file'], ['id', 'link', 'Copy the replay ID']]) { const bx = px + DW - 18 - (k === 'dl' ? 104 : 50);
    s += btn('ln_r' + k, tip, (M ? `<path class="rim" d="${box(bx, jy + 3, 48, 46, 6)}" fill="#04080a" fill-opacity=".75" stroke="${T.dim}"/>` : `<rect class="rim" x="${bx}" y="${jy}" width="48" height="46" rx="10" fill="#fff" fill-opacity=".07" stroke="#fff" stroke-opacity=".12"/>`) + lic(ic, bx + 13, jy + (M ? 15 : 12), 22, TXT)); }
  return s;
}

function lnClick(id) {
  const f = LN.f, tg = (set, v) => set.has(v) ? set.delete(v) : set.add(v);
  const sx = id.match(/^ln_sx_(\w+?)(?:_(s?)(\d+))?$/), hs = LN.hd;
  if (id === 'ln_close') { LN.menu = null; LN.fopen = false; }
  else if (id === 'ln_eye') { LN.watch = true; LN.menu = null; } else if (id === 'ln_unwatch') LN.watch = false; else if (id === 'ln_tx') LN.toast = null;
  else if (id === 'ln_dc') { LN.paused = true; LN.menu = null; } else if (id === 'ln_rc') { LN.paused = false; LN.menu = null; }
  else if (id === 'ln_set') { LN.page = 'set'; LN.menu = null; LN.fopen = false; }
  else if (/^ln_sc\d/.test(id)) LN.scat = +id.slice(5);
  else if (sx) { const [, k, sl, i] = sx, row = LNSET.flatMap(c => c[4]).find(r => r[1] === k);
    if (!row || row[0] === 'sel' || row[0] === 'path' || row[0] === 'btnv') return true;
    if (row[0] === 'tog') { LN.st[k] = !lnSt(k); if (k === 'spoil') LN.peek.clear(); } else if (row[0] === 'sld') LN.st[k] = Math.round(row[4][0] + (row[4][1] - row[4][0]) * +i / 10);
    else if (k === 'look') LN.look = +i ? 'modern' : 'metal'; else if (k === 'fac') V.fac = LNFAC[+i]; else LN.st[k] = +i; }
  else if (id === 'ln_host') LN.hostOpen = true; else if (id === 'ln_hclose') LN.hostOpen = false; else if (id === 'ln_hcreate') lnHost();
  else if (id === 'ln_hmap') { const ks = Object.keys(LNMAP); hs.m = ks[(ks.indexOf(hs.m) + 1) % ks.length]; } else if (id === 'ln_hvault') { LN.hostOpen = false; LN.page = 'vault'; LN.vt = 0; LN.vsel = Object.keys(LNMAP).indexOf(hs.m); }
  else if (/^ln_hk_/.test(id)) hs.kind = LNHK[+id.slice(6)]; else if (/^ln_hv_/.test(id)) hs.vis = +id.slice(6); else if (/^ln_hr_/.test(id)) hs.rr = +id.slice(6); else if (/^ln_hm_/.test(id)) hs.mod = +id.slice(6);
  else if (id === 'ln_hrated') hs.rated = !hs.rated; else if (id === 'ln_hobs') hs.obs = !hs.obs;
  else if (id === 'ln_lret') { LN.toast = null; go('lobby'); return true; } else if (id === 'ln_lclose') { LN.lobby = null; LN.toast = null; }
  else if (id === 'ln_send') (LN.said ??= []).push(['19:08', 0, 'on my way']); else if (/^ln_vm\d/.test(id)) LN.vsel = +id.slice(5); else if (/^ln_md\d/.test(id)) LN.msel = +id.slice(5); else if (/^ln_mdon\d/.test(id)) { const r = LNMODS[+id.slice(7)]; r[6] = r[6] ? 0 : 1; }
  else if (id === 'ln_mdgo') { const r = LNMODS[LN.msel]; if (r[2] === 'UI' || !r[6]) r[6] = r[6] && r[2] === 'UI' ? 0 : 1; else LN.hostOpen = true; }
  else if (id === 'ln_vhost') { const m = LN.vt === 2 ? Object.keys(LNMAP)[(LN.gen.pl * 3 + LN.gen.sz + LN.gen.ter) % 8] : Object.keys(LNMAP)[LN.vsel]; if (LN.lobby) { const lb = LN.lobby; lb.m = m; lb.seats = LNPLY[m]; const ex = lb.joined.splice(lb.seats); lb.obs = (lb.obs || []).concat(ex); lb.ready = Math.min(lb.ready, lb.joined.length - 1); LN.toast = { t: 'Map changed in your lobby', sub: LNMAP[m][0] + (ex.length ? `: ${ex.length} moved to watch, no seat left` : ': players are told'), at: Date.now() }; } else { hs.m = m; LN.hostOpen = true; } }
  else if (/^ln_gp_/.test(id)) LN.gen.pl = +id.slice(6); else if (/^ln_gs_/.test(id)) LN.gen.sz = +id.slice(6); else if (/^ln_gt_/.test(id)) LN.gen.ter = +id.slice(6);
  else if (/^ln_gw_s/.test(id)) LN.gen.water = +id.slice(7) * 10; else if (/^ln_gm_s/.test(id)) LN.gen.mex = +id.slice(7) * 10;
  else if (/^ln_l_/.test(id)) LN.look = id.slice(5);
  else if (/^ln_nav_/.test(id)) { const p = id.slice(7); if (p === 'units') return true; LN.page = p; LN.menu = null; LN.fopen = false; }
  else if (/^ln_tab_/.test(id)) { const p = id.slice(7); if (p !== 'custom' && p !== 'mm' && p !== 'camp') return true; LN.page = p; }
  else if (/^ln_k_/.test(id)) f.kind = id.slice(5);
  else if (id === 'ln_spoil') { LN.st.spoil = !lnSt('spoil'); LN.peek.clear(); } else if (/^ln_peek\d/.test(id)) LN.peek.add(+id.slice(7));
  else if (id === 'ln_rid' || id === 'ln_fact8') navigator.clipboard?.writeText(String(LN.rid)).catch(() => {});
  else if (id === 'ln_ver' || id === 'ln_book') { LN.cl = 0; LN.clS = 0; LN.menu = null; } else if (/^ln_clv\d/.test(id)) { LN.cl = +id.slice(6); LN.clS = 0; } else if (id === 'ln_clx') LN.cl = null;
  else if (id === 'ln_clcopy') navigator.clipboard?.writeText('scfa-re 2026.12.004 x64 6b48060').catch(() => {});
  else if (id === 'ln_fa' || id === 'ln_clfa') { LN.cl = null; PNS.v = Math.max(0, PN_LIST.findIndex(p => p[0] === 3841)); go('patchnotes'); return true; }
  else if (id === 'ln_fo') { LN.fopen = !LN.fopen; LN.menu = null; }
  else if (id === 'ln_fclear') { Object.assign(f, { fits: false, pw: false, full: false, friends: false, foes: false, rr: 'any' }); f.sizes.clear(); f.maps.clear(); f.mods.clear(); }
  else if (/^ln_fr_/.test(id)) f.rr = id.slice(6);
  else if (/^ln_ft_/.test(id)) { const k = id.slice(6); f[k] = !f[k]; }
  else if (/^ln_fs_/.test(id)) tg(f.sizes, id.slice(6)); else if (/^ln_fm_/.test(id)) tg(f.maps, +id.slice(6)); else if (/^ln_fd_/.test(id)) tg(f.mods, id.slice(6).replace('_', ' '));
  else if (/^ln_fx_/.test(id)) { const k = id.slice(6); if (k === 'rr') f.rr = 'any'; else if (/^sz_/.test(k)) f.sizes.delete(k.slice(3)); else if (/^mp_/.test(k)) f.maps.delete(+k.slice(3)); else if (/^md_/.test(k)) f.mods.delete(k.slice(3)); else f[k] = false; }
  else if (id === 'ln_sort') { LN.menu = LN.menu === 'sort' ? null : 'sort'; LN.fopen = false; }
  else if (/^ln_so_/.test(id)) { LN.sort = id.slice(6); LN.menu = null; }
  else if (/^ln_v_/.test(id)) LN.view = id.slice(5);
  else if (/^ln_g\d/.test(id)) LN.sel = +id.slice(4);
  else if (id === 'ln_acct' || id === 'ln_bell') { const m = id.slice(3); LN.menu = LN.menu === m ? null : m; LN.fopen = false; }
  else if (id === 'ln_st0') { LN.menu = LN.menu === 'srv' ? null : 'srv'; LN.fopen = false; }
  else if (/^ln_(way\d|srv_)/.test(id)) { if (id[3] === 'w') LN.way = +id.slice(6); else LN.srv = id.slice(7); LN.menu = null; LN.paused = false; }
  else if (/^ln_(a_|b_)/.test(id)) LN.menu = null;
  else if (/^ln_qs\d/.test(id)) LN.mmq = +id.slice(5); else if (id === 'ln_qx') LN.mmq = -1; else if (/^ln_q\d/.test(id)) return true;
  else if (/^ln_ch\d/.test(id)) LN.chan = +id.slice(5); else if (/^ln_lq\d/.test(id)) LN.lbq = +id.slice(5); else if (/^ln_rp\d/.test(id)) LN.rsel = +id.slice(5);
  else if (/^ln_rt\d/.test(id)) LN.rt = +id.slice(5); else if (/^ln_vt\d/.test(id)) LN.vt = +id.slice(5);
  else return /^ln_/.test(id); // the rest are for show
  const v = lnList(); if (LN.page === 'custom' && v.length && !v.some(([, i]) => i === LN.sel)) LN.sel = v[0][1];
  LN.hov = null; render(); return true;
}
addEventListener('keydown', e => { if (V.scr !== 'launcher') return; if (e.key === 'Escape' && LN.watch) { LN.watch = false; e.stopImmediatePropagation(); render(); } else if (e.key === 'Escape' && (LN.menu || LN.fopen || LN.hostOpen || LN.cl != null)) { LN.menu = null; LN.fopen = false; LN.hostOpen = false; LN.cl = null; render(); } else if (e.ctrlKey && e.key.toLowerCase() === 'l' && LN.lobby) { e.preventDefault(); go('lobby'); } });
// Words of the address: modern, list, page names (mm tr lan chat lb rp vault units), filters, sort, acct, bell, paused (left FAF's lobby), watch (the battle), g<n> (chosen game), hov<n> (hover card)
{ const r = location.hash.slice(1).split('/'); if (r.includes('modern')) LN.look = 'modern'; if (r.includes('list')) LN.view = 'list';
  for (const p of ['mm', 'camp', 'tr', 'lan', 'chat', 'lb', 'rp', 'vault', 'units']) if (r.includes(p)) LN.page = p; if (r.includes('filters')) LN.fopen = true; for (const m of ['sort', 'acct', 'bell', 'srv']) if (r.includes(m)) LN.menu = m; if (r.includes('relay')) LN.way = 1; if (r.includes('paused')) LN.paused = true; if (r.includes('watch')) LN.watch = true; if (r.includes('testsrv')) LN.srv = 'test';
  const q = r.find(q => /^g\d$/.test(q)); if (q) LN.sel = +q[1]; const h = r.find(q => /^hov\d$/.test(q)); if (h) LN.hov = +h.slice(3); }
