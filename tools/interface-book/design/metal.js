// ---- The projectors: dark machined metal that throws the light the interface is drawn with. ----
// One set for every faction, as in the game's own windows (textures/ui/common/scx_menu); only the light takes the faction's colour.
const kdefs = () => {
  const g = (id, st, v) => `<linearGradient id="${id}" ${v ? 'x2="0" y2="1"' : ''}>${st.map(([o, c, a]) => `<stop offset="${o}" stop-color="${c}" ${a != null ? `stop-opacity="${a}"` : ''}/>`).join('')}</linearGradient>`;
  const cyl = [[0, '#08090a'], [.14, '#1d2022'], [.3, '#5d656a'], [.38, '#7f898e'], [.5, '#3b4145'], [.78, '#15181a'], [.94, '#26292c'], [1, '#050606']];
  return g('kx', cyl) + g('ky', cyl, 1) + g('kface', [[0, '#3c4246'], [.5, '#24282b'], [1, '#121415']], 1) + g('ksteel', [[0, '#dfe5e7'], [.5, '#9aa4a9'], [1, '#626b70']], 1) + g('kchrome', [[0, '#1b1e20'], [.35, '#c3ccd0'], [.5, '#6a7378'], [1, '#0d0f10']], 1) +
    g('kfl', [[0, T.core, 1], [.25, T.core, .75], [1, T.glow, 0]], 1) + g('kbeam', [[0, T.glow, .26], [1, T.glow, 0]]) + g('ktab', [[0, T.glow, 0], [1, T.glow, .22]], 1) +
    `<pattern id="ktrack" width="30" height="16" patternUnits="userSpaceOnUse"><path d="M0 0H30V1.6H0Z" fill="#030404"/><path d="M0 1.6H30V2.4H0Z" fill="#7a848a" opacity=".5"/><path d="M4 6H10V12H4ZM20 6H26V12H20Z" fill="#050606"/><path d="M4 12H10M20 12H26" stroke="#6b757a" stroke-width=".7"/><path d="M13.500 4.500H16.500V14H13.500Z" fill="#0a0b0c" stroke="#4e575c" stroke-width=".5"/></pattern>`;
};
const bolt = (x, y, r = 1.1) => `<circle cx="${x}" cy="${y}" r="${r}" fill="#040505"/><path d="M${n(x - r * .7)} ${n(y + r * .7)}A${r} ${r} 0 0 0 ${n(x + r * .9)} ${n(y + r * .4)}" fill="none" stroke="#89949a" stroke-width="${n(r * .4)}"/>`;
const led = (x, y, w, h) => `<rect x="${x - 1}" y="${y - 1}" width="${w + 2}" height="${h + 2}" fill="#020303"/><rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${T.glow}"/><rect x="${n(x + w * .25)}" y="${n(y + h * .12)}" width="${n(w * .3)}" height="${n(h * .76)}" fill="${T.core}"/>`;

