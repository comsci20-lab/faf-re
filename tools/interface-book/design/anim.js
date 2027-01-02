// ---- Show and hide: how windows, panels, notices and the transmission appear and go. ----
// Every effect is a list of stops per part: [ms, css, easing to the next stop]. One list makes three things: the one-shot
// open and close a real window plays (.draw / .shut), the looping demo on the Effects screen, and frozen frames of it.
const EZ = { out: 'cubic-bezier(.2,.8,.2,1)', in: 'cubic-bezier(.4,0,1,1)', io: 'cubic-bezier(.4,0,.2,1)', lin: 'linear' };
const FXS = {
  // a window (QuickDialog, input, desync, game menu, Options): open 0..580 ms, close 0..180 ms
  win: {
    dim:  { o: [[0, 'opacity:0', EZ.out], [180, 'opacity:1']], c: [[0, 'opacity:1', EZ.in], [140, 'opacity:0']] },
    glass: { o: [[0, 'opacity:0;transform:scale(.97)', EZ.out], [220, 'opacity:1;transform:scale(1)']], c: [[0, 'opacity:1', EZ.in], [140, 'opacity:0']] },
    rim:  { o: [[0, 'opacity:1;stroke-dashoffset:1'], [60, 'opacity:1;stroke-dashoffset:1', EZ.io], [420, 'opacity:1;stroke-dashoffset:0', 'ease-out'], [640, 'opacity:0;stroke-dashoffset:0']],
            c: [[0, 'opacity:1;stroke-dashoffset:0', EZ.in], [120, 'opacity:.7;stroke-dashoffset:1'], [130, 'opacity:0;stroke-dashoffset:1']] },
    tube: { o: [[0, 'opacity:0'], [300, 'opacity:0', 'ease-out'], [440, 'opacity:1']], c: [[0, 'opacity:1', EZ.in], [80, 'opacity:0']] },
    brkL: { o: [[0, 'opacity:0;transform:translateX(-8px)'], [120, 'opacity:0;transform:translateX(-8px)', EZ.out], [320, 'opacity:1;transform:translateX(0)']], c: [[0, 'opacity:1;transform:translateX(0)', EZ.in], [100, 'opacity:0;transform:translateX(-8px)']] },
    brkR: { o: [[0, 'opacity:0;transform:translateX(8px)'], [120, 'opacity:0;transform:translateX(8px)', EZ.out], [320, 'opacity:1;transform:translateX(0)']], c: [[0, 'opacity:1;transform:translateX(0)', EZ.in], [100, 'opacity:0;transform:translateX(8px)']] },
    ttl:  { o: [[0, 'opacity:0;transform:scaleX(.03)'], [100, 'opacity:0;transform:scaleX(.03)', EZ.out], [440, 'opacity:1;transform:scaleX(1)']], c: [[0, 'opacity:1', EZ.in], [100, 'opacity:0']] },
    scan: { o: [[0, 'opacity:0;transform:translateY(0)'], [100, 'opacity:.6;transform:translateY(0)', EZ.lin], [560, 'opacity:0;transform:translateY(var(--h))']], c: [[0, 'opacity:0']] },
    b0:   { o: [[0, 'opacity:0;transform:scaleX(.03)'], [200, 'opacity:0;transform:scaleX(.03)', EZ.out], [540, 'opacity:1;transform:scaleX(1)']], c: [[0, 'opacity:1', EZ.in], [100, 'opacity:0']] },
    b1:   { o: [[0, 'opacity:0;transform:scaleX(.03)'], [240, 'opacity:0;transform:scaleX(.03)', EZ.out], [580, 'opacity:1;transform:scaleX(1)']], c: [[0, 'opacity:1', EZ.in], [100, 'opacity:0']] },
    b2:   { o: [[0, 'opacity:0;transform:scaleX(.03)'], [280, 'opacity:0;transform:scaleX(.03)', EZ.out], [620, 'opacity:1;transform:scaleX(1)']], c: [[0, 'opacity:1', EZ.in], [100, 'opacity:0']] },
  },
  // a battle panel from its screen edge (collapse button, or the HUD coming back after a cinematic)
  panel: {
    slide: { o: [[0, 'transform:translateX(var(--off))', EZ.out], [240, 'transform:translateX(0)']], c: [[0, 'transform:translateX(0)', EZ.in], [180, 'transform:translateX(var(--off))']] },
    flash: { o: [[0, 'opacity:0'], [200, 'opacity:0', 'ease-out'], [240, 'opacity:1', 'ease-in'], [520, 'opacity:0']], c: [[0, 'opacity:0']] },
  },
  // a notice under the top menu: drops in, stays its seconds, fades
  note: {
    bar: { o: [[0, 'opacity:0;transform:translateY(-16px)', 'ease-out'], [200, 'opacity:1;transform:translateY(0)']], c: [[0, 'opacity:1', EZ.in], [300, 'opacity:0']] },
    ttl: { o: [[0, 'opacity:0;transform:scaleX(.03)'], [60, 'opacity:0;transform:scaleX(.03)', EZ.out], [400, 'opacity:1;transform:scaleX(1)']], c: [[0, 'opacity:1']] },
    scan: { o: [[0, 'opacity:0;transform:translateY(0)'], [120, 'opacity:.6;transform:translateY(0)', EZ.lin], [420, 'opacity:0;transform:translateY(var(--h))']], c: [[0, 'opacity:0']] },
  },
  // the transmission: a line opens to the picture, the picture flickers on, the words run out; the reverse to go
  tx: {
    frame: { o: [[0, 'opacity:0;transform:scale(.06,.03)'], [40, 'opacity:1;transform:scale(.2,.03)', 'ease-out'], [160, 'opacity:1;transform:scale(1,.03)', EZ.out], [400, 'opacity:1;transform:scale(1,1)']],
             c: [[0, 'opacity:1;transform:scale(1,1)'], [360, 'opacity:1;transform:scale(1,1)', EZ.in], [520, 'opacity:1;transform:scale(1,.03)', EZ.in], [620, 'opacity:0;transform:scale(.06,.03)']] },
    video: { o: [[0, 'opacity:0'], [400, 'opacity:0', EZ.lin], [460, 'opacity:.75'], [500, 'opacity:.25'], [560, 'opacity:1']], c: [[0, 'opacity:1'], [200, 'opacity:1', EZ.in], [360, 'opacity:0']] },
    name:  { o: [[0, 'opacity:0'], [400, 'opacity:0', 'ease-out'], [560, 'opacity:1']], c: [[0, 'opacity:1', EZ.in], [200, 'opacity:0']] },
    subs:  { o: [[0, 'transform:scaleX(0)'], [560, 'transform:scaleX(0)', EZ.lin], [935, 'transform:scaleX(1)']], c: [[0, 'transform:scaleX(1)', EZ.lin], [200, 'transform:scaleX(0)']] },
  },
};
// how long each effect's open and close last, from its parts
const fxLen = (e, k) => Math.max(...Object.values(FXS[e]).map(p => p[k].at(-1)[0]));
// the demo loop: open at 0, close at `hold`, then a pause with it gone
const FXLOOP = { win: [1700, 2600], panel: [1700, 2600], note: [2600, 3400], tx: [2200, 3300] };
function fxCss() {
  const kf = (name, stops, P) => `@keyframes ${name}{` + stops.map(([t, c, e]) => `${n(t / P * 100)}%{${c}${e ? `;animation-timing-function:${e}` : ''}}`).join('') + '}';
  let s = '[class*="fx-"]{transform-box:view-box}.fxrd{opacity:0}.fxsc{opacity:0}';
  for (const [e, parts] of Object.entries(FXS)) {
    const [hold, P] = FXLOOP[e], To = fxLen(e, 'o'), Tc = fxLen(e, 'c');
    for (const [p, { o, c }] of Object.entries(parts)) {
      const loop = [...o, [hold, o.at(-1)[1], c[0][2]], ...c.slice(1).map(([t, css, ez]) => [hold + t, css, ez]), [P, c.at(-1)[1]]];
      s += kf(`fxO_${e}_${p}`, [...o, [To, o.at(-1)[1]]], To) + kf(`fxC_${e}_${p}`, [...c, [Tc, c.at(-1)[1]]], Tc) + kf(`fxL_${e}_${p}`, loop, P);
      s += `.draw .fx-${e}-${p}{animation:fxO_${e}_${p} ${To}ms linear backwards}.shut .fx-${e}-${p}{animation:fxC_${e}_${p} ${Tc}ms linear forwards}.fxlive .fx-${e}-${p},.fxfz .fx-${e}-${p}{animation:fxL_${e}_${p} ${P}ms linear infinite}`;
    }
  }
  // a frozen frame: every part stopped at the same moment of its loop
  s += '.fxfz *{animation-play-state:paused!important;animation-delay:var(--t)!important}';
  return s + '@media(prefers-reduced-motion:reduce){.draw [class*="fx-"],.shut [class*="fx-"],.fxlive [class*="fx-"]{animation:none!important}}';
}
{ const st = document.createElement('style'); st.textContent = fxCss(); document.head.appendChild(st); }
const fx = (e, p, x = '') => `class="fx-${e}-${p}" ${x}`;
const fxo = (x, y) => `style="transform-origin:${n(x)}px ${n(y)}px"`;

