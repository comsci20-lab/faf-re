// ---- The kit: every frame, button and icon below is drawn from these few parts. ----
const F = {
  uef:      { core:'#f2fdff', glow:'#8ed3de', dim:'#6a98a2', tint:'#0a161b', tint2:'#05090c', text:'#cfe6ea', soft:'#8fb4bc', arrow:'#c9f6ff', btn:'#7fb9c4' },
  cybran:   { core:'#ffb9ac', glow:'#ff2a1c', dim:'#a8382e', tint:'#180909', tint2:'#0b0404', text:'#f0d6d2', soft:'#c08c86', arrow:'#ffb238', btn:'#d0564a' },
  aeon:     { core:'#f0ffd0', glow:'#86e62a', dim:'#6f9c46', tint:'#0b170b', tint2:'#050a05', text:'#dcecd2', soft:'#9bb98a', arrow:'#c4ff4a', btn:'#8fc05e' },
  seraphim: { core:'#fff8da', glow:'#eebf3a', dim:'#a88f4a', tint:'#17130b', tint2:'#0a0804', text:'#efe6cc', soft:'#bcae83', arrow:'#ffcb45', btn:'#cfae55' },
};
const METAL = ['#7b858c','#343a3f','#14171a','#07090a'], EDGE = '#a9b6bd';
let T = F.uef, uid = 0;
const MASS = '#9be52e', ENERGY = '#ffa51f', BAD = '#ff5a4a', GOOD = '#8fe06a';
const n = v => Math.round(v * 100) / 100;

// A panel outline: cut corners for UEF and Cybran, swept ones for Aeon and Seraphim. c = [tl,tr,br,bl].
function box(x, y, w, h, c = 9) {
  const [a, b, d, e] = Array.isArray(c) ? c : [c, c, c, c];
  const k = (r, x1, y1, qx, qy) => !r ? `L${n(qx)} ${n(qy)}` : T.round ? `Q${n(qx)} ${n(qy)} ${n(x1)} ${n(y1)}` : `L${n(x1)} ${n(y1)}`;
  return `M${n(x + a)} ${n(y)}L${n(x + w - b)} ${n(y)}${k(b, x + w, y + b, x + w, y)}L${n(x + w)} ${n(y + h - d)}${k(d, x + w - d, y + h, x + w, y + h)}L${n(x + e)} ${n(y + h)}${k(e, x, y + h - e, x, y + h)}L${n(x)} ${n(y + a)}${k(a, x + a, y, x, y)}Z`;
}
const path = (d, a = '') => `<path d="${d}" ${a}/>`;
const line = (x1, y1, x2, y2, a = '') => `<path d="M${x1} ${y1}L${x2} ${y2}" ${a}/>`;

// The light tube: a hot core in its own halo.
function tube(d, w = 1.5, k = 1) {
  return `<g fill="none" stroke-linejoin="round" stroke-linecap="round">
    <path d="${d}" stroke="${T.glow}" stroke-width="${w + 6}" opacity="${.34 * k}" filter="url(#bl4)"/>
    <path d="${d}" stroke="${T.glow}" stroke-width="${w + 1.8}" opacity="${.55 * k}"/>
    <path d="${d}" stroke="${T.core}" stroke-width="${w}" opacity="${.65 + .35 * k}"/></g>`;
}
// Smoked glass: the world behind it, blurred and darkened, so text reads over snow as well as over grass.
let blurImg = 'world_blur';
// How solid the options' Glass rows make it: 0 clear and not blurred, 70 as designed, 100 solid. `o.part` is a battle
// panel's group, which follows the battle interface until it has a level of its own; without one it is a window.
const GPART = { bar: 'Glass: bottom bar', resources: 'Glass: mass and energy', map: 'Glass: map buttons and minimap', unit: 'Glass: unit info', score: 'Glass: score and top menu' };
function glassLevel(part) {
  const row = t => OPTS[1][1].find(r => r.t === t); if (!part) return row('Glass opacity: windows and menus').v;
  const r = row(GPART[part]); return r.v ? parseInt(r.o[r.v], 10) : row('Glass opacity: battle interface').v; }