// The emitter head. Local: it points down, its lit side is x = 0, and it spans x -22..0, y -2..32.
function head() {
  return `<path d="M-19 1L-14 -2H0V21L-8 32L-17 25L-22 13Z" fill="url(#kface)" stroke="#020303" stroke-width="1.2" stroke-linejoin="round"/>
    <path d="M-19 1L-22 13L-17 25L-13 20.500L-17 12.500L-14.500 3Z" fill="#4b5257"/><path d="M-17 25L-13 20.500L-8 27V32Z" fill="#6d767b"/><path d="M-8 32V27L-2.500 19L0 21Z" fill="#191c1e"/>
    <path d="M-12.500 4H-.8V11L-11.500 12.500Z" fill="url(#ksteel)" stroke="#0a0b0c" stroke-width=".7"/><path d="M-9 4.400V12M-5 4.400V11.400" stroke="#4b5459" stroke-width=".6"/>
    <path d="M-18.600 12.500L-14.600 20" stroke="#020303" stroke-width="2.600"/><path d="M-19.800 13.200L-15.900 20.600" stroke="#8d989d" stroke-width=".6"/>${bolt(-9.5, 16.5)}${bolt(-6.2, 20.3)}
    <path d="M-21.500 12.800L-18.600 1.500L-13.900 -1.400H-.6" fill="none" stroke="#a5b0b5" stroke-width=".8"/>`;
}
// Light leaving a head. Local: from 0,0 downwards along x = 0.
const flare = (l = 84) => `<ellipse cx="0" cy="3" rx="11" ry="15" fill="${T.glow}" opacity=".55" filter="url(#bl4)"/><path d="M0 -14C3.400 -6 4 4 3.200 14C2.400 ${l * .4} 1.200 ${l * .7} .7 ${l}H-.7C-1.200 ${l * .7} -2.400 ${l * .4} -3.200 14C-4 4 -3.400 -6 0 -14Z" fill="url(#kfl)"/>`;
// A piston between two points.
function piston(x1, y1, x2, y2, w) {
  const a = Math.atan2(y2 - y1, x2 - x1) * 180 / Math.PI, l = Math.hypot(x2 - x1, y2 - y1), R = (x, h, d, f, s = '#020303') => `<rect x="${n(x)}" y="${n(-h / 2)}" width="${n(d)}" height="${n(h)}" fill="${f}" stroke="${s}" stroke-width=".8"/>`;
  return `<g transform="translate(${x1} ${y1}) rotate(${n(a)})">` + R(0, w * .5, l, 'url(#kchrome)') + R(0, w * .8, w * .45, 'url(#ky)') + R(l - w * .45, w * .8, w * .45, 'url(#ky)') + R(l * .2, w, l * .54, 'url(#ky)') + R(l * .2, w * 1.1, Math.max(1.6, l * .05), 'url(#ky)') + R(l * .7, w * 1.1, Math.max(1.6, l * .05), 'url(#ky)') +
    `<rect x="${n(l * .32)}" y="${n(-w * .13)}" width="${n(l * .28)}" height="${n(w * .3)}" fill="#040505" stroke="#555f64" stroke-width=".5"/></g>`;
}
// The motor hub. Local: lit side x = 0, spans x -32..0, y 0..38.
const hub = (win = 1) => `<path d="M-27 4L-32 5V33L-27 34Z" fill="#17191b" stroke="#020303"/><path d="M-31.200 5.600V32" stroke="#7f8a90" stroke-width=".8"/>${bolt(-29.2, 9)}${bolt(-29.2, 29)}
    <path d="M-27 5L-22 0H-5L0 4V34L-5 38H-22L-27 33Z" fill="url(#ky)" stroke="#020303" stroke-width="1.100"/><path d="M-22 0V38M-18.500 0V38M-5 0V38" stroke="#020303" stroke-width="1"/><path d="M-21 1V37M-17.500 1V37M-4 1V37" stroke="#8a959a" stroke-width=".5" opacity=".7"/>
    <path d="M-15.500 6H-8V31H-15.500Z" fill="#0b0d0e" stroke="#59636a" stroke-width=".6"/>${win ? led(-13.6, 11, 3.6, 14) : `<path d="M-13.600 9V28" stroke="#2f3539" stroke-width="1.6"/>`}<path d="M-26.500 5L-21.700 .5H-5" fill="none" stroke="#a5b0b5" stroke-width=".8"/>`;

// A window's corner: hub, two pistons and two heads outside the glass, after scx_menu/panel-brackets. Local: the glass corner at 0,0, cut by 23.
function rig(x, y, sx, sy) {
  return `<g transform="translate(${x} ${y}) scale(${sx} ${sy})">` + tube('M56 0H23L0 23V136', 3.4, 1) + `<g transform="matrix(0 1 1 0 52 0)">${flare()}</g><g transform="translate(0 136)">${flare()}</g>` +
    `<path d="M-20 60C-30 74 -30 92 -21 108M26 -20C8 -27 -15 -10 -18 25" fill="none" stroke="#020303" stroke-width="3.400"/><path d="M-20.600 60C-30.600 74 -30.600 92 -21.600 108M26 -20.700C7.600 -27.700 -15.600 -10.600 -18.600 25" fill="none" stroke="#5a646a" stroke-width=".9"/>` +
    piston(25, -11, -9, 22, 12) + piston(-12, 58, -12, 110, 13) + `<g transform="translate(-2 22)">${hub()}</g><g transform="matrix(0 1 1 0 21 -2)">${head()}</g><g transform="translate(-2 106)">${head()}</g></g>`;
}
// The menu rail's end claw, after scx_menu/main-menu/bracket_bmp. Local: the light tube at x = 0, the rail below y = 99.
const claw = () => `<path d="M1 29L22 15M7 39L28 21" stroke="#020303" stroke-width="4.200"/><path d="M1 28.400L21.500 14.600M7 38.400L27.500 20.600" stroke="#848f95" stroke-width="1.100"/>
    <path d="M-46 53L-34 43L-6 20L17 4L21 7L3 28L9 40L-1 49V90L-6 100H-29L-39 85L-45 69Z" fill="url(#kface)" stroke="#020303" stroke-width="1.300" stroke-linejoin="round"/>
    <path d="M-46 53L-34 43L-6 20L17 4L-4 26L-28 47L-37 56L-35 70L-29 84L-29 100L-39 85L-45 69Z" fill="#4a5156"/><path d="M-6 20L17 4L21 7L3 28L-2 27Z" fill="#646d72"/><path d="M-28 47L-4 26L3 28L9 40L-1 49Z" fill="#2c3134"/>
    <path d="M-28 73L-2 74.500V88H-28Z" fill="url(#ksteel)" stroke="#0a0b0c"/><path d="M-20 73.600V88M-10 74V88" stroke="#4b5459" stroke-width=".8"/><path d="M-39 59L-31 71" stroke="#020303" stroke-width="5"/><path d="M-41.600 60.600L-33.600 72.600" stroke="#8d989d" stroke-width=".8"/>
    ${bolt(-21, 53, 1.6)}${bolt(-15, 60, 1.6)}<path d="M-25 42L-8 28" stroke="#b9c4c9" stroke-width="1.400"/><path d="M-45.600 53L-33.600 43.200L-5.600 20.200L17 4.400" fill="none" stroke="#b4bfc4" stroke-width="1"/>${led(-9, 60, 3, 10)}`;
