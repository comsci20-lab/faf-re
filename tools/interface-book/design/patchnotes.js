// FAF data, read from the game (see the comment below): the overview, two patches' notes verbatim, the units they name.
const PN_LIST = PATCH_LIST;
const PN_NOTES = PATCH_NOTES;
const PN_UNITS = {"delk002":["","Mobile Rapid-fire AA Cannon","T3","UEF","land"],"uaa0203":["Specter","Gunship","T2","Aeon","air"],"uaa0204":["Skimmer","Torpedo Bomber","T2","Aeon","air"],"uab1303":["","Mass Fabricator","T3","Aeon","land"],"uab2204":["Marr","Anti-Air Flak Artillery","T2","Aeon","amph"],"uab2302":["Emissary","Heavy Artillery Installation","T3","Aeon","land"],"ual0001":["","Armored Command Unit","ACU","Aeon","aes"],"uas0202":["Infinity Class","Cruiser","T2","Aeon","sea"],"uas0302":["Omen Class","Battleship","T3","Aeon","sea"],"uas0303":["Keefer Class","Aircraft Carrier","T3","Aeon","sea"],"uas0401":["Tempest","Experimental Battleship","EXP","Aeon","sea"],"uea0203":["Stinger","Gunship","T2","UEF","air"],"uea0204":["Stork","Torpedo Bomber","T2","UEF","air"],"ueb1303":["","Mass Fabricator","T3","UEF","land"],"ueb2204":["Air Cleaner","Anti-Air Flak Artillery","T2","UEF","amph"],"ueb2302":["Duke","Heavy Artillery Installation","T3","UEF","land"],"uel0104":["Archer","Mobile Anti-Air Gun","T1","UEF","land"],"ues0103":["Thunderhead Class","Frigate","T1","UEF","sea"],"ues0201":["Valiant Class","Destroyer","T2","UEF","sea"],"ues0202":["Governor Class","Cruiser","T2","UEF","sea"],"ura0103":["Zeus","Attack Bomber","T1","Cybran","air"],"ura0104":["Dragon Fly","Air Transport","T2","Cybran","air"],"ura0204":["Cormorant","Torpedo Bomber","T2","Cybran","air"],"ura0401":["Soul Ripper","Experimental Gunship","EXP","Cybran","air"],"urb1303":["","Mass Fabricator","T3","Cybran","land"],"urb2204":["Burst Master","Anti-Air Flak Artillery","T2","Cybran","amph"],"urb2302":["Disruptor","Heavy Artillery Installation","T3","Cybran","land"],"url0104":["Sky Slammer","Mobile Anti-Air Gun","T1","Cybran","land"],"urs0103":["Trident Class","Frigate","T1","Cybran","sea"],"urs0201":["Salem Class","Destroyer","T2","Cybran","amph"],"urs0202":["Siren Class","Cruiser","T2","Cybran","sea"],"urs0303":["Command Class","Aircraft Carrier","T3","Cybran","sea"],"xaa0305":["Restorer","AA Gunship","T3","Aeon","air"],"xaa0306":["Solace","Torpedo Bomber","T3","Aeon","air"],"xal0305":["Sprite Striker","Sniper Bot","T3","Aeon","land"],"xes0102":["Cooper","Torpedo Boat","T2","UEF","sea"],"xra0105":["Jester","Light Gunship","T1","Cybran","air"],"xsb1303":["Hyaliya","Mass Fabricator","T3","Seraphim","land"],"xsb2204":["Sinnatha","Anti-Air Flak Artillery","T2","Seraphim","amph"],"xsb2302":["Hovatham","Heavy Artillery Installation","T3","Seraphim","land"],"xsl0303":["Othuum","Siege Tank","T3","Seraphim","amph"],"xss0202":["Ithalua","Cruiser","T2","Seraphim","sea"],"xss0303":["Iavish","Aircraft Carrier","T3","Seraphim","sea"],"xss0304":["Yathsou","Submarine Hunter","T3","Seraphim","sea"]};
// ---- Patch notes: FAF's notes for each version, rendered from their Markdown; a unit's changes become a card. ----
// PN_LIST is FAF's changelog overview as the game ships it (version, name, date); PN_NOTES holds the Description lines of
// two real patches (3822, 3836), verbatim; PN_UNITS: blueprint id -> name, kind, tech, faction, icon layer, read from
// FAF's strings (loc/US/strings_db.lua) and unit blueprints.
const PN_NUM = String.raw`[-+]?\d[\d,]*(?:\.\d+)?`;
// a value: a figure (10, 4/2.5, 5x2, 10s), up to two unit words (seconds, E, deg/s, per shot), any bracketed notes
const PN_VAL = String.raw`(?:${PN_NUM}(?:\s*[x×/]\s*${PN_NUM})*(?:\s*(?:%|(?:[a-z][a-z/]*|E\/s|M\/s|E|M|HP|DPS)\b)){0,2}|[Ii]nfinite|[Uu]nlimited|[Nn]one)(?:\s*\((?:(?!-{1,2}>|→)[^()])*\))*`;
const PN_AR = String.raw`(?:-{1,2}>|→|=>)`;
const PN_STAT = new RegExp(String.raw`^([^:]{1,60}?)\s*:\s*(${PN_VAL})\s*${PN_AR}\s*(${PN_VAL})(.*)$`);      // Label: a --> b
const PN_STATB = new RegExp(String.raw`^([A-Za-z][^:→>]{0,58}?[A-Za-z)])\s+(${PN_VAL})\s*:?\s*${PN_AR}\s*(${PN_VAL})(.*)$`); // Label a → b
const PN_ONE = new RegExp(String.raw`^([^:]{1,60}?)\s*:\s*(${PN_VAL})\s*$`);                                 // Label: a (in a card)
const PN_SUB = new RegExp(String.raw`^\(\s*([A-Za-z][^()]*?)\s+(${PN_VAL})\s*${PN_AR}\s*(${PN_VAL})\s*\)\s*(.*)$`); // (DPS 156 -> 184)
const PN_OLD = /^Old\s+(.+?):\s*(\S+)$/i, PN_NEW = /^New\s+(.+?):\s*(\S+)$/i;
const PN_UNITLINE = /^(.+?):\s*(T[1-4]|Tech \d|Experimental)?\s*(.*?)\s*\(([A-Za-z]{3,4}\d{3,4})\)\s*$/i;      // Jester: T1 Light Gunship (XRA0105)
const PN_FAC = { e: 'uef', r: 'cybran', a: 'aeon', s: 'seraphim' };
// A blueprint id: u (the original game), x (Forged Alliance), d or b (added later), then the faction letter.
const pnIsId = w => /^[a-z]{3}\d{4}$|^[a-z]{4}\d{3}$/i.test(w) && 'uxdb'.includes(w[0].toLowerCase()) && 'eras'.includes(w[1].toLowerCase());
const pnIds = t => [...new Set((t.match(/\b[A-Za-z]{3,4}\d{3,4}\b/g) || []).filter(pnIsId).map(w => w.toLowerCase()))];

