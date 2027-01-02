// What the book measures on a screen that is drawn: words that are cut, lie over other words or leave the screen, words too
// small to read and buttons too small to hit on that display, and buttons that something else covers.
const Checks = {
  names: { cut: 'Words are cut', over: 'Words over words', out: 'Outside the screen', small: 'Too small to read', hit: 'Too small to hit', covered: 'Covered button' },
  // The least that one can read and hit, in pixels of the display: a finger needs more than a pointer, and a television is
  // read from across the room.
  least: { text: 10, far: 20, pointer: 16, finger: 36 },

  run(frame, { touch, far }) {
    const win = frame.contentWindow, doc = win.document, svg = doc.getElementById('stage'), screen = svg.getBoundingClientRect(), found = [];
    const dialog = doc.getElementById('dlg'), root = dialog || svg; // under a window the battle's panels are only its background
    const add = (kind, rect, what) => found.push({ kind, what, box: [rect.left, rect.top, rect.width, rect.height].map(v => Math.round(v)) });

    // What is invisible until the pointer is there doesn't count, and what a clip path hides doesn't either.
    const seen = new Map();
    const visible = el => {
      if (el === svg || !el) return true;
      if (seen.has(el)) return seen.get(el);
      const style = win.getComputedStyle(el), yes = style.opacity !== '0' && style.display !== 'none' && style.visibility !== 'hidden' && el.getAttribute('fill-opacity') !== '0' && visible(el.parentElement);
      seen.set(el, yes); return yes;
    };
    const window_ = new Map();
    const open = el => { // the part of the screen that the clip paths above it leave, or null
      if (!el || el === svg) return { left: screen.left, top: screen.top, right: screen.right, bottom: screen.bottom };
      if (window_.has(el)) return window_.get(el);
      let area = open(el.parentElement);
      const id = /#([^)"]+)/.exec(el.getAttribute('clip-path') || ''), shape = id && doc.getElementById(id[1])?.firstElementChild;
      if (shape && area) {
        const q = shape.getBBox(), m = el.getScreenCTM(), x = [q.x, q.x + q.width].map(v => m.a * v + m.e).sort((a, b) => a - b), y = [q.y, q.y + q.height].map(v => m.d * v + m.f).sort((a, b) => a - b);
        area = { left: Math.max(area.left, x[0]), top: Math.max(area.top, y[0]), right: Math.min(area.right, x[1]), bottom: Math.min(area.bottom, y[1]) };
      }
      window_.set(el, area); return area;
    };

    // Is something solid drawn later, over this point? Then it is a window over a page, and what is under it isn't seen.
    const under = (el, x, y, but) => doc.elementsFromPoint(x, y).some(top => {
      if (top === svg || top.tagName === 'text' || top.tagName === 'tspan' || but?.contains(top) || !(el.compareDocumentPosition(top) & 4)) return false;
      let solid = parseFloat(top.getAttribute('fill-opacity') ?? 1);
      if (!top.getAttribute('fill') || /^(none|transparent)$/.test(top.getAttribute('fill'))) solid = top.tagName === 'image' ? 1 : 0;
      for (let up = top; up && up !== svg; up = up.parentElement) solid *= win.getComputedStyle(up).opacity;
      return solid > .45 && top.getBoundingClientRect().width > 90;
    });
    // A screen that shows a part of the battle larger, such as the scoreboard, leaves the rest of it outside.
    const crop = svg.viewBox.baseVal.x > 0 || svg.viewBox.baseVal.y > 0;

    const texts = [];
    for (const el of root.querySelectorAll('text')) {
      const words = el.textContent.trim(); if (!words || !visible(el)) continue;
      const r = el.getBoundingClientRect(); if (!r.width) continue;
      const area = open(el.parentElement);
      if (r.right <= area.left || r.left >= area.right || r.bottom <= area.top || r.top >= area.bottom) { // all of it is hidden: a list that scrolls
        if (!crop && area.left <= screen.left && area.right >= screen.right) add('out', r, words);
        continue;
      }
      const edge = 1.5;
      if (r.left < screen.left - edge || r.right > screen.right + edge || r.top < screen.top - edge * 3 || r.bottom > screen.bottom + edge * 3) add('out', r, words);
      else if (r.left < area.left - edge || r.right > area.right + edge) add('cut', r, words);
      const size = parseFloat(win.getComputedStyle(el).fontSize) * Math.abs(el.getScreenCTM().d);
      if (size < (far ? Checks.least.far : Checks.least.text)) add('small', r, `${words} (${size.toFixed(1)} px)`);
      // the letters themselves, without the air over and under them
      const high = Math.min(r.height, size * 1.05), middle = (r.top + r.bottom) / 2;
      texts.push({ words, el, left: Math.max(r.left, area.left), right: Math.min(r.right, area.right), top: Math.max(middle - high * .36, area.top), bottom: Math.min(middle + high * .36, area.bottom), rect: r });
    }
    texts.sort((a, b) => a.top - b.top);
    // A card beside the pointer lets the pointer through, and still hides what is under it: for this everything can be hit.
    const all = doc.createElement('style'); all.textContent = '#stage * { pointer-events: visiblePainted !important; }'; doc.head.append(all);
    texts.forEach((a, i) => {
      for (let j = i + 1; j < texts.length && texts[j].top < a.bottom; j++) {
        const b = texts[j], w = Math.min(a.right, b.right) - Math.max(a.left, b.left), h = Math.min(a.bottom, b.bottom) - Math.max(a.top, b.top);
        // The same words twice in one place are a glow and its text.
        if (w < 2.5 || h < 2.5 || (a.words === b.words && Math.abs(a.left - b.left) < 3)) continue;
        const x = Math.max(a.left, b.left) + w / 2, y = Math.max(a.top, b.top) + h / 2;
        if (!under(a.el, x, y) && !under(b.el, x, y)) add('over', b.rect, `"${b.words}" and "${a.words}"`);
      }
    });

    all.remove();

    const need = touch ? Checks.least.finger : Checks.least.pointer;
    for (const el of root.querySelectorAll('.b[data-id]')) {
      if (!visible(el)) continue;
      const r = win.Stage.rect(el), area = open(el.parentElement), x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2, name = el.querySelector('title')?.textContent || el.textContent.trim().slice(0, 60) || el.dataset.id;
      if (x < area.left || x > area.right || y < area.top || y > area.bottom) continue;
      if (Math.min(r.width, r.height) < need) add('hit', r, `${name} (${Math.round(r.width)} x ${Math.round(r.height)})`);
      const top = doc.elementFromPoint(x, y)?.closest('.b');
      if (!top || top === el || el.contains(top) || top.contains(el) || under(el, x, y, top)) continue;
      const over = win.Stage.rect(top); // one click anywhere, as on the loading screen, covers on purpose
      if (over.width * over.height < screen.width * screen.height * .5) add('covered', r, `${name}, by ${top.querySelector('title')?.textContent || top.textContent.trim().slice(0, 60) || top.dataset.id}`);
    }
    return found;
  },
};