// The light that draws a window's rim: from the top's middle down both sides to the bottom's middle, over the tube,
// then fades so the tube stays. Same corners as box(): cut, or swept for Aeon and Seraphim.
function rimDraw(x, y, w, h, c = 10, e = 'win') {
  const m = n(x + w / 2), k = (x1, y1, qx, qy) => T.round ? `Q${n(qx)} ${n(qy)} ${n(x1)} ${n(y1)}` : `L${n(x1)} ${n(y1)}`;
  const R = `M${m} ${y}L${n(x + w - c)} ${y}${k(x + w, y + c, x + w, y)}L${x + w} ${n(y + h - c)}${k(x + w - c, y + h, x + w, y + h)}L${m} ${y + h}`;
  const L = `M${m} ${y}L${n(x + c)} ${y}${k(x, y + c, x, y)}L${x} ${n(y + h - c)}${k(x + c, y + h, x, y + h)}L${m} ${y + h}`;
  const one = d => `<path d="${d}" pathLength="1" stroke-dasharray="1 1" stroke="${T.glow}" stroke-width="7" opacity=".55" filter="url(#bl4)"/><path d="${d}" pathLength="1" stroke-dasharray="1 1" stroke="#fff" stroke-width="2"/>`;
  return `<g class="fxrd fx-${e}-rim" fill="none" stroke-linecap="round">${one(R)}${one(L)}</g>`;
}
// One sweep of brighter scan lines down the glass, clipped to it.
function scanSweep(d, x, y, w, h, e = 'win') {
  const id = 'sw' + (++uid), gid = 'swg' + uid;
  return `<defs><linearGradient id="${gid}" x2="0" y2="1"><stop offset="0" stop-color="${T.glow}" stop-opacity="0"/><stop offset=".8" stop-color="${T.glow}" stop-opacity=".55"/><stop offset="1" stop-color="${T.core}" stop-opacity=".9"/></linearGradient></defs>` +
    `<clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})"><g class="fxsc fx-${e}-scan" style="--h:${h + 30}px"><rect x="${x}" y="${y - 30}" width="${w}" height="30" fill="url(#${gid})"/><rect x="${x}" y="${y - 30}" width="${w}" height="30" fill="url(#scan)" opacity="1"/></g></g>`;
}

