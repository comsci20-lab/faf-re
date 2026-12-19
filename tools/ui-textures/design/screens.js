// ---- Screens. Every position is taken from the game's own frame at 1920 x 1080, interface scale 1. ----
const S = { late: false, perf: false, sel: new Set(['t3', 'tab0']), hist: [] };
const btn = (id, tip, g, x = '') => `<g class="b${S.sel.has(id) ? ' on' : ''}" data-id="${id}" ${x}>${title(tip)}${g}</g>`;

function bar(x, y, w, h, k, grad, glow) {
  return `<rect x="${x - 1.5}" y="${y - 1.5}" width="${w + 3}" height="${h + 3}" rx="1.5" fill="url(#slot)" stroke="#000" stroke-width="1"/><rect x="${x}" y="${y}" width="${n(w * k)}" height="${h}" fill="${glow}" opacity=".55" filter="url(#bl2)"/>
    <rect x="${x}" y="${y}" width="${n(w * k)}" height="${h}" fill="url(#${grad})"/>${[.25, .5, .75].map(v => `<rect x="${n(x + w * v)}" y="${y}" width="1" height="${h}" fill="#000" opacity=".45"/>`).join('')}`;
}
const medal = (x, y, g, c, r = 15) => `<circle cx="${x}" cy="${y}" r="${r}" fill="url(#metalV)" stroke="#000" stroke-width=".8"/><circle cx="${x}" cy="${y}" r="${r - 2}" fill="#070a0b"/>${at(x - r * .84, y - r * .84, r * 1.68, glowIc(g, c))}`;
const hair = (x1, y1, x2, y2, o = .7) => line(x1, y1, x2, y2, `stroke="${T.dim}" stroke-width="1" opacity="${o}"`);

