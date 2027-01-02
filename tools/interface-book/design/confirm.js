// ---- A question that waits for an answer (FAF's UIUtil.QuickDialog): one, two or three buttons over the dimmed world. ----
// FAF's group is 428 wide and its text height + 85 tall (text from 15 at the top, buttons 10 from the bottom); the glass
// here takes exactly that box. FAF has no title: the title row sits inside the same 85, above the words.
const QD = { n: 2 };
const QDC = {
  1: { title: 'Markers', text: 'You must delete an existing marker before making a new one.', b: ['Ok'] },
  2: { title: 'Quit Game', text: 'Are you sure you’d like to quit?', b: ['Quit the game now', 'Keep playing'] },
  3: { title: 'End Game', text: 'Are you sure you’d like to quit?', b: ['Quit', 'Save first', 'Keep playing'] },
};
// words to lines, by an average advance per character (Exo 16 px: about 8 px), the way FAF's WrapText breaks at spaces
function wrapWords(t, max) {
  const out = []; let l = '';
  for (const w of t.split(' ')) { if (l && (l + ' ' + w).length > max) { out.push(l); l = w; } else l = l ? l + ' ' + w : w; }
  return l ? [...out, l] : out;
}
// cx, cy: the screen's middle, as FAF's Popup centres it. Returns the dialog; the world dim comes with it.
function quickDialog(title, text, labels, cx = 960, cy = 540) {
  const w = 428, LH = 22, lines = wrapWords(text, Math.floor((w - 80) / 8)), h = lines.length * LH + 85, x = cx - w / 2, y = Math.round(cy - h / 2);
  const d = box(x, y, w, h, 10), L = x + 16, Rr = x + w - 16, nb = labels.length, gap = 12, bh = 34, by = y + h - 10 - bh;
  // the parts open and close on their own times (anim.js, effect 'win'): dim, glass with its contents, tube, brackets, rim light
  let s = `<g ${fx('win', 'dim')}>${dimWorld(.45)}</g><g ${fx('win', 'glass', fxo(cx, y + h / 2))}>` + glass(d, { a: .92 }) + `${coat(d, .42)}` + wash(d, 18, .18);
  if (title) s += `<g ${fx('win', 'ttl', fxo(cx, y + 19))}>${holoTitle(cx, y + 24, w - 40, title, 15)}</g>`;
  s += lines.map((l, i) => txt(cx, y + (title ? 50 : 34) + i * LH, l, { s: 16, a: 'middle', f: '#e6f0f2' })).join('');
  // the buttons share the row: one in the middle; two or three across, the first on the left (FAF's order)
  const bw = nb === 1 ? 150 : (Rr - L - gap * (nb - 1)) / nb, b0 = nb === 1 ? cx - bw / 2 : L;
  s += labels.map((t, i) => hbtn('qd_b' + i, n(b0 + i * (bw + gap)), by, n(bw), bh, t, { s: nb === 3 ? 14 : 15, in: 5, c: 7, f: '#eef8fa', dl: 200 + i * 40 })).join('') + '</g>';
  s += `<g ${fx('win', 'tube')}>${tube(d, 1.3, .8)}</g><g ${fx('win', 'brkL')}>${bracket(x - 6, y + 14, h - 28, -1, 8)}</g><g ${fx('win', 'brkR')}>${bracket(x + w + 6, y + 14, h - 28, 1, 8)}</g>`;
  return s + rimDraw(x, y, w, h, 10) + scanSweep(d, x, y, w, h);
}
function confirmDlg() {
  if (FL.ask) return quickDialog(FL.ask.title, FL.ask.text, FL.ask.b);
  const c = QDC[QD.n];
  // the book's own switch between the cases, above the dialog
  let s = [1, 2, 3].map(k => { const on = QD.n === k, x = 960 - 225 + (k - 1) * 150;
    return btn('qd_n' + k, '', `<path class="rim" d="${box(x, 360, 146, 30, 6)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .85 : .7}" stroke="${on ? T.core : T.dim}"/>` + txt(x + 73, 380, `${k} button${k > 1 ? 's' : ''}`, { s: 14, w: 700, a: 'middle', f: on ? '#04090b' : T.soft })); }).join('');
  return quickDialog(c.title, c.text, c.b) + s;
}