const coat = (d, a, part) => `<path d="${d}" fill="#05090b" opacity="${n(a * Math.min(1, glassLevel(part) / 70))}"/>`; // a dark coat over the glass
function glass(d, o = {}) {
  const id = 'g' + (++uid), lv = glassLevel(o.part), k = Math.min(1, lv / 70), solid = lv > 70 ? (lv - 70) / 30 : 0;
  return `<path d="${d}" fill="#000" opacity="${(o.shadow ?? .55) * k}" filter="url(#sh)"/>
    <clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})">
    ${lv ? `<image href="${IMG[blurImg]}" width="1920" height="1080" preserveAspectRatio="none"/>` : ''}${solid ? `<path d="${d}" fill="#05090b" opacity="${solid}"/>` : ''}
    <path d="${d}" fill="url(#glass)" opacity="${(o.a ?? 1) * k}"/><path d="${d}" fill="url(#scan)" opacity="${.5 * k}"/>
    <path d="${d}" fill="none" stroke="#000" stroke-width="9" opacity="${(o.soft ? .1 : .28) * k}"/></g>`;
}
function panel(x, y, w, h, c, o = {}) { const d = box(x, y, w, h, c); return glass(d, o) + tube(d, o.w ?? 1.5, o.k ?? 1); }

// Doubled bracket beside a panel's end.
function bracket(x, y, h, side = 1, c = 9) {
  const s = side, f = T.round ? `M${x} ${y}Q${x + s * c} ${y} ${x + s * c} ${y + c}V${y + h - c}Q${x + s * c} ${y + h} ${x} ${y + h}`
    : `M${x} ${y}L${x + s * c} ${y + c}V${y + h - c}L${x} ${y + h}`;
  return `<g class="brk">${tube(f, 2.6, 1)}</g>`;
}
function node(x, y, r = 2.6) {
  return `<circle cx="${x}" cy="${y}" r="${r * 3}" fill="${T.glow}" opacity=".5" filter="url(#bl4)"/><circle cx="${x}" cy="${y}" r="${r}" fill="${T.core}"/>`;
}
const ball = (x, y, r = 5) => `<circle cx="${x}" cy="${y}" r="${r}" fill="url(#ball)" stroke="#050607" stroke-width=".8"/><circle cx="${n(x - r * .3)}" cy="${n(y - r * .35)}" r="${n(r * .24)}" fill="#fff" opacity=".75"/>`;
// A machined arm between two joints.
function arm(x1, y1, x2, y2, w = 8) {
  const a = Math.atan2(y2 - y1, x2 - x1) * 180 / Math.PI, l = Math.hypot(x2 - x1, y2 - y1), r = T.round ? w / 2 : 1.6;
  return `<g transform="translate(${x1} ${y1}) rotate(${n(a)})"><rect x="0" y="${-w / 2}" width="${n(l)}" height="${w}" rx="${r}" fill="url(#metalV)" stroke="#040506" stroke-width="1"/>
    <path d="M3 ${-w / 2 + 1.2}H${n(l - 3)}" stroke="${EDGE}" stroke-width=".8" opacity=".8"/>
    ${T.round ? '' : `<rect x="${n(l * .34)}" y="${-w / 2 + 2.2}" width="${n(l * .32)}" height="${w - 4.4}" fill="#050607"/><rect x="${n(l * .34)}" y="${w / 2 - 2.6}" width="${n(l * .32)}" height=".7" fill="${EDGE}" opacity=".35"/>`}</g>`;
}
// The panel's edge at the screen side: its light tube and the collapse button, nothing running along the edge.
// Local: the screen's edge at 0, the panel's light tube at 17.
function clamp(y, h, right, ay = h / 2, tip = 'Collapse panel') {
  let g = '';
  // its own light tube, on the panel's side
  g += tube(`M25 1L17 9V${h - 9}L25 ${h - 1}`, 1.8, .9);
  const d = `M-1 ${ay - 15}H8L14 ${ay - 9}V${ay + 9}L8 ${ay + 15}H-1Z`;
  g += `<g class="b">${title(tip)}<path d="${d}" fill="#04080a" fill-opacity=".82"/><path class="ring" d="${d}" fill="${T.glow}" opacity=".14"/><path d="${d}" fill="none" stroke="${T.glow}" stroke-width="3.500" opacity=".3" filter="url(#bl2)"/><path d="${d}" fill="none" stroke="${T.core}" stroke-width="1.200"/><path class="lit" d="${d}" fill="${T.glow}"/><path class="ic" d="M9.400 ${ay - 7}V${ay + 7}L2.2 ${ay}Z" fill="${T.arrow}"/></g>`;
  return `<g transform="translate(${right ? 1920 : 0} ${y})${right ? ' scale(-1 1)' : ''}">${g}</g>`;
}
// A frame's corner joint, after options-panel/options_brd_ul of each faction. Local: the frame's corner at 0,0,
// the joint inside it, its tubes leaving at (40,0) and (0,40).
function corner(x, y, sx, sy, k = 1, mini = 0) {
  let g = '';
  g = piston(19, -1, 1, 18, 8) + `<g transform="matrix(0 1 1 0 17 5) scale(.52)">${head()}</g>` + (mini ? `<g transform="translate(5 14) scale(.52)">${head()}</g>` : `<g transform="translate(6 17) scale(.46)">${hub()}</g>`);
  return `<g transform="translate(${x} ${y}) scale(${sx * k} ${sy * k})">${g}</g>`;
}
// A straight rod joint along a side, after options_brd_vert_*.
function rodv(x, y1, y2, flip, hubs) {
  const up = y1 > 300, f = flip ? -1 : 1, hy = up ? y2 + 8 : y1 - 11; return piston(x, up ? y1 + 4 : y1 + 4, x, up ? y2 + 10 : y2 - 8, 7.5) + (hubs ? `<g transform="translate(${x + f * 6} ${hy}) scale(${f * .46} .46)">${hub()}</g>` : '') + `<g transform="translate(${x + f * 5} ${up ? y1 + 4 : y2 - 12}) scale(${f * .5} ${up ? -.5 : .5})">${head()}</g>`;
}
const title = t => t ? `<title>${t}</title>` : '';
function txt(x, y, s, o = {}) {
  return `<text x="${x}" y="${y}" font-size="${o.s ?? 14}" font-weight="${o.w ?? 500}" fill="${o.f ?? T.text}" text-anchor="${o.a ?? 'start'}" ${o.l ? `letter-spacing="${o.l}"` : ''} class="${o.t ? 'ttl' : 'tx'}" ${o.id ? `id="${o.id}"` : ''} ${o.x ?? ''}>${s}</text>`;
}
// A pressed-metal button face. shape 'r' = round (the second order row).
function face(x, y, w, h, o = {}) {
  const c = o.c ?? 7, rim = o.rim ?? T.btn;
  if (o.round) { const cx = x + w / 2, cy = y + h / 2, r = w / 2;
    return `<circle cx="${cx}" cy="${cy + 1}" r="${r + 1.5}" fill="#000" opacity=".6"/><circle cx="${cx}" cy="${cy}" r="${r}" fill="url(#metalV)"/><circle cx="${cx}" cy="${cy}" r="${r - 2.6}" fill="url(#btnFace)" stroke="${rim}" stroke-width="1"/><path d="M${cx - r * .62} ${cy - r * .5}A${r * .8} ${r * .8} 0 0 1 ${cx + r * .62} ${cy - r * .5}" fill="none" stroke="#fff" stroke-width="1.2" opacity=".28"/>`; }
  const d = box(x, y, w, h, c), e = box(x + 2.4, y + 2.4, w - 4.8, h - 4.8, Math.max(0, c - 1.6));
  return `<path d="${box(x - 1, y, w + 2, h + 1.6, c)}" fill="#000" opacity=".6"/><path d="${d}" fill="url(#metalV)"/><path d="${e}" fill="url(#btnFace)" stroke="${rim}" stroke-width="1" ${o.ra ? `stroke-opacity="${o.ra}"` : ''}/>
    <path d="M${x + c + 1} ${y + 3.6}H${x + w - c - 1}" stroke="#fff" stroke-width="1" opacity=".26"/>`;
}
function key(x, y, s, f = '#f2f7f8') { // hotkey cap, bottom-right, beside the icon instead of over it; 20 tall, 15 px key
  const w = Math.max(20, 9 + s.length * 9.4);
  return `<g><path d="${box(x - w, y - 20, w, 20, 4)}" fill="#07090b" fill-opacity=".94" stroke="${f}" stroke-opacity=".6" stroke-width="1"/>${txt(x - w / 2, y - 4.6, s, { s: 15, w: 700, a: 'middle', f })}</g>`;
}
const glowIc = (g, c) => `<g class="ic" color="${c}"><g filter="url(#bl2)" opacity=".75">${g}</g>${g}</g>`;
const at = (x, y, s, g, box = 48) => `<g transform="translate(${n(x)} ${n(y)}) scale(${n(s / box * 1000) / 1000})">${g}</g>`;