// Markdown lines -> flat blocks: h1-h3, p, li (with its level), code, table, hr, mark ({% unit ID %} Name {% endunit %}).
// The level of a block is its indentation in steps of two spaces; a list item's text sits one level deeper.
function pnBlocks(lines) {
  const out = []; let last = null, blank = true, fence = null;
  for (const raw0 of lines) {
    let raw = raw0.replace(/\t/g, '    ');
    if (fence) { if (/^\s*```/.test(raw)) fence = null; else fence.lines.push(raw.slice(Math.min(fence.ind, raw.search(/\S|$/)))); continue; }
    const ind = raw.search(/\S|$/), hard = / {2}$/.test(raw); let line = raw.trim(), m;
    if (!line) { blank = true; if (last && last.k === 'table') last = null; continue; }
    if ((m = line.match(/^\{%\s*unit\s+(\w+)\s*%\}\s*(.*?)\s*\{%\s*endunit\s*%\}\s*(.*)$/))) { // FAF's unit mark: its own block, the words after it a paragraph
      out.push({ k: 'mark', lv: ind >> 1, id: m[1], t: m[2] }); last = null; blank = false; if (!m[3]) continue; line = m[3]; raw = ' '.repeat(ind) + line; }
    line = line.replace(/\{%\s*unit\s+\w+\s*%\}\s*(.*?)\s*\{%\s*endunit\s*%\}/g, '$1');
    if (/^```/.test(line)) { out.push(fence = { k: 'code', lv: ind >> 1, ind, lines: [] }); last = null; blank = false; continue; }
    if ((m = line.match(/^(#{1,6})\s+(.*)$/)) && ind < 4) { out.push({ k: 'h' + Math.min(3, m[1].length), lv: 0, t: m[2].replace(/\s+#+$/, '') }); last = null; blank = false; continue; }
    if (/^([-*_])(\s*\1){2,}$/.test(line)) { out.push({ k: 'hr', lv: 0 }); last = null; blank = false; continue; }
    if (/^\|.*\|$/.test(line)) { const cells = line.slice(1, -1).split('|').map(c => c.trim());
      if (last && last.k === 'table') { if (!cells.every(c => /^:?-{2,}:?$/.test(c))) last.rows.push(cells); } else out.push(last = { k: 'table', lv: ind >> 1, rows: [cells] });
      blank = false; continue; }
    if ((m = raw.match(/^(\s*)(?:[-*+]|(\d+)[.)])\s+(.*)$/))) { out.push(last = { k: 'li', lv: m[1].length >> 1, t: (m[2] ? m[2] + '. ' : '') + m[3].trim() + (hard ? '\\' : '') }); blank = false; continue; }
    if (last && !blank && (last.k === 'p' || last.k === 'li')) { last.t = /\\$/.test(last.t) ? last.t.slice(0, -1) + '\n' + line : last.t + ' ' + line; if (hard) last.t += '\\'; continue; }
    out.push(last = { k: 'p', lv: ind >> 1, t: line + (hard ? '\\' : '') }); blank = false;
  }
  for (const b of out) if (b.t) b.t = b.t.replace(/\\$/, '');
  return out;
}

// "(#6414) text" -> ['(#6414)', 'text']: the pull requests a note starts with, as numbers or links to them.
function pnPR(t) {
  if (t[0] !== '(') return ['', t];
  for (let i = 0, d = 0; i < t.length; i++) { if (t[i] === '(') d++; else if (t[i] === ')' && !--d) { const h = t.slice(0, i + 1);
    return /^\((?:\s*,?\s*(?:#\d+|\[#\d+\]\([^)]*\)))+\s*\)$/.test(h) ? [h, t.slice(i + 1).trim()] : ['', t]; } }
  return ['', t];
}

// A line that heads a unit's changes: a whole-line bold ("**Cooper: T2 Torpedo Boat (XES0102):**"), FAF's unit mark, or
// a bullet that ends in a colon and names a unit ("(#7077) Cybran T1 Bomber (URA0103):"). Null for anything else.
function pnHead(b) {
  let t = (b.t || '').trim(), pr = '', m;
  if (b.k === 'mark') t = b.t + ' (' + b.id + ')';
  else if (b.k === 'p') { if (!(m = t.match(/^\*\*([^*]+?)\*\*\s*:?$/))) return null; t = m[1].trim(); }
  else if (b.k === 'li') { [pr, t] = pnPR(t); if (!/:$/.test(t) || t.length > 90 || /\*\*|`/.test(t) || !pnIds(t).length) return null; }
  else return null;
  t = t.replace(/:$/, '').trim();
  const ids = pnIds(t), h = { ids, pr, title: t, part: '', name: '', tech: '', kind: '', lead: '' };
  if ((m = t.match(/^([^:()]+?):\s*(T[1-4]|Tech \d|Experimental)\s+([^()]+?)\s*\(([A-Za-z]{3,4}\d{3,4})\)\s*(.*)$/i)))
    Object.assign(h, { name: m[1].trim(), tech: /^exp/i.test(m[2]) ? 'EXP' : 'T' + m[2].slice(-1), kind: m[3].trim(), part: m[5] });
  else if (ids.length === 1 && (m = t.match(/^(.*?)\(([A-Za-z]{3,4}\d{3,4})\)\s*(.*)$/))) { h.lead = m[1].trim(); h.part = m[3]; }
  else if (ids.length > 1) h.title = t.replace(/\s*\((?:\s*,?\s*(?:and\s+)?[A-Za-z]{3,4}\d{3,4})+\s*\)/g, '').replace(/\s+/g, ' ').trim();
  h.part = h.part.replace(/:$/, '').trim();
  return h;
}

// The label without the verb FAF sometimes writes around it: "Increased build time" -> "Build time".
const pnLabel = l => { l = l.trim().replace(/^(?:increased?|decreased?|reduced?|raised?|lowered?|changed?)\s+/i, '').replace(/\s+(?:increased|decreased|reduced|raised|lowered|changed)$/i, ''); return l[0].toUpperCase() + l.slice(1); };
const pnLabelOk = l => l.trim().length > 0 && l.length <= 60 && !/^\(|\.\s|`|^\d/.test(l.trim());
function pnRest(r) {
  const o = {}; let m; r = r.trim();
  if ((m = r.match(/^\(([-+]?\d[\d.]*\s*%)\)\s*(.*)$/))) { o.pct = m[1].replace(/\s/g, ''); r = m[2]; }
  if ((m = r.match(PN_SUB))) { o.sub = { label: m[1].trim(), old: m[2].trim(), nw: m[3].trim() }; o.sub.dir = pnDir(o.sub.old, o.sub.nw); r = m[4].trim(); }
  if (r) o.note = r;
  return o;
}
// A stat line: {label, old, nw, dir, pct, sub, note, form}; with `inCard` also "Label: value" (a value stated, not changed).
// "79000 (+7.9%)": the bracketed percentage is the change's size, not part of the value.
const pnPct = (st) => { const m = st.nw.match(/^(.*?)\s*\(([-+]\d[\d.]*\s*%)\)$/); if (m && !st.pct) { st.nw = m[1]; st.pct = m[2].replace(/\s/g, ''); } return st; };
function pnStat(t0, inCard) {
  const t = t0.replace(/\*\*|__|`/g, '').trim(); let m;
  if ((m = t.match(PN_STAT)) && pnLabelOk(m[1])) return pnPct({ label: m[1].trim(), old: m[2].trim(), nw: m[3].trim(), dir: pnDir(m[2], m[3]), form: 'colon', ...pnRest(m[4]) });
  if ((m = t.match(PN_STATB)) && pnLabelOk(m[1]) && m[1].split(/\s+/).length <= 7) return pnPct({ label: pnLabel(m[1]), old: m[2].trim(), nw: m[3].trim(), dir: pnDir(m[2], m[3]), form: 'bare', ...pnRest(m[4]) });
  if (inCard && (m = t.match(PN_ONE)) && pnLabelOk(m[1])) return { label: m[1].trim(), nw: m[2].trim(), only: 1, form: 'value' };
  return null;
}
// Which way a value moved: 1, -1, 0, or null (mixed or unreadable). "10/33 (97)": a rate whose bracket is its DPS, compared
// by the bracket; "4/2.5": values of two units, each compared; "5x2": a product; "infinite" is above any number.
function pnFig(v) {
  const p = v.match(/\(([^()]*)\)/), main = v.replace(/\([^()]*\)/g, '').trim(), num = s => (s.match(/\d[\d,]*(?:\.\d+)?/g) || []).map(x => +x.replace(/,/g, ''));
  const a = /^(infinite|unlimited)/i.test(main) ? [Infinity] : num(main);
  return { a: /\d\s*[x×]\s*\d/.test(main) && a.length === 2 ? [a[0] * a[1]] : a, sl: /\d\s*\/\s*\d/.test(main), p: p ? num(p[1])[0] : undefined };
}
function pnDir(o, w) {
  const A = pnFig(o), B = pnFig(w);
  if ((A.sl || B.sl) && A.p != null && B.p != null) return Math.sign(B.p - A.p);
  if (!A.a.length || !B.a.length) return null;
  const d = A.a.length === B.a.length ? A.a.map((x, i) => Math.sign(B.a[i] - x)) : A.a.flatMap(x => B.a.map(y => Math.sign(y - x)));
  const u = [...new Set(d)]; return u.length === 1 ? u[0] : null;
}

// Blocks -> blocks with cards: a head line and the bullets under it (deeper, or at its level for a bold line or a mark)
// until a heading, the next head, or a paragraph at the head's level. A card needs a unit id or one stat.
function pnCards(B) {
  const out = [];
  for (let i = 0; i < B.length; i++) {
    const b = B[i], nx = B[i + 1];
    if (b.k === 'li' && nx && nx.k === 'li') { const o = b.t.match(PN_OLD), w = nx.t.match(PN_NEW);
      if (o && w && o[1].toLowerCase() === w[1].toLowerCase()) { out.push({ k: 'chips', lv: b.lv, stats: [{ label: o[1], old: o[2], nw: w[2], dir: pnDir(o[2], w[2]), form: 'oldnew' }] }); i++; continue; } }
    const h = pnHead(b);
    if (!h) { if (b.k === 'mark') out.push({ k: 'p', lv: b.lv, t: b.t }); else out.push(b); continue; }
    const lc = b.k === 'li' ? b.lv + 1 : b.lv, items = []; let j = i + 1;
    if (b.k === 'mark' && B[j] && B[j].k === 'p' && B[j].lv === b.lv) { h.about = B[j].t; j++; }
    for (; j < B.length; j++) { const c = B[j]; if ((c.k !== 'li' && c.k !== 'p') || c.lv < lc || pnHead(c) || (c.k === 'p' && b.k !== 'li' && c.lv <= b.lv)) break; items.push(c); }
    const gs = []; let stats = 0;
    const body = items.map((c, k) => { const rel = c.lv - lc, st = c.k === 'li' && pnStat(c.t, true);
      if (st) { gs.length = Math.min(gs.length, rel); st.group = gs.filter(Boolean).pop() || ''; st.rel = rel; stats += (st.only ? 0 : 1) + (st.sub ? 1 : 0); return { k: 'stat', ...st }; }
      const label = c.t.replace(/:$/, '').trim(), next = items[k + 1];
      if (c.k === 'li' && ((next && next.lv > c.lv) || /:$/.test(c.t)) && label.length <= 48 && !/[.!?]$/.test(label)) { gs.length = rel; gs[rel] = label; return { k: 'group', rel, t: label }; }
      return { k: 'note', rel, t: c.t }; });
    if (!h.ids.length && !stats) { out.push(b.k === 'mark' ? { k: 'p', lv: b.lv, t: b.t } : b); continue; }
    out.push({ k: 'card', lv: b.lv, h, body, stats, from: b.k });
    i = j - 1;
  }
  return out;
}

// ---- drawing ----
const PNS = { v: 0, s: 0, ls: null, ds: 0, lay: 'full', drop: false, col: 'dir', doc: null, list: null, dl: null, sb: false, jump: null, parsed: {} };
PNS.v = Math.max(0, PN_LIST.findIndex(p => p[0] === 3836));
const PNLAY = { full: { W: 1920, H: 1080 }, s720: { W: 1280, H: 720 } };
const pnL = () => PNLAY[PNS.lay], pnVB = () => [0, 0, pnL().W, pnL().H], pnBig = () => PNS.lay === 'full';
const pnTx = (...a) => txt(...a).replace('class="tx"', 'font-family="Exo,sans-serif"');
const pnEsc = t => String(t).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
const pnCv = document.createElement('canvas').getContext('2d');
function pnW(t, s, o = {}) { pnCv.font = `${o.i ? 'italic ' : ''}${o.w ?? 500} ${s}px ${o.mono ? 'Consolas,monospace' : '"Exo 2",sans-serif'}`; return pnCv.measureText(t).width; }
const PN_MON = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
const pnDate = d => { const [y, m, dd] = String(d).split('-').map(Number); return y && m ? `${dd} ${PN_MON[m - 1]} ${y}` : String(d); };
const pnName = p => { const m = String(p[1]).match(/^(\d+)\s*-\s*(.*)$/); return m ? [m[1], m[2]] : [String(p[0]), p[1]]; };
const pnFac = id => { const u = PN_UNITS[id]; return u && u[3] ? u[3].toLowerCase() : PN_FAC[id[1]] || null; };
const pnTech = id => { const u = PN_UNITS[id]; if (u && u[2]) return u[2]; const m = id.match(/\d(\d)\d\d$/); return m ? ({ 0: 'ACU', 4: 'EXP' }[m[1]] ?? 'T' + m[1]) : ''; };
const pnPrep = v => { const p = PN_LIST[v]; if (!p || !PN_NOTES[p[0]]) return null; return PNS.parsed[p[0]] ??= pnCards(pnBlocks(PN_NOTES[p[0]])); };
const PN_UP = GOOD, PN_DN = BAD, PN_MID = '#c3ced2', PN_MIX = '#ffd27a';

// Rich text: runs {t, w, i, mono, link, unit, pr} from one line of Markdown (bold, italic, code, links, bare links), with
// unit ids and pull request numbers picked out of the plain text.
function pnInline(t, base = {}) {
  const out = [], re = /`([^`]+)`|\*\*(.+?)\*\*|__(.+?)__|\[([^\]]+)\]\(([^)\s]+)\)|(https?:\/\/[^\s)]+)|(?<![\w*])[*_](?![\s*_])(.+?)(?<![\s*_])[*_](?![\w*])/g;
  let at = 0, m;
  while ((m = re.exec(t))) {
    if (m.index > at) pnPlain(t.slice(at, m.index), base, out);
    if (m[1] != null) out.push({ ...base, t: m[1], mono: 1 });
    else if (m[2] != null || m[3] != null) out.push(...pnInline(m[2] ?? m[3], { ...base, w: 700 }));
    else if (m[4] != null) out.push(...pnInline(m[4], { ...base, link: 1 }));
    else if (m[6] != null) out.push({ ...base, t: m[6].replace(/^https?:\/\//, ''), link: 1 });
    else out.push(...pnInline(m[7], { ...base, i: 1 }));
    at = re.lastIndex;
  }
  if (at < t.length) pnPlain(t.slice(at), base, out);
  return out;
}
function pnPlain(t, base, out) {
  for (const p of t.split(/(\b[A-Za-z]{3,4}\d{3,4}\b|#\d{3,5}\b)/)) if (p)
    out.push(pnIsId(p) ? { ...base, t: p, unit: p.toLowerCase(), w: 700 } : /^#\d+$/.test(p) ? { ...base, t: p, pr: 1 } : { ...base, t: p });
}
const pnSz = (r, s) => r.mono ? s * .9 : s;
// Greedy wrap of runs into lines no wider than w: [{p: [{t, r, x, wd}], w}]. A newline in a run breaks the line.
function pnWrap(runs, w, s) {
  const lines = []; let cur = [], x = 0;
  const push = () => { while (cur.length && !cur[cur.length - 1].t.trim()) x -= cur.pop().wd; lines.push({ p: cur, w: x }); cur = []; x = 0; };
  for (const r of runs) for (const tok of r.t.split(/(\n|[ \t]+)/)) {
    if (!tok) continue; if (tok === '\n') { push(); continue; }
    const sp = !tok.trim(), wd = pnW(sp ? ' ' : tok, pnSz(r, s), r);
    if (sp) { if (cur.length) { cur.push({ t: ' ', r, x, wd }); x += wd; } continue; }
    if (x + wd > w && cur.length) push();
    cur.push({ t: tok, r, x, wd }); x += wd;
  }
  if (cur.length || !lines.length) push();
  return lines;
}
// One laid line as SVG text; code gets a faint plate behind it.
function pnLine(L, x, y, s, fill = '#e2ecee') {
  let bg = '', a = null;
  const flush = (e) => { if (a) { bg += `<rect x="${n(x + a.x - 3)}" y="${n(y - s * .8)}" width="${n(e.x + e.wd - a.x + 6)}" height="${n(s * 1.08)}" rx="2" fill="#fff" opacity=".08"/>`; a = null; } };
  L.p.forEach((p, i) => { if (p.r.mono) { a ??= p; if (!L.p[i + 1]?.r.mono) flush(p); } });
  const ts = L.p.map(p => { const r = p.r, c = r.unit ? (F[pnFac(r.unit)]?.glow ?? T.glow) : r.pr ? T.soft : r.link ? T.glow : r.mono ? '#f2e2b0' : r.w >= 700 ? '#ffffff' : fill;
    return `<tspan fill="${c}"${r.w ? ` font-weight="${r.w}"` : ''}${r.i ? ' font-style="italic"' : ''}${r.mono ? ` font-family="Consolas,monospace" font-size="${n(s * .9)}"` : ''}${r.link ? ' text-decoration="underline"' : ''}>${pnEsc(p.t)}</tspan>`; }).join('');
  return bg + `<text x="${n(x)}" y="${n(y)}" font-size="${s}" font-family="'Exo 2',sans-serif" style="white-space:pre">${ts}</text>`;
}
const pnText = (t, x, y, w, s, lh, fill, base) => { const L = pnWrap(pnInline(t, base), w, s); return { g: L.map((l, i) => pnLine(l, x, y + s + i * lh, s, fill)).join(''), h: L.length * lh }; };

// A unit's picture: its build icon when there is one (the game: /textures/ui/common/icons/units/<id>_icon.dds),
// else a framed square with the id; the tech level in the corner, the frame in the unit's faction light.
function pnIcon(id, x, y, s) {
  const u = PN_UNITS[id] || [], P = F[pnFac(id)] || T, d = box(x, y, s, s, s > 40 ? 7 : 4), cid = 'pni' + (++uid), bg = { air: 'bg_air', sea: 'bg_sea', amph: 'bg_amph' }[u[4]] || 'bg_land', tech = pnTech(id);
  let g = `<path d="${box(x - 1, y - 1, s + 2, s + 2, s > 40 ? 8 : 5)}" fill="#000" opacity=".6"/><clipPath id="${cid}"><path d="${d}"/></clipPath><g clip-path="url(#${cid})"><image href="${IMG[bg]}" x="${x}" y="${y}" width="${s}" height="${s}" opacity="${IMG['u_' + id] ? 1 : .32}"/><path d="${d}" fill="url(#ivig)"/>`;
  g += IMG['u_' + id] ? `<image href="${IMG['u_' + id]}" x="${x}" y="${y}" width="${s}" height="${s}"/>` : `<path d="M${x} ${y + s}L${x + s} ${y}" stroke="${P.dim}" opacity=".35"/>` + (s > 30 ? txt(n(x + s / 2), n(y + s / 2 + 4), id.toUpperCase(), { s: n(s * .18), w: 700, a: 'middle', f: P.core }) : '');
  g += `<path d="M${x} ${y}h${s}v${n(s * .4)}h${-s}Z" fill="url(#gloss)" opacity=".35"/></g><path d="${d}" fill="none" stroke="${P.glow}" stroke-width="${s > 40 ? 1.5 : 1.1}" stroke-opacity=".85"/>`;
  if (tech && s > 30) { const tw = tech.length * s * .12 + 8; g += `<path d="${box(x + 2, y + 2, n(tw), n(s * .24), 3)}" fill="#04080a" fill-opacity=".85"/>` + txt(n(x + 2 + tw / 2), n(y + 2 + s * .19), tech, { s: n(s * .18), w: 800, a: 'middle', f: P.core }); }
  return g;
}
// A change chip: label, old value, an arrow, new value and its direction; coloured by direction or by what it does.
const pnPol = (label, group) => { const l = label.toLowerCase();
  if (/death/i.test(group) || /size|scale|lifebar|selection|collision|offset|hitbox|footprint|number of|^(torpedoes|projectiles|missiles|bombs|shells|bolts)\b.*\bper\b/.test(l)) return 0;
  return /cost|build ?time|buildtime|reload|delay|randomness|energy (?:usage|drain|use)|upkeep|consumption|cooldown|recharge|charge (?:time|cost|drain)/.test(l) ? -1 : 1; };
function pnCol(st) {
  if (st.only || st.dir === 0) return PN_MID; if (st.dir == null) return PN_MIX;
  if (PNS.col === 'dir') return st.dir > 0 ? PN_UP : PN_DN;
  const e = st.dir * pnPol(st.label, st.group || ''); return e > 0 ? GOOD : e < 0 ? BAD : PN_MID;
}
function pnChip(st, x, y, s, maxW) {
  const c = pnCol(st), h = n(s + 11), pad = 9, aw = 13, ls = s * .92, full = `${st.label}: ${st.old ? st.old + ' → ' : ''}${st.nw}${st.pct ? ' (' + st.pct + ')' : ''}`;
  let label = st.label, o = st.old || '', w2 = st.nw;
  const meas = () => pad + pnW(label, ls, { w: 600 }) + 8 + (o ? pnW(o, s, { w: 600 }) + 6 + aw + 6 : 0) + pnW(w2, s, { w: 700 }) + (st.only || st.dir == null || st.dir === 0 ? 0 : 13) + (st.pct ? 6 + pnW(st.pct, s * .85, { w: 700 }) : 0) + pad;
  let w = meas();
  if (w > maxW) { o = o.replace(/\s*\([^()]*\)/g, ''); w2 = w2.replace(/\s*\([^()]*\)/g, ''); w = meas(); } // too wide: brackets go to the tooltip
  while (w > maxW && label.length > 8) { label = label.slice(0, -2).trimEnd() + '…'; w = meas(); }
  w = n(w); const d = box(x, y, w, h, 5), ty = n(y + h / 2 + s * .35);
  let g = `<g class="b">${title(pnEsc(full))}<path class="rim" d="${d}" fill="#04080a" fill-opacity=".72" stroke="${c}" stroke-opacity="${st.only ? .35 : .55}"/><path d="${box(x, y, 3, h, 0)}" fill="${c}" opacity="${st.only ? .4 : .9}"/>`;
  let xx = x + pad; g += pnTx(n(xx), ty, pnEsc(label), { s: n(ls), w: 600, f: '#c9d4d7' }); xx += pnW(label, ls, { w: 600 }) + 8;
  if (o) { g += pnTx(n(xx), ty, pnEsc(o), { s, w: 600, f: '#93a5ab' }); xx += pnW(o, s, { w: 600 }) + 6;
    const ay = n(y + h / 2); g += `<path d="M${n(xx)} ${ay}H${n(xx + aw - 1)}M${n(xx + aw - 5)} ${ay - 4}L${n(xx + aw)} ${ay}L${n(xx + aw - 5)} ${ay + 4}" fill="none" stroke="${c}" stroke-width="1.6"/>`; xx += aw + 6; }
  g += pnTx(n(xx), ty, pnEsc(w2), { s, w: 700, f: st.only ? '#eef4f5' : c }); xx += pnW(w2, s, { w: 700 });
  if (!(st.only || st.dir == null || st.dir === 0)) { const cy = n(y + h / 2); xx += 4; g += `<path d="${st.dir > 0 ? `M${n(xx)} ${cy + 3.5}L${n(xx + 4.5)} ${cy - 4}L${n(xx + 9)} ${cy + 3.5}Z` : `M${n(xx)} ${cy - 3.5}L${n(xx + 4.5)} ${cy + 4}L${n(xx + 9)} ${cy - 3.5}Z`}" fill="${c}"/>`; xx += 9; }
  if (st.pct) { xx += 6; g += pnTx(n(xx), ty, st.pct, { s: n(s * .85), w: 700, f: c }); }
  return { g: g + '</g>', w };
}
// A unit card: picture, name, tech, kind, faction and id; then the changes as chips, grouped under the part they belong
// to (a weapon, Economy...), and the lines that aren't changes as notes.
function pnCard(c, x, y, w) {
  const big = pnBig(), s = big ? 14 : 12.5, pad = big ? 12 : 10, ic = big ? 64 : 50, H = c.h, ids = H.ids;
  const facs = [...new Set(ids.map(pnFac))], fac = facs.length === 1 ? facs[0] : null, P = fac ? F[fac] : T;
  const cx = x + pad + ic + 14, cw = x + w - pad - cx, u = ids.length === 1 ? PN_UNITS[ids[0]] || [] : [];
  let g = '', yy = y + pad;
  // name line, then what it is
  const name = ids.length === 1 ? (u[0] || H.name || H.lead || u[1] || ids[0].toUpperCase()) : H.title;
  const nameS = big ? 18 : 16; g += pnTx(cx, n(yy + nameS * .85), pnEsc(fitText(name, cw - 120, nameS)), { s: nameS, w: 700, f: '#ffffff' });
  let nx = cx + pnW(fitText(name, cw - 120, nameS), nameS, { w: 700 }) + 10;
  if (H.part) g += pnTx(n(nx), n(yy + nameS * .85), '· ' + pnEsc(H.part), { s: n(nameS * .85), w: 600, f: P.core });
  if (H.pr) g += txt(x + w - pad, n(yy + nameS * .85), pnEsc(H.pr.replace(/\[(#\d+)\]\([^)]*\)/g, '$1')), { s: n(s * .9), a: 'end', f: T.soft });
  yy += nameS + 6;
  let meta;
  if (ids.length === 1) { const id = ids[0], tech = pnTech(id) || H.tech, kind = u[1] || H.kind;
    meta = `<tspan fill="${P.glow}" font-weight="700">${pnEsc([/ACU/.test(tech) ? '' : tech, kind].filter(Boolean).join(' '))}</tspan><tspan fill="${T.soft}">  ·  ${FACN[fac] || ''}${id[0] === 'x' ? ' (Forged Alliance)' : id[0] === 'u' ? '' : ' (added by FAF)'}  ·  </tspan><tspan fill="${P.core}" font-family="Consolas,monospace">${id.toUpperCase()}</tspan>`; }
  else if (ids.length) meta = ids.map(id => `<tspan fill="${F[pnFac(id)]?.glow ?? T.glow}" font-family="Consolas,monospace" font-weight="700">${id.toUpperCase()}</tspan>`).join(`<tspan fill="${T.soft}">  ·  </tspan>`);
  else meta = `<tspan fill="${T.soft}">Several units, named in the line above</tspan>`;
  g += `<text x="${cx}" y="${n(yy + s * .85)}" font-size="${n(s * .95)}" font-family="'Exo 2',sans-serif" style="white-space:pre">${meta}</text>`; yy += s + 10;
  if (H.about) { const t = pnText(H.about, cx, yy - 2, cw, s, s * 1.5, '#dfe8ea'); g += t.g; yy += t.h + 6; }
  // the changes
  const rowH = s + 11, gap = 6; let rx = cx, grp, open = false;
  const nl = () => { if (open) { yy += rowH + gap; rx = cx; open = false; } };
  for (const it of c.body) {
    if (it.k === 'group') continue;
    if (it.k === 'note') { nl(); const t = pnText(it.t, cx + 14 + (it.rel > 0 ? 14 : 0), yy - 3, cw - 14, s, s * 1.45, '#cfd9dc'); g += `<path d="M${n(cx + 2 + (it.rel > 0 ? 14 : 0))} ${n(yy + s * .6)}h7" stroke="${P.dim}" stroke-width="1.6"/>` + t.g; yy += t.h + 5; continue; }
    if (it.group !== grp) { nl(); grp = it.group; if (grp) { const lw = pnW(grp, s * .88, { w: 700 }); g += pnTx(rx, n(yy + rowH / 2 + s * .32), pnEsc(grp), { s: n(s * .88), w: 700, f: P.glow }); rx += lw + 10; open = true; } }
    for (const st of [it, it.sub && { ...it.sub, group: it.group }].filter(Boolean)) {
      let ch = pnChip(st, 0, 0, s, cw);
      if (open && rx + ch.w > cx + cw) { nl(); }
      ch = pnChip(st, n(rx), n(yy), s, cw - (rx - cx)); g += ch.g; rx += ch.w + gap; open = true;
    }
    if (it.note) { nl(); const t = pnText(it.note, cx + 14, yy - 3, cw - 14, s * .95, s * 1.4, '#b9c6ca', { i: 1 }); g += t.g; yy += t.h + 4; }
  }
  if (open) yy += rowH;
  const h = n(Math.max(yy, y + pad + ic) + pad - y), d = box(x, y, w, h, 8);
  let icons;
  if (ids.length === 1) icons = pnIcon(ids[0], x + pad, y + pad, ic);
  else if (ids.length) { const q = (ic - 4) / 2; icons = ids.slice(0, 4).map((id, i) => pnIcon(id, n(x + pad + (i % 2) * (q + 4)), n(y + pad + Math.floor(i / 2) * (q + 4)), n(q))).join(''); }
  else icons = `<path d="${box(x + pad, y + pad, ic, ic, 7)}" fill="#04080a" fill-opacity=".7" stroke="${T.dim}" stroke-dasharray="4 3"/>` + at(x + pad + ic * .2, y + pad + ic * .2, ic * .6, `<g color="${T.dim}">${I.tank}</g>`);
  return { g: `<path d="${d}" fill="#05090b" fill-opacity=".78" stroke="${P.dim}" stroke-opacity=".75"/><path d="${d}" fill="${P.glow}" opacity=".045"/><rect x="${x}" y="${y + 9}" width="3" height="${h - 18}" fill="${P.glow}"/>` + icons + g, h, P, name, fac };
}
// "Previously affected units" code blocks of "Name: T1 Kind (ID)" lines: a grid of small unit tags.
function pnTags(rows, x, y, w) {
  const big = pnBig(), th = big ? 44 : 38, ic = big ? 34 : 28, cols = Math.max(1, Math.floor(w / (big ? 300 : 260))), cw = w / cols;
  let g = '';
  rows.forEach((r, i) => { const tx = n(x + (i % cols) * cw), ty = n(y + Math.floor(i / cols) * th), id = r[4].toLowerCase(), u = PN_UNITS[id] || [], P = F[pnFac(id)] || T;
    g += pnIcon(id, tx, ty + 3, ic) + txt(n(tx + ic + 10), n(ty + 3 + ic * .45), pnEsc(fitText(u[0] || r[1], cw - ic - 20, 15)), { s: big ? 15 : 13.5, w: 700, f: '#fff' }) +
      txt(n(tx + ic + 10), n(ty + 3 + ic * .92), pnEsc(fitText([pnTech(id) || r[2], u[1] || r[3]].filter(Boolean).join(' '), cw - ic - 20, 12.5)), { s: big ? 12.5 : 11.5, f: P.glow }); });
  return { g, h: Math.ceil(rows.length / cols) * th };
}
// The whole document: SVG, its height, where each section and card starts.
function pnLayout(blocks, w) {
  const big = pnBig(), s = big ? 16 : 14.5, lh = big ? 25 : 22, ind = big ? 24 : 20;
  let y = 0, g = ''; const secs = [], cards = [];
  blocks.forEach((b, i) => {
    const x0 = b.lv * ind, nb = blocks[i + 1];
    if (b.k === 'h1') { const t = pnText(b.t, 0, y, w, n(s * 1.55), n(s * 1.9), '#f4fbfc', { w: 400 }); g += t.g.replace(/font-family="'Exo 2',sans-serif"/g, 'class="ttl"'); y += t.h + 14; return; }
    if (b.k === 'h2') { if (i) y += 22; secs.push({ t: b.t, y }); const hs = n(s * 1.3), tw = pnW(b.t, hs, { w: 400 }) + 8;
      g += txt(0, n(y + hs), pnEsc(b.t), { s: hs, t: 1, w: 400, f: '#f4fbfc' }) + `<path d="M${n(tw + 14)} ${n(y + hs * .62)}H${w}" stroke="${T.glow}" opacity=".35"/>` + node(n(tw + 14), n(y + hs * .62), 2) + `<path d="M${w - 70} ${n(y + hs * .62 + 4)}H${w}" stroke="${T.glow}" stroke-width="3" stroke-dasharray="2 4" opacity=".45"/>`; y += hs + 16; return; }
    if (b.k === 'h3') { y += 8; const t = pnText(b.t, 0, y, w, n(s * 1.05), lh, T.glow, { w: 700 }); g += t.g; y += t.h + 6; return; }
    if (b.k === 'hr') { g += `<path d="M0 ${y + 8}H${w}" stroke="${T.dim}" opacity=".4"/>`; y += 18; return; }
    if (b.k === 'p') { const t = pnText(b.t, x0, y, w - x0, s, lh, '#e2ecee'); g += t.g; y += t.h + 9; return; }
    if (b.k === 'li') { const [pr, rest] = pnPR(b.t), tx = x0 + ind, runs = [...(pr ? pnInline(pr, { pr: 1 }) : []), ...(pr ? [{ t: ' ' }] : []), ...pnInline(rest)], L = pnWrap(runs, w - tx, s), by = n(y + s * .62);
      g += b.lv ? `<rect x="${x0 + 7}" y="${by - 3}" width="6" height="6" fill="none" stroke="${T.glow}" stroke-width="1.2" opacity=".8"/>` : `<path d="M${x0 + 10} ${by - 5}L${x0 + 15} ${by}L${x0 + 10} ${by + 5}L${x0 + 5} ${by}Z" fill="${T.glow}"/>`;
      g += L.map((l, k) => pnLine(l, tx, y + s + k * lh, s)).join(''); y += L.length * lh + (nb && nb.k === 'li' && nb.lv >= b.lv ? 5 : 9); return; }
    if (b.k === 'code') { const rows = b.lines.filter(l => l.trim()).map(l => l.trim().match(PN_UNITLINE));
      if (rows.length && rows.every(r => r && pnIsId(r[4]))) { const t = pnTags(rows, x0, y + 4, w - x0); g += t.g; y += t.h + 14; return; }
      const ms = n(s * .88), ch = b.lines.length * ms * 1.45 + 16; g += `<path d="${box(x0, y, w - x0, ch, 5)}" fill="#020405" fill-opacity=".7" stroke="${T.dim}" stroke-opacity=".4"/>` + b.lines.map((l, k) => `<text x="${x0 + 14}" y="${n(y + 8 + ms + k * ms * 1.45)}" font-size="${ms}" font-family="Consolas,monospace" fill="#f2e2b0" style="white-space:pre">${pnEsc(l)}</text>`).join(''); y += ch + 12; return; }
    if (b.k === 'table') { const cols = Math.max(...b.rows.map(r => r.length)), cw = (w - x0) / cols, rh = lh + 8;
      b.rows.forEach((r, k) => { r.forEach((c, j) => { g += pnLine(pnWrap(pnInline(c, k ? {} : { w: 700 }), cw - 16, s)[0], x0 + j * cw + 8, n(y + k * rh + rh / 2 + s * .35), s); }); g += `<path d="M${x0} ${n(y + (k + 1) * rh)}H${w}" stroke="${T.dim}" opacity="${k ? .25 : .6}"/>`; });
      y += b.rows.length * rh + 12; return; }
    if (b.k === 'chips') { let cx = x0 + ind; for (const st of b.stats) { const ch = pnChip(st, cx, y, n(s * .88), w - cx); g += ch.g; cx += ch.w + 6; } y += s + 11 + 10; return; }
    if (b.k === 'card') { const cx = b.from === 'li' ? x0 : x0, c = pnCard(b, cx, y, w - cx); cards.push({ y, n: b.stats, ids: b.h.ids, name: c.name, fac: c.fac, sec: secs.length - 1 }); g += c.g; y += c.h + (nb && nb.k === 'card' ? 10 : 14); return; }
  });
  return { g, h: y, secs, cards };
}

// ---- the window ----
function pnSize(x, y) {
  return [['full', '1920 x 1080'], ['s720', '1280 x 720']].map(([k, t], i) => { const on = PNS.lay === k, bx = x + i * 132;
    return btn('pn_sz' + i, 'The window at ' + t, `<path class="rim" d="${box(bx, y, 126, 28, 6)}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .85 : .7}" stroke="${on ? T.core : T.dim}"/>` + txt(bx + 63, y + 19, t, { s: 13.5, w: 700, a: 'middle', f: on ? '#04090b' : T.soft })); }).join('');
}
function pnRow(p, i, x, y, w, h, one) {
  const on = i === PNS.v, has = !!PN_NOTES[p[0]], d = box(x, y, w, h, 5), [num, name] = pnName(p), big = pnBig();
  const inner = one ? txt(x + 14, n(y + h / 2 + 6), num, { s: 16, w: 700, f: on ? '#fff' : has ? '#eef4f5' : T.soft }) + txt(x + 70, n(y + h / 2 + 5), pnEsc(name), { s: 14, f: on ? T.core : T.text }) + txt(x + w - 12, n(y + h / 2 + 5), pnDate(p[2]), { s: 13, a: 'end', f: T.soft })
    : txt(x + 14, y + 26, num, { s: 20, w: 700, f: on ? '#fff' : has ? '#eef4f5' : T.soft }) + txt(x + 14, y + 46, pnEsc(name), { s: 13.5, f: on ? T.core : T.soft }) + txt(x + w - 12, y + 26, pnDate(p[2]), { s: 13, a: 'end', f: T.soft });
  return btn('pn_v' + i, has ? '' : 'The book doesn’t have these notes', `<path class="rim" d="${d}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .2 : .35}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .9 : .28}"/><path class="lit" d="${d}" fill="${T.glow}"/>` + (on ? `<rect x="${x}" y="${y + 6}" width="3" height="${h - 12}" fill="${T.core}"/>` : '') + inner +
    (has && !one ? `<g transform="translate(${x + w - 28} ${y + 34})" fill="none" stroke="${T.glow}" stroke-width="1.5" opacity=".85"><path d="M1 1h12v14H1zM4 5h6M4 8h6M4 11h4"/></g>` : ''));
}
const pnThumb = (x, b0, bh, frac, pos) => { const th = Math.max(36, bh * Math.min(1, frac)), ty = b0 + (bh - th) * pos; return [`<path d="M${x} ${b0}V${b0 + bh}" stroke="${T.dim}" stroke-width="2" opacity=".5"/>` + tube(`M${x} ${n(ty + 2)}V${n(ty + th - 2)}`, 3, .9), th]; };
function pnList(x, y, w, h) {
  const rh = 60, y0 = y + 46, vh = h - 46 - 10, id = 'pnl' + (++uid), max = Math.max(0, PN_LIST.length * rh - vh);
  if (PNS.ls == null) PNS.ls = Math.max(0, PNS.v * rh - vh / 3);
  PNS.ls = Math.min(max, Math.max(0, PNS.ls)); PNS.list = { x, y: y0, w, h: vh, max, rh };
  const rows = PN_LIST.map((p, i) => pnRow(p, i, x + 8, i * rh, w - 34, rh - 6)).join('');
  return panelBox(x, y, w, h, 'Versions') + txt(x + w - 16, y + 28, PN_LIST.length, { s: 14, w: 700, a: 'end', f: T.glow }) +
    `<clipPath id="${id}"><rect x="${x + 2}" y="${y0}" width="${w - 4}" height="${vh}"/></clipPath><g clip-path="url(#${id})"><g id="pnlist" transform="translate(0 ${n(y0 - PNS.ls)})">${rows}</g></g><g id="pnlsb">${pnListBar()}</g>`;
}
const pnListBar = () => { const L = PNS.list; return L && L.max ? pnThumb(L.x + L.w - 12, L.y + 4, L.h - 8, L.h / (L.h + L.max), PNS.ls / L.max)[0] : ''; };
function pnDropList(x, y, w) {
  const rh = 40, vh = Math.min(PN_LIST.length * rh, 452), id = 'pnd' + (++uid), max = PN_LIST.length * rh - vh;
  if (PNS.dl == null || PNS.dl.fresh) PNS.ds = Math.min(max, Math.max(0, PNS.v * rh - vh / 3));
  PNS.ds = Math.min(max, Math.max(0, PNS.ds)); PNS.dl = { x, y, w, h: vh, max };
  return `<path d="${box(x - 3, y - 3, w + 6, vh + 6, 6)}" fill="#000" opacity=".6" filter="url(#sh)"/><path d="${box(x - 3, y - 3, w + 6, vh + 6, 6)}" fill="#04080a" fill-opacity=".97" stroke="${T.glow}" stroke-opacity=".75"/>` +
    `<clipPath id="${id}"><rect x="${x}" y="${y}" width="${w}" height="${vh}"/></clipPath><g clip-path="url(#${id})"><g id="pndl" transform="translate(0 ${n(y - PNS.ds)})">${PN_LIST.map((p, i) => pnRow(p, i, x + 4, i * rh + 2, w - 26, rh - 4, 1)).join('')}</g></g>` +
    (max ? `<g id="pndsb">${pnThumb(x + w - 10, y + 4, vh - 8, vh / (vh + max), PNS.ds / max)[0]}</g>` : '');
}
function pnNav() {
  const D = PNS.doc; if (!D || !D.secs.length) return ''; const big = pnBig(), fs = big ? 13.5 : 12.5, h = big ? 30 : 26;
  let cur = 0; D.secs.forEach((q, i) => { if (q.y <= PNS.s + 40) cur = i; });
  let x = D.x + 16, s = '';
  D.secs.forEach((q, i) => { const w = n(pnW(q.t, fs, { w: 700 }) + 22); if (x + w > D.x + D.w - 16) return; const on = i === cur, d = box(x, D.ny, w, h, 5);
    s += btn('pn_sec' + i, 'Go to ' + pnEsc(q.t), `<path class="rim" d="${d}" fill="${on ? T.glow : '#04080a'}" fill-opacity="${on ? .22 : .5}" stroke="${on ? T.core : T.dim}" stroke-opacity="${on ? .9 : .5}"/><path class="lit" d="${d}" fill="${T.glow}"/>` + txt(n(x + w / 2), n(D.ny + h / 2 + fs * .36), pnEsc(q.t), { s: fs, w: 700, a: 'middle', f: on ? '#fff' : T.text }));
    x += w + 6; });
  return s;
}
function pnBar() { const D = PNS.doc; if (!D || !D.max) return ''; const [bx, b0, bh] = D.sb, [g, th] = pnThumb(bx, b0, bh, D.h / (D.h + D.max), PNS.s / D.max); D.th = th;
  return `<g class="b" data-pnsb="1"><rect x="${bx - 10}" y="${b0}" width="20" height="${bh}" fill="transparent"/><g class="ic">${g}</g></g>`; }
function pnDoc(x, y, w, h, blocks, p) {
  const big = pnBig(), navH = big ? 30 : 26, cy = y + navH + 22, ch = y + h - 8 - cy, ix = x + 26, iw = w - 26 - 40;
  let s = panelBox(x, y, w, h);
  if (!blocks) { PNS.doc = null; const [num] = pnName(p);
    return s + txt(x + w / 2, y + h / 2 - 12, `The notes of ${num} aren’t in this book.`, { s: 18, a: 'middle', f: '#eef4f5', w: 600 }) + txt(x + w / 2, y + h / 2 + 16, 'Versions 3836 and 3822 carry FAF’s own notes; the game reads every version’s file.', { s: 14.5, a: 'middle', f: T.soft }); }
  const L = pnLayout(blocks, iw), D = PNS.doc = { x, y: cy, w, h: ch, ix, ny: y + 12, max: Math.max(0, n(L.h - ch + 24)), secs: L.secs, cards: L.cards, sb: [x + w - 16, cy + 4, ch - 8] };
  if (PNS.jump) { const [k, v] = PNS.jump, q = k === 'y' ? { y: v } : D[k][v]; if (q) PNS.s = q.y - (k === 'cards' ? 10 : 4); PNS.jump = null; }
  PNS.s = Math.min(D.max, Math.max(0, PNS.s));
  const id = 'pnc' + (++uid);
  return s + `<path d="M${x + 12} ${cy - 6}H${x + w - 12}" stroke="${T.dim}" opacity=".35"/><clipPath id="${id}"><rect x="${x + 2}" y="${cy}" width="${w - 4}" height="${ch}"/></clipPath><g clip-path="url(#${id})"><g id="pndoc" transform="translate(${ix} ${n(cy + 6 - PNS.s)})">${L.g}</g></g>` +
    `<g id="pnnav">${pnNav()}</g><g id="pnsb">${pnBar()}</g>`;
}
function pnRail(x, y, w, h) {
  const D = PNS.doc, cards = D ? D.cards : [], big = pnBig(), rh = big ? 48 : 40, ic = big ? 34 : 28, legH = big ? 132 : 112, nch = cards.reduce((a, c) => a + c.n, 0);
  let s = panelBox(x, y, w, h, 'Unit changes') + (cards.length ? txt(x + w - 16, y + 28, `${cards.length} cards · ${nch} values`, { s: 13, w: 700, a: 'end', f: T.glow }) : '');
  const y0 = y + 46, all = Math.floor((h - 46 - legH) / rh), fit = cards.length > all ? Math.floor((h - 46 - legH - 22) / rh) : all;
  if (!cards.length) s += txt(x + 18, y0 + 24, D ? 'No unit changes in this version.' : '', { s: 14, f: T.soft });
  let sec = -2, k = 0;
  for (let i = 0; i < cards.length && k < fit; i++, k++) { const c = cards[i], yy = y0 + k * rh, P = F[c.fac] || T, d = box(x + 10, yy, w - 20, rh - 6, 5);
    s += btn('pn_card' + i, 'Go to its card', `<path class="rim" d="${d}" fill="#04080a" fill-opacity=".4" stroke="${T.dim}" stroke-opacity=".3"/><path class="lit" d="${d}" fill="${T.glow}"/>` +
      (c.ids.length ? pnIcon(c.ids[0], x + 16, n(yy + (rh - 6 - ic) / 2), ic) : `<path d="${box(x + 16, n(yy + (rh - 6 - ic) / 2), ic, ic, 4)}" fill="none" stroke="${T.dim}" stroke-dasharray="3 3"/>`) + (c.ids.length > 1 ? txt(x + 16 + ic - 2, n(yy + rh - 10), '+' + (c.ids.length - 1), { s: 11, w: 800, a: 'end', f: '#fff', x: 'style="paint-order:stroke" stroke="#000" stroke-width="2.5"' }) : '') +
      txt(x + 26 + ic, n(yy + rh / 2 - 4), pnEsc(fitText(c.name, w - ic - 80, big ? 15 : 13.5)), { s: big ? 15 : 13.5, w: 700, f: '#eef4f5' }) + txt(x + 26 + ic, n(yy + rh / 2 + 12), pnEsc(fitText(D.secs[c.sec]?.t ?? '', w - ic - 90, 12)), { s: big ? 12 : 11.5, f: P.glow }) +
      txt(x + w - 22, n(yy + rh / 2 + 4), c.n ? String(c.n) : '–', { s: big ? 15 : 13.5, w: 700, a: 'end', f: c.n ? T.core : T.soft })); }
  if (cards.length > fit) s += txt(x + 18, n(y0 + fit * rh + 12), `and ${cards.length - fit} more in the notes`, { s: 13, f: T.soft });
  const by = y + h - legH;
  s += secHead(x + 16, x + w - 16, by + 12, 'Chip colour') + chips('pn_col', x + 16, by + 22, w - 32, big ? 32 : 28, ['Up / down', 'Better / worse'], PNS.col === 'dir' ? 0 : 1, big ? 13.5 : 12.5);
  const ex = PNS.col === 'dir' ? [[PN_UP, 'went up'], [PN_DN, 'went down'], [PN_MID, 'stated, unchanged']] : [[GOOD, 'better for the unit'], [BAD, 'worse for the unit'], [PN_MID, 'size, count: neither']];
  ex.forEach(([c, t], i) => { const ly = n(by + (big ? 74 : 66) + i * (big ? 19 : 16)); s += `<rect x="${x + 18}" y="${ly - 9}" width="10" height="10" fill="${c}"/>` + txt(x + 36, ly, t, { s: big ? 13 : 12, f: T.text }); });
  return s;
}
function patchnotes() {
  const { W, H } = pnL(), big = pnBig(), X = big ? 44 : 12, Y = big ? 30 : 12, WW = W - 2 * X, HH = H - 2 * Y, cx = W / 2, p = PN_LIST[PNS.v], blocks = pnPrep(PNS.v);
  let s = `<image href="${IMG.world_blur}" width="${W}" height="${H}" preserveAspectRatio="xMidYMid slice"/><rect width="${W}" height="${H}" fill="#020507" opacity=".55"/>` + holoWin(X, Y, WW, HH, Math.min(260, WW * .22), !big) + `<path d="${notched(X, Y, WW, HH, 23, Math.min(260, WW * .22), 7)}" fill="#05090b" opacity=".3"/>`;
  s += big ? holoTitle(cx, Y + 50, 1000, 'Patch Notes', 30) + txt(cx, Y + 82, 'What changed in each version of FAF’s game', { s: 15, a: 'middle', f: T.soft }) : holoTitle(cx, Y + 36, 620, 'Patch Notes', 23);
  s += pnSize(big ? X + WW - 44 - 258 : X + WW - 22 - 258, big ? Y + 30 : Y + 16);
  let top, bot, dx, dw, rx, rw, by, bh;
  if (big) { const L = X + 44; top = Y + 108; bot = Y + HH - 104; s += pnList(L - 8, top, 360, bot - top); dx = L - 8 + 372; dw = 1010; rx = dx + dw + 12; rw = X + WW - 36 - rx; by = Y + HH - 82; bh = 52; }
  else { top = 120; bot = H - 70; const [num, name] = pnName(p); dx = 26; rw = 300; rx = W - 26 - rw; dw = rx - 12 - dx; by = H - 62; bh = 40;
    s += txt(dx + 2, 99, 'Version', { s: 13, w: 700, f: T.glow }) + lbDrop('pn_drop', dx + 64, 76, 430, 34, txt(dx + 78, 99, num, { s: 17, w: 700, f: '#fff' }) + txt(dx + 130, 98, pnEsc(name) + '  ·  ' + pnDate(p[2]), { s: 14, f: T.text }), 'Choose a version', PNS.drop); }
  s += pnDoc(dx, top, dw, bot - top, blocks, p) + pnRail(rx, top, rw, bot - top);
  const D = PNS.doc, [num, name] = pnName(p), line = `${num}  ·  ${name}  ·  ${pnDate(p[2])}` + (D ? `  ·  ${D.cards.length} unit cards, ${D.cards.reduce((a, c) => a + c.n, 0)} changed values` : '');
  s += hbtn('pn_back', big ? X + 36 : dx, by, big ? 200 : 150, bh, 'Back', { s: big ? 19 : 16, in: big ? 7 : 5, c: 9, f: '#eef8fa' }) + txt(cx, by + bh / 2 + 5, line, { s: big ? 15 : 13, w: 600, a: 'middle', f: T.text }) +
    hbtn('pn_web', big ? X + WW - 36 - 330 : rx + rw - 260, by, big ? 330 : 260, bh, 'Read on the Website', { s: big ? 18 : 15, in: big ? 7 : 5, c: 9, f: '#eef8fa', x: `data-url="https://faforever.github.io/fa/changelog/${p[0]}"` });
  if (!big && PNS.drop) s += pnDropList(dx + 64, 114, 430);
  return s;
}
// The original side: today's launcher Changelog page, drawn after launcher/changelog.lua (versions and dates in a list,
// the notes as a document of headings, bullets and paragraphs, Markdown marks left as written); not a capture.

// ---- pointer, wheel, keys ----
function pnScroll() {
  const D = PNS.doc; if (!D) return; PNS.s = Math.min(D.max, Math.max(0, PNS.s));
  const g = document.querySelector('#pndoc'); if (g) g.setAttribute('transform', `translate(${D.ix} ${n(D.y + 6 - PNS.s)})`);
  const a = document.querySelector('#pnnav'); if (a) a.innerHTML = pnNav(); const b = document.querySelector('#pnsb'); if (b) b.innerHTML = pnBar();
}
function pnWheel(x, y, dy) {
  const inR = r => r && x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
  if (PNS.drop && PNS.dl && inR(PNS.dl)) { const L = PNS.dl; PNS.ds = Math.min(L.max, Math.max(0, PNS.ds + dy)); document.querySelector('#pndl')?.setAttribute('transform', `translate(0 ${n(L.y - PNS.ds)})`);
    const b = document.querySelector('#pndsb'); if (b && L.max) b.innerHTML = pnThumb(L.x + L.w - 10, L.y + 4, L.h - 8, L.h / (L.h + L.max), PNS.ds / L.max)[0]; return true; }
  if (inR(PNS.doc)) { PNS.s += dy; pnScroll(); return true; }
  if (pnBig() && inR(PNS.list)) { const L = PNS.list; PNS.ls = Math.min(L.max, Math.max(0, PNS.ls + dy)); document.querySelector('#pnlist')?.setAttribute('transform', `translate(0 ${n(L.y - PNS.ls)})`); const b = document.querySelector('#pnlsb'); if (b) b.innerHTML = pnListBar(); return true; }
  return false;
}
function pnKey(e) {
  if (e.key === 'Escape' && PNS.drop) { PNS.drop = false; render(); return true; } const D = PNS.doc; if (!D) return false;
  const st = { PageDown: D.h * .9, PageUp: -D.h * .9, ArrowDown: 60, ArrowUp: -60, Home: -1e9, End: 1e9 }[e.key]; if (st == null) return false;
  e.preventDefault(); PNS.s += st; pnScroll(); return true;
}
function pnClick(id) {
  const k = +id.replace(/\D/g, '');
  if (/^pn_v\d/.test(id)) { if (k !== PNS.v) { PNS.v = k; PNS.s = 0; } PNS.drop = false; }
  else if (id === 'pn_drop') { PNS.drop = !PNS.drop; if (PNS.drop) PNS.dl = { fresh: 1 }; }
  else if (/^pn_sec/.test(id)) { const q = PNS.doc?.secs[k]; if (q) { PNS.s = q.y - 4; pnScroll(); } return true; }
  else if (/^pn_card/.test(id)) { const q = PNS.doc?.cards[k]; if (q) { PNS.s = q.y - 10; pnScroll(); } return true; }
  else if (/^pn_col/.test(id)) PNS.col = k ? 'eff' : 'dir';
  else if (/^pn_sz/.test(id)) { const l = k ? 's720' : 'full'; if (l !== PNS.lay) { PNS.lay = l; PNS.drop = false; PNS.ls = null; } }
  else if (id === 'pn_back') { go('lobby'); return true; }
  else if (id === 'pn_web') return true;
  else return false;
  render(); return true;
}
// Words of the address: s720 (the small window), v<version> (v3822), drop (the version dropdown open), better (chips coloured by
// what the change does), card<n> / sec<n> / y<px> (scrolled to the n-th card, section, or a height).
function pnHash(r) {
  if (r.includes('s720')) PNS.lay = 's720';
  const v = r.find(q => /^v\d{3,5}$/.test(q)); if (v) { const i = PN_LIST.findIndex(p => p[0] === +v.slice(1)); if (i >= 0) PNS.v = i; }
  if (r.includes('drop')) { PNS.drop = true; PNS.dl = { fresh: 1 }; } if (r.includes('better')) PNS.col = 'eff';
  const c = r.find(q => /^card\d+$/.test(q)), sc = r.find(q => /^sec\d+$/.test(q)), y = r.find(q => /^y\d+$/.test(q));
  PNS.jump = c ? ['cards', +c.slice(4)] : sc ? ['secs', +sc.slice(3)] : y ? ['y', +y.slice(1)] : null;
}
svg.addEventListener('pointerdown', e => { if (V.scr !== 'patchnotes' || !e.target.closest?.('[data-pnsb]')) return; PNS.sb = true; pnSbTo(e); });
addEventListener('pointermove', e => { if (PNS.sb) pnSbTo(e); });
addEventListener('pointerup', () => { PNS.sb = false; });
function pnSbTo(e) { const D = PNS.doc; if (!D || !D.max) return; const [, b0, bh] = D.sb, th = D.th || 40; PNS.s = (pt(e)[1] - b0 - th / 2) / (bh - th) * D.max; pnScroll(); }
// The measures wait for the page's font; draw again once it is there.
document.fonts?.load('500 16px "Exo 2"').then(() => { PNS.parsed = {}; if (V.scr === 'patchnotes') render(); });
