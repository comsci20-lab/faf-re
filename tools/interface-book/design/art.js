// ---- The pictures: units, maps and the world behind the interface. ----
// The game's own pictures are not in this repository. Each one that is asked for is drawn here as a simple stand-in, always
// the same for the same name. `serve.js --art <folder>` puts real pictures in their place: a file's name is the picture's.
const Art = (() => {
  // Numbers that look random and are the same for the same name.
  const seeded = name => {
    let h = 2166136261;
    for (const c of name) h = Math.imul(h ^ c.charCodeAt(0), 16777619);
    return () => {
      h = Math.imul(h ^ (h >>> 15), 2246822507) ^ Math.imul(h ^ (h >>> 13), 3266489909);
      return ((h ^= h >>> 16) >>> 0) / 4294967296;
    };
  };
  const picture = (w, h, inner) =>
    `data:image/svg+xml,${encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">${inner}</svg>`)}`;

  // ---- The world: ground, water and light, seen from above ----
  const ground = (id, seed, scale, colours) => `<filter id="${id}" x="0" y="0" width="100%" height="100%">
    <feTurbulence type="fractalNoise" baseFrequency="${scale}" numOctaves="5" seed="${seed}"/>
    <feColorMatrix values="0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  1.6 1.2 0 0 -1"/><feComposite operator="in" in2="SourceGraphic"/>
    <feFlood flood-color="${colours}"/><feComposite operator="in" in2="SourceGraphic" result="c"/></filter>`;
  const noise = (id, seed, scale, matrix) => `<filter id="${id}" x="0" y="0" width="100%" height="100%">
    <feTurbulence type="fractalNoise" baseFrequency="${scale}" numOctaves="5" seed="${seed}"/><feColorMatrix values="${matrix}"/></filter>`;
  const world = blurred => picture(1920, 1080, `<defs>
      ${noise('hills', 4, '.0022 .003', '.25 0 0 0 .1  .3 0 0 0 .13  .14 0 0 0 .05  0 0 0 0 1')}
      ${noise('grain', 9, '.03', '0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  0 .9 0 0 -.34')}
      <linearGradient id="sea" x2="1" y2="1"><stop stop-color="#12323f"/><stop offset="1" stop-color="#0a1c26"/></linearGradient>
      <filter id="soft"><feGaussianBlur stdDeviation="${blurred ? 26 : 0}"/></filter></defs>
    <g ${blurred ? 'filter="url(#soft)"' : ''}><rect width="1920" height="1080" filter="url(#hills)"/><rect width="1920" height="1080" filter="url(#grain)" opacity=".5"/>
    <path d="M-20 760C260 700 420 860 700 830S1120 620 1400 700S1760 900 1960 820V1100H-20Z" fill="url(#sea)" opacity=".92"/>
    <path d="M-20 760C260 700 420 860 700 830S1120 620 1400 700S1760 900 1960 820" fill="none" stroke="#9fb9a6" stroke-width="5" opacity=".3"/></g>
    ${blurred ? '<rect width="1920" height="1080" fill="#020507" opacity=".25"/>' : ''}`);

  // ---- Maps: land in water, in one of a few climates ----
  const climates = [['#1d5573', '#5c6f3a', '#8a8f5c'], ['#1a4a66', '#8a744c', '#b9a070'], ['#3a6d8c', '#b9c6cc', '#e6eef1'], ['#2a1512', '#7a3322', '#b4553a'], ['#173f4c', '#3f5c44', '#6f8a62']];
  const map = name => {
    const r = seeded(name), [sea, land, high] = climates[Math.floor(r() * climates.length)];
    const blob = (x, y, size) => {
      const points = Array.from({ length: 11 }, (_, i) => { const a = i / 11 * Math.PI * 2, d = size * (.62 + r() * .5); return [x + Math.cos(a) * d, y + Math.sin(a) * d]; });
      const middle = (a, b) => `${((a[0] + b[0]) / 2).toFixed(1)} ${((a[1] + b[1]) / 2).toFixed(1)}`;
      return `M${middle(points[10], points[0])}` + points.map((p, i) => `Q${p[0].toFixed(1)} ${p[1].toFixed(1)} ${middle(p, points[(i + 1) % 11])}`).join('') + 'Z';
    };
    let inner = `<rect width="256" height="256" fill="${sea}"/>`;
    for (let i = 0; i < 4; i++) { // the same land on both sides, as most maps have it
      const x = 30 + r() * 196, y = 20 + r() * 100, size = 34 + r() * 44;
      for (const [u, v] of [[x, y], [256 - x, 256 - y]]) {
        inner += `<path d="${blob(u, v, size + 7)}" fill="${high}" opacity=".35"/><path d="${blob(u, v, size)}" fill="${land}"/><path d="${blob(u, v, size * .45)}" fill="${high}" opacity=".55"/>`;
      }
    }
    return picture(256, 256, inner);
  };

  // ---- Units: what moves how, from the third letter of their name ----
  const shapes = {
    l: '<path d="M14 40V28L20 20H34L44 26V40Z"/><path d="M32 23H56V27H32Z"/><path d="M10 42H50L46 50H14Z"/>',
    a: '<path d="M32 8L38 26L58 40V45L38 41L36 52L42 57H22L28 52L26 41L6 45V40L26 26Z"/>',
    s: '<path d="M6 38H58L50 52H14Z"/><path d="M20 26H38V36H20ZM27 14H31V26H27Z"/><path d="M38 29H52V32H38Z"/>',
    b: '<path d="M10 54V30L22 22V54ZM26 54V14H42V54ZM46 54V32H56V54Z"/>',
    upgrade: '<path d="M32 8L53 20V44L32 56L11 44V20Z" fill="none" stroke="currentColor" stroke-width="5"/><path d="M32 20V44M20 32H44" stroke="currentColor" stroke-width="6"/>',
  };
  const unit = name => {
    const id = name.replace(/^(un|u|s|pr)_/, ''), known = /^[uxdb][erasn]?[a-z]?(\w)\d{3,4}/i.exec(id) || /^(?:[a-z]{2})(\w)/i.exec(id);
    const kind = /^(AEON|UEF|CYBRAN|SERAPHIM)_/i.test(id) ? 'upgrade' : { l: 'l', a: 'a', s: 's', b: 'b' }[(id[2] || '').toLowerCase()] || (known ? 'l' : 'upgrade');
    const r = seeded(name), tone = Math.round(190 + r() * 40), turn = kind === 'upgrade' ? 0 : Math.round(r() * 6 - 3);
    return picture(64, 64, `<g transform="rotate(${turn} 32 32)" fill="rgb(${tone - 14},${tone},${tone + 4})" color="rgb(${tone - 14},${tone},${tone + 4})" stroke="#0b1114" stroke-width="1" stroke-linejoin="round">${shapes[kind]}</g>`);
  };
  const strategic = name => picture(32, 32, `<g fill="none" stroke="#dfe8ea" stroke-width="3">${/eng/.test(name) ? '<path d="M16 5L27 16L16 27L5 16Z"/>' : /[bB]\d/.test(name) ? '<path d="M6 6H26V26H6Z"/>' : '<path d="M6 11L16 5L26 11V21L16 27L6 21Z"/>'}<path d="M16 12V20M12 16H20"/></g>`);

  const grounds = { bg_land: ['#3c4a2e', '#1f2a1a'], bg_air: ['#54788c', '#25404f'], bg_sea: ['#1d4a63', '#0d2735'], bg_amph: ['#3a5a4c', '#183038'] };
  // The four factions' marks, as white shapes: a colour is laid over them.
  const marks = {
    uef: '<path d="M32 4L44 16L32 28L20 16ZM16 20L28 32L16 44L4 32ZM48 20L60 32L48 44L36 32ZM32 36L44 48L32 60L20 48Z"/>',
    cybran: '<path fill-rule="evenodd" d="M32 4L62 56H2ZM32 21L17 47H47Z"/><path d="M32 29L40 43H24Z"/>',
    aeon: '<path d="M32 6C36 16 36 24 32 34C28 24 28 16 32 6ZM8 16C22 18 30 28 30 46C18 42 9 32 8 16ZM56 16C42 18 34 28 34 46C46 42 55 32 56 16ZM27 46H37L32 60Z"/>',
    seraphim: '<path d="M32 4C38 12 40 20 38 28L52 14C56 30 50 44 38 50L32 60L26 50C14 44 8 30 12 14L26 28C24 20 26 12 32 4Z"/>',
  };
  const draw = name => {
    if (name === 'world' || name === 'world_blur') return world(name !== 'world');
    if (name.startsWith('w_') && marks[name.slice(2)]) return picture(64, 64, `<g fill="#fff">${marks[name.slice(2)]}</g>`);
    if (grounds[name]) return picture(64, 64, `<defs><linearGradient id="g" x2="0" y2="1"><stop stop-color="${grounds[name][0]}"/><stop offset="1" stop-color="${grounds[name][1]}"/></linearGradient></defs><rect width="64" height="64" fill="url(#g)"/>`);
    if (name.startsWith('mp_') || name === 'lobbymap' || name === 'minimap_raw') return map(name === 'lobbymap' ? 'mp_scmp_009' : name);
    if (name === 'repo_logo') return picture(64, 64, '<path d="M32 4L58 18V46L32 60L6 46V18Z" fill="#14191c" stroke="#eebf3a" stroke-width="3"/><path d="M32 14L46 40H18Z" fill="none" stroke="#8ed3de" stroke-width="4"/>');
    if (name.startsWith('s_')) return strategic(name);
    return unit(name);
  };
  const made = {};
  return name => ART_FILES[name] ? `art/${ART_FILES[name]}` : made[name] ??= draw(name);
})();
// A part asks for IMG.world or IMG['u_' + unit].
const IMG = new Proxy({}, { get: (_, name) => typeof name === 'string' ? Art(name) : undefined, has: () => true });
