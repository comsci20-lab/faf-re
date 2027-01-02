// ---- The transmission (FAF's missiontext.lua PlayMFDMovie): a mission's speaker as a hologram, the name, the words. ----
// FAF plays a 190 x 190 video at 2,147 (UI 1.25: 237 px at 2,184), over the minimap, with the words under it at 30,395,
// 300 wide. Here one glass panel holds all of it, beside the minimap instead of over it (top with the MFD's): the
// speaker's name on top, the picture as a hologram in the faction's light, the side, voice level and time beside it, the
// words under it, and how far the line has got. The lines are made up; the speakers are the campaign's own.
const TXM = { k: .58, big: false };
const TXS = { uef: ['General Samantha Clarke', 'UEF', 'uef'], cybran: ['Elite Commander Dostya', 'Cybran Nation', 'cybran'], aeon: ['Crusader Rhiza', 'Aeon Loyalists', 'aeon'], seraphim: ['Dr. Brackman', 'Cybran Nation', 'cybran'] };
const TXLINE = 'Commander, the Seraphim are massing beyond the northern ridge. Hold the gate; my forces will come around their flank within the hour.';
// A head and shoulders in light: the shape lit from inside, scan lines across, one band slipped sideways.
function holoBust(x, y, w, h, mark) {
  const id = 'hb' + (++uid), gid = 'hbg' + uid, pid = 'hbp' + uid, X = u => n(x + u * w), Y = v => n(y + v * h);
  const fig = `M${X(.08)} ${Y(1)}C${X(.1)} ${Y(.8)} ${X(.22)} ${Y(.72)} ${X(.36)} ${Y(.68)}L${X(.4)} ${Y(.6)}C${X(.31)} ${Y(.55)} ${X(.3)} ${Y(.42)} ${X(.31)} ${Y(.32)}C${X(.32)} ${Y(.16)} ${X(.42)} ${Y(.1)} ${X(.5)} ${Y(.1)}C${X(.58)} ${Y(.1)} ${X(.68)} ${Y(.16)} ${X(.69)} ${Y(.32)}C${X(.7)} ${Y(.42)} ${X(.69)} ${Y(.55)} ${X(.6)} ${Y(.6)}L${X(.64)} ${Y(.68)}C${X(.78)} ${Y(.72)} ${X(.9)} ${Y(.8)} ${X(.92)} ${Y(1)}Z`;
  let s = `<defs><linearGradient id="${gid}" x2="0" y2="1"><stop offset="0" stop-color="${T.core}" stop-opacity=".75"/><stop offset=".45" stop-color="${T.glow}" stop-opacity=".5"/><stop offset="1" stop-color="${T.glow}" stop-opacity=".08"/></linearGradient>` +
    `<pattern id="${pid}" width="4" height="3" patternUnits="userSpaceOnUse"><rect width="4" height="1.2" fill="#000" opacity=".55"/></pattern></defs>`;
  s += `<clipPath id="${id}"><rect x="${x}" y="${y}" width="${w}" height="${h}"/></clipPath><g clip-path="url(#${id})"><rect x="${x}" y="${y}" width="${w}" height="${h}" fill="#020608"/>` +
    `<ellipse cx="${X(.5)}" cy="${Y(.45)}" rx="${n(w * .55)}" ry="${n(h * .5)}" fill="${T.glow}" opacity=".16" filter="url(#bl9)"/>` +
    // the floor grid the projector throws
    Array.from({ length: 7 }, (_, i) => `<path d="M${x} ${Y(.12 + i * .14)}H${x + w}" stroke="${T.glow}" opacity=".08"/>`).join('') +
    // the projector's beam from below, and a faint copy of the figure a little to the side
    `<path d="M${X(.42)} ${y + h}L${X(.02)} ${y}H${X(.98)}L${X(.58)} ${y + h}Z" fill="${T.glow}" opacity=".07"/><path d="${fig}" transform="translate(-4 0)" fill="${T.glow}" opacity=".14"/>` +
    `<path d="${fig}" fill="${T.glow}" opacity=".35" filter="url(#bl4)"/><path d="${fig}" fill="url(#${gid})" stroke="${T.core}" stroke-width="1.200" stroke-opacity=".8"/>` +
    // shoulder plates, a headset with its microphone, the side's mark on the chest
    `<path d="M${X(.12)} ${Y(.9)}C${X(.14)} ${Y(.8)} ${X(.22)} ${Y(.74)} ${X(.34)} ${Y(.72)}L${X(.36)} ${Y(.8)}C${X(.26)} ${Y(.81)} ${X(.18)} ${Y(.85)} ${X(.12)} ${Y(.9)}Z" fill="${T.glow}" fill-opacity=".3" stroke="${T.core}" stroke-opacity=".8"/>` +
    `<path d="M${X(.88)} ${Y(.9)}C${X(.86)} ${Y(.8)} ${X(.78)} ${Y(.74)} ${X(.66)} ${Y(.72)}L${X(.64)} ${Y(.8)}C${X(.74)} ${Y(.81)} ${X(.82)} ${Y(.85)} ${X(.88)} ${Y(.9)}Z" fill="${T.glow}" fill-opacity=".3" stroke="${T.core}" stroke-opacity=".8"/>` +
    `<path d="M${X(.31)} ${Y(.3)}C${X(.3)} ${Y(.12)} ${X(.7)} ${Y(.12)} ${X(.69)} ${Y(.3)}" fill="none" stroke="${T.core}" stroke-width="2" opacity=".55"/><rect x="${X(.67)}" y="${Y(.3)}" width="${n(w * .05)}" height="${n(h * .1)}" rx="2" fill="${T.core}" opacity=".7"/><path d="M${X(.7)} ${Y(.4)}Q${X(.68)} ${Y(.5)} ${X(.56)} ${Y(.5)}" fill="none" stroke="${T.core}" stroke-width="1.400" opacity=".7"/>` +
    (mark ? `<g opacity=".8">${mark(X(.5) - n(w * .045), Y(.84), n(w * .09))}</g>` : '') +
    // a visor and collar in brighter light
    `<path d="M${X(.36)} ${Y(.3)}H${X(.64)}L${X(.62)} ${Y(.36)}H${X(.38)}Z" fill="${T.core}" opacity=".75"/><path d="M${X(.36)} ${Y(.68)}L${X(.5)} ${Y(.76)}L${X(.64)} ${Y(.68)}" fill="none" stroke="${T.core}" stroke-width="1.400" opacity=".7"/>` +
    // one band slipped sideways, and a bright line where the scan is
    `<clipPath id="${id}b"><rect x="${x}" y="${Y(.5)}" width="${w}" height="${n(h * .05)}"/></clipPath><g clip-path="url(#${id}b)" transform="translate(7 0)"><rect x="${x}" y="${Y(.5)}" width="${w}" height="${n(h * .05)}" fill="#020608"/><path d="${fig}" fill="url(#${gid})" opacity=".9"/></g>` +
    `<rect x="${x}" y="${Y(.82)}" width="${w}" height="2" fill="${T.core}" opacity=".35"/><rect x="${x}" y="${y}" width="${w}" height="${h}" fill="url(#${pid})"/></g>`;
  // the frame's corner marks
  return s + [[x, y, 1, 1], [x + w, y, -1, 1], [x, y + h, 1, -1], [x + w, y + h, -1, -1]].map(([a, b, i, j]) => `<path d="M${a} ${b + j * 16}V${b}H${a + i * 16}" fill="none" stroke="${T.core}" stroke-width="1.600"/>`).join('');
}
function txBig() {
  const x = 312, y = 101, W = 392, [who, side, f] = TXS[V.fac], vs = 240, vx = x + 12, vy = y + 46, lines = wrapWords(TXLINE, 46), H = 318 + lines.length * 21 + 20, d = box(x, y, W, H, 10);
  let s = `<g ${fx('tx', 'frame', fxo(x + W / 2, y + H / 2))}>` + glass(d, { a: .94 }) + `${coat(d, .45)}` + wash(d, 16, .18) + tube(d, 1.4, .95) + bracket(x + W + 6, y + 16, H - 32, 1, 9);
  s += `<g ${fx('tx', 'video')}>${holoBust(vx, vy, vs, vs, (mx, my, ms) => flag(f, T.core, mx, my, ms))}</g></g>`;
  // who speaks: the side's mark, the name, the side
  s += `<g ${fx('tx', 'name')}>` + flag(f, T.core, x + 14, y + 13, 20) + txt(x + 42, y + 30, who, { s: 17, w: 700, f: '#fff' }) + hair(x + 12, y + 40, x + W - 12, y + 40, .45);
  // beside the picture: what it is, the voice's level, the time
  const cx = vx + vs + 14, cw = x + W - 12 - cx;
  s += txt(cx, vy + 14, 'Transmission', { s: 12.5, w: 700, f: T.glow }) + txt(cx, vy + 32, side, { s: 12.5, f: T.soft });
  const lv = [.3, .55, .9, .7, 1, .6, .8, .45, .25, .5, .35];
  s += lv.map((v, i) => { const bh = 46 * v; return `<rect x="${n(cx + i * (cw / lv.length))}" y="${n(vy + 112 - bh / 2)}" width="${n(cw / lv.length - 3)}" height="${n(bh)}" rx="1.5" fill="${T.glow}" opacity="${.5 + v * .5}"/>`; }).join('');
  s += txt(cx, vy + 168, '0:07', { s: 18, w: 700, f: '#fff' }) + txt(cx + 46, vy + 168, '/ 0:12', { s: 13.5, f: T.soft });
  s += lbIco('tx_big', cx + cw - 30, vy - 2, 30, 'Back to the small panel', '<path d="M6 1v5H1M12 1v5h5M6 17v-5H1M12 17v-5h5"/>') + btn('tx_log', 'Transmission log: every line so far', `<path class="rim" d="${box(cx, vy + 196, cw, 30, 5)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}"/><path class="lit" d="${box(cx, vy + 196, cw, 30, 5)}" fill="${T.glow}"/><g class="ic">${txt(cx + cw / 2, vy + 216, 'Log', { s: 14, w: 700, a: 'middle', f: T.core })}</g>`) + '</g>';
  // the words, then how far the line has got
  const ty = vy + vs + 30;
  const cid = 'txc' + (++uid); // the words are uncovered from the left, as FAF's subtitle strip grows
  s += `<clipPath id="${cid}"><rect ${fx('tx', 'subs', fxo(x + 10, ty))} x="${x + 10}" y="${ty - 20}" width="${W - 20}" height="${lines.length * 21 + 12}"/></clipPath><g clip-path="url(#${cid})">` + lines.map((l, i) => txt(x + 16, ty + i * 21, l, { s: 15.5, f: '#eef4f5' })).join('') + '</g>';
  return s + `<g ${fx('tx', 'name')}>` + `<path d="M${x + 16} ${y + H - 16}H${x + W - 16}" stroke="${T.dim}" stroke-width="1.600" opacity=".6"/>` + tube(`M${x + 16} ${y + H - 16}H${n(x + 16 + (W - 32) * TXM.k)}`, 2, 1) + '</g>';
}
// The usual size: under the minimap's frame, as wide as it, clear of the unit view. The picture, the name and the words;
// the side, voice, time, Log and Enlarge small beside the picture. Enlarge opens the big one (txBig) beside the minimap.
function txSmall() {
  const x = 10, y = 438, W = 282, [who, side, f] = TXS[V.fac], ps = 84, px = x + 12, py = y + 34, lines = wrapWords(TXLINE, 37), H = 34 + ps + 14 + lines.length * 18 + 16, d = box(x, y, W, H, 9);
  let s = `<g ${fx('tx', 'frame', fxo(x + W / 2, y + H / 2))}>` + glass(d, { a: .94 }) + `${coat(d, .45)}` + wash(d, 12, .16) + tube(d, 1.3, .9) + bracket(x + W + 6, y + 14, H - 28, 1, 8);
  s += `<g ${fx('tx', 'video')}>${holoBust(px, py, ps, ps, (mx, my, ms) => flag(f, T.core, mx, my, ms))}</g></g>`;
  const cx = px + ps + 12, cw = x + W - 12 - cx, lv = [.3, .55, .9, .7, 1, .6, .8, .45, .25, .5, .35];
  s += `<g ${fx('tx', 'name')}>` + flag(f, T.core, x + 12, y + 10, 16) + txt(x + 34, y + 23, fitText(who, W - 46, 14.5), { s: 14.5, w: 700, f: '#fff' }) +
    txt(cx, py + 11, side, { s: 11.5, f: T.soft }) + lv.map((v, i) => { const bh = 22 * v; return `<rect x="${n(cx + i * (cw / lv.length))}" y="${n(py + 32 - bh / 2)}" width="${n(cw / lv.length - 2.5)}" height="${n(bh)}" rx="1" fill="${T.glow}" opacity="${.5 + v * .5}"/>`; }).join('') +
    txt(cx, py + 66, '0:07', { s: 14, w: 700, f: '#fff' }) + txt(cx + 34, py + 66, '/ 0:12', { s: 11.5, f: T.soft }) +
    lbIco('tx_log', x + W - 12 - 58, py + 54, 26, 'Transmission log: every line so far', '<path d="M3 3h12M3 7h12M3 11h12M3 15h8"/>') + lbIco('tx_big', x + W - 12 - 26, py + 54, 26, 'Enlarge', '<path d="M1 6V1h5M17 6V1h-5M1 12v5h5M17 12v5h-5"/>') + '</g>';
  const ty = py + ps + 22, cid = 'txc' + (++uid);
  s += `<clipPath id="${cid}"><rect ${fx('tx', 'subs', fxo(x + 10, ty))} x="${x + 10}" y="${ty - 16}" width="${W - 20}" height="${lines.length * 18 + 8}"/></clipPath><g clip-path="url(#${cid})">` + lines.map((l, i) => txt(x + 13, ty + i * 18, l, { s: 13.5, f: '#eef4f5' })).join('') + '</g>';
  return s + `<g ${fx('tx', 'name')}><path d="M${x + 13} ${y + H - 9}H${x + W - 13}" stroke="${T.dim}" stroke-width="1.400" opacity=".6"/>` + tube(`M${x + 13} ${y + H - 9}H${n(x + 13 + (W - 26) * TXM.k)}`, 1.6, 1) + '</g>';
}
const transmission = () => TXM.big ? txBig() : txSmall();
function txClick(id) { if (id === 'tx_log') return true; if (id === 'tx_big') { TXM.big = !TXM.big; render(); return true; } return false; }