function economy() {
  const L = S.late, d = box(22, 9, 394, 74, 10);
  const m = L ? { k: .31, a: '612', b: '1950', r: '-38', rc: BAD, c: ['+24', '94', '+118', '-156'] } : { k: 1, a: '1490', b: '1490', r: '+81', rc: '#fff', c: ['+0', '0', '+81', '-0'] };
  const e = L ? { k: .78, a: '49.8k', b: '63.9k', r: '+640', rc: GOOD, c: ['+0', '0', '+12400', '-11760'] } : { k: 1, a: '63900', b: '63900', r: '+1970', rc: GOOD, c: ['+0', '0', '+10020', '-8050'] };
  const row = (v, y, ic, col, grad, name) => medal(46, y, ic, col) + bar(66, y - 12, 119, 6.5, v.k, grad, col) + txt(65, y + 11.5, v.a, { s: 13, f: col, w: 600 }) + txt(188, y + 11.5, v.b, { s: 13, f: col, a: 'end', w: 600 }) +
    txt(195, y + 8, v.r, { s: 23, f: v.rc, w: 600 }) + txt(346, y - 3.6, v.c[0], { s: 13, a: 'end' }) + txt(346, y + 12.5, v.c[1], { s: 13, a: 'end', f: col }) + txt(404, y - 3.6, v.c[2], { s: 13, a: 'end', f: GOOD }) + txt(404, y + 12.5, v.c[3], { s: 13, a: 'end', f: BAD }) +
    `<rect x="66" y="${y - 14}" width="120" height="28" fill="transparent">${title(name)}</rect>`;
  return glass(d) + (L ? '' : `<clipPath id="ecc"><path d="${d}"/></clipPath><g clip-path="url(#ecc)"><rect class="pulse" x="22" y="9" width="394" height="37" fill="url(#warn)"/></g>`) +
    hair(24, 46, 414, 46, .85) + hair(296, 16, 296, 76, .35) + tube(d) + bracket(408, 8, 76) +
    row(m, 28, I.mass, MASS, 'gm', 'Mass: stored and capacity') + row(e, 65, I.energy, ENERGY, 'ge', 'Energy: stored and capacity') + clamp(5, 81, 0, 39);
}
function mfd() {
  const p = [['alert', '#ffc02e', 'Ping: alert'], ['move', '#35cdf5', 'Ping: move'], ['attack', '#ff3b30', 'Ping: attack'], ['marker', '#f2f6f7', 'Place a marker']];
  const q = [['globe', '#a4dd4a', 'Map options'], ['team', '#a4dd4a', 'Team colours'], ['econ', '#a4dd4a', 'Economy overlay'], ['mil', '#a9c9d2', 'Intel and range overlays'], ['more', '#c8ff4a', 'Show filters']];
  const pl = (k, c, t, x, y, w) => btn('m_' + k, t, face(x, y, w, 26, { c: T.round ? 9 : 5, rim: c, ra: .8 }) + `<g transform="translate(${x + (w - 44 * .72) / 2} ${y + 2.9}) scale(.72)">${glowIc(ping[k], c)}</g>`);
  return panel(26, 101, 208, 74, 9) + hair(28, 138.5, 232, 138.5, .85) + bracket(231, 100, 76) + p.map(([k, c, t], i) => pl(k, c, t, 43.5 + i * 43, 108.5, 35)).join('') +
    line(30, 155.5, 230, 155.5, `stroke="${T.glow}" stroke-width="1.2" opacity=".5"`) + q.map(([k, c, t], i) => pl(k, c, t, [29, 72, 115, 157.5, 195][i], 142.5, i === 4 ? 32 : 35)).join('') + clamp(98, 80, 0, 40);
}
function minimap() {
  const o = box(10, 160, 282, 254, [4, 26, 26, 26]), v = box(23, 196, 255, 208, 9);
  const t = (x, g, id, tip) => btn(id, tip, `<rect x="${x - 10}" y="167" width="20" height="18" fill="transparent"/>${at(x - 7, 170, 14, glowIc(g, T.arrow), 24)}`);
  let s = glass(o, { a: .92 }) + `<path d="${v}" fill="#030506"/><clipPath id="mmc"><path d="${v}"/></clipPath><g clip-path="url(#mmc)"><image href="${IMG.minimap_raw}" x="50" y="199" width="203" height="203" preserveAspectRatio="none"/><path d="M23 196H278V216H23Z" fill="url(#gloss)" opacity=".25"/></g><path d="${v}" fill="none" stroke="#000" stroke-width="4" opacity=".5"/>` + tube(v, 1.2, .6);
  s += t(212, '<path d="M4 4h9M4 4v16h16v-9M14 4h6v6M20 4l-9 9" fill="none" stroke="currentColor" stroke-width="2"/>', 'mmr', 'Restore size') + t(239, '<path d="M9 3h6l-1 7 4 3v2H6v-2l4-3zM12 15v7" fill="currentColor" stroke="currentColor" stroke-width="1.4"/>', 'mmp', 'Pin the minimap') + t(266, '<path d="M4 4l16 16M20 4L4 20" stroke="currentColor" stroke-width="3" fill="none"/>', 'mmx', 'Close the minimap');
  s += tube(o, 1.5, .9) + bracket(4, 186, 204, -1, 10) + bracket(298, 186, 204, 1, 10);
  return s + btn('mmz', 'Drag to resize', `<path d="M279 423L299 405" stroke="#05080a" stroke-width="8"/><path class="ic" d="M280 422L298 406" stroke="${T.glow}" stroke-width="3.4"/>`);
}
function tabs() {
  const d = box(858, 11, 202, 62, 26);
  let s = glass(d, { a: .95 }) + tube(d, 1.5, .9) + bracket(851, 20, 44, -1, 8) + bracket(1067, 20, 44, 1, 8);
  s += btn('tcol', 'Collapse', (T.round ? `<ellipse cx="959" cy="6.5" rx="15" ry="9" fill="#0a0d0b" stroke="${T.glow}" stroke-width="1.4"/>` : `<path d="${box(944, -2, 30, 17, 5)}" fill="url(#btnFace)" stroke="${T.dim}" stroke-width="1.2"/>`) + `<path class="ic" d="M950 11L959 4.5L968 11Z" fill="${T.arrow}"/>`);
  return s + [['menu', 897, 'Game menu (F10)'], ['hands', 957, 'Diplomacy (F11)'], ['pause', 1017, 'Pause']].map(([k, x, t]) => btn('tab_' + k, t, face(x - 20.5, 23.5, 41, 35, { c: 10 }) + at(x - 12, 29, 24, glowIc(I[k], T.arrow)))).join('');
}
const ARMY0 = [['FAF_Draiget', 'cybran', '#ff2a22'], ['Kayleen (AI: Rush)', 'cybran', '#b02222'], ['Emily (AI: Rush)', 'cybran', '#ff7847'], ['El Guapo (AI: Rush)', 'uef', '#b5702c'], ['Steenis (AI: Rush)', 'uef', '#b3a11c'], ['Rokion Era (AI: Rush)', 'cybran', '#ffee2e'], ['Oum-Uthinaa (AI: Rush)', 'seraphim', '#9be52e'], ['Spyder (AI: Rush)', 'cybran', '#2fae4e']].map((a, i) => ({ name: a[0] + ' [0]', f: a[1], c: a[2], m: i ? '' : '81', e: i ? '' : '10k', me: !i }));
const ARMY1 = [['FAF_Draiget [1240]', 'uef', '#ff2a22', '118', '12.4k', 1], ['Player 2 [1612]', 'cybran', '#ff7847', '204', '18.1k'], ['Player 3 [987]', 'aeon', '#ffee2e', '96', '8.2k'], ['Player 4 [1433]', 'seraphim', '#ff9a2e', '0', '0', 0, 1], ['Player 5 [1508]', 'aeon', '#39c8ff', '187', '16.6k'], ['Player 6 [1120]', 'uef', '#4a6cff', '131', '11.0k'], ['Player 7 [1705]', 'seraphim', '#9be52e', '226', '21.3k'], ['Player 8 [856]', 'cybran', '#2fae4e', '74', '6.9k']].map(a => ({ name: a[0], f: a[1], c: a[2], m: a[3], e: a[4], me: a[5], dead: a[6] }));
const perfH = () => S.perf ? 62 : 0;
function score() {
  const x = 1494, y = 10, w = 402, h = 211 + perfH(), d = box(x, y, w, h, 10), L = S.late;
  let s = glass(d) + `<clipPath id="scc"><path d="${d}"/></clipPath><g clip-path="url(#scc)"><rect x="${x}" y="${y}" width="${w}" height="27" fill="${T.glow}" opacity=".12"/><rect x="${x}" y="39" width="${w}" height="17" fill="url(#me)"/></g>` + hair(x + 2, 37, x + w - 2, 37);
  s += at(1506.5, 16.5, 14, glowIc(I.clock, '#e9f7fb')) + txt(1524, 29, L ? '00:23:41 (+0 / +0) Q:88.98%' : '00:00:59 (-10 / -10) Q:88.98%', { s: 15, f: '#4fd6f7', w: 600 });
  s += txt(1840, 29, L ? '412/500' : '38/500', { s: 15, a: 'end', w: 600, f: L ? '#ffc04a' : '#ff9a2e' }) + at(1846, 9.4, 30, `<g class="ic" color="#dfe8ea">${I.tank}</g>`);
  (L ? ARMY1 : ARMY0).forEach((a, i) => {
    const r = 47.5 + i * 17;
    s += `<g class="row" opacity="${a.dead ? .42 : 1}"><rect x="${x + 4}" y="${r - 8.5}" width="${w - 8}" height="17" fill="${T.glow}" class="hov"/>` + (L && i === 4 ? hair(x + 8, r - 8.5, x + w - 8, r - 8.5, .6) : '') +
      `<rect x="1501.5" y="${r - 7.5}" width="15" height="15" rx="2" fill="#05080a"/><mask id="fm${i}"><image href="${IMG['w_' + a.f]}" x="1502" y="${r - 7}" width="14" height="14"/></mask><rect x="1502" y="${r - 7}" width="14" height="14" fill="${a.c}" mask="url(#fm${i})"/>` +
      txt(1521, r + 5, a.name, { s: 14.5, w: a.me ? 700 : 500, f: a.me ? '#ff9d2e' : '#eef4f5', x: a.dead ? 'text-decoration="line-through"' : '' }) + txt(1789, r + 5, a.m, { s: 14, a: 'end', f: '#b9ee6a', w: 600 }) + at(1792, r - 6.5, 13, `<g color="${MASS}">${I.mass}</g>`) + txt(1843, r + 5, a.e, { s: 14, a: 'end', f: '#ffc861', w: 600 }) + at(1845.5, r - 6.5, 13, `<g color="${ENERGY}">${I.energy}</g>`) +
      at(1865, r - 7, 14, a.dead ? `<g color="#ff6a5c"><path d="M8 8L40 40M40 8L8 40" ${cs(7)}/></g>` : `<g color="#e3ecee">${I.acu}</g>`) + '</g>';
  });
  s += at(1502, 176.5, 15, `<g color="#b9c8a0">${I.eye}</g>`) + txt(1521, 189, 'Observer', { s: 14.5 }) + btn('info', 'Show income, balance or storage', `<circle cx="1851" cy="187" r="7.6" fill="#05080a" stroke="${T.core}" stroke-width="1.3"/>${txt(1851, 191.3, 'I', { s: 11.5, a: 'middle', w: 700 })}`);
  s += txt(1506, 209.5, 'Share Until Death - 20x20 - Seton\'s Clutch', { s: 12.5, f: T.soft }) + btn('fps', 'Frames per second. Click for the frame-time graph', `<path class="rim" d="${box(1790, 196.5, 96, 19, 4)}" fill="#04080a" fill-opacity=".7" stroke="${T.dim}" stroke-opacity=".75"/><g id="fpsSpark" transform="translate(1795 200.0)"></g>${txt(1859, 210.8, '144', { s: 14, w: 700, a: 'end', f: GOOD, id: 'fpsNum' })}${txt(1862, 210.4, 'FPS', { s: 9.5, w: 600, f: T.soft })}`); // the FPS meter: right of the map line, as the header holds the game quality
  if (S.perf) s += hair(x + 8, 218, x + w - 8, 218, .5) + `<g id="perf" transform="translate(1506 224)"></g>`;
  return s + tube(d) + bracket(x - 4, y - 1, h + 2, -1) + clamp(5, h + 10, 1, 39);
}
function avatars() {
  const cell = (x, y, s, img, id, tip, num, warn) => btn(id, tip, face(x, y, s, s, { c: 8 }) + `<clipPath id="av${id}"><path d="${box(x + 3.5, y + 3.5, s - 7, s - 7, 6)}"/></clipPath><g clip-path="url(#av${id})"><image href="${IMG[img]}" x="${x + 3}" y="${y + 3}" width="${s - 6}" height="${s - 6}" class="ui"/><path d="M${x} ${y}h${s}v${s * .42}h${-s}Z" fill="url(#gloss)" opacity=".5"/></g>` +
    (warn ? at(x + 2, y + 1, 21, glowIc(I.idle, '#ffc02e')) : '') + (num ? key(x + s + 1, y + s + 1, num, '#d9f6ff') : ''));
  const f = y => `<g class="b">${title('Show the list')}<path d="M1840 ${y}h-7l-4 4v30l4 4h7z" fill="url(#btnFace)" stroke="${T.dim}"/><path class="ic" d="M1837.6 ${y + 12}v14l-5-7z" fill="${T.arrow}"/></g>`;
  return `<g transform="translate(0 ${perfH()})">` + [279, 351, 405].map(y => line(1889, y, 1902, y, `stroke="${T.glow}" stroke-width="2"`)).join('') +
    `<path d="${box(1830, 304, 58, 19, [0, 0, 5, 5])}" fill="#05080a" stroke="${T.dim}"/>` + cell(1829, 249, 60, 'u_ual0001', 'acu', 'Select the commander', '', 1) + bar(1835, 311, 48, 6, 1, 'gm', MASS) + f(333) + f(387) + cell(1840, 328, 47, 'u_ual0309', 'eng', 'Idle engineers', '9') + cell(1840, 382, 47, 'u_uab0301', 'fac', 'Idle factories', '2') + clamp(238, 204, 1, 35) + '</g>';
}
function unitview() {
  const d = box(22, 796, 396, 124, 11), r = (x, g, c, t) => `<g>${title(t)}<circle cx="${x}" cy="880" r="19" fill="#05080a" opacity=".35"/>${at(x - 18, 862, 36, glowIc(I.recyc, c))}<circle cx="${x}" cy="880" r="9.600" fill="#070b0c" stroke="${c}" stroke-opacity=".75" stroke-width="1"/>${at(x - 7.5, 872.5, 15, `<g color="${c}">${g}</g>`)}</g>` + txt(x, 913, '0', { s: 12.5, a: 'middle' });
  const lite = { a: .42, shadow: .28, soft: 1 };
  return glass(d, lite) + `<clipPath id="uvc"><path d="${d}"/></clipPath><rect x="22" y="796" width="396" height="23" fill="${T.glow}" opacity=".07" clip-path="url(#uvc)"/>` + tube(d) + bracket(411, 794, 129) + txt(41, 813.5, 'T3 Engineer', { s: 16, w: 600, f: '#f1f7f8' }) +
    `<path d="${box(36, 830, 60, 60, 7)}" fill="#000" opacity=".35" stroke="${T.dim}" stroke-opacity=".5"/><image href="${IMG.u_uel0309}" x="37" y="831" width="58" height="58" class="ui"/><image href="${IMG.s_eng_sel}" x="33" y="828" width="24" height="24" class="ui"/>` +
    bar(105, 822, 232, 15, 1, 'hp', '#4fd33c') + txt(221, 834.3, '800 / 800 +0/s', { s: 14, a: 'middle', w: 600, f: '#fff', x: 'style="paint-order:stroke" stroke="#041204" stroke-width="3.6" stroke-linejoin="round"' }) +
    [9, 4.5, 0].map((d, i) => `<g opacity="${[.3, .55, 1][i]}">${at(107 + d, 892, 23, glowIc(I.wrench, '#e6edef'))}</g>`).join('') + txt(141, 910, '32.5', { s: 15, w: 600 }) + r(273, I.mass, MASS, 'Mass used or made') + r(316, I.energy, ENERGY, 'Energy used or made') +
    `<g>${face(351, 834, 52, 52, { c: 9 })}${at(359, 841, 36, glowIc(I.idle, '#ffc02e'))}</g>` + txt(377, 903, 'Idle', { s: 13, a: 'middle', f: '#ffd98a', w: 600 }) + clamp(791, 133, 0, 66) +
    panel(444, 812, 142, 78, 10, lite) + bracket(584, 810, 82) + bracket(446, 810, 82, -1) + ['Transportable', 'Engineering Suite', 'Aquatic'].map((t, i) => txt(456, 840 + i * 17, t, { s: 14.5 })).join('');
}
function orders() {
  const off = '#63798a', a = [['amove', '#ff3b30', 'RMB', 'Attack-move', '#ffb27d'], ['move', '#35d3f7', 'Tab', 'Move'], ['attack', off, 'A', 'Attack (this unit has no weapon)'], ['patrol', '#35d3f7', 'Q', 'Patrol'], ['stop', '#f0303a', 'S', 'Stop', '#ffe94a'], ['guard', '#ffc42e', 'I', 'Assist'], ['transport', off, '[', 'Call transport']], b = [['reclaim', '#ffc42e', 'R', 'Reclaim'], ['capture', '#ffc42e', 'C', 'Capture'], ['repair', '#ffc42e', 'E', 'Repair']];
  const o = ([k, c, h, t, kf], x, y, round) => btn('o_' + k, t, face(x - 25, y - 25, 50, 50, { c: 9, round, rim: c === off ? '#4b5d67' : c, ra: .6 }) + at(x - 20, y - 20, 40, glowIc(I[k], c)) + key(x + 29, y + 29, h, kf));
  return panel(22, 941, 466, 133, 12) + bracket(482, 938, 139, 1, 12) + a.map((v, i) => o(v, 75 + i * 62, 973.5)).join('') + b.map((v, i) => o(v, 323 + i * 62, 1035, 1)).join('') + clamp(935, 145, 0, 72);
}
const BUILD = [['ueb0301', 'land', 690, '', 'Land factory'], ['ueb0302', 'air', 750, '', 'Air factory'], ['ueb1302', 'amph', 835, 'S', 'Mass extractor'], ['ueb1303', 'amph', 895, 'S', 'Mass fabricator'], ['ueb1301', 'land', 955, 'F', 'Power generator'], ['xeb2306', 'land', 1040, '', 'Heavy point defence'], ['ueb2304', 'amph', 1100, 'C', 'Anti-air SAM launcher'], ['ueb4302', 'land', 1160, '', 'Strategic missile defence'], ['ueb4301', 'land', 1220, '', 'Shield generator'], ['ueb2302', 'land', 1305, '', 'Heavy artillery'], ['ueb2305', 'land', 1365, 'T', 'Strategic missile launcher'], ['ueb0304', 'land', 1425, 'W', 'Quantum gateway'], ['ues0305', 'sea', 1510, '', 'Sonar platform'], ['ueb3104', 'land', 1570, 'E', 'Omni sensor array']];
function construction() {
  const dd = T.round ? `M599 907H871Q884 907 884 920V941H1876Q1890 941 1890 955V1060Q1890 1074 1876 1074H588V919Q588 907 599 907Z` : `M599 907H872L884 919V941H1878L1890 953V1062L1878 1074H588V918Z`;
  let s = glass(dd) + `<clipPath id="cpc"><path d="${dd}"/></clipPath><g clip-path="url(#cpc)"><path d="M684 907H884V941H684Z" fill="${T.glow}" opacity=".15"/><path d="M588 1004H1890V1074H588Z" fill="#000" opacity=".28"/></g>` + hair(690, 1003.5, 1830, 1003.5, .5) + tube(dd);
  s += bracket(520, 938, 138, -1, 10);
  [939, 985, 1031].forEach((y, i) => {
    const d = box(517, y, 64, 40, i === 0 ? [11, 0, 0, 0] : i === 2 ? [0, 0, 0, 11] : 0), on = S.sel.has('tab' + i), col = on ? '#06181c' : i === 2 ? '#74878f' : T.glow, g = i === 1 ? I.shapes : I.torso, sz = i === 1 ? 42 : 36;
    s += btn('tab' + i, ['Build', 'Selection', 'Upgrades (none for this unit)'][i], (on ? `<path d="${d}" fill="${T.glow}" opacity=".5" filter="url(#bl4)"/>` : '') + `<path d="${d}" fill="url(#${on ? 'btnOn' : 'btnFace'})" stroke="${on ? T.core : T.dim}" stroke-width="1.2"/><path d="M530 ${y + 2}H579V${y + 15}H519V${y + 11}Z" fill="url(#gloss)" opacity=".7"/>` +
      (i === 0 ? [8, 0, -8].map((o, j) => at(549 - 15 + o, y + 5, 30, `<g color="${on ? '#e8fbff' : col}" opacity="${[.35, .65, 1][j]}" ${on ? 'stroke="#07191d" stroke-width="1.500" paint-order="stroke"' : ''}>${I.wrench}</g>`)).join('') : at(549 - sz / 2, y + 20 - sz / 2, sz, on ? `<g color="#e8fbff" stroke="#07191d" stroke-width="1.500" paint-order="stroke">${g}</g>` : glowIc(g, col))) + (on ? line(582, y + 20, 588, y + 20, `stroke="${T.core}" stroke-width="10"`) : ''), 'data-group="tab"');
  });
  [['t1', I.t(1), 704, 'Tech 1'], ['t2', I.t(2), 741, 'Tech 2'], ['t3', I.t(3), 778, 'Tech 3'], ['t4', I.t4, 815, 'Experimental'], ['tpl', I.tpl, 852, 'Templates']].forEach(([id, g, x, t]) => { const on = S.sel.has(id); s += btn(id, t, `<rect x="${x - 17}" y="909" width="34" height="30" fill="transparent"/>` + (on ? `<path d="M${x - 14} 938.6H${x + 14}" stroke="${T.core}" stroke-width="2.4"/>` : '') + at(x - 11.5, 910, 23, glowIc(g, on ? '#fff' : T.glow)), 'data-group="tech"'); });
  const sm = (id, t, x, y, w, h, g, sz, col) => btn(id, t, `<path class="rim" d="${box(x, y, w, h, T.round ? 5 : 3)}" fill="url(#btnFace)" stroke="${T.dim}" stroke-opacity=".7"/><path d="M${x + 3} ${y + 1.6}H${x + w - 3}" stroke="#fff" opacity=".2"/>` + at(x + w / 2 - sz / 2, y + h / 2 - sz / 2, sz, glowIc(g, col)));
  s += sm('rep', 'Repeat build (factories only)', 597, 945, 25, 56, I.loop, 20, '#5d7078') + sm('pau', 'Pause building', 597, 1007, 25, 58, I.pause, 22, '#d6f3fa');
  [945, 1007].forEach((y, r) => { const h = r ? 58 : 56, q = '#577079'; s += sm('f' + r, 'First page', 632, y, 25, h, I.first, 18, q) + sm('p' + r, 'Previous page', 659, y, 25, h, I.prev, 18, q) + `<g transform="translate(3720 0) scale(-1 1)">` + sm('n' + r, 'Next page', 1861, y, 25, h, I.prev, 18, q) + sm('l' + r, 'Last page', 1834, y, 25, h, I.first, 18, q) + '</g>'; });
  [822, 1027, 1292, 1497].forEach(x => s += line(x, 949, x, 997, `stroke="${T.glow}" stroke-width="2" opacity=".35"`));
  BUILD.forEach(([u, bg, x, k, name], i) => { const p = box(x + 1, 944, 56, 56, 8);
    s += btn('u_' + u, name, `<path d="${box(x - 1, 942, 60, 61, 9)}" fill="#000" opacity=".6"/><clipPath id="bi${i}"><path d="${p}"/></clipPath><g clip-path="url(#bi${i})"><image href="${IMG['bg_' + bg]}" x="${x}" y="943" width="58" height="58" class="ubg"/><path d="${p}" fill="url(#ivig)"/><image href="${IMG['u_' + u]}" x="${x}" y="943" width="58" height="58" class="ui"/><path d="M${x} 943h58v22l-58 10z" fill="url(#gloss)" opacity=".5"/></g><path d="${p}" fill="none" stroke="#000" stroke-width="3"/><path class="rim" d="${p}" fill="none" stroke="${T.btn}" stroke-width="1.5"/><image href="${IMG['s_' + u]}" x="${x + 1}" y="944" width="19" height="19"/>` + (k ? key(x + 60, 1003.5, k) : '')); });
  return s + clamp(935, 145, 1, 72);
}
const hud = () => economy() + minimap() + mfd() + tabs() + score() + avatars() + unitview() + orders() + construction();

const dimWorld = a => `<rect width="1920" height="1080" fill="#020507" opacity="${a}"/>`;
