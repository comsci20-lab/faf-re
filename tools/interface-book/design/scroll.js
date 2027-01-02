// ---- Lists that scroll: the wheel and the bar move the rows, the picture never zooms. A list draws all its rows and hands
// them to sbox with their whole height. SBS keeps each list's place, SB holds the lists on the screen now. ----
const SB = {}, SBS = {}, SBEND = new Set();
function sbox(key, x, y, w, h, ch, inner, o = {}) {
  const max = Math.max(0, ch - h), id = 'sb' + (++uid);
  if (o.end && !(key in SBS)) SBEND.add(key); // a chat starts at its newest line and stays there until it is scrolled up
  const s = SBS[key] = SBEND.has(key) ? max : Math.min(max, Math.max(0, SBS[key] ?? 0));
  delete SB[key]; SB[key] = { x, y, w, h, max, ch, end: o.end };
  const bx = x + w - (o.bar ?? 6), th = Math.max(28, h * h / Math.max(ch, 1));
  return `<clipPath id="${id}"><rect x="${n(x)}" y="${n(y)}" width="${n(w)}" height="${n(h)}"/></clipPath><g clip-path="url(#${id})"><g data-scl="${key}" transform="translate(0 ${n(-s)})">${inner}</g></g>` +
    (max > 0 ? `<g class="b" data-sbt="${key}" style="cursor:default"><rect x="${n(bx - 6)}" y="${n(y)}" width="16" height="${n(h)}" fill="transparent"/><rect x="${n(bx)}" y="${n(y + 4)}" width="4" height="${n(h - 8)}" rx="2" fill="#fff" fill-opacity=".07"/><rect class="sbth" data-sbh="${key}" x="${n(bx)}" y="${n(y + 4 + (h - 8 - th) * s / max)}" width="4" height="${n(th)}" rx="2" fill="${T.glow}" fill-opacity=".75"/></g>` : '');
}
function sbTo(key, v) { const b = SB[key]; if (!b) return; v = Math.min(b.max, Math.max(0, v)); if (b.end) v >= b.max - 1 ? SBEND.add(key) : SBEND.delete(key); SBS[key] = v;
  document.querySelectorAll(`[data-scl="${key}"]`).forEach(e => e.setAttribute('transform', `translate(0 ${n(-v)})`));
  const th = Math.max(28, b.h * b.h / b.ch); document.querySelectorAll(`[data-sbh="${key}"]`).forEach(e => e.setAttribute('y', n(b.y + 4 + (b.h - 8 - th) * v / b.max))); }
// the list under the pointer; the one drawn last lies on top. True when there is one, also at its end.
function sbWheel(x, y, d) { const k = Object.keys(SB).reverse().find(k => { const b = SB[k]; return b.max > 0 && x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h; }); if (!k) return false; sbTo(k, SBS[k] + d); return true; }
function sbDrag(key, y) { const b = SB[key], th = Math.max(28, b.h * b.h / b.ch); sbTo(key, (y - b.y - 4 - th / 2) / (b.h - 8 - th) * b.max); }
const sbClear = () => { for (const k of Object.keys(SB)) delete SB[k]; };
const over0 = s => { sbClear(); return s; }; // what lies under an open window doesn't scroll
