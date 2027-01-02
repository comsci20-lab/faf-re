// ---- Survival: the scenarios, the battle's panels in their three phases, the result. ----
// SVD holds the numbers of the difficulty model: the chance to get past each round by rating,
// a wave priced for round 11, and one sample run. Players' names, their best runs and the reclaimed mass are examples.
const SVD = {"perf":1040,"chance":{"Recruit":[[99,98,96,95,89,86,82,74,72,61,57,50,41,37,27,22,16,10,7,4],[100,98,97,96,92,90,87,82,80,71,68,63,54,51,41,35,28,20,17,10],[100,99,98,97,94,93,91,87,86,80,77,73,66,63,54,49,42,33,29,20],[100,99,98,98,96,95,94,91,90,86,84,81,76,74,66,62,56,48,43,34],[100,99,99,99,97,97,95,94,93,90,89,86,83,81,76,72,67,61,57,48],[100,100,99,99,98,98,97,96,95,93,92,91,88,87,83,80,77,71,68,61],[100,100,99,99,99,98,98,97,97,95,95,94,92,91,88,86,84,80,78,72],[100,100,100,99,99,99,98,98,98,97,96,96,94,94,92,91,89,86,84,80],[100,100,100,100,99,99,99,99,98,98,98,97,96,96,95,94,92,90,89,86],[100,100,100,100,100,99,99,99,99,99,98,98,97,97,96,96,95,94,93,91],[100,100,100,100,100,100,100,99,99,99,99,99,98,98,98,97,97,96,95,94],[100,100,100,100,100,100,100,100,100,99,99,99,99,99,98,98,98,97,97,96],[100,100,100,100,100,100,100,100,100,100,99,99,99,99,99,99,98,98,98,97],[100,100,100,100,100,100,100,100,100,100,100,100,99,99,99,99,99,99,99,98],[100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,99,99,99,99,99],[100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,99,99,99],[100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,99],[100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100],[100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100]],"Veteran":[[98,92,82,75,51,42,30,17,13,6,4,2,1,0,0,0,0,0,0,0],[98,94,86,81,61,53,42,28,24,13,9,5,3,2,1,0,0,0,0,0],[99,95,90,86,71,64,54,41,36,23,18,13,7,5,2,1,1,0,0,0],[99,96,92,90,78,73,65,54,49,36,30,23,15,13,7,4,2,1,1,0],[99,97,94,92,84,80,74,65,61,49,44,37,27,24,15,11,7,4,2,1],[99,98,96,95,89,86,82,74,72,61,57,50,41,37,27,22,16,10,7,4],[100,98,97,96,92,90,87,82,80,71,68,63,54,51,41,35,28,20,17,10],[100,99,98,97,94,93,91,87,86,80,77,73,66,64,54,49,42,33,29,20],[100,99,98,98,96,95,94,91,90,86,84,81,76,74,66,62,56,48,43,34],[100,99,99,99,97,97,96,94,93,90,89,87,83,81,76,72,68,61,57,48],[100,100,99,99,98,98,97,96,95,93,92,91,88,87,83,81,77,72,69,61],[100,100,99,99,99,98,98,97,97,95,95,94,92,91,88,87,84,80,78,72],[100,100,100,100,99,99,99,98,98,97,96,96,95,94,92,91,89,86,85,80],[100,100,100,100,99,99,99,99,99,98,98,97,96,96,95,94,93,91,89,86],[100,100,100,100,100,99,99,99,99,99,98,98,98,97,96,96,95,94,93,91],[100,100,100,100,100,100,100,99,99,99,99,99,98,98,98,97,97,96,95,94],[100,100,100,100,100,100,100,100,100,99,99,99,99,99,98,98,98,97,97,96],[100,100,100,100,100,100,100,100,100,100,100,99,99,99,99,99,98,98,98,97],[100,100,100,100,100,100,100,100,100,100,100,100,100,99,99,99,99,99,99,98]],"Elite":[[93,68,38,23,5,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0],[94,74,48,33,10,5,2,0,0,0,0,0,0,0,0,0,0,0,0,0],[95,80,57,44,17,10,4,1,1,0,0,0,0,0,0,0,0,0,0,0],[96,84,66,54,26,18,9,3,2,1,0,0,0,0,0,0,0,0,0,0],[97,88,74,64,37,28,17,8,6,2,1,0,0,0,0,0,0,0,0,0],[98,91,80,73,49,40,28,16,13,5,3,2,1,0,0,0,0,0,0,0],[98,93,85,80,60,52,41,27,23,12,9,5,2,2,1,0,0,0,0,0],[99,95,89,85,70,63,53,40,35,22,18,12,7,5,2,1,1,0,0,0],[99,96,92,89,78,73,65,53,49,35,30,23,15,12,7,4,2,1,1,0],[99,97,94,92,84,80,74,65,61,49,43,36,27,24,15,11,7,4,2,1],[99,98,96,94,88,86,81,74,71,61,57,50,41,37,27,22,16,10,7,4],[100,98,97,96,92,90,87,82,80,71,68,63,54,51,41,35,28,20,17,10],[100,99,98,97,94,93,91,87,86,80,77,73,66,64,54,49,42,34,29,20],[100,99,99,98,96,95,94,91,90,86,84,81,76,74,66,62,56,48,44,34],[100,99,99,99,97,97,96,94,93,90,89,87,83,82,76,73,68,61,57,48],[100,100,99,99,98,98,97,96,95,93,92,91,88,87,83,81,77,72,69,61],[100,100,99,99,99,98,98,97,97,95,95,94,92,91,88,87,84,80,78,72],[100,100,100,100,99,99,99,98,98,97,97,96,95,94,92,91,89,86,85,80],[100,100,100,100,99,99,99,99,99,98,98,97,96,96,95,94,93,91,90,86]],"Legend":[[75,24,4,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[79,30,7,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[82,38,11,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[85,46,16,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[88,54,24,12,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[90,62,33,19,4,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[92,70,43,29,8,4,1,0,0,0,0,0,0,0,0,0,0,0,0,0],[94,76,53,40,15,8,4,1,0,0,0,0,0,0,0,0,0,0,0,0],[95,82,63,51,24,16,8,3,2,0,0,0,0,0,0,0,0,0,0,0],[96,86,71,62,35,26,16,8,5,2,1,0,0,0,0,0,0,0,0,0],[97,90,78,71,47,38,27,15,12,5,3,2,1,0,0,0,0,0,0,0],[98,92,84,78,59,51,40,27,22,12,8,5,2,2,1,0,0,0,0,0],[98,94,88,84,69,62,53,39,35,22,17,12,7,5,2,1,1,0,0,0],[99,96,92,89,77,72,64,53,48,35,30,23,15,12,7,4,2,1,1,0],[99,97,94,92,84,80,74,64,61,48,43,36,27,23,15,11,7,4,2,1],[99,98,96,94,88,86,81,74,71,61,57,50,41,37,27,22,16,10,7,4],[100,98,97,96,92,90,87,82,80,71,68,63,54,51,41,35,28,20,17,10],[100,99,98,97,94,93,91,87,86,80,77,73,66,64,55,49,42,34,29,20],[100,99,99,98,96,95,94,91,90,86,84,81,76,74,67,62,56,48,44,34]]},"run":[[1,3.0,1280,3056],[2,5.5,2637,5813],[3,8.1,4619,9763],[4,10.7,6581,14818],[5,13.9,12473,22556],[6,17.1,15689,31967],[7,19.9,22126,41573],[8,22.7,30387,52461],[9,25.6,32901,65087],[10,29.0,51284,81641],[11,32.6,56670,101227],[12,35.6,71975,119166],[13,38.7,91030,139247],[14,41.8,93001,160899],[15,45.5,133352,188796],[16,49.3,145612,219776],[17,52.6,175445,248594]],"wave":[["W",[["ual0303",12],["ual0205",4],["ual0307",2]]],["N",[["uel0303",12],["xel0305",5],["uel0307",2]]],["E",[["ura0203",14],["ura0303",4]]],["S",[["url0402",1],["url0303",8]]]],"S":57914,"mine":101227,"mass":53180,"n":64,"clock":32.6,"T":216};
const SV = { map: 0, tier: 1, mode: 0, me: 1240, ph: 'build', t: 16, open: true };
const SVPH = { build: ['Next wave in', 60], wave: ['The ring closes in', SVD.T], closing: ['Get inside', 8] };
const SVT = [['Recruit', 500, 3], ['Veteran', 1000, 4], ['Elite', 1500, 6], ['Legend', 2000, 8]];
// name, line, players, minutes, who can play, what the engine adds, how it plays
const SVMAPS = [
  ['Crater', 'A safe ring in a crater. It takes in more mass points each round.', '1–2', 60, 0, ['Growing ring', 'Dust storms'], 'Hold the middle, step out for more mass points, and be back before the ring closes.'],
  ['Cascade', 'Three lakes, each higher than the last. Your base is at the foot of the falls.', '1–2', 40, 0, ['Lakes at their own levels', 'River and falls'], 'Ships in the upper lakes can’t come down, so they shell you from above. Take the ridge or lose the shore.'],
  ['Long Night', 'Twelve minutes of day, then the dark, when everyone sees half as far.', '1–2', 40, 0, ['Day and night', 'Fog', 'Lightning'], 'Waves are light by day and heavy by night. Build in the sun and keep your radar powered.'],
  ['Convoy', 'Six haulers cross the map. Each one that arrives pays for the next stretch.', '1–4', 35, 0, ['Rain', 'Mission objectives'], 'You choose when a hauler leaves. Waves aim for the road, not for your base.'],
  ['Two Gates', 'Two bases and two gates inside one ring. A wave picks the weaker gate.', '2–4', 60, 1, ['Game server', 'Save together'], 'Share units across the bridge. Save the run and go on another evening.'],
  ['Swarm', 'A thousand small units at once, and walls to steer them with.', '1–4', 25, 1, ['Crowd paths', 'Hit effects'], 'Nothing above tech 2 comes. The shape of your walls is your best weapon.'],
];

// A scenario from above, drawn, in the look of the lobby's map holograms
function svMap(k, x, y, s, big) {
  const id = 'svm' + (++uid), u = v => n(v * s), c = [x + s / 2, y + s / 2], g = T.glow, dot = (px, py, r = .012, f = MASS) => `<circle cx="${n(x + u(px))}" cy="${n(y + u(py))}" r="${n(Math.max(big ? 2 : 1.3, u(r)))}" fill="${f}"/>`;
  const P = d => d.replace(/(-?[\d.]+) (-?[\d.]+)/g, (_, a, b) => `${n(x + a / 100 * s)} ${n(y + b / 100 * s)}`), ln = (d, w = 1.4, o = .8, e = '') => `<path d="${P(d)}" fill="none" stroke="${g}" stroke-width="${big ? w : n(Math.max(1, w * .45))}" opacity="${o}" ${e}/>`, fl = (d, f, o) => `<path d="${P(d)}" fill="${f}" opacity="${o}"/>`;
  const ar = (px, py, a) => `<path transform="translate(${n(x + u(px))} ${n(y + u(py))}) rotate(${a}) scale(${big ? 1.25 : .5})" d="M-9 -8L0 3L9 -8" fill="none" stroke="#ff6a5c" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/>`;
  const base = (px, py) => `<circle cx="${n(x + u(px))}" cy="${n(y + u(py))}" r="${n(u(.026))}" fill="${T.core}"/><circle cx="${n(x + u(px))}" cy="${n(y + u(py))}" r="${n(u(.05))}" fill="none" stroke="${T.core}" stroke-width="1.2"/>`;
  let i = '';
  if (k === 0) { i = [.46, .37, .28, .2, .12].map((r, q) => `<circle cx="${c[0]}" cy="${c[1]}" r="${n(u(r))}" fill="${q === 4 ? g : 'none'}" fill-opacity=".14" stroke="${g}" stroke-width="${q === 4 ? 2.2 : 1}" ${q === 4 ? '' : 'stroke-dasharray="3 5"'} opacity="${q === 4 ? 1 : .5}"/>`).join('');
    [[4, .085, .7], [5, .165, .2], [7, .245, 0], [9, .33, .3], [11, .42, .1]].forEach(([m, r, o]) => { for (let q = 0; q < m; q++) { const a = o + q / m * Math.PI * 2; i += dot(.5 + Math.cos(a) * r, .5 + Math.sin(a) * r); } }); i += base(.5, .5) + ar(.5, .05, 0) + ar(.95, .5, 90) + ar(.05, .5, -90) + ar(.5, .95, 180); }
  if (k === 1) { [['M8 6L60 4L74 16L62 30L30 32L10 22Z', .5], ['M22 38L70 36L84 48L66 58L34 58Z', .34], ['M30 66L84 64L96 80L78 96L40 96L22 84Z', .2]].forEach(([d, o]) => { i += fl(d, '#3f9fd0', o) + ln(d, 1.2, .8); }); i += ln('M46 31L48 37M52 57L55 65', 5, .9) + [[.34, .2], [.6, .12], [.45, .48], [.7, .47], [.12, .7], [.12, .86], [.24, .92]].map(p => dot(...p)).join('') + base(.13, .78) + ar(.4, .15, 0) + ar(.62, .47, 0) + ar(.62, .8, 90); }
  if (k === 2) { i = `<rect x="${x + s / 2}" y="${y}" width="${s / 2}" height="${s}" fill="#01030a" opacity=".72"/><circle cx="${c[0]}" cy="${c[1]}" r="${n(u(.3))}" fill="${g}" fill-opacity=".1" stroke="${g}" stroke-dasharray="4 5"/><path d="M${c[0]} ${n(c[1] - u(.16))}a${n(u(.16))} ${n(u(.16))} 0 0 1 0 ${n(u(.32))}" fill="${g}" fill-opacity=".16" stroke="${T.core}"/>` + ln('M8 30C24 22 30 44 46 36M12 70C26 62 34 82 47 72M58 22C70 30 78 16 92 26M56 76C68 66 80 84 94 72', 1.2, .5) + base(.5, .5) + [[.3, .4], [.36, .64], [.64, .36], [.68, .62]].map(p => dot(...p)).join('') + ar(.94, .34, 90) + ar(.94, .66, 90) + ar(.72, .94, 180) + `<circle cx="${n(x + u(.14))}" cy="${n(y + u(.14))}" r="${n(u(.045))}" fill="#ffd97a"/><circle cx="${n(x + u(.86))}" cy="${n(y + u(.14))}" r="${n(u(.045))}" fill="#cfe0ff"/><circle cx="${n(x + u(.88))}" cy="${n(y + u(.125))}" r="${n(u(.04))}" fill="#02050b"/>`; }
  if (k === 3) { const r = 'M4 84C24 84 22 56 42 56C58 56 58 26 74 26C90 26 84 14 96 12'; i = ln(r, 11, .22) + ln(r, 1.8, 1, 'stroke-dasharray="7 5"') + ln('M30 8L38 30L30 44M62 92L70 66L88 58', 1.1, .5) + [[.1, .83], [.17, .79], [.235, .7]].map(([a, b]) => `<rect x="${n(x + u(a - .016))}" y="${n(y + u(b - .016))}" width="${n(u(.032))}" height="${n(u(.032))}" fill="${T.core}"/>`).join('') + base(.12, .6) + [[.3, .62], [.5, .5], [.64, .32], [.84, .22]].map(p => dot(...p)).join('') + ar(.34, .3, 20) + ar(.72, .6, 150) + ar(.6, .1, 0); }
  if (k === 4) { i = fl('M46 0L54 0L54 40L58 50L54 60L54 100L46 100L46 60L42 50L46 40Z', '#3f9fd0', .4) + ln('M46 0L46 40L42 50L46 60L46 100M54 0L54 40L58 50L54 60L54 100', 1.2, .7) + `<ellipse cx="${c[0]}" cy="${c[1]}" rx="${n(u(.42))}" ry="${n(u(.26))}" fill="${g}" fill-opacity=".1" stroke="${g}" stroke-width="2"/>` + ln('M34 50L66 50', 5, .8) + base(.24, .5) + base(.76, .5) + [[.2, .38], [.2, .62], [.32, .4], [.8, .38], [.8, .62], [.68, .6]].map(p => dot(...p)).join('') + ar(.2, .08, 0) + ar(.8, .08, 0) + ar(.2, .93, 180) + ar(.8, .93, 180); }
  if (k === 5) { i = ln('M20 20L62 20M80 20L80 62M80 80L38 80M20 80L20 38M34 34L50 34M66 34L66 50M66 66L50 66M34 66L34 50', 5, .85) + base(.5, .5); for (let q = 0; q < 90; q++) { const a = q * 2.39996, r = .41 + (q * 7 % 11) / 120; i += dot(.5 + Math.cos(a) * r, .5 + Math.sin(a) * r, .006, '#ff6a5c'); } }
  return `<clipPath id="${id}"><path d="${box(x, y, s, s, big ? 10 : 6)}"/></clipPath><g clip-path="url(#${id})"><rect x="${x}" y="${y}" width="${s}" height="${s}" fill="#050d11"/>${Array.from({ length: 9 }, (_, q) => `<path d="M${n(x + s * (q + 1) / 10)} ${y}v${s}M${x} ${n(y + s * (q + 1) / 10)}h${s}" stroke="${g}" opacity=".07"/>`).join('')}${i}</g><path d="${box(x, y, s, s, big ? 10 : 6)}" fill="none" stroke="${T.dim}" stroke-opacity=".7"/>`;
}
const svChance = (t, me) => SVD.chance[SVT[t][0]][Math.min(18, Math.max(0, Math.round((me - 400) / 100)))];
const svHalf = a => { const k = a.findIndex(v => v < 50); return k < 0 ? null : k + 1; };

// The chance to get past each round, for this player at this difficulty; each round's column shows its number
function svCurve(x, y, w, h, t, me) {
  const a = svChance(t, me), px = i => n(x + (i + .5) / 20 * w), py = v => n(y + h - v / 100 * h), hf = svHalf(a), d = a.map((v, i) => `${i ? 'L' : 'M'}${px(i)} ${py(v)}`).join('');
  let s = [0, 50, 100].map(v => `<path d="M${x} ${py(v)}H${x + w}" stroke="${T.dim}" opacity="${v ? .28 : .6}"/>` + txt(x - 8, py(v) + 4, v + '%', { s: 12.5, a: 'end', f: T.soft })).join('');
  s += [5, 10, 15, 20].map(r => `<path d="M${px(r - 1)} ${y + h}v5" stroke="${T.dim}"/>` + txt(px(r - 1), y + h + 19, r, { s: 12.5, a: 'middle', f: T.soft })).join('') + txt(x, y + h + 19, 'Round', { s: 12.5, f: T.soft });
  s += `<path d="${d}L${px(19)} ${py(0)}L${px(0)} ${py(0)}Z" fill="${T.glow}" opacity=".12"/><path d="${d}" fill="none" stroke="${T.glow}" stroke-width="2.2" stroke-linejoin="round"/>`;
  if (hf) s += `<path d="M${px(hf - 1)} ${y}V${y + h}" stroke="#fff" stroke-dasharray="3 4" opacity=".6"/><circle cx="${px(hf - 1)}" cy="${py(a[hf - 1])}" r="5" fill="${T.core}" stroke="#050d11" stroke-width="2"/>`;
  return s + a.map((v, i) => `<g class="row">${title(`Past round ${i + 1}: ${v}%`)}<rect x="${n(x + i / 20 * w)}" y="${y}" width="${n(w / 20)}" height="${h}" fill="#fff" class="hov"/></g>`).join('');
}

const svMode = () => SV.mode;

// ---- In the battle ----
const svClock = t => `${Math.floor(t / 60)}:${String(Math.max(0, t % 60)).padStart(2, '0')}`;
// Calling a wave early pays half of what a reference economy (a 1000 rating) would have made in the time skipped
const svBonus = () => Math.round((420 + 168 * SVD.clock) / 60 * SV.t / 2 / 10) * 10;
const svDead = { W: .55, N: .2, E: .8, S: 0 }, SVDIR = { N: [0, 'North'], E: [90, 'East'], S: [180, 'South'], W: [270, 'West'] };
const svLeft = (d, k) => SV.ph === 'build' ? k : SV.ph === 'closing' ? 0 : Math.ceil(k * (1 - svDead[d]));
const svTotal = f => SVD.wave.reduce((a, [d, g]) => a + g.reduce((b, [, k]) => b + (f ? svLeft(d, k) : k), 0), 0);
// under the top menu: the round, one clock, the ground held. The rest of the middle stays free.
function svStrip() {
  const w = 620, h = 64, x = 960 - w / 2, y = 86, d = box(x, y, w, h, 12), p = SV.ph, red = p === 'closing' || (p === 'wave' && SV.t <= 30), c = red ? '#ff6a5c' : '#fff', q = SV.t / SVPH[p][1];
  let s = glass(d, { a: .92 }) + coat(d, .45) + `<clipPath id="svsc"><path d="${d}"/></clipPath><g clip-path="url(#svsc)"><rect x="${x}" y="${y + h - 5}" width="${w}" height="5" fill="#000" opacity=".5"/><rect id="svbar" x="${x}" y="${y + h - 5}" width="${n(w * Math.min(1, q))}" height="5" fill="${red ? '#ff5a4a' : T.glow}"/></g>` + tube(d, 1.4, .9);
  s += txt(x + 24, y + 28, 'Round 11', { s: 20, t: 1, w: 400, f: '#f4fbfc' });
  for (let i = 0; i < 5; i++) { const px = x + 31 + i * 21, py = y + 44; s += i === 4 ? `<g>${title('Round 15: boss')}<path d="M${px} ${py - 7}l7 7l-7 7l-7 -7z" fill="#04080a" stroke="#ffb45a" stroke-width="1.6"/></g>` : `<rect x="${px - 7}" y="${py - 3}" width="14" height="6" rx="2" fill="${i === 0 ? T.core : '#04080a'}" stroke="${T.dim}"/>`; }
  s += txt(960, y + 18, SVPH[p][0], { s: 13.5, w: 600, a: 'middle', f: red ? '#ffb0a6' : '#cfdcdf' }) + txt(960, y + 51, svClock(SV.t), { s: 34, w: 700, a: 'middle', f: c, id: 'svclock' });
  s += p === 'wave' ? txt(x + w - 24, y + 30, `${svTotal(1)} left`, { s: 19, w: 700, a: 'end', f: '#fff' }) + txt(x + w - 24, y + 48, `of ${svTotal(0)}`, { s: 13, a: 'end', f: '#cfdcdf' })
    : `<g>${title('Mass points inside the ring, and what the next size adds')}` + at(x + w - 122, y + 12, 22, `<g color="${MASS}">${I.mass}</g>`) + txt(x + w - 24, y + 30, '24 / 40', { s: 19, w: 700, a: 'end', f: '#fff' }) + txt(x + w - 24, y + 48, '+3 next round', { s: 13, a: 'end', f: '#b9ee6a' }) + '</g>';
  if (p === 'build') s += `<g id="svcall">${wBtn('sv_call', 820, y + h + 10, 280, `Send it now, +${svBonus()} mass`, { s: 15, h: 38 })}</g>`;
  if (p === 'closing') s += wBtn('sv_recall', 820, y + h + 10, 280, 'Bring 23 units home', { s: 15.5, h: 38, red: 1 });
  return s;
}
// under the scoreboard: what comes, by side. In the fight the same rows count down.
function svCard() {
  const X = 1494, Y = 236, w = 318, p = SV.ph, rows = SVD.wave, h = SV.open ? 58 + rows.length * 62 + (p === 'build' ? 92 : 2) : 44, d = box(X, Y, w, h, 10), dot = '#ff6a5c';
  let s = glass(d, { a: .92 }) + coat(d, .4) + tube(d, 1.4, .9) + bracket(X - 7, Y + 12, h - 24, -1, 9) + btn('sv_card', SV.open ? 'Fold' : 'Unfold', `<rect x="${X + 4}" y="${Y + 4}" width="${w - 8}" height="38" fill="transparent"/><g class="ic">${txt(X + 16, Y + 28, p === 'build' ? 'Wave 11' : p === 'wave' ? 'Still fighting' : 'Wave 11 is beaten', { s: 17, t: 1, w: 400, f: '#f4fbfc' })}<path d="M${X + w - 28} ${Y + (SV.open ? 25 : 19)}l7 ${SV.open ? -7 : 7}l7 ${SV.open ? 7 : -7}" fill="none" stroke="${T.arrow}" stroke-width="2.4"/></g>`);
  if (!SV.open) return s;
  s += hair(X + 12, Y + 44, X + w - 12, Y + 44, .5);
  rows.forEach(([k, g], i) => { const y = Y + 52 + i * 62, left = g.reduce((a, [, c]) => a + svLeft(k, c), 0); s += `<g opacity="${left ? 1 : .4}"><g>${title('From the ' + SVDIR[k][1].toLowerCase())}<circle cx="${X + 30}" cy="${y + 26}" r="17" fill="#04080a" stroke="${left ? dot : T.dim}" stroke-width="1.5"/><path transform="translate(${X + 30} ${y + 26}) rotate(${SVDIR[k][0] + 180})" d="M0 10V-8M-7 -1L0 -9L7 -1" fill="none" stroke="${left ? '#ffb0a6' : T.dim}" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/></g>`;
    g.forEach(([u, c], j) => { const x = X + 60 + j * 62, l = svLeft(k, c), big = u === 'url0402'; s += `<path d="${box(x, y + 2, 48, 48, 6)}" fill="#0b1316" stroke="${big ? '#ffb45a' : T.dim}" stroke-width="${big ? 2 : 1}"/><image href="${IMG['bg_' + (u[2] === 'a' ? 'air' : 'land')]}" x="${x + 2}" y="${y + 4}" width="44" height="44"/><image href="${IMG['un_' + u]}" x="${x + 2}" y="${y + 4}" width="44" height="44"/>` + key(x + 49, y + 51, String(l), l ? '#fff' : '#8a9498'); });
    s += '</g>'; });
  if (p === 'build') { const y = Y + 56 + rows.length * 62, a = SVD.mine, b = SVD.S, W = w - 32; // strengths from the model
    s += hair(X + 12, y - 4, X + w - 12, y - 4, .4) + txt(X + 16, y + 16, 'Your strength', { s: 13.5, f: '#dfe9eb' }) + txt(X + w - 16, y + 16, 'This wave', { s: 13.5, a: 'end', f: '#dfe9eb' });
    s += `<g>${title(`You ${Math.round(a / 1000)}k, the wave ${Math.round(b / 1000)}k`)}<rect x="${X + 16}" y="${y + 24}" width="${n(W * a / (a + b) - 1)}" height="9" rx="2" fill="#eaf6f8"/><rect x="${n(X + 17 + W * a / (a + b))}" y="${y + 24}" width="${n(W * b / (a + b) - 1)}" height="9" rx="2" fill="${dot}"/></g>`;
    s += `<path d="M${X + 25} ${y + 46}l9 16h-18z" fill="none" stroke="#ffc02e" stroke-width="2" stroke-linejoin="round"/><path d="M${X + 25} ${y + 52}v4.5M${X + 25} ${y + 58.6}v.6" stroke="#ffc02e" stroke-width="2" stroke-linecap="round"/>` + txt(X + 42, y + 60, 'East: 18 aircraft, 3 anti-air there', { s: 14.5, w: 600, f: '#ffe2a8' }); }
  return s;
}
// the ring in the world, the size it takes next, and where the wave stands
function svWorld() {
  const cx = 900, cy = 560, r = 300, p = SV.ph, red = p === 'closing', c = red ? '#ff5a4a' : '#ffdf9a';
  let s = ''; // the whole map stays visible: the safe area is only a ring on the ground
  s += `<circle cx="${cx}" cy="${cy}" r="${r}" fill="none" stroke="${c}" stroke-width="12" opacity=".28" filter="url(#bl4)"/><circle cx="${cx}" cy="${cy}" r="${r}" fill="none" stroke="${c}" stroke-width="2.6" ${p === 'wave' ? 'stroke-dasharray="14 10" opacity=".7"' : ''} class="${red ? 'pulse' : ''}"/>`;
  if (red) return s;
  s += `<circle cx="${cx}" cy="${cy}" r="${r + 38}" fill="none" stroke="${c}" stroke-width="1.4" stroke-dasharray="3 9" opacity=".75"/>`;
  SVD.wave.forEach(([k, g]) => { const [x, y] = { N: [cx, cy - r + 40], S: [cx, cy + r - 34], E: [cx + r + 92, cy], W: [cx - r - 92, cy] }[k], c0 = g.reduce((q, [, v]) => q + svLeft(k, v), 0), a = 'M-15 -8L0 7L15 -8M-15 4L0 19L15 4';
    s += `<g transform="translate(${x} ${y})">${title(SVDIR[k][1])}<g transform="rotate(${SVDIR[k][0]})"><path d="${a}" fill="none" stroke="#ff4a3a" stroke-width="9" opacity=".4" filter="url(#bl4)"/><path d="${a}" fill="none" stroke="#ff8a7c" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"/></g><g transform="translate(${k === 'W' ? -48 : 48} 4)"><path d="${box(-22, -14, 44, 28, 6)}" fill="#0a0504" fill-opacity=".85" stroke="#ff6a5c" stroke-opacity=".7"/>${txt(0, 6, c0, { s: 17, w: 700, a: 'middle', f: '#ffe4df' })}</g></g>`; });
  return s;
}
const svKind = () => `${SVT[SV.tier][0]}, ${['ranked', 'weekly', 'practice'][svMode()]}`;
// the scoreboard of a run: the player, and the run so far in the rows other players would take
function svHud() {
  const a = ARMY0[0], team = SV.team?.length ? SV.team : [['FAF_Draiget', '', 1184, 0, a.c, a.f]], nt = team.length;
  const keep = ARMY0.splice(0, ARMY0.length, ...team.map((p, i) => ({ ...a, me: i === 0, name: `${p[0]} [${p[2]}]`, c: p[4], f: p[5] === 'random' ? 'uef' : p[5] })));
  let s; try { s = hud(); } finally { ARMY0.splice(0, ARMY0.length, ...keep); }
  s = s.replace('00:00:59 (-10 / -10) Q:88.98%', '00:32:36 (+0 / +0)').replace('38/500', '141/500').replace("Share Until Death - 20x20 - Seton's Clutch", `${svKind()} - ${SVKM[SV.map]}x${SVKM[SV.map]} - ${SVMAPS[SV.map][0]}`);
  return s + [['Destroyed', '311k'], ['Lost', '118k'], ['Reclaimed', '61k'], ['Your best run here', 'round 16'], ['First place, Kazbek_77', 'round 19']].slice(0, 6 - nt).map(([k, v], i) => txt(1521, 78 + (nt - 1) * 17 + i * 20, k, { s: 14.5, f: '#cfdcdf' }) + txt(1880, 78 + (nt - 1) * 17 + i * 20, v, { s: 14.5, w: 600, a: 'end', f: '#eef4f5' })).join('');
}
const survhud = () => svWorld() + svHud() + svStrip() + svCard();

// ---- The result ----
function survend() {
  const X = 300, Y = 126, w = 1320, h = 820, L = X + 44, R = X + w - 44, top = Y + 84, run = SVD.run, last = run.length, sp = v => String(v).replace(/(\d)(\d{3})$/, '$1 $2');
  let s = txt(L, top + 62, String(last - 1), { s: 84, w: 700, f: '#fff' }) + txt(L + 112, top + 32, 'rounds survived', { s: 20, t: 1, w: 400, f: '#f4fbfc' }) + txt(L + 112, top + 58, `${SVMAPS[SV.map][0]}, ${svKind()}, ${Math.round(run[last - 1][1])} minutes`, { s: 15, f: '#cfdcdf' });
  const cards = [['This run played like', sp(SVD.perf), 'the rating that explains it best'], ['Your survival rating', '1 184', 'updated once the replay is checked'], ['Reclaimed', '94k', 'mass from wrecks']], cw = 236;
  cards.forEach(([a, b, c], i) => { const x = R - 3 * cw - 24 + i * (cw + 12); s += `<path d="${box(x, top - 10, cw, 90, 7)}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".45"/>` + txt(x + 14, top + 13, a, { s: 14, f: '#cfdcdf' }) + txt(x + 14, top + 45, b, { s: 28, w: 700, f: '#fff' }) + txt(x + 14, top + 67, c, { s: 13, f: T.soft }); });
  // your strength against each wave
  const gx = L + 56, gy = top + 156, gw = R - gx - 100, gh = 300, mx = Math.max(...run.map(q => Math.max(q[2], q[3]))) * 1.08, px = i => n(gx + (i + .5) / last * gw), py = v => n(gy + gh - v / mx * gh), kk = v => v >= 1000 ? Math.round(v / 1000) + 'k' : v;
  s += secHead(L, R, top + 122, 'Your strength against each wave');
  s += [0, 50000, 100000, 150000, 200000, 250000, 300000].filter(v => v < mx).map(v => `<path d="M${gx} ${py(v)}H${n(gx + gw)}" stroke="${T.dim}" opacity="${v ? .25 : .6}"/>` + txt(gx - 10, py(v) + 4, kk(v), { s: 13, a: 'end', f: T.soft })).join('');
  const bw = gw / last * .5; run.forEach((q, i) => { const yy = Math.min(+py(q[2]), gy + gh - 4); s += `<path d="M${n(px(i) - bw / 2)} ${gy + gh}V${n(yy + 4)}q0 -4 4 -4h${n(bw - 8)}q4 0 4 4V${gy + gh}Z" fill="${i === last - 1 ? '#ff6a5c' : '#a8564c'}"/>` + (q[0] % 5 === 0 ? `<path d="M${px(i)} ${gy + gh + 29}l6 6l-6 6l-6 -6z" fill="#ffd9a0"/>` : '') + txt(px(i), gy + gh + 20, q[0], { s: 13, a: 'middle', f: i === last - 1 ? '#fff' : T.soft }); });
  const ln = run.map((q, i) => `${i ? 'L' : 'M'}${px(i)} ${py(q[3])}`).join('');
  s += `<path d="${ln}" fill="none" stroke="#050d11" stroke-width="6"/><path d="${ln}" fill="none" stroke="#eaf6f8" stroke-width="2.4"/>` + run.map((q, i) => `<circle cx="${px(i)}" cy="${py(q[3])}" r="4.5" fill="${T.core}" stroke="#050d11" stroke-width="2"/>`).join('');
  const ex = gx + gw + 12, l0 = +py(run[last - 1][3]) + 5, l1 = +py(run[last - 1][2]) + 5, sep = Math.abs(l0 - l1) < 22; s += txt(ex, sep ? l0 + (l0 <= l1 ? -11 : 11) : l0, 'You', { s: 15, w: 700, f: '#eef4f5' }) + txt(ex, sep ? l1 + (l0 <= l1 ? 11 : -11) : l1, 'The wave', { s: 15, w: 700, f: '#eef4f5' }) + `<path d="M${ex + 6} ${gy + gh + 29}l6 6l-6 6l-6 -6z" fill="#ffd9a0"/>` + txt(ex + 18, gy + gh + 40, 'Boss', { s: 13.5, f: T.soft }) + txt(gx - 10, gy + gh + 20, 'Round', { s: 13, a: 'end', f: T.soft });
  s += run.map((q, i) => `<g class="row">${title(`Round ${q[0]}, minute ${Math.round(q[1])}: you ${kk(q[3])}, the wave ${kk(q[2])}`)}<rect x="${n(gx + i / last * gw)}" y="${gy}" width="${n(gw / last)}" height="${gh}" fill="#fff" class="hov"/></g>`).join('');
  // what ended it
  const y2 = gy + gh + 74; s += secHead(L, R, y2, 'What ended it');
  s += txt(L, y2 + 32, `Round ${last} came from four sides, and the north had no defence for 40 seconds.`, { s: 18, w: 700, f: '#fff' }) + txt(L, y2 + 58, 'Your army was strong enough for the wave as a whole, but 70% of it stood in the west.', { s: 15.5, f: '#cfdcdf' });
  s += wBtn('sv_watch', L, Y + h - 82, 250, `Watch round ${last}`, { s: 16.5 }) + wBtn('sv_retry', L + 262, Y + h - 82, 250, `Practise round ${last}`, { s: 16.5 }) + wBtn('sv_leave', R - 462, Y + h - 82, 220, 'Leave', { s: 17 }) + wBtn('sv_again', R - 230, Y + h - 82, 230, 'New run', { s: 19 });
  return fwin(X, Y, w, h, 'Survival', s, { dim: .55 });
}
const svPhase = p => { SV.ph = p; SV.t = SVPH[p][1]; };
function svClick(id) {
  const k = +id.replace(/\D/g, ''); if (id === 'w_x' && V.scr === 'survend') { go('survset'); return true; } if (svPlaces(id)) return true; if (!/^sv_/.test(id)) return false;
  if (id === 'sv_card') SV.open = !SV.open;
  else if (id === 'sv_again' || id === 'sv_retry') { svPhase('build'); go('survhud'); return true; }
  else if (id === 'sv_call') svPhase('wave'); else if (id === 'sv_recall') svPhase('build'); else if (id === 'sv_watch') { play('replay'); return true; } else if (id === 'sv_leave') { toFront('survset'); return true; }
  render(); return true;
}
// the clock runs; at zero the next phase begins, as in the game
setInterval(() => {
  if (V.scr !== 'survhud' || document.hidden || SV.still) return;
  if (--SV.t < 0) { svPhase({ build: 'wave', wave: 'closing', closing: 'build' }[SV.ph]); return render(); }
  if (SV.ph === 'wave' && SV.t === 30) return render();
  const c = $('#svclock'), b = $('#svcall text'); if (!c) return;
  c.textContent = svClock(SV.t); $('#svbar').setAttribute('width', n(620 * SV.t / SVPH[SV.ph][1])); if (b) b.textContent = `Send it now, +${svBonus()} mass`;
}, 1000);
Object.assign(SCR, {
  survhud: { vb: [0, 0, 1920, 1080], draw: survhud, note: 'In a survival battle: one clock under the top menu, the wave by side under the scoreboard, its places around the ring; the whole map stays visible. The clock runs through build, wave and closing; “Send it now” moves on at once. Original: Reforged Survival.' },
  survend: { vb: [0, 0, 1920, 1080], draw: () => over0(survhud()) + opened(survend), note: 'The end of a run: rounds, the rating the run played like, your strength against every wave and what ended it, then the replay or that round again.' },
});
{ const r = location.hash.slice(1).split('/'); for (const q of r) { if (q === 'wave' || q === 'closing') SV.ph = q;  } if (SV.ph !== 'build') SV.t = { wave: 142, closing: 6 }[SV.ph]; if (r.includes('still')) { SV.still = 1; setTimeout(() => { S.open = 0; render(); }, 50); } }

// ---- One game room for every game but the campaign: a lobby with others, Skirmish alone, and Survival in either. ----
// A survival room is an ordinary room whose LN.lobby.sv says scenario, difficulty and kind of run. Its lists (options, chat,
// start places, map picture) take the place of the battle's only while it is drawn, so a battle room stays as it was.
const SVSEAT = SVMAPS.map(m => +m[2].split('–')[1]), SVKM = [20, 20, 20, 40, 20, 10], SVMODE = ['Ranked', 'Weekly', 'Practice'];
const SVSPOT = [[[.45, .5], [.55, .5]], [[.1, .73], [.17, .85]], [[.45, .5], [.55, .5]], [[.07, .53], [.18, .53], [.07, .67], [.18, .67]], [[.24, .42], [.76, .42], [.24, .58], [.76, .58]], [[.44, .44], [.56, .44], [.44, .56], [.56, .56]]];
{ const pic = {}, hid = (o, k, v) => Object.defineProperty(o, k, { value: v, enumerable: false }); // not in the lists of battle maps
  SVMAPS.forEach((m, k) => { const id = 'surv_' + k; hid(LNMAP, id, [m[0], SVKM[k]]); hid(LNPLY, id, SVSEAT[k]); hid(MAPD, id, [m[0], SVKM[k], SVSEAT[k], m[1]]);
    Object.defineProperty(IMG, 'mp_' + id, { enumerable: false, get: () => pic[V.fac + k] ??= 'data:image/svg+xml,' + encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 400 400" width="400" height="400">${svMap(k, 0, 0, 400, 1)}</svg>`) }); }); }
const svRoom = () => LN.lobby?.sv, svTitle = r => `${SVMAPS[r.map][0]}, ${SVT[r.tier][0]}`;
const svSwap = (pairs, f) => { const keep = pairs.map(([a, v]) => a.splice(0, a.length, ...v)); try { return f(); } finally { pairs.forEach(([a], i) => a.splice(0, a.length, ...keep[i])); } };
// the room's options: name, choices, the chosen one (or a fixed text), whether it differs from the default
const svOpts = r => [['Scenario', SVMAPS.map(m => m[0]), 'map'], ['Difficulty', SVT.map(t => t[0]), 'tier'], ['Run', SVMODE, 'mode'], ['Sides that attack at once', `Up to ${SVT[r.tier][2]}`], ['Unit cap', ['500', '1000', '1500'], 'cap'],
  ['When a commander dies', ['Units go to the team', 'Units die'], 'die'], ['The run ends', 'With the last commander'], ['Share conditions', ['Full share', 'Own units only'], 'share'], ['Pause and slow down', r.mode === 2 ? 'On' : 'Off'], ['Save and go on later', ['Yes', 'No'], 'save'], ['Allow observers', ['Yes', 'No'], 'obs'], ['Fit the waves to how you play', r.mode === 2 ? ['On', 'Off'] : 'Practice only', r.mode === 2 ? 'fit' : undefined]];
const svOptRows = r => svOpts(r).map(([k, v, key]) => key ? [k, v[r[key]], key === 'map' || key === 'tier' || r[key] !== SVNEW[key] ? 1 : 0] : [k, v]);
const SVNEW = { map: 4, tier: 1, mode: 0, cap: 1, die: 0, share: 0, save: 0, obs: 0, fit: 0 };
const svTeam = () => LBP.filter(Boolean), svMean = () => { const r = svTeam().filter(p => p[2]).map(p => p[2]); return Math.round(r.reduce((a, b) => a + b, 0) / (r.length || 1)); };
const svSide = SVT.map(t => t[2]);

// Host a game: a battle or a survival run, chosen at the top
LN.hd.surv = false; LN.hd.sv = { ...SVNEW };
const lnHostDlg0 = lnHostDlg;
lnHostDlg = function (K, M) {
  const d = LN.hd, w = 780, h = 640, x = 960 - w / 2, y = 540 - h / 2 + (M ? 10 : 0), LX = x + 32, CX = x + 200, seg = () => lnSeg('sv_hg', CX, y + 22, ['Battle', 'Survival'], d.surv ? 1 : 0)[0];
  if (!d.surv) return lnHostDlg0(K, M) + seg();
  const r = d.sv, m = SVMAPS[r.map], near = SVT.reduce((b, t, i) => Math.abs(t[1] - SV.me) < Math.abs(SVT[b][1] - SV.me) ? i : b, 0);
  let s = `<rect width="1920" height="1080" fill="#000" opacity=".55"/>` + btn('ln_hclose', '', `<rect width="1920" height="1080" fill="transparent"/>`) + K.pop(x, y, w, h);
  s += K.title(LX, y + 44, 'Host a game', 22) + seg() + btn('ln_hclose', 'Close (Esc)', `<rect x="${x + w - 52}" y="${y + 20}" width="32" height="32" fill="transparent"/>` + lic('x', x + w - 46, y + 26, 20, SUB, 2.4));
  const lab = (yy, t) => txt(LX, yy, t, { s: 14, w: 700, f: SUB }); let yy = y + 78;
  s += lab(yy + 24, 'Title') + lnField(CX, yy, w - 232, svTitle(r), { focus: 1 }); yy += 58;
  s += lab(yy + 24, 'Scenario') + `<image href="${IMG['mp_surv_' + r.map]}" x="${CX}" y="${yy}" width="92" height="92"/>` + (M ? `<path d="${box(CX, yy, 92, 92, 5)}" fill="none" stroke="${T.dim}"/>` : '');
  s += txt(CX + 110, yy + 18, m[0], { s: 17, w: 700, f: '#f4fbfc' }) + txt(CX + 110, yy + 38, fitW(m[1], w - 342, 13), { s: 13, f: TXT }) + txt(CX + 110, yy + 56, `${m[2]} players  ·  about ${m[3]} min${m[4] ? '  ·  this engine only' : ''}`, { s: 13, f: SUB });
  { const [a] = K.chip('sv_hnext', CX + 110, yy + 66, 'Next scenario', false, { ic: 'swap', w: mw('Next scenario', 13.5, 700) }); s += a; } yy += 114;
  const row = (t, id, opts, cur, hint) => { s += lab(yy + 20, t) + lnSeg(id, CX, yy, opts, cur)[0] + (hint ? txt(CX, yy + 50, hint, { s: 12.5, f: DIM }) : ''); yy += hint ? 70 : 48; };
  row('Difficulty', 'sv_ht', SVT.map(t => `${t[0]}  ·  ${t[1]}`), r.tier, `The number is the rating it is made for${r.tier === near ? ', and it suits yours' : ''}. Attacks from up to ${svSide[r.tier]} sides at once.`);
  row('Run', 'sv_hr', SVMODE, r.mode, ['The same waves for every team. No pause; the replay is checked, then it counts.', 'One set of waves for the whole week. The best run of the team counts.', 'Pause, slow down, start again from any round. It doesn’t count.'][r.mode]);
  row('Runs on', 'ln_hk', LNHK.map(k => LNKINDS[k][0]), LNHK.indexOf(d.kind), LNKINDS[d.kind][1]);
  row('Who can join', 'ln_hv', ['Everyone', 'Friends', 'With a password'], d.vis, '');
  const fy = y + h - 74; s += M ? hair(x + 20, fy - 14, x + w - 20, fy - 14, .35) : `<path d="M${x + 20} ${fy - 13.5}H${x + w - 20}" stroke="#fff" stroke-opacity=".08"/>`;
  s += lic('eye', LX, fy + 14, 16, DIM) + txt(LX + 24, fy + 28, 'It stays open while you browse', { s: 12.5, f: DIM });
  return s + K.chip('ln_hclose', x + w - 32 - 240 - 12 - (mw('Cancel', 13.5, 700) + 26), fy + 8, 'Cancel', false)[0] + K.go('ln_hcreate', x + w - 32 - 240, fy, 240, M ? 48 : 44, 'Create lobby');
};
// entering a survival room, as its host or a guest; everyone is on one team
function svEnter(host, r, o = {}) { r = { ...SVNEW, ...r };
  enterRoom(host, { t: o.t ?? svTitle(r), m: 'surv_' + r.map, kind: o.kind, empty: 1 }); LN.lobby.sv = { ...SVNEW, ...r };
  (o.with ?? []).forEach(p => { const u = LNPL[p], i = LBP.indexOf(null); LBP[i] = [u[0], u[1], u[2], u[3], LBCOL.find(c => !LBP.some(q => q?.[4] === c)), ['cybran', 'aeon', 'seraphim'][i % 3], 1, 160, 58, 50, 0, u[4], u[5]]; if (i > 1) LB.ready.add(i); });
  if (!host) { LB.host = false; LB.hostName = LBP[1][0]; LBP[1].splice(8, 1, 48); }
  LN.lobby.q = LN.lobby.q.filter(p => !(o.with ?? []).includes(p)); syncRoom();
}
const lnHost0 = lnHost, lnJoin0 = lnJoin;
lnHost = function () { const d = LN.hd; if (!d.surv) return lnHost0(); svEnter(true, d.sv, { kind: d.kind }); LN.hostOpen = false; LN.toast = { t: 'Your lobby is open', sub: 'Players can join now. It stays open while you browse.', at: Date.now() }; };
lnJoin = function () { const j = lnJoin0(); if (j && svRoom()) LBP.forEach(p => p && (p[6] = 1)); return j; };

// ---- The room. LN.lobby says what it is: local (Skirmish: nobody to talk to, wait for or measure), sv (a survival run), m (the map). ----
const svLocal = () => !!LN.lobby?.local, svInfo = k => LNMAP[k] ?? LNMAP0[k], svPl = k => LNPLY[k] ?? LNMAP0[k][2];
const svAIs = () => LBP.some(p => p?.[10]), svRun = r => svLocal() && svAIs() ? 2 : r.mode; // with an AI partner a run is practice
const svRing = c => Array.from({ length: c }, (_, i) => { const a = (i * 2 + 1) / c * Math.PI * (c % 2 ? 1 : 1) + Math.PI; return [.5 + Math.cos(a) * .36, .5 + Math.sin(a) * .36]; });
const SVLK = new Set(['num', 'name', 'colour', 'faction', 'team']); // the slot columns that mean something alone
const LBO0 = [...LBO], svAlone = { room: null, slots: null };
function svOpenLocal(surv) {
  if (!svAlone.room) { svAlone.room = { local: 1, t: 'Skirmish', m: 'scmp_009', kind: 0, seats: 8, host: true, joined: [], ready: 0, q: [], sv: null };
    svAlone.slots = SKP.map((p, i) => p && (i ? [p[0], '', 0, 0, p[3], p[1], p[2], 0, 0, 0, 1] : [...LBP0[0]])); }
  if (!SV.local) { SV.local = true; LN.lobby = svAlone.room; svAlone.slots.forEach((p, i) => { LBP[i] = p; }); }
  LN.lobby = svAlone.room; LB.host = true; LB.me = 0; LB.hostName = 'Draiget'; LB.menu = LB.pick = LB.swap = null; LB.ready.clear(); LB.closed.clear(); LN.toast = null;
  if (surv != null && !!LN.lobby.sv !== surv) svTurn(surv);
}
function svCloseLocal() { svAlone.slots = [...LBP]; SV.local = false; if (LN.lobby?.local) LN.lobby = null; LBP0.forEach((p, i) => { LBP[i] = p && [...p]; }); LB.ready.clear(); [1, 2, 4, 5, 6].forEach(i => LB.ready.add(i)); }
// who has no place on the new map: a player watches, an AI goes
function svSeat(seats, team) { const lb = LN.lobby, ps = LBP.filter(Boolean); LBP.fill(null); ps.forEach((p, i) => { if (i < seats) { LBP[i] = p; p[6] = team ? 1 : 1 + i % 2; } else if (!p[10]) LBO.push([p[0], p[2], p[8] || 40, p[1]]); });
  lb.seats = seats; LB.ready.clear(); LB.menu = LB.pick = LB.swap = null; LB.me = LBP.findIndex(p => p?.[0] === 'Draiget'); syncRoom(); }
function svRoomSet(r) { const lb = LN.lobby; lb.sv = { ...lb.sv, ...r }; lb.m = 'surv_' + lb.sv.map; if (!lb.local) lb.t = svTitle(lb.sv); if (lb.seats !== SVSEAT[lb.sv.map]) svSeat(SVSEAT[lb.sv.map], 1); }
const svAuto = m => svInfo(m)[0] + ', all welcome'; // the name of a room that nobody named: it follows the map
function svMapSet(k) { const lb = LN.lobby, c = Math.min(8, svPl(k)); if (lb.t === svAuto(lb.m)) lb.t = svAuto(k); lb.m = k; if (c !== lb.seats) svSeat(c); }
function svTurn(surv) { // Battle or Survival, for the room that is open
  const lb = LN.lobby, was = lb.kept; lb.kept = { sv: lb.sv, m: lb.m, t: lb.t, ps: lb.local && [...LBP] };
  if (surv) { lb.sv = was?.sv ?? { ...SVNEW, map: lb.local ? 0 : 4 }; lb.m = 'surv_' + lb.sv.map; if (!lb.local) lb.t = svTitle(lb.sv); if (lb.local) { const ps = was?.ps ?? [LBP[0]]; for (let i = 0; i < 8; i++) LBP[i] = ps[i] ?? null; } svSeat(SVSEAT[lb.sv.map], 1); }
  else { lb.sv = null; lb.m = was?.m ?? 'scmp_009'; if (!lb.local) lb.t = was?.t ?? svAuto(lb.m); if (lb.local && was?.ps) { for (let i = 0; i < 8; i++) LBP[i] = was.ps[i] ?? null; lb.seats = Math.min(8, svPl(lb.m)); LB.me = 0; } else svSeat(Math.min(8, svPl(lb.m))); }
}
// a scenario as a card: in the room alone, and in the room's window
const svCard1 = (id, i, x, y, w, h, on) => { const q = SVMAPS[i], z = h - 20, tx = x + z + 24, cw = w - z - 38; return wRow(id + i, x, y, w, h, on, svMap2(i, x + 10, y + 10, z) + txt(tx, y + 28, q[0], { s: 18.5, t: 1, w: 400, f: on ? '#fff' : '#eef4f5' }) +
  wrapWords(q[1], Math.floor(cw / 7)).slice(0, h > 110 ? 3 : 2).map((l, k) => txt(tx, y + 50 + k * 18, l, { s: 13.5, f: '#cfdcdf' })).join('') + txt(tx, y + h - 13, `${q[2]} players  ·  ${q[3]} min`, { s: 13, f: T.soft }) + (q[4] && cw > 270 ? txt(x + w - 12, y + h - 13, 'This engine only', { s: 13, w: 700, a: 'end', f: '#ffd24a' }) : '')); };
const svMap2 = (i, x, y, s) => `<image href="${IMG['mp_surv_' + i]}" x="${x}" y="${y}" width="${s}" height="${s}"/>`;

const lbCell0 = lbCell, lbLegBtn0 = lbLegBtn; // alone, a name needs no second line and no key of name colours
lbCell = function (k, i, x, w, y, rh, cols) { return lbCell0(k, i, x, w, y, rh, k === 'name' && svLocal() ? [...cols, ['rating', 0]] : cols); };
lbLegBtn = (x, y) => svLocal() ? '' : lbLegBtn0(x, y);
const lbSlots0 = lbSlots; lbSlots = function (x, y, w, lay, from = 0, to = 8) { const s = lbSlots0(x, y, w, lay, from, to); return svRoom() && from >= LN.lobby.seats ? s.slice(svHeadEnd(s)) : s; };
const svHeadEnd = s => { let i = 0; while (/^<text/.test(s.slice(i))) i = s.indexOf('</text>', i) + 7; return i; };
// alone, the place of the chat holds the maps or the scenarios
const lbChat0 = lbChat, lbObservers0 = lbObservers, lbTools0 = lbTools, lbStatus0 = lbStatus, lbBar0 = lbBar, lbGoButton0 = lbGoButton, lbMenuItems0 = lbMenuItems, lbRow0 = lbRow, lobby0 = lobby, roomWin0 = roomWin;
lbChat = function (x, y, w, h) {
  if (!svLocal()) return lbChat0(x, y, w, h);
  const r = svRoom(), d = box(x, y, w, h, 8), wide = w > 760, tch = lbT(); let b = '', tall;
  let s = `<path d="${d}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".45"/>` + txt(x + 16, y + 26, r ? 'Scenarios' : 'Maps', { s: 17, t: 1, w: 400, f: '#f4fbfc' });
  if (r || !wide || tch) s += hair(x + (r ? 114 : 76), y + 21, x + w - 16, y + 21, .4);
  else s += txt(x + 92, y + 26, 'Players', { s: 13, w: 700, f: T.glow }) + chips('sk_p', x + 148, y + 9, 230, 26, ['Any', '2', '4', '6', '8+'], SK.players, 13) + txt(x + 398, y + 26, 'Size', { s: 13, w: 700, f: T.glow }) + chips('sk_z', x + 432, y + 9, w - 446, 26, ['Any', '5', '10', '20', '40', '81'], SK.size, 13);
  const ix = x + 12, iw = w - 34, y0 = y + 46;
  if (r) { const c = iw > 660 ? 2 : 1, cw = (iw - (c - 1) * 8) / c, ch = Math.max(100, Math.min(132, Math.floor((h - 58) / (6 / c)) - 8)); tall = 6 / c * (ch + 8) + 4; for (let i = 0; i < 6; i++) b += svCard1('sv_sm', i, n(ix + i % c * (cw + 8)), y0 + Math.floor(i / c) * (ch + 8), n(cw), ch, i === r.map); }
  else { const list = SKMAPS.map((m, i) => [m, i]).filter(([m]) => (!SK.players || (SK.players === 4 ? m[2] >= 8 : m[2] === SK.players * 2)) && (!SK.size || m[1] === [0, 5, 10, 20, 40, 80][SK.size])), c = Math.max(1, Math.floor(iw / 262)), cw = (iw - (c - 1) * 8) / c, ch = 82; tall = Math.ceil(list.length / c) * (ch + 8) + 4;
    list.forEach(([[nm, km, pl, k], i], q) => { const cx = n(ix + q % c * (cw + 8)), cy = y0 + Math.floor(q / c) * (ch + 8), on = k === LN.lobby.m; b += wRow('sv_bm' + i, cx, cy, n(cw), ch, on, `<image href="${IMG['mp_' + k]}" x="${cx + 7}" y="${cy + 7}" width="68" height="68"/>` + wrapWords(nm, Math.floor((cw - 90) / 8.2)).slice(0, 2).map((l, z) => txt(cx + 86, cy + 26 + z * 18, l, { s: 15, w: 700, f: on ? '#fff' : '#eef4f5' })).join('') + txt(cx + 86, cy + 68, `${pl} players  ·  ${km} km`, { s: 13, f: T.soft })); }); }
  return s + sbox('lbpick' + (r ? 1 : 0), x + 4, y + 42, w - 8, h - 50, tall, b);
};
// and the place of the observers holds the mods, the limits and, for a run, the best ones
lbObservers = function (x, y, w, h) {
  if (!svLocal()) return lbObservers0(x, y, w, h);
  const r = svRoom(), d = box(x, y, w, h, 8); let yy = y + 26, s = `<path d="${d}" fill="#04080a" fill-opacity=".6" stroke="${T.dim}" stroke-opacity=".45"/>`;
  const head = t => { s += txt(x + 16, yy, t, { s: 17, t: 1, w: 400, f: '#f4fbfc' }); yy += 28; };
  if (r) { head(svRun(r) === 1 ? 'Best runs this week' : 'Best runs'); [['1', 'Kazbek_77', '19', '1 742'], ['2', 'northwind', '16', '1 588'], ['34', 'Draiget', '16', '1 184']].forEach(([a, b, c, e], i) => { const f = i === 2 ? '#ff9d2e' : '#eef4f5'; s += txt(x + 34, yy, a, { s: 14, a: 'end', f: T.soft }) + txt(x + 46, yy, b, { s: 14.5, w: i === 2 ? 700 : 500, f }) + txt(x + w - 74, yy, 'round ' + c, { s: 14, a: 'end', f }) + txt(x + w - 16, yy, e, { s: 14.5, w: 700, a: 'end', f }); yy += 25; }); yy += 18; }
  if (yy + 60 < y + h - 40) { head('Mods'); s += txt(x + 16, yy, r ? 'None' : 'Advanced Target Priorities', { s: 14.5, w: 700, f: '#eef4f5' }) + txt(x + 16, yy + 20, r ? 'interface mods are always allowed' : 'changes the game', { s: 13, f: T.soft }); yy += 58; }
  if (yy + 60 < y + h - 40) { head('Unit restrictions'); s += txt(x + 16, yy, 'None', { s: 14.5, w: 700, f: '#eef4f5' }) + txt(x + 16, yy + 20, 'every unit can be built', { s: 13, f: T.soft }); }
  return s + lbTools(x + 14, y + h - (lbT() ? 44 : 30) - 10, w - 28);
};
lbTools = function (x, y, w) { if (!svLocal()) return lbTools0(x, y, w); const s0 = lbT() ? 44 : 30; return lbIco('lb_rnd', n(x + w - 2 * s0 - 6), y, s0, svRoom() ? 'A random scenario' : 'A random map', LBI.dice) + lbIco('lb_def', n(x + w - s0), y, s0, 'Back to the default options', LBI.reset); };
const svNeed = () => { const r = svRoom(); return r && svTeam().length < +SVMAPS[r.map][2][0]; };
lbStatus = function () { if (!svLocal()) return lbStatus0(); const c = svTeam().length; return [svNeed() ? 0 : 1, 1, svNeed() ? 'This one needs two players' : `${c} of ${LN.lobby.seats} places taken`]; };
lbGoButton = function (x, y, w, h) { return svLocal() ? hbtn('lb_go', x, y, w, h, svRoom() ? 'Start Run' : 'Start Game', { s: h < 48 ? 18 : 20, in: 6, c: 9, f: svNeed() ? T.dim : '#eef8fa' }) : lbGoButton0(x, y, w, h); };
const svWhy = () => svNeed() ? 'Add an AI partner, or play it with others.' : svRoom() ? (svAIs() ? 'With an AI partner it is a practice run.' : `A ${['ranked', 'weekly', 'practice'][svRoom().mode]} run.`) : 'Open slots stay empty.';
lbBar = function (x, y, w, h, exit) {
  if (!svLocal()) return lbBar0(x, y, w, h, exit);
  const gw = Math.min(300, w * .26), s0 = h < 48 ? 17 : 19, bw = Math.min(200, w * .16), [ok, , line] = lbStatus();
  return hbtn('sv_back', x, y, bw, h, 'Back', { s: s0, in: 6, c: 9, f: '#eef8fa' }) + hbtn('sv_with', x + bw + 12, y, 230, h, 'Play with others', { s: s0 - 1, in: 6, c: 9, f: '#d8f4ff' }) + txt(x + w / 2 + 20, y + h / 2 - 2, line, { s: h < 48 ? 14 : 16, w: 700, a: 'middle', f: ok ? '#d8f4d0' : '#ffd98a' }) + txt(x + w / 2 + 20, y + h / 2 + 18, svWhy(), { s: 13, a: 'middle', f: T.soft }) + lbGoButton(x + w - gw, y, gw, h);
};
lbMenuItems = function (i) { const p = LBP[i]; if (!svLocal()) return lbMenuItems0(i); return p?.[10] ? [...LBAI.map(a => [a, 'ai:' + a]), ['-'], ['Remove AI', 'kick', 1]] : lbMenuItems0(i).filter(q => q[1] !== 'close' && q[1] !== 'obs'); };

// The slots a map has no place for stay out; in a survival run they show the wave's side of the table
lbRow = function (i, x, y, w, rh, cols, gap) {
  const r = svRoom(), lb = LN.lobby;
  if (!lb || i < lb.seats) { let s = lbRow0(i, x, y, w, rh, cols, gap); if (!svLocal() || LBP[i]) return s;
    const cx = x + cols[0][1] + gap + 58, bh = lbT() ? 40 : Math.min(26, rh - 8), d = box(cx, y + (rh - bh) / 2, 96, bh, 5); return s.replace('double-click to take it, or open its menu', '') + btn('sv_ai' + i, 'Put an AI here; its name opens the choice', `<path class="rim" d="${d}" fill="#04080a" fill-opacity=".7" stroke="${T.dim}" stroke-dasharray="3 3"/><path class="lit" d="${d}" fill="${T.glow}"/>` + txt(cx + 48, y + rh / 2 + 5, '+ Add AI', { s: 14, w: 700, a: 'middle', f: T.glow })); }
  if (!r) return '';
  const lay = LB.lay === 'phone', first = Math.max(lb.seats, lay && i >= 4 ? 4 : 0); if (i !== first) return '';
  const rows = (lay && i < 4 ? 4 : 8) - i, h = rows * rh - 6, x0 = x - 8, W0 = w + 16, y0 = y + 4, d = box(x0, y0, W0, h, 7), wide = W0 > 700 && h > 110, tier = SVT[r.tier], lw = wide ? Math.min(430, W0 * .4) : W0 - 28, tall = h > 160, run = svRun(r);
  let s = `<path d="${d}" fill="#1a0806" fill-opacity=".55" stroke="#ff6a5c" stroke-opacity=".45"/><rect x="${x0}" y="${y0 + 8}" width="3" height="${h - 16}" fill="#ff6a5c"/>`;
  if (lay && i < 4) return s + wrapWords(SVMAPS[r.map][6], Math.floor(lw / 7)).slice(0, Math.floor((h - 14) / 19)).map((l, k) => txt(x0 + 16, y0 + 28 + k * 19, l, { s: 14, f: '#eef4f5' })).join('');
  s += txt(x0 + 16, y0 + 27, 'Against you: the waves', { s: 17, t: 1, w: 400, f: '#ffe4df' });
  let cy = y0 + 38; const ch = lbT() ? 44 : 30, near = SVT.reduce((b, t, k) => Math.abs(t[1] - svMean()) < Math.abs(SVT[b][1] - svMean()) ? k : b, 0);
  if (LB.host) { s += chips('sv_rt', x0 + 14, cy, lw, ch, SVT.map(t => t[0]), r.tier, 14); cy += ch + 6; if (tall) { s += chips('sv_rr', x0 + 14, cy, lw, ch, SVMODE, run, 14); cy += ch + 6; } } else { s += txt(x0 + 16, cy + 20, `${tier[0]}, for a rating of ${tier[1]}. ${SVMODE[r.mode]}.`, { s: 16, w: 700, f: '#fff' }); cy += 30; }
  const hf = svHalf(svChance(r.tier, svMean())), n0 = svTeam().length, one = n0 === 1;
  const L = [`${tier[0]} is made for a rating of ${tier[1]}${near === r.tier ? (one ? ': it suits you' : ': it suits your team') : ''}. Attacks come from up to ${tier[2]} sides at once.`, one ? '' : `Each player brings their own share of a wave (${n0} now).`, hf ? `Half of ${one ? 'your' : 'the'} runs should end by round ${hf}.` : `Most runs should pass round 20.`].filter(Boolean);
  let ty = cy + 14; for (const t of L) { const ls = wrapWords(t, Math.floor(lw / 6.9)); if (ty + (ls.length - 1) * 18 >= y0 + h - 6) break; ls.forEach(l => { s += txt(x0 + 16, ty, l, { s: 13.5, f: '#e6d6d3' }); ty += 18; }); } // whole sentences only
  if (wide) { const gx = x0 + lw + 84, gw = x0 + W0 - gx - 20, v = tall ? 26 : 0; s += (v ? txt(gx, y0 + 26, wrapWords(SVMAPS[r.map][6], Math.floor((gw + 16) / 7.2))[0].replace(/[,.]$/, '') + (wrapWords(SVMAPS[r.map][6], Math.floor((gw + 16) / 7.2))[1] ? ' …' : '.'), { s: 14, f: '#eef4f5' }) : '') + txt(gx, y0 + 22 + v * 1.1, `${one ? 'Your' : 'Your team’s'} chance to get past each round (rating ${svMean()})`, { s: 13.5, w: 700, f: T.glow }) + svCurve(gx, y0 + 36 + v * 1.1, gw, h - 64 - v * 1.1, r.tier, svMean()); }
  return s;
};
// Battle or Survival: one switch at the room's top left, for the host
const svSwitch = () => { const { W } = lbL(), k = svRoom() ? 1 : 0, o = ['Battle', 'Survival'], p = { full: [WM + 36, WM + 46, 300, 36, 16], tablet: [36, 26, 172, 44, 14.5], phone: [W - (svLocal() ? 262 : 316), 18, 184, 44, 14.5] }[LB.lay] ?? [32, 28, 190, 30, 14]; return LB.host ? chips('sv_g', p[0], p[1], p[2], p[3], o, k, p[4]) : ''; };
const lbTitle0 = LBTITLE, lbSub0 = LBSUB, lbChatN = LBCHAT.length, lbSpot0 = [...LBSPOT], lbMb0 = [...LBMB];
lobby = function () {
  const lb = LN.lobby, r = lb?.sv, loc = svLocal(), m = lb?.m ?? 'scmp_009', seats = lb?.seats ?? 8, own = m === 'scmp_009', [nm, km] = svInfo(m), im = IMG.lobbymap, closed = [...LB.closed], ck = LBCOLS[LB.lay] ? LB.lay : 'compact', cols = LBCOLS[ck], pl = r ? SVMAPS[r.map][2] : svPl(m), said = ['I can take the east side', 'first time on this one, gl', 'ready, who has voice?'];
  const sw = [[LBSPOT, r ? SVSPOT[r.map].slice(0, seats) : own ? lbSpot0 : svRing(seats)], [LBMB, [r ? 'Scenario' : 'Change Map', 'Game Options', r ? 'Mods' : 'Mods (1)', 'Unit Manager', 'Presets']]];
  if (r) sw.push([LBOPT, svOptRows(r).filter(o => !loc || o[0] !== 'Allow observers')], [LBCHAT, svTeam().slice(1).flatMap((p, i) => [[-1, `${p[0]} has joined the game.`], [p[0], said[i % 3]]]).concat(LBCHAT.slice(lbChatN))]);
  else if (loc) sw.push([LBOPT, LBOPT.filter(o => !/^(Allow observers|Timeouts|Disconnect delay|Wait for a Lost Player)$/.test(o[0]))]);
  if (loc) sw.push([LBO, []], [LBTABS, LBTABS.map((t, i) => i === 3 ? [r ? 'Scenarios' : 'Maps', LBTABS[1][1]] : i === 1 ? ['Preview', t[1]] : t)]);
  LBTITLE = loc ? 'Skirmish' : lb?.t ?? lbTitle0; if (LB.lay === 'phone') LBTITLE = fitText(LBTITLE, lbL().W - 470, 19);
  LBSUB = r ? `Survival  ·  ${nm}  ·  ${SVT[r.tier][0]}  ·  ${SVMODE[svRun(r)]}` : loc ? 'Against the AI, on this computer' : lbSub0;
  IMG.lobbymap = r || !own ? IMG['mp_' + m] : im; for (let i = seats; i < 8; i++) LB.closed.add(i);
  const hb = hbtn, ico = lbIco, hn = LB.hostName; if (loc) { LB.hostName = ''; LBCOLS[ck] = [cols[0].filter(c => SVLK.has(c[0])), cols[1], cols[2]]; hbtn = (id, ...a) => id === 'lb_obs' ? hb('sv_with', a[0], a[1], a[2], a[3], 'Play with others', { ...a[5], s: 14 }) : hb(id, ...a); lbIco = (id, ...a) => id === 'lb_ln' ? '' : ico(id, ...a); }
  let s; try { s = svSwap(sw, lobby0); } finally { LBTITLE = lbTitle0; LBSUB = lbSub0; IMG.lobbymap = im; LB.closed.clear(); closed.forEach(i => LB.closed.add(i)); LBCOLS[ck] = cols; hbtn = hb; lbIco = ico; LB.hostName = hn; }
  if (r || !own) s = s.replaceAll('Seton’s Clutch', nm).replaceAll('20 x 20 km  ·  8 players', `${km} x ${km} km  ·  ${pl} players`);
  if (r) s = s.replace('FAF  ·  Rated  ·  Q 84 %', `${SVT[r.tier][0]}  ·  ${SVMODE[svRun(r)]}`).replace('Advanced Target Priorities', 'None').replace('sim mod: every player runs it', 'interface mods are always allowed').replace('No experimentals, no nukes', 'None').replace('2 build restrictions: see Unit Manager', 'every unit can be built').replace('starts the match when', 'starts the run when');
  if (loc) s = s.replaceAll('>Nickname<', '>Player<').replaceAll('>Observers<', LB.lay === 'phone' ? `>Mods: ${r ? 'none' : 'Advanced Target Priorities'}. Unit restrictions: none.<` : '>Mods<').replace('FAF  ·  Rated  ·  Q 84 %', 'on this computer').replace(/Launch starts the (match|run) when every player is ready\./, svWhy()).replace(/<circle[^>]*r="9"[^>]*\/><text[^>]*>2<\/text>/, '');
  return s + (LB.menu == null && LB.pick == null && !LB.steam ? svSwitch() : '');
};
// the room's window: in a survival room its first tab shows the scenarios
roomWin = function () {
  const r = svRoom(); if (!r) return roomWin0(); if (W.room !== 'map') return svSwap([[LBOPT, svOptRows(r)]], roomWin0);
  const X = 260, Y = 90, w = 1400, h = 900, L = X + 40, top = Y + 84, by = Y + h - 76, y = top + 56, H = by - 18 - y;
  return fwin(X, Y, w, h, LB.host ? 'Game Setup' : 'Game Setup (the host decides)', RMT.map(([k, t], i) => wTab('w_rt_' + k, L + i * 252, top, 246, i ? t : 'Scenarios', k === W.room)).join('') + wList(L - 8, y, w - 64, H) + SVMAPS.map((_, i) => svCard1('sv_wm', i, L + 4 + i % 2 * 656, y + 14 + Math.floor(i / 2) * 212, 646, 200, i === (SV.wm ?? r.map))).join('') + wBtn('w_x2', X + w - 440, by, 200, 'Cancel', { dl: 240 }) + wBtn('w_ok', X + w - 240, by, 200, 'Ok', { dl: 280 }), { nt: 240 });
};
// Skirmish is the room alone, so its old page and the survival page are gone; what led to them opens the room
const go0 = go, jump0 = jump; SCR.skirmish = SCR.survset = SCR.lobby;
go = function (s) { if (s === 'skirmish' || s === 'survset') { svOpenLocal(FL.game === 'survival' || s === 'survset' ? true : SV.local ? null : false); s = 'lobby'; } else if (SV.local && !['lobby', 'room', 'restrict', 'confirm'].includes(s)) svCloseLocal(); go0(s); };
jump = function (k) { if (k === 'lobby' && SV.local) svCloseLocal(); jump0(k); };

// Survival rooms in the list of games
LNG.push({ k: 'server', t: 'Two Gates, need two more', m: 'surv_4', h: 17, teams: [[17, 11, null, null]], coop: 1, sv: { map: 4, tier: 1, mode: 0 }, r: null, mod: 'FAF', srv: { id: 'eu-1', city: 'Frankfurt', cc: 'DE', ping: 61, load: '2 of 8 games' }, open: 4, obs: [] },
  { k: 'p2p', t: 'Crater duo, weekly run', m: 'surv_0', h: 12, teams: [[12, null]], coop: 1, sv: { map: 0, tier: 2, mode: 1 }, r: null, mod: 'FAF', open: 2, obs: [] });
const svMods = f => (...a) => { const g = LNG.filter(g => g.sv); g.forEach(q => { q.mod = SVT[q.sv.tier][0]; }); try { return f(...a); } finally { g.forEach(q => { q.mod = 'FAF'; }); } }; // the card's second chip shows the difficulty
lnCards = svMods(lnCards); lnRows = svMods(lnRows);
const lnDetail0 = lnDetail;
lnDetail = function (...a) { const v = LNG[LN.sel]?.sv, s = lnDetail0(...a); return v ? s.replace('>Victory<', '>Difficulty<').replace('>Mission<', `>${SVT[v.tier][0]}<`).replace('>Sim mods<', '>Run<').replace('>None<', `>${SVMODE[v.mode]}<`).replace('>1500<', '>1000<') : s; };

function svPlaces(id) { // the clicks of all of the above; true when handled
  const k = +id.replace(/\D/g, ''), hd = LN.hd, r = svRoom(), lb = LN.lobby, loc = svLocal(), done = () => { LB.tip = null; render(); return true; };
  if (/^sv_hg_/.test(id)) { hd.surv = k === 1; return done(); } if (id === 'sv_hnext') { hd.sv.map = (hd.sv.map + 1) % 6; return done(); }
  if (/^sv_ht_/.test(id)) { hd.sv.tier = k; return done(); } if (/^sv_hr_/.test(id)) { hd.sv.mode = k; return done(); }
  if (/^sv_g\d/.test(id)) { if (!lb) enterRoom(true); if (!!svRoom() !== !!k) svTurn(!!k); return done(); }
  if (/^sv_rt\d/.test(id) && r) { r.tier = k; if (!loc) lb.t = svTitle(r); return done(); } if (/^sv_rr\d/.test(id) && r) { r.mode = k; if (k < 2 && loc) LBP.forEach((p, i) => { if (p?.[10]) LBP[i] = null; }); return done(); }
  if (/^sv_sm\d/.test(id)) { svRoomSet({ map: k }); return done(); } if (/^sv_bm\d/.test(id)) { SK.map = k; svMapSet(SKMAPS[k][3]); return done(); } if (/^sv_wm\d/.test(id)) { SV.wm = k; return done(); }
  if (/^sv_ai\d/.test(id)) { lbAct(k, 'ai:AI: Adaptive'); if (r) LBP[k][6] = 1; return done(); }
  if (/^lb_mi/.test(id) && loc && r) { const m = LB.menu; lobbyClick(id); if (LBP[m]) LBP[m][6] = 1; return done(); }
  if (loc && id === 'lb_n' + LB.me) return true;
  if (/^lb_[ft]\d/.test(id)) { const p = LBP[k]; if (!p || !(k === LB.me ? !LB.ready.has(k) : LB.host && p[10])) return true; if (id[3] === 't') { if (!r) p[6] = p[6] % 4 + 1; } else { const f = ['uef', 'aeon', 'cybran', 'seraphim', 'random']; p[5] = f[(f.indexOf(p[5]) + 1) % 5]; } return done(); }
  if (id === 'lb_rnd' && lb) { if (r) svRoomSet({ map: (r.map + 1 + Math.floor(Math.random() * 5)) % 6 }); else svMapSet(SKMAPS[Math.floor(Math.random() * SKMAPS.length)][3]); return done(); }
  if (loc && (id === 'sv_back' || id === 'lb_exit')) { go('launcher'); return true; }
  if (id === 'sv_with') { hd.surv = !!r; if (r) Object.assign(hd.sv, r); else if (LNMAP[lb.m]) { hd.m = lb.m; hd.t = LNMAP[lb.m][0] + ', all welcome'; } LN.page = 'custom'; go('launcher'); LN.hostOpen = true; return done(); }
  if (id === 'lb_m0' && lb) { SV.wm = r ? r.map : null; W.rmap = Math.max(0, Object.keys(LNMAP).indexOf(lb.m)); return false; }
  if (id === 'w_ok' && V.scr === 'room' && W.room === 'map' && FL.from === 'lobby' && lb && LB.host) { if (r) svRoomSet({ map: SV.wm ?? r.map }); else svMapSet(Object.keys(LNMAP)[W.rmap]); return false; }
  if (/^w_op_/.test(id) && r) { const [i, q] = id.slice(5).split('_').map(Number), o = svOpts(r)[i]; if (o[2]) { const v = (r[o[2]] + q + o[1].length) % o[1].length; if (o[2] === 'map') svRoomSet({ map: v }); else r[o[2]] = v; if (!loc) lb.t = svTitle(r); } return done(); }
  if (id === 'lb_go' && r) { if (loc && svNeed()) return true; Object.assign(SV, { map: r.map, tier: r.tier, mode: svRun(r), team: svTeam().map(p => [...p]) }); SV.solo = loc; LN.lobby = loc ? lb : null; svPhase('build'); go('survhud'); return true; }
  if (id === 'lb_go' && loc) { LBP.forEach((p, i) => { SKP[i] = p && [i ? p[0] : 'You', p[5], p[6], p[4], i ? 0 : 1]; }); SK.map = Math.max(0, SKMAPS.findIndex(q => q[3] === lb.m)); play('skirmish'); return true; }
  const g = LNG[LN.sel]; if (id === 'ln_join' && g?.sv && !lb && V.scr === 'launcher') { svEnter(false, g.sv, { t: g.t, kind: g.k === 'server' ? 1 : 0, with: gFilled(g).filter(p => p !== ME) }); go('lobby'); return true; }
  return false;
}
// address words: lobby/…/surv (a room with two others), skirmish/…/surv (alone), sm<n> the scenario; launcher/…/host/surv (the window on Survival), launcher/…/svsel (a run in the list)
{ const r = location.hash.slice(1).split('/'), q = r.find(q => /^sm\d$/.test(q)), m = q ? +q[2] : null; if (r.includes('surv')) { LN.hd.surv = true; if (r[0] === 'lobby' || r[0] === 'room') svEnter(true, { map: m ?? 4 }, { kind: 1, with: [1, 4].slice(0, SVSEAT[m ?? 4] - 1) }); if (r[0] === 'skirmish') { svOpenLocal(true); if (m != null) svRoomSet({ map: m }); } }
  if (r.includes('team')) { svEnter(true, SVNEW, { with: [1, 4, 6] }); SV.map = 4; SV.team = svTeam().map(p => [...p]); LN.lobby = null; }
  if (r.includes('svsel')) LN.sel = LNG.findIndex(g => g.sv); }