// ---- The Effects screen: one row per effect, frozen frames of it and a live loop at the end. ----
// A small window, as the QuickDialog draws it, for the window rows.
function fxMiniWin(cx, cy) {
  const w = 168, h = 92, x = cx - w / 2, y = cy - h / 2, d = box(x, y, w, h, 8);
  let s = `<g ${fx('win', 'dim')}><rect x="${cx - 105}" y="${cy - 70}" width="210" height="140" fill="#000" opacity=".45"/></g>`;
  s += `<g ${fx('win', 'glass', fxo(cx, cy))}>` + glass(d, { a: .92 }) + `${coat(d, .42)}` + wash(d, 12, .18) + '</g>';
  s += `<g ${fx('win', 'tube')}>${tube(d, 1.2, .8)}</g>` + `<g ${fx('win', 'brkL')}>${bracket(x - 5, y + 12, h - 24, -1, 6)}</g><g ${fx('win', 'brkR')}>${bracket(x + w + 5, y + 12, h - 24, 1, 6)}</g>` + rimDraw(x, y, w, h, 8) + scanSweep(d, x, y, w, h);
  s += `<g ${fx('win', 'ttl', fxo(cx, y + 17))}>${holoTitle(cx, y + 20, w - 24, 'Quit Game', 11)}</g>` + `<g ${fx('win', 'glass', fxo(cx, cy))}>${txt(cx, y + 44, 'Are you sure?', { s: 11, a: 'middle', f: '#e6f0f2' })}</g>`;
  [0, 1].forEach(i => { const bx = x + 12 + i * 76, by = y + h - 30; s += `<g ${fx('win', 'b' + i, fxo(bx + 34, by + 10))}>${hbtn('fxb' + i, bx, by, 68, 22, ['Quit', 'Keep'][i], { s: 10, in: 3, c: 5, f: '#eef8fa' })}</g>`; });
  return s;
}
// A battle panel against the screen's left edge.
function fxMiniPanel(cx, cy) {
  const x0 = cx - 105, y = cy - 34, w = 120, h = 68, d = box(x0 + 8, y, w, h, 8), id = 'fpc' + (++uid);
  let s = `<rect x="${x0}" y="${cy - 70}" width="2" height="140" fill="${T.dim}" opacity=".6"/><clipPath id="${id}"><rect x="${x0}" y="${cy - 70}" width="210" height="140"/></clipPath><g clip-path="url(#${id})"><g ${fx('panel', 'slide', `style="--off:-${w + 20}px"`)}>`;
  s += glass(d) + tube(d, 1.4, 1) + bracket(x0 + w + 13, y + 6, h - 12, 1, 6) + `<g ${fx('panel', 'flash')}><path d="${d}" fill="none" stroke="${T.core}" stroke-width="3" filter="url(#bl2)"/><path d="${d}" fill="${T.glow}" opacity=".12"/></g>`;
  s += at(x0 + 18, y + 14, 18, `<g color="${MASS}">${I.mass}</g>`) + bar(x0 + 42, y + 18, 70, 5, .7, 'gm', MASS) + at(x0 + 18, y + 40, 18, `<g color="${ENERGY}">${I.energy}</g>`) + bar(x0 + 42, y + 44, 70, 5, .45, 'ge', ENERGY);
  return s + '</g></g>';
}
function fxMiniNote(cx, cy) {
  const w = 186, h = 44, x = cx - w / 2, y = cy - 40, d = box(x, y, w, h, 8);
  let s = `<rect x="${cx - 60}" y="${cy - 70}" width="120" height="16" fill="${T.dim}" opacity=".25"/><g ${fx('note', 'bar')}>` + glass(d, { a: .92 }) + `${coat(d, .45)}` + wash(d, 12, .2) + tube(d, 1.2, .9) + scanSweep(d, x, y, w, h, 'note');
  return s + `<g ${fx('note', 'ttl', fxo(cx, y + 23))}>${holoTitle(cx, y + 28, w - 20, 'Player 4 defeated', 12)}</g></g>`;
}
function fxMiniTx(cx, cy) {
  const vw = 72, vh = 72, x = cx - 98, y = cy - 50, d = box(x, y, vw + 12, vh + 12, 6);
  let s = `<g ${fx('tx', 'frame', fxo(x + (vw + 12) / 2, y + (vh + 12) / 2))}>` + glass(d, { a: .9 }) + tube(d, 1.2, 1) + `<g ${fx('tx', 'video')}>${holoBust(x + 6, y + 6, vw, vh)}</g></g>`;
  s += `<g ${fx('tx', 'name')}>${txt(x + vw + 22, y + 14, 'Dostya', { s: 12, w: 700, f: T.core })}${hair(x + vw + 22, y + 20, x + vw + 112, y + 20, .5)}</g>`;
  const cid = 'ftc' + (++uid);
  s += `<clipPath id="${cid}"><rect ${fx('tx', 'subs', fxo(x + vw + 20, 0))} x="${x + vw + 20}" y="${y + 24}" width="100" height="50"/></clipPath><g clip-path="url(#${cid})">${['Seraphim forces', 'are massing at', 'the northern gate.'].map((t, i) => txt(x + vw + 22, y + 38 + i * 15, t, { s: 11, f: '#e6f0f2' })).join('')}</g>`;
  return s;
}
const FXROWS = [
  ['Window opens', 'QuickDialog, input, desync, game menu, Options', 'win', [0, 100, 220, 380, 640], fxMiniWin,
    ['World dims 180 ms; glass fades in from 97 % size, 220 ms.', 'Light runs from the title down both sides, 60-420 ms,', 'then the rim stays; brackets close in, title unfolds,', 'buttons follow 40 ms apart; one scan sweep.']],
  ['Window closes', 'any button, Esc, a click outside where allowed', 'win', [1700, 1740, 1780, 1820, 1880], fxMiniWin,
    ['Everything at once, 140 ms, easing in:', 'the light runs back up to the title, glass and', 'world dim fade out. No scale, no sweep, so', 'the next thing is in reach at once.']],
  ['Battle panel', 'collapse button, HUD back after a cinematic', 'panel', [0, 60, 120, 240, 400], fxMiniPanel,
    ['Slides in from its screen edge, 240 ms, easing out;', 'the rim flashes once as it lands (to 520 ms).', 'Out: 180 ms, easing in, no flash.', '']],
  ['Notice', 'defeats, votes, mission words, Game Paused', 'note', [0, 100, 200, 400, 2750], fxMiniNote,
    ['Drops 16 px and fades in, 200 ms; title unfolds', 'from 60 ms; one scan sweep. Stays its seconds,', 'then fades out over 300 ms where it is.', '']],
  ['Transmission', 'a mission’s speaker, with the words', 'tx', [80, 160, 280, 480, 760], fxMiniTx,
    ['A line grows across (160 ms), opens to the picture', '(to 400 ms); the picture flickers on; the words run', 'out at 800 px a second, as FAF’s do. Going: the', 'words draw back, the picture folds to a line.']],
];
function effects() {
  const X = 44, Y = 30, W = 1832, H = 1020, cx = X + W / 2;
  let s = `<image href="${IMG.world_blur}" width="1920" height="1080"/>` + dimWorld(.55) + holoWin(X, Y, W, H, 330) + holoTitle(cx, Y + 52, 1100, 'Show and Hide', 32);
  s += txt(cx, Y + 84, 'Each row: frozen moments, then the same effect on a loop. The times are from the moment it is asked to show (or, for Window closes, to go).', { s: 14.5, a: 'middle', f: T.soft });
  const top = Y + 112, rh = 176, TW = 210, gap = 14, tx0 = X + 412;
  FXROWS.forEach(([name, where, e, times, draw, spec], r) => {
    const y = top + r * rh, cy = y + 80;
    s += txt(X + 44, y + 30, name, { s: 20, t: 1, w: 400, f: '#f4fbfc' }) + txt(X + 44, y + 52, where, { s: 13, f: T.glow }) + spec.map((l, i) => txt(X + 44, y + 78 + i * 19, l, { s: 13, f: '#dfe8ea' })).join('');
    [...times, null].forEach((t, i) => { const x = tx0 + i * (TW + gap), live = t == null, c = x + TW / 2, id = 'fxc' + (++uid);
      s += `<path d="${box(x, y + 8, TW, 146, 6)}" fill="#020507" fill-opacity=".55" stroke="${live ? T.glow : T.dim}" stroke-opacity="${live ? .7 : .35}"/><clipPath id="${id}"><path d="${box(x, y + 8, TW, 146, 6)}"/></clipPath>`;
      s += `<g clip-path="url(#${id})"><g class="${live ? 'fxlive' : 'fxfz'}" ${live ? '' : `style="--t:-${t}ms"`}>${draw(c, cy)}</g></g>`;
      s += txt(c, y + 172, live ? 'Live, on a loop' : `${e === 'win' && r === 1 ? '+' + (t - 1700) : t} ms`, { s: 12.5, w: live ? 700 : 600, a: 'middle', f: live ? T.glow : T.soft }); });
    if (r < FXROWS.length - 1) s += hair(X + 30, y + rh - 1, X + W - 30, y + rh - 1, .25);
  });
  return s;
}