// What holds one button: a small hub with a head above and below it, lit side to the button. Local: middle of the button's edge at 0,0.
const holder = () => `<g transform="translate(0 -9.500) scale(.5)">${hub(0)}</g><g transform="translate(0 9) scale(.5)">${head()}</g><g transform="translate(0 -9) scale(.5 -.5)">${head()}</g>`;

// A window: light in a notched outline, thrown by the four rigs.
const notched = (X, Y, W, H, c, nt, dp) => { const m = X + W / 2; return `M${X + c} ${Y}H${m - nt - dp * 1.7}L${m - nt} ${Y + dp}H${m + nt}L${m + nt + dp * 1.7} ${Y}H${X + W - c}L${X + W} ${Y + c}V${Y + H - c}L${X + W - c} ${Y + H}H${m + nt + dp * 1.7}L${m + nt} ${Y + H - dp}H${m - nt}L${m - nt - dp * 1.7} ${Y + H}H${X + c}L${X} ${Y + H - c}V${Y + c}Z`; };
function wash(d, w, o) { const id = 'h' + (++uid); return `<clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})"><path d="${d}" fill="none" stroke="${T.glow}" stroke-width="${w}" opacity="${o}" filter="url(#bl9)"/></g>`; }
// full: a window that fills the screen; it stands WM from the edges and has no brackets beside it, as in the game (holo_full)
const WM = 4;
function holoWin(X, Y, W, H, nt = 190, full = false, open = false) {
  const d = notched(X, Y, W, H, 23, nt, 7), cy = Y + 41;
  const beam = (sx, sy) => `<path transform="translate(${sx > 0 ? X : X + W} ${sy > 0 ? Y : Y + H}) scale(${sx} ${sy})" d="M0 34L330 8V210L0 52Z" fill="url(#kbeam)" opacity=".42" filter="url(#bl9)"/>`;
  if (open) return `<path d="${d}" fill="#04080a" opacity=".04"/>` + wash(d, 16, T.glow === F.uef.glow ? .18 : .14) + tube(d, 1.2, .55); // the launcher's: the battle shows through
  return `<path d="${d}" fill="#000" opacity=".6" filter="url(#sh)"/>` + glass(d, { a: .82, shadow: 0 }) + wash(d, 30, T.glow === F.uef.glow ? .36 : .24) + tube(d, 1.5, .9) + (full ? '' : bracket(X - 7, Y + 30, H - 60, -1, 16) + bracket(X + W + 7, Y + 30, H - 60, 1, 16));
}
const holoTitle = (x, y, w, t, s) => { const tw = t.length * s * .3 + 30; return txt(x, y, t, { s, a: 'middle', t: 1, w: 400, f: '#f4fbfc' }) + [1, -1].map(k => `<g transform="translate(${x} ${y - s * .34}) scale(${k} 1)"><path d="M${tw} 0H${w / 2}" stroke="${T.glow}" opacity=".55"/><path d="M${tw} -3V3" stroke="${T.core}" stroke-width="2"/><path d="M${w / 2 - 60} 4H${w / 2}" stroke="${T.glow}" stroke-width="3" stroke-dasharray="2 4" opacity=".5"/></g>`).join(''); };
// A button: notched light ring, flat dark inside, brightest where the metal feeds it.
function hbtn(id, x, y, w, h, label, o = {}) {
  const c = o.c ?? 10, nt = Math.min(84, w * .22), p = o.in ?? 9, rim = o.rim ?? T.glow, d = notched(x, y, w, h, c, nt, 4), q = box(x + p * 1.8, y + p, w - p * 3.6, h - p * 2, 6), g0 = T.glow, c0 = T.core;
  if (o.rim) { T.glow = rim; T.core = '#ffd9d3'; }
  const feed = '<g opacity=".72">' + tube(`M${x + c} ${y}L${x} ${y + c}V${y + h - c}L${x + c} ${y + h}M${x + w - c} ${y}L${x + w} ${y + c}V${y + h - c}L${x + w - c} ${y + h}`, 2, 1) + '</g>', t = tube(d, 1, .38), ws = wash(d, 8, T.glow === F.uef.glow ? .22 : .18); T.glow = g0; T.core = c0;
  return `<g class="holo" style="animation-delay:${o.dl ?? 0}ms">` + btn(id, '', (o.glass ? glass(d, { a: .55, shadow: .3, soft: 1 }) : `<path d="${d}" fill="#050a0c" opacity=".5"/>`) + `<path class="ring" d="${d}" fill="${rim}" opacity=".10"/>${ws}${t}${feed}<path d="${q}" fill="#05090b" fill-opacity="${o.glass ? .3 : .84}" stroke="${rim}" stroke-opacity=".5"/><path class="lit" d="${q}" fill="${rim}"/><g class="ic">${txt(x + w / 2, y + h / 2 + (o.s ?? 21) * .35, label, { s: o.s ?? 21, a: 'middle', t: 1, f: o.f ?? '#f6f07c', w: 400 })}</g>`, o.x ?? '') + '</g>';
}