// ---- Icons, redrawn on a 48 grid from the game's own ----
const rot = (f, a, c = 24) => a.map(v => `<g transform="rotate(${v} ${c} ${c})">${f}</g>`).join('');
const cc = 'fill="currentColor"', cs = (w, x = '') => `fill="none" stroke="currentColor" stroke-width="${w}" ${x}`;
const arc = (r, a0, a1) => { const p = a => `${n(24 + r * Math.cos(a * Math.PI / 180))} ${n(24 + r * Math.sin(a * Math.PI / 180))}`; return `M${p(a0)}A${r} ${r} 0 ${a1 - a0 > 180 ? 1 : 0} 1 ${p(a1)}`; };
const gear = (() => { let d = ''; for (let i = 0; i < 8; i++) { const a = i * 45, q = (r, b) => `${n(24 + r * Math.cos((a + b) * Math.PI / 180))} ${n(24 + r * Math.sin((a + b) * Math.PI / 180))}`; d += `${i ? 'L' : 'M'}${q(14, -14)}L${q(19, -9)}L${q(19, 9)}L${q(14, 14)}`; } return d + 'Z'; })();
const WR = 'M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.77-3.77a6 6 0 0 1-7.94 7.94l-6.91 6.91a2.12 2.12 0 0 1-3-3l6.91-6.91a6 6 0 0 1 7.94-7.94l-3.76 3.76z';
const ACU = 'M18 4H30L35 8L37 17L43 23V33H36.5L35 26L32.5 21.5L31.5 27L35.500 37L36.500 44H27.5L26.500 33L24 26.500L21.500 33L20.500 44H11.500L12.500 37L16.500 27L15.5 21.5L13 26L11.500 33H5V23L11 17L13 8Z';
const massG = `<path d="M5.500 26A18.500 18.500 0 0 1 42.500 26H34A10 10 0 0 0 14 26Z" ${cc}/><circle cx="24" cy="24.500" r="5.400" ${cc}/><path d="M12 33.500H19.600L24 37.600L28.400 33.500H36L24 45Z" ${cc}/>`;
const boltG = `<path d="M29 9L14 25.5H22.5L18 39L34 21.5H25Z" ${cc}/>`;
const energyG = `<path d="${arc(18.5, -38, 128)}" ${cs(4.4)}/><path d="${arc(18.5, 142, 308)}" ${cs(4.4)}/>${boltG}`;
const I = {
  mass: massG, energy: energyG,
  move: `<path d="${arc(11.5, 18, 72)}" ${cs(3.4)}/><path d="${arc(11.5, 108, 162)}" ${cs(3.4)}/><path d="${arc(11.5, 198, 252)}" ${cs(3.4)}/><path d="${arc(11.5, 288, 342)}" ${cs(3.4)}/>${rot(`<path d="M24 3L31.5 11.5H26.2V17.5H21.8V11.5H16.5Z" ${cc}/>`, [0, 90, 180, 270])}<circle cx="24" cy="24" r="4.6" ${cs(1.6)}/><circle cx="24" cy="24" r="1.7" ${cc}/>`,
  amove: `<circle cx="24" cy="24" r="11" ${cs(2.2)}/>${rot(`<path d="M24 3L29.6 9.6H25.1V19H22.9V9.6H18.4Z" ${cc}/>`, [0, 90, 180, 270])}<circle cx="24" cy="24" r="1.8" ${cc}/>`,
  attack: `<rect x="16" y="16" width="16" height="16" ${cs(3.2)}/><rect x="22" y="22" width="4" height="4" ${cc}/>${rot(`<path d="M8 17V8H17" ${cs(2.4)}/><path d="M24 5V14" ${cs(2)}/>`, [0, 90, 180, 270])}`,
  patrol: rot(`<path d="${arc(14, -152, -112)}" ${cs(7)}/><path d="M20 3.2L31 10.6L20 18.2Z" ${cc}/>`, [0, 90, 180, 270]),
  stop: [205, 115, 25, -65].map(a => `<path d="${arc(18.6, a, a + 48)}" ${cs(3.2)}/>`).join('') + [[15.4, 15], [19.5, 11.4], [23.6, 10.4], [27.7, 13.2]].map(([x, y]) => `<rect x="${x}" y="${y}" width="3.3" height="${24 - y}" rx="1.6" ${cc}/>`).join('') + `<path d="M15.4 22.6H31V26L33.1 21.6C33.900 19.8 35 19.2 36.2 19.8C37.300 20.400 37.400 21.600 36.900 22.900L33.400 31.600C32.600 33.800 31.200 34.800 29 34.800H20C17 34.800 15.400 33.200 15.400 30.200Z" ${cc}/>`,
  guard: `<circle cx="24" cy="24" r="15.5" ${cs(3.6, 'stroke-dasharray="20.35 4" stroke-dashoffset="-2"')}/><path d="M24 15.5V32.5M15.5 24H32.5" ${cs(3.8)}/>`,
  transport: `<path d="M6 27C7 13 22 8 31 16" ${cs(5)}/><path d="M37 8L37 24L22 21Z" ${cc}/><path d="M17 29H37L44 43H10Z M24 29L20.5 43 M30.5 29L34 43 M14 35.5H40" ${cs(1.5)}/>`,
  reclaim: [[24, 14], [14.6, 30.4], [33.4, 30.4]].map(([x, y]) => `<path fill-rule="evenodd" d="M${x} ${y - 10}l8.7 5v10l-8.7 5l-8.7 -5v-10zM${x} ${y - 5}a5 5 0 1 0 .01 0z" ${cc}/>`).join(''),
  capture: `<path d="M12 12H36V24H41L33 33L25 24H30V18H12Z" ${cs(2.4)}/><path d="M16 22L25 31H20V37H33V42H12V31H7Z" ${cc}/>`,
  repair: `<path fill-rule="evenodd" d="${gear}M24 15a9 9 0 1 0 .01 0z" ${cc}/><g transform="translate(13.5 13) scale(.92)"><path d="${WR}" ${cc} stroke="#0a0d0f" stroke-width="1.6" paint-order="stroke"/></g>`,
  kills: `<circle cx="24" cy="24" r="14" ${cs(4)}/><path d="M24 2V12M24 36V46M2 24H12M36 24H46" ${cs(4)}/><circle cx="24" cy="24" r="4.5" ${cc}/>`,
  nuke: `<g transform="rotate(45 24 24)"><path d="M24 2C28 6 30 11 30 16V33L35 39V45L24 41L13 45V39L18 33V16C18 11 20 6 24 2Z" ${cc}/></g>`,
  tml: `<g transform="rotate(45 24 24)"><path d="M24 7C27 10 28 13 28 17V32L32 37V42L24 39L16 42V37L20 32V17C20 13 21 10 24 7Z" ${cc}/></g>`,
  shieldG: `<path d="M24 4L40 10V22C40 33 33 40 24 44C15 40 8 33 8 22V10Z" fill="currentColor" fill-opacity=".3" stroke="currentColor" stroke-width="4" stroke-linejoin="round"/>`,
  fuel: `<path d="M24 4C24 4 10 21 10 30A14 14 0 0 0 38 30C38 21 24 4 24 4Z" ${cc}/>`,
  cargo: `<circle cx="17" cy="24" r="10" ${cs(4.5)}/><circle cx="31" cy="24" r="10" ${cs(4.5)}/>`,
  unknown: `<path d="M16 17A8 8 0 1 1 28 24C25.5 25.5 24 27 24 30V32" ${cs(5)} stroke-linecap="round"/><circle cx="24" cy="40" r="3.2" ${cc}/>`,
  idle: `<path d="M24 8L42 39H6Z" ${cc}/><path d="M24 18V29" stroke="#120d02" stroke-width="4"/><circle cx="24" cy="34.2" r="2.3" fill="#120d02"/>`,
  wrench: `<g transform="translate(48 0) scale(-2 2)"><path d="${WR}" ${cc}/></g>`,
  acu: `<path d="${ACU}" ${cc}/>`, torso: `<g transform="translate(0 -.650)"><path fill-rule="evenodd" d="M20.500 7.500H27.500L30.500 11V16L27.500 19.800L24 22.500L20.500 19.800L17.500 16V11ZM20 12.800V15.200H28V12.800Z" ${cc}/><path fill-rule="evenodd" d="M3 13.500L9 9.500H15.500V14.500L17 17.500L12.500 31L10 33.500H7.500L5.200 22.500L3 19ZM8.300 14V17.600H13V14Z" ${cc}/><g transform="translate(48 0) scale(-1 1)"><path fill-rule="evenodd" d="M3 13.500L9 9.500H15.500V14.500L17 17.500L12.500 31L10 33.500H7.500L5.200 22.500L3 19ZM8.300 14V17.600H13V14Z" ${cc}/></g><path fill-rule="evenodd" d="M19 20L24 24.800L29 20L34.600 34.500L29.500 35.200L24 32.600L18.500 35.200L13.400 34.500ZM19 27.800V29.800H29V27.800Z" ${cc}/><path d="M18 37.400L24 34.800L30 37.400L27 40.600L24 41.800L21 40.600Z" ${cc}/></g>`,
  tank: `<path d="M12.500 24.500L16 16.500H27L29.500 19H46.500V21.600H31L32.500 24.500Z" ${cc}/><path fill-rule="evenodd" d="M4.500 26.300H41L43.500 29.500L39.500 36H8L2 30.500ZM10 30.200V32.400H37V30.200Z" ${cc}/>`,
  clock: `<circle cx="24" cy="24" r="19" ${cc}/><path d="M24 12V24L32 28" fill="none" stroke="#0b1114" stroke-width="3.6"/>`,
  eye: `<path d="M3 24C12 10 36 10 45 24C36 38 12 38 3 24Z" ${cs(3.4)}/><circle cx="24" cy="24" r="6.5" ${cc}/>`,
  recyc: (() => { const p = (r, a) => `${n(24 + r * Math.cos(a * Math.PI / 180))} ${n(24 + r * Math.sin(a * Math.PI / 180))}`; return [-205, -85, 35].map(a => `<path d="M${p(16.6, a)}L${p(20.6, a)}A20.600 20.600 0 0 1 ${p(20.6, a + 72)}L${p(25.6, a + 70)}L${p(18.6, a + 104)}L${p(16.6, a + 100)}A16.600 16.600 0 0 0 ${p(16.6, a)}Z" ${cc}/>`).join(''); })(),
  menu: `<path d="${arc(13, -52, 232)}" ${cs(5.4)}/><circle cx="24" cy="24" r="5.4" ${cc}/>`,
  pause: `<rect x="13" y="11" width="8" height="26" ${cc}/><rect x="27" y="11" width="8" height="26" ${cc}/>`,
  hands: `<path d="M1.500 12L8 15L4.800 29L1 26.800ZM9.800 15.800L12.500 17L9.200 31.200L6.600 29.900ZM46.500 12L40 15L43.200 29L47 26.800Z" ${cc}/><path d="M14.500 18L22 15.500L26.500 17L38 16L41 29.500L36.500 33L33 35.500L29.500 37.500L25.500 38.500L20.500 36.500L11.500 31Z" ${cc}/><path d="M26.500 17L19.500 23.500C20.500 27 24 26.500 27 23.800L37.500 32M33.500 35L28 30M29.800 37.300L24.800 32.800M25.500 38.400L21.800 35" fill="none" stroke="#080c0e" stroke-width="1.7" stroke-linecap="round"/>`,
  loop: `<path d="M16 34H10V14H34V30" ${cs(3.6)}/><path d="M26 28H42L34 38Z" ${cc}/>`,
  t: k => `<circle cx="24" cy="25" r="17" ${cs(3.6)}/><path d="M20 8L24 2.5L28 8Z" ${cc}/>` + Array.from({ length: k }, (_, i) => `<rect x="${24 - 2 - (k - 1) * 4 + i * 8}" y="17" width="4" height="16" ${cc}/>`).join(''),
  t4: `<path d="${arc(17, -170, 100)}" ${cs(4)}/><circle cx="11" cy="37" r="4.6" ${cc}/>`,
  tpl: `<path d="M8 30V8H36" ${cs(3.6)}/><rect x="17" y="17" width="23" height="22" ${cs(3.6)}/><path d="M17 23H40" ${cs(3)}/>`,
  shapes: `<rect x="5" y="13" width="12" height="13" ${cc}/><path d="M25 12L32 26H18Z" ${cc}/><path d="M33 26A6.5 6.5 0 0 1 46 26Z" ${cc}/><path d="M4 30V36H46V30" ${cs(2.2)}/>`,
  prev: `<path d="M33 8V40L12 24Z" ${cc}/>`, first: `<path d="M40 8V40L18 24Z" ${cc}/><rect x="8" y="8" width="5" height="32" ${cc}/>`,
};
for (const [i, [x, y]] of Object.entries({ mass: [0, -2.3], transport: [-1, -1.5], reclaim: [0, 1.8], capture: [0, -3], wrench: [1, 1], tank: [-.3, -2.3], hands: [0, -1.3], loop: [-2, -2], tpl: [0, .5], shapes: [-1, 0], prev: [1.5, 0] })) I[i] = `<g transform="translate(${x} ${y})">${I[i]}</g>`;
// Pings and overlays, on their own 44 x 28 plates.
const PB = `<g opacity=".7"><path d="M2 2L12.400 8.400M42 2L31.600 8.400M2 26L12.400 19.600M42 26L31.600 19.600M22 0V2.400M22 28V25.600M3.400 14H8.400M40.600 14H35.600" ${cs(1.300)}/></g>`;
const ping = {
  // one frame for all four (lines in from the corners, short axis marks), the command's own symbol in the middle
  alert: `${PB}<circle cx="22" cy="14" r="7.600" ${cs(2)}/><path d="M22 9.800V18.200M17.800 14H26.200" ${cs(2.400)}/>`,
  move: `${PB}<circle cx="22" cy="14" r="5" ${cs(1.800)}/>${[0, 90, 180, 270].map(a => `<path transform="rotate(${a} 22 14)" d="M22 3.400L25.300 7.600H18.700Z" ${cc}/>`).join('')}<circle cx="22" cy="14" r="1.800" ${cc}/>`,
  attack: `${PB}<rect x="17.200" y="9.200" width="9.600" height="9.600" ${cs(2)}/><rect x="20.300" y="12.300" width="3.400" height="3.400" ${cc}/><path d="M14 9V5.600H17.400M30 9V5.600H26.600M14 19V22.400H17.400M30 19V22.400H26.600" ${cs(1.600)}/>`,
  marker: `${PB}<path d="M14.500 7.400H29.500V18.400H25L22 22.400L19 18.400H14.500Z" ${cs(1.800)} stroke-linejoin="round"/><path d="M17.600 11.200H26.400M17.600 14.800H23.600" ${cs(1.800)}/>`,
  globe: `<circle cx="22" cy="14" r="10" ${cs(1.5)}/><ellipse cx="22" cy="14" rx="4.6" ry="10" ${cs(1.3)}/><path d="M12 14H32M13.6 8.6H30.4M13.6 19.4H30.4M22 4V24" ${cs(1.2)}/>`,
  team: `<g transform="translate(.5 2.800) scale(.465)"><path d="${ACU}" fill="#b4f04e"/></g><g transform="translate(21 2.800) scale(.465)"><path d="${ACU}" fill="#ffa02e"/></g>`,
  econ: `<path d="M14 25L30 3" stroke="#8fa27a" stroke-width="1.3"/><g color="${MASS}" transform="translate(4 2) scale(.3)">${massG}</g><g color="${ENERGY}" transform="translate(26 11) scale(.3)">${energyG}</g>`,
  mil: `<path d="M14 26L30 2" ${cs(1.3)} opacity=".7"/><g transform="translate(1.500 -2.500) scale(.42)">${I.tank}</g><path d="M26.500 11.500H39.500A6.500 6.500 0 0 1 26.500 11.500ZM32 17H34V19.500L38 26H28L32 19.500Z" ${cc}/><path d="M33 12V7.500" ${cs(1.5)}/>`,
  more: `<path d="M5 10.5H25V5L39 14L25 23V17.5H5Z" ${cc}/>`,
};
function defs() { return defs0() + kdefs(); }
function defs0() {
  const m = METAL, g = (id, st, v) => `<linearGradient id="${id}" ${v ? 'x2="0" y2="1"' : ''}>${st.map(([o, c, a]) => `<stop offset="${o}" stop-color="${c}" ${a != null ? `stop-opacity="${a}"` : ''}/>`).join('')}</linearGradient>`;
  return g('glass', [[0, T.tint, .62], [.5, T.tint2, .74], [1, T.tint, .8]], 1) + g('glassSolid', [[0, T.tint, .9], [1, T.tint2, .96]], 1) + g('metalV', [[0, m[0]], [.32, m[1]], [.7, m[2]], [1, m[3]]], 1) + g('metalH', [[0, m[2]], [.35, m[1]], [.62, m[0]], [.8, m[1]], [1, m[3]]]) +
    g('btnFace', [[0, '#1c2529'], [.48, '#0c1114'], [.5, '#05080a'], [1, '#0b1114']], 1) + g('btnOn', [[0, T.glow, .95], [.5, T.glow, .55], [1, T.glow, .8]], 1) + g('plate', [[0, '#26363b'], [.12, '#131d21'], [.6, '#060a0c'], [1, '#0f1b1f']], 1) +
    g('hinge', [[0, '#c9cfd2'], [1, '#6f777b']], 1) + g('gm', [[0, '#d4ff6a'], [.45, '#93de1f'], [1, '#4f8a0c']], 1) + g('ge', [[0, '#ffd876'], [.45, '#ffa01c'], [1, '#a85406']], 1) + g('hp', [[0, '#3fae35'], [1, '#3fae35']], 1) + g('slot', [[0, '#000'], [1, '#1b2326']], 1) +
    g('warn', [[0, '#ff3a20', .5], [.6, '#ff3a20', .16], [1, '#ff3a20', .1]]) + g('me', [[0, '#7ee04a', .05], [.5, '#4fb52a', .34], [1, '#4fb52a', .42]]) + g('gloss', [[0, '#fff', .22], [1, '#fff', 0]], 1) + g('rail', [[0, m[3]], [.2, m[1]], [.36, m[0]], [.5, m[1]], [.8, m[2]], [1, m[3]]]) +
    `<radialGradient id="ball" cx=".36" cy=".3" r=".8"><stop offset="0" stop-color="${m[0]}"/><stop offset=".4" stop-color="${m[1]}"/><stop offset="1" stop-color="${m[3]}"/></radialGradient>
    <pattern id="scan" width="4" height="3" patternUnits="userSpaceOnUse"><rect width="4" height="1" fill="#fff" opacity=".035"/></pattern>
    <pattern id="ribs" width="3" height="3" patternUnits="userSpaceOnUse"><rect width="1.2" height="3" fill="#fff" opacity=".07"/></pattern>
    <filter id="bl1" x="-60%" y="-60%" width="220%" height="220%"><feGaussianBlur stdDeviation="1"/></filter><filter id="bl2" x="-60%" y="-60%" width="220%" height="220%"><feGaussianBlur stdDeviation="2.4"/></filter>
    <filter id="bl4" x="-200" y="-200" width="2400" height="1600" filterUnits="userSpaceOnUse"><feGaussianBlur stdDeviation="3.4"/></filter><filter id="bl9" x="-200" y="-200" width="2400" height="1600" filterUnits="userSpaceOnUse"><feGaussianBlur stdDeviation="9"/></filter><filter id="sh" x="-200" y="-200" width="2400" height="1600" filterUnits="userSpaceOnUse"><feGaussianBlur stdDeviation="7"/></filter>`;
}