function gamemenu() {
  const items = ['Save Game', 'Load Game', 'Options', 'Key Bindings', 'Notify Management', 'Scenario', 'Restart Game', 'End Game', 'Exit to Windows'];
  const y0 = 232, st = 68, bh = 58, top = 150, bot = 936, mid = (top + bot) / 2;
  const back = notched(752, 168, 416, 750, 18, 110, 6);
  let s = dimWorld(.5) + glass(back, { a: .6, shadow: .5 }) + wash(back, 34, .2) + tube(back, 1.2, .7) + bracket(745, 196, 694, -1, 13) + bracket(1175, 196, 694, 1, 13) + holoTitle(960, 212, 330, 'Game Menu', 25);
  items.forEach((t, i) => s += hbtn('gm' + i, 777, y0 + i * st, 366, bh, t, { s: 20, dl: i * 22, glass: 1, ...(i > 6 ? { rim: '#ff5a4a', f: '#ffb0a6' } : {}) }));
  return s + btn('gmc', '', `<rect x="860" y="852" width="200" height="38" fill="transparent"/><g class="ic">${txt(960, 877, 'Close Menu', { s: 16, a: 'middle', t: 1, w: 400, f: T.text })}</g>`);
}

// ---- Options: the game's own options, on flat rows, in a window of any size. ----
const sw = (t, v, h) => ({ t, k: 'tg', o: ['Off', 'On'], v, h }), st = (t, o, v, h) => ({ t, k: 'st', o, v, h }), sl = (t, v, a, b, h) => ({ t, k: 'sl', v, a, b, h }), hd = t => ({ t, k: 'h' });
const GL5 = ['As the battle interface', '0 %', '15 %', '30 %', '50 %', '70 %', '85 %', '100 %'];
const OPTS = [
  ['Gameplay', [hd('Camera controls'), sw('Invert pan direction with middle mouse button', 0, 'Dragging with the middle button moves the view the other way.'), sw('Screen Edge Pans Main View', 1, 'Moving the pointer to the edge of the screen moves the view.'), sl('Zoom Wheel Sensitivity', 40, 1, 100, 'How far one step of the mouse wheel zooms.'), sl('Pan Speed', 90, 1, 200, 'How fast the view moves.'), sl('Accelerated Pan Speed Multiplier', 4, 1, 10, 'How much faster the view moves while the speed-up key is held.'), sl('Keyboard Rotation Speed', 10, 1, 100, 'How fast the keys turn the view.'), sl('Accelerated Keyboard Rotate Speed Multiplier', 2, 1, 10, 'How much faster the view turns while the speed-up key is held.'), sl('Zoom Pop Distance', 80, 1, 160, 'How far out the quick zoom key goes.'), sw('Arrow Keys Pan Main View', 1, 'The arrow keys move the view.'), sl('Shake intensity', 100, 0, 100, 'How strongly explosions shake the view.'),
    hd('In battle'), sw('Always Render Strategic Icons', 0, 'Shows the map icons of units at every zoom.'), sw('Economy Warnings', 1, 'Warns when mass or energy runs out or is wasted.'), sw('Show Waypoint ETAs', 1, 'Shows when units reach each point of their path.'), sw('Multiplayer Taunts', 1, 'Plays the taunts other players send.'), sw('Accept Build Templates', 1, 'Lets allies send you their building layouts.'),
    hd('Replays'), st('Replay keyframe spacing', ['15 s', '30 s', '60 s', '120 s'], 1, 'Game time between the points a replay can jump to.'), st('Replay keyframe cache', ['1 GB', '2 GB', '4 GB', '8 GB'], 1, 'Disk space one replay may use for those points.'), sw('Replay background preparation', 1, 'Reads the replay ahead, so moves forward are quick.')]],
  ['Interface', [hd('Look'), sw('Remastered UI look', 1, 'The whole interface in the updated look. Off: the original one.'), sw('Updated map pings', 1, 'The pings (alert, move, attack, nuke), their arrows and named markers in the updated look. Off: the original ones. Without Remastered UI look the original ones are always shown.'),
    hd('Display'), sw('Display Tooltips', 1, 'Shows a short help text under the pointer.'), sl('Tooltip Delay', 0, 0, 3, 'Seconds before a tooltip appears.'), sw('Display Subtitles', 0, 'Shows spoken lines as text.'), sw('Display World Border', 1, 'Shows the border around the map.'), sw('Show Lifebars of Attached Units', 1, 'Units inside transports keep their health bars.'), sw('Use Factional UI Skin', 1, 'The interface takes the colour of your faction.'), sw('Lock Fullscreen Cursor To Window', 0, 'Keeps the pointer on the game screen.'), sw('Main Menu Background Movie', 1, 'Plays the film behind the main menu.'), sw('Quick Exit', 0, 'Closes the game without asking first.'),
    hd('Glass'), sl('Glass opacity: windows and menus', 70, 0, 100, 'How solid the glass of windows and menus is. 0 is clear, 70 is as designed, 100 is solid.'), sl('Glass opacity: battle interface', 70, 0, 100, 'How solid the glass of the battle panels is. Each part below can have its own.'), st('Glass: bottom bar', GL5, 0, 'The glass of the construction and orders panels: its own opacity, or the same as the battle interface.'), st('Glass: mass and energy', GL5, 0, 'The glass of the mass and energy panel: its own opacity, or the same as the battle interface.'), st('Glass: map buttons and minimap', GL5, 0, 'The glass of the map buttons and the minimap frame: its own opacity, or the same as the battle interface.'), st('Glass: unit info', GL5, 0, 'The glass of the selected unit panels: its own opacity, or the same as the battle interface.'), st('Glass: score and top menu', GL5, 0, 'The glass of the score board and the tabs at the top: its own opacity, or the same as the battle interface.')]],
  ['Video', [hd('Screen'), st('Display mode', ['Windowed', 'Borderless window', 'Full screen'], 2, 'How the game takes the screen.'), st('Resolution', ['The display\u2019s own', '2560 x 1440', '1920 x 1080'], 0, 'How many pixels the picture has in full screen. In a window it has the window\u2019s own.'),
    hd('Picture quality'), st('Fidelity Presets', ['Low', 'Medium', 'High', 'Ultra', 'Custom'], 3, 'Sets all the options below at once.'), st('Fidelity', ['Low', 'Medium', 'High'], 2, 'Detail of terrain, water and unit surfaces.'), st('Shadow Fidelity', ['Off', 'Low', 'Medium', 'High'], 3, 'Sharpness of shadows.'), st('Texture Detail', ['Low', 'Medium', 'High'], 2, 'Sharpness of surfaces up close.'), st('Level Of Detail', ['Low', 'Medium', 'High'], 2, 'How far away units keep their full shape.'), sw('Render Sky', 1, 'Draws the sky.'), sw('Bloom Render', 0, 'Bright things glow.'), sw('Vertical Sync', 1, 'Matches the picture to the screen, so it does not tear.')]],
  ['Sound', [hd('Volume'), sl('Master Volume', 100, 0, 100, 'Volume of everything.'), sl('FX Volume', 80, 0, 100, 'Volume of weapons, engines and explosions.'), sl('Music Volume', 45, 0, 100, 'Volume of the music.'), sw('Launcher music', 1, 'The music of the launcher and the sound of its background movie. Off keeps the launcher quiet; the music in games plays on, at the music volume.'), sl('VO Volume', 90, 0, 100, 'Volume of spoken lines.')]],
];
let optTab = 0;
const O0 = { x: 529, y: 181, w: 864, h: 719 }, O = { ...O0, s: 0, max: 0, list: null, bar: null }, OMIN = [760, 480], OEDGE = [38, 28];
const TABI = ['<path d="M12 3v5M12 16v5M3 12h5M16 12h5"/><circle cx="12" cy="12" r="5.500"/>', '<path d="M3 5h18v14H3zM3 9.500h18M9 9.500V19"/>', '<path d="M3 4h18v12H3zM9 20h6M12 16v4"/>', '<path d="M4 9.500v5h3.500L13 19V5L7.500 9.500zM16.500 9a4 4 0 0 1 0 6M19 6.500a8 8 0 0 1 0 11"/>'];
const hintText = i => OPTS[optTab][1][i]?.h ?? 'Point at an option to see what it does.';
function optResize(d, o, dx, dy) { const Q = win(), MIN = V.scr === 'hotbuild' ? HBMIN : OMIN; // d: the sides being dragged, or m for the whole window
  if (d === 'm') { Q.x = Math.min(1920 - OEDGE[0] - o.w, Math.max(OEDGE[0], o.x + dx)); Q.y = Math.min(1080 - OEDGE[1] - o.h, Math.max(OEDGE[1], o.y + dy)); return; }
  if (d.includes('e')) Q.w = Math.min(1920 - OEDGE[0] - o.x, Math.max(MIN[0], o.w + dx));
  if (d.includes('s')) Q.h = Math.min(1080 - OEDGE[1] - o.y, Math.max(MIN[1], o.h + dy));
  if (d.includes('w')) { Q.x = Math.max(OEDGE[0], Math.min(o.x + o.w - MIN[0], o.x + dx)); Q.w = o.x + o.w - Q.x; }
  if (d.includes('n')) { Q.y = Math.max(OEDGE[1], Math.min(o.y + o.h - MIN[1], o.y + dy)); Q.h = o.y + o.h - Q.y; }
}
function options() {
  const { x: X, y: Y, w: W, h: H } = O, rows = OPTS[optTab][1], cx0 = X + W / 2, nt = Math.min(260, W * .22), L = X + 22, Rr = X + W - 22;
  let s = dimWorld(.28) + holoWin(X, Y, W, H, nt) + `<rect data-rz="m" x="${X + 40}" y="${Y + 12}" width="${W - 80}" height="52" fill="transparent" style="cursor:move"/><g pointer-events="none">${holoTitle(cx0, Y + 47, Math.min(W - 160, 900), 'Options', 27)}</g>`;
  // tabs: flat cells on the rail; the open one is lit along its width, with the carriage under it
  const tw = Math.min(300, (W - 44) / 4), tx0 = cx0 - tw * 2, ax = tx0 + optTab * tw + tw / 2, y = Y + 70, cell = c => `M${n(c - tw / 2 + 4)} ${y + 1}H${n(c + tw / 2 - 4)}V${y + 43}H${n(c - tw / 2 + 4)}Z`;
  s += `<path d="${cell(ax)}" fill="url(#ktab)"/><path d="M${n(ax - tw / 2 + 4)} ${y + 41.500}H${n(ax + tw / 2 - 4)}" stroke="${T.glow}" stroke-width="6" opacity=".55" filter="url(#bl4)"/><path d="M${n(ax - tw / 2 + 4)} ${y + 42}H${n(ax + tw / 2 - 4)}" stroke="${T.core}" stroke-width="2"/>` + [1, 2, 3].map(k => `<path d="M${n(tx0 + k * tw)} ${y + 12}V${y + 32}" stroke="${T.dim}" opacity=".45"/>`).join('') +
    `<rect x="${L}" y="${y + 44}" width="${W - 44}" height="5" fill="url(#ky)" stroke="#020303"/><path d="M${L + 6} ${y + 51.500}H${Rr - 6}" stroke="${T.glow}" stroke-width="2" stroke-dasharray="1 7" opacity=".4"/>` +
    `<g transform="translate(${n(ax)} ${y - 251})"><path d="M-44 300L-37 291H37L44 300L37 305H-37Z" fill="url(#ky)" stroke="#020303"/><path d="M-36.500 291.500H36.500" stroke="#a5b0b5" stroke-width=".8"/><path d="M-27 296H27V299.500H-27Z" fill="#040505"/><rect x="-25" y="297" width="50" height="1.600" fill="${T.core}"/>${bolt(-36, 298.500, 1.300)}${bolt(36, 298.500, 1.300)}</g>`;
  OPTS.forEach(([t], i) => { const cx = tx0 + i * tw + tw / 2, on = i === optTab, lw = t.length * 10.6 + 30, f = on ? '#ffffff' : T.soft;
    s += btn('ot' + i, '', `<rect x="${n(cx - tw / 2)}" y="${y - 3}" width="${n(tw)}" height="48" fill="transparent"/><path class="lit" d="${cell(cx)}" fill="${T.glow}" opacity="0"/><path class="lit2" d="M${n(cx - tw / 2 + 4)} ${y + 42}H${n(cx + tw / 2 - 4)}" stroke="${T.core}" stroke-width="2"/><g class="ic"><g transform="translate(${n(cx - lw / 2)} ${y + 11}) scale(.83)" fill="none" stroke="${on ? T.core : T.soft}" stroke-width="2">${TABI[i]}</g>${txt(n(cx - lw / 2 + 28), y + 28, t, { s: 19, t: 1, w: 400, f })}</g>`, `data-opt="${i}"`); });
  // the list: as many rows as fit, in two columns once there is room for them
  const top = Y + 129, bot = Y + H - 102, lh = bot - top - 46, per = Math.max(3, Math.floor((lh - 8) / 39)), RH = Math.min(46, (lh - 8) / per), cols = W >= 1400 ? 2 : 1, gap = 34, cw = (W - 92 - gap * (cols - 1)) / cols;
  const half = cols > 1 && rows.length <= 2 * per ? rows.map((q, i) => i).filter(i => i && rows[i].k === 'h' && i <= per && rows.length - i <= per).sort((a, b) => Math.abs(2 * a - rows.length) - Math.abs(2 * b - rows.length))[0] : 0; // a section starts the second column when it can
  const place = from => { if (half) return [rows.map((_, i) => [i, i < half ? i : per + i - half]), rows.length]; const out = []; let slot = 0; for (let i = from; i < rows.length; i++) { if (rows[i].k === 'h' && slot % per === per - 1) slot++; if (slot >= per * cols) return [out, i]; out.push([i, slot++]); } return [out, rows.length]; };
  O.max = 0; while (place(O.max)[1] < rows.length) O.max++; O.s = Math.min(O.max, Math.max(0, O.s)); O.list = [L, top, W - 44, lh]; O.seen = per * cols;
  s += `<path d="${box(L, top, W - 44, bot - top, 8)}" fill="#04080a" fill-opacity=".66"/>`;
  if (cols > 1) s += `<path d="M${n(L + 24 + cw + gap / 2)} ${top + 14}V${top + lh - 4}" stroke="${T.dim}" opacity=".35"/>`;
  for (const [i, slot] of place(O.s)[0]) { const r = rows[i], c = Math.floor(slot / per), x0 = n(L + 24 + c * (cw + gap)), x1 = n(x0 + cw), yy = n(top + 8 + (slot % per) * RH), mid = n(yy + RH / 2);
    if (r.k === 'h') { s += txt(x0, mid + 8, r.t, { s: 14, w: 700, f: T.glow }) + hair(x0 + r.t.length * 7.6 + 14, mid + 3.5, x1, mid + 3.5, .55); continue; }
    const cwid = Math.max(180, Math.min(420, cw * .345, cw - 445)), first = slot % per === 0 || rows[i - 1]?.k === 'h';
    s += `<g class="row" data-hint="${i}"><rect x="${x0 - 16}" y="${yy + 1}" width="${n(cw + 24)}" height="${n(RH - 2)}" fill="transparent"/><rect class="hov" x="${x0 - 16}" y="${yy + 1}" width="${n(cw + 24)}" height="${n(RH - 2)}" fill="${T.glow}"/><rect class="hov2" x="${x0 - 16}" y="${yy + 1}" width="3" height="${n(RH - 2)}" fill="${T.core}"/>` + (first ? '' : hair(x0, yy + .5, x1, yy + .5, .22)) + txt(x0, mid + 5.5, r.t, { s: 17, f: '#e6f0f2' });
    if (r.k === 'tg') { const w = 60, h = 26, x = x1 - 2 * w; r.o.forEach((o, j) => { const on = r.v === j, d = box(x + j * w, mid - h / 2, w, h, j ? [0, 6, 6, 0] : [6, 0, 0, 6]); // both states in view, On lit
        s += btn(`os${i}_${j}`, '', (on && j ? `<path d="${d}" fill="${T.glow}" opacity=".5" filter="url(#bl4)"/>` : '') + `<path class="rim" d="${d}" fill="${on ? (j ? T.glow : T.dim) : '#04080a'}" fill-opacity="${on ? (j ? .92 : .5) : .6}" stroke="${on && j ? T.core : T.dim}" stroke-opacity="${on ? 1 : .6}"/>` + txt(x + j * w + w / 2, mid + 5, o, { s: 14.5, w: 700, a: 'middle', f: on ? (j ? '#04090b' : '#fff') : T.soft }), `data-set="${i}:${1 - r.v}"`); });
    } else if (r.k === 'st') { const w = cwid + 61, x = n(x1 - w), N = r.o.length, c2 = n(x + w / 2), g = Math.min(34, (w - 100) / N); // steps: one click each way, with a mark for every choice
      s += `<path d="${box(x, mid - 14, w, 28, 6)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".55"/>` + txt(c2, mid + 2.5, r.o[r.v], { s: 15.5, w: 700, a: 'middle', f: '#fff' }) + r.o.map((_, j) => `<rect x="${n(c2 - N * g / 2 + j * g + 3)}" y="${mid + 7}" width="${n(g - 6)}" height="2.600" fill="${j <= r.v ? T.glow : T.dim}" opacity="${j <= r.v ? 1 : .4}"/>`).join('') +
        [[-1, x], [1, x1]].map(([k, ex]) => { const ok = r.v + k >= 0 && r.v + k < N; return btn(`os${i}_${k}`, '', `<rect x="${k < 0 ? ex : ex - 40}" y="${mid - 14}" width="40" height="28" fill="transparent"/><path class="ic" d="M${ex - k * 17} ${mid - 6}l${k * 6} 6l${-k * 6} 6" fill="none" stroke="${ok ? T.arrow : T.dim}" stroke-width="2.400" opacity="${ok ? 1 : .4}"/>`, ok ? `data-set="${i}:${r.v + k}"` : ''); }).join('');
    } else { const sx = n(x1 - 61 - cwid), q = (r.v - r.a) / (r.b - r.a), kx = n(sx + cwid * q); r.gx = sx; r.gw = cwid;
      s += `<g class="b" data-sl="${i}"><rect x="${sx - 10}" y="${yy + 3}" width="${n(cwid + 20)}" height="${n(RH - 6)}" fill="transparent"/><path d="M${sx} ${mid}H${n(sx + cwid)}" stroke="${T.dim}" stroke-width="1.600" opacity=".7"/>${Array.from({ length: 11 }, (_, j) => `<path d="M${n(sx + cwid * j / 10)} ${mid + 5}v${j % 5 ? 3 : 6}" stroke="${T.dim}" opacity=".8"/>`).join('')}${q > 0 ? tube(`M${sx} ${mid}H${kx}`, 2.2, 1) : ''}
        <g class="ic"><path d="M${n(kx - 5)} ${mid - 10}h10l3 4v12l-3 4h-10l-3 -4v-12z" fill="#0b1113" stroke="${T.core}" stroke-width="1.500"/><path d="M${kx} ${mid - 5.5}V${mid + 5.500}" stroke="${T.glow}" stroke-width="2.600"/></g></g>` + txt(x1, mid + 5.5, r.v, { s: 16, a: 'end', w: 700, f: '#fff' }); }
    s += '</g>'; }
  if (O.max) { const bx = Rr - 13, b0 = top + 12, bh = lh - 18, th = Math.max(40, bh * Math.min(1, O.seen / rows.length)), ty = b0 + (bh - th) * O.s / O.max; O.bar = [b0, bh, th];
    s += `<path d="M${bx} ${b0}V${b0 + bh}" stroke="${T.dim}" stroke-width="2" opacity=".5"/><g class="b" data-sb="1"><rect x="${bx - 9}" y="${b0}" width="18" height="${bh}" fill="transparent"/><g class="ic">${tube(`M${bx} ${n(ty + 2)}V${n(ty + th - 2)}`, 3, .9)}</g></g>`; }
  s += hair(L + 8, bot - 43, Rr - 28, bot - 43, .35) + `<g transform="translate(${L + 24} ${bot - 32}) scale(.75)" fill="none" stroke="${T.glow}" stroke-width="2"><circle cx="12" cy="12" r="9"/><path d="M12 11v6M12 7v1.600"/></g>` + txt(L + 50, bot - 18, hintText(-1), { s: 14.5, f: T.soft, id: 'hint' }) + (O.drag ? txt(Rr - 14, bot - 18, `${Math.round(O.w)} x ${Math.round(O.h)}`, { s: 14.5, w: 700, a: 'end', f: T.core }) : '');
  // the sides and corners take the pointer; the lower right corner shows it
  const e = (d, x, y2, w, h, c) => `<rect data-rz="${d}" x="${x}" y="${y2}" width="${w}" height="${h}" fill="transparent" style="cursor:${c}-resize"/>`;
  s += e('n', X + 60, Y - 8, W - 120, 16, 'ns') + e('s', X + 60, Y + H - 9, W - 120, 18, 'ns') + e('w', X - 9, Y + 60, 18, H - 120, 'ew') + e('e', X + W - 9, Y + 60, 18, H - 120, 'ew');
  const bw = Math.min(189, (W - 66 - 42) / 4), b0 = cx0 - (bw * 4 + 42) / 2;
  s += ['Reset', 'Ok', 'Cancel', 'Apply'].map((t, i) => hbtn('ob' + i, n(b0 + i * (bw + 14)), Y + H - 82, n(bw), 50, t, { s: 19, in: 7, c: 9, f: '#eef8fa' })).join('');
  s += [['nw', X, Y, 'nwse'], ['ne', X + W, Y, 'nesw'], ['sw', X, Y + H, 'nesw'], ['se', X + W, Y + H, 'nwse']].map(([d, x, y2, c]) => e(d, x - 36, y2 - 36, 62, 62, c)).join('');
  return s + `<g pointer-events="none" stroke="${T.core}" stroke-width="2" stroke-linecap="round">${[0, 6, 12].map((k, i) => `<path d="M${n(X + W - 27 - k)} ${Y + H - 9}L${X + W - 9} ${n(Y + H - 27 - k)}" opacity="${[.95, .65, .35][i]}"/>`).join('')}</g>`;
}
const win = () => V.scr === 'hotbuild' ? HBW : O;
const dlgDraw = () => { const g = $('#dlg'); if (g) g.innerHTML = V.scr === 'hotbuild' ? hotbuild() : options(); };
