// Draws every screen and every part of the design for each faction, without a browser, and says what came out wrong.
//   node tools/interface-book/check.js
// It finds what breaks a picture: a script that stops, a value that is missing (undefined, NaN), markup that doesn't close,
// a name that nothing defines, a screen of the list that can't be opened, a state that changes nothing. And it finds a
// screen that is called in the game without the file that draws it there, and a page of the game that the map leaves out.
// It presses the buttons, too: none may stop a script or leave a broken picture. How a picture looks, and whether words fit, needs
// a browser: the Checks page of the book measures that.
const fs = require('node:fs'), path = require('node:path'), vm = require('node:vm');
const here = name => path.join(__dirname, name);

// ---- As much of a browser as the design asks for while it loads and draws ----
function element() {
  const known = { style: {}, dataset: {}, classList: { add() {}, remove() {}, contains: () => false }, children: [], innerHTML: '', textContent: '' };
  return new Proxy(known, {
    get(target, name) {
      if (name in target) return target[name];
      if (name === 'getContext') return () => ({ font: '', measureText(text) { return { width: String(text).length * (parseFloat(/([\d.]+)px/.exec(this.font)?.[1]) || 14) * .54 }; } });
      if (name === 'getBoundingClientRect') return () => ({ left: 0, top: 0, width: 1920, height: 1080 });
      if (name === 'querySelectorAll') return () => [];
      if (name === 'querySelector' || name === 'closest') return () => null;
      return typeof name === 'symbol' ? undefined : () => undefined;
    },
    set(target, name, value) { target[name] = value; return true; },
  });
}
const faults = [], fault = (where, what) => faults.push(`${where}: ${what}`);

// A page of its own, with the scripts of stage.html loaded as its address says.
const files = [...fs.readFileSync(here('stage.html'), 'utf8').matchAll(/<script src="([^"]+)"/g)].map(([, name]) => new vm.Script(fs.readFileSync(here(name), 'utf8'), { filename: name }));
function load(hash = '') {
  const elements = { '#stage': element(), '#press': element(), '#dlg': element() }, heard = [], later = [];
  const document = Object.assign(Object.create(null), {
    querySelector: s => elements[s] || null, querySelectorAll: () => [], getElementById: () => null, createElement: () => element(), addEventListener() {},
    head: element(), body: element(), hidden: true, fonts: { ready: new Promise(() => {}), load: () => new Promise(() => {}) },
  });
  const world = {
    document, console, location: { hash, origin: '' }, navigator: {}, performance, innerWidth: 1920, innerHeight: 1080,
    addEventListener(kind, listener) { if (kind === 'pointerup') heard.push(listener); }, setInterval() {}, setTimeout(run) { later.push(run); }, clearTimeout() {}, clearInterval() {}, requestAnimationFrame() {}, matchMedia: () => ({ matches: true, addEventListener() {} }),
  };
  world.window = world; world.parent = world; world.globalThis = world;
  vm.createContext(world);
  for (const file of files) file.runInContext(world);
  later.length = 0;
  const ask = (where, code) => { try { return vm.runInContext(code, world); } catch (error) { fault(where, String(error.stack).split('\n').slice(0, 3).join(' ')); } };
  // A button pressed and let go, and what it does a moment later. `data` is what its markup has in data-...
  const press = (where, data) => {
    const button = Object.assign(element(), { dataset: data });
    world.pressed = { closest: s => s === '.b' ? button : null };
    ask(where, `drag = { k: 'pan', t: pressed }`);
    for (const run of heard) { try { run({ clientX: 900, clientY: 500, target: world.pressed }); } catch (error) { fault(where, String(error.stack).split('\n').slice(0, 3).join(' ')); } }
    for (const run of later.splice(0)) { try { run(); } catch (error) { fault(where, `a moment later: ${String(error.stack).split('\n').slice(0, 3).join(' ')}`); } }
    later.length = 0;
    if (elements['#dlg'].innerHTML) { elements['#dlg'].innerHTML = ''; ask(where, 'render()'); } // a window drew only itself again
  };
  return { stage: elements['#stage'], ask, press };
}

// Markup that closes what it opens, and refers only to names it defines.
function look(where, svg) {
  for (const [, word] of svg.matchAll(/\b(undefined|NaN|\[object Object\])\b/g)) { const at = svg.indexOf(word); fault(where, `"${word}" in ${svg.slice(Math.max(0, at - 70), at + 30)}`); break; }
  const open = [];
  for (const [, closing, tag, , alone] of svg.matchAll(/<(\/?)([a-zA-Z]+)((?:"[^"]*"|'[^']*'|[^'">])*?)(\/?)>/g)) {
    if (closing) { const last = open.pop(); if (last !== tag) { fault(where, `</${tag}> closes <${last}>`); break; } } else if (!alone) open.push(tag);
  }
  if (open.length) fault(where, `<${open.at(-1)}> is never closed`);
  const names = new Set([...svg.matchAll(/\bid="([^"]+)"/g)].map(m => m[1]));
  for (const name of new Set([...svg.matchAll(/url\(#([^)]+)\)/g)].map(m => m[1]))) if (!names.has(name)) fault(where, `nothing is called #${name}`);
}

let first;
try { first = load(); } catch (error) { console.error(`A script stops while it loads: ${error.stack}`); process.exit(1); }
const { ask, stage } = first;
const factions = ask('kit', 'Object.keys(F)'), screens = ask('the list of screens', 'Stage.screens()') || [], parts = ask('the library', 'Stage.parts()') || [];
let drawn = 0, states = 0, clicks = 0;
// Every screen as it opens, and in each of its states, which has to show something else.
for (const { screens: items } of screens) for (const { id, states: more, state, file } of items) {
  if ((state === 1) !== !!file) fault(`screen ${id}`, file ? `the map doesn't call it in the game, and in-game.js has ${file}` : 'the map calls it in the game, and in-game.js has no file for it');
  let plain = '';
  for (const [words] of [[''], ...more]) {
    const name = `screen ${id}${words && `, ${words}`}`; states += words ? 1 : 0;
    let page; try { page = load(`#${id}/uef${words && `/${words}`}`); } catch (error) { fault(name, `it stops while it loads: ${String(error.stack).split('\n').slice(0, 3).join(' ')}`); continue; }
    for (const faction of factions) {
      const where = `${name}, ${faction}`;
      page.stage.innerHTML = ''; page.ask(where, `Stage.show('${id}', '${faction}', '${words}')`); drawn++;
      const svg = page.stage.innerHTML;
      svg.length < 3000 ? fault(where, 'nothing was drawn') : look(where, svg);
      if (faction !== factions[0]) continue;
      const still = svg.replace(/\d+(\.\d+)?/g, '0'); // without the numbers, as some of them are the time
      if (!words) plain = still; else if (still === plain) fault(where, 'it looks as the screen does without this state');
    }
    // Each button of it, one after the other as a person would; of a numbered row the first and the last.
    const buttons = () => new Map([...page.stage.innerHTML.matchAll(/<g class="b[ "][^>]*>/g)].map(([tag]) => Object.fromEntries([...tag.matchAll(/data-(\w+)="([^"]*)"/g)].map(([, k, v]) => [k, v]))).filter(data => data.id).map(data => [JSON.stringify(data), data]));
    const open = () => page.ask(name, `Stage.show('${id}', 'uef', '${words}')`), kind = key => key.replace(/\d+/g, '#');
    open(); const all = [...buttons()], rows = new Map();
    for (const [key] of all) rows.set(kind(key), [rows.get(kind(key))?.[0] ?? key, key]);
    for (const [key, data] of all) {
      if (!rows.get(kind(key)).includes(key)) continue;
      if (!buttons().has(key)) { open(); if (!buttons().has(key)) continue; }
      const where = `${name}, a click on ${data.id}`; page.press(where, data); clicks++;
      const svg = page.stage.innerHTML; svg.length < 3000 ? fault(where, 'nothing was drawn') : look(where, svg);
    }
  }
}
for (const faction of factions) {
  // The launcher's pages in its two looks, and the screens that have layouts of their own for other displays.
  const more = ['custom', 'mm', 'chat', 'lb', 'rp', 'vault', 'set', 'tr', 'camp', 'lan', 'units'].flatMap(p => ['modern', 'metal'].map(look => [`launcher page ${p}, ${look}`, `LN.look = '${look}'; LN.page = '${p}'; go('launcher')`]));
  for (const size of ['1280, 720, 0', '1366, 768, 0', '1280, 800, 1', '1067, 480, 1', '1920, 1080, 0']) for (const id of ['lobby', 'skirmish', 'patchnotes']) more.push([`screen ${id} on ${size}`, `Stage.show('${id}', '${faction}'); Stage.display(${size})`]);
  for (const [name, code] of more) {
    const where = `${name}, ${faction}`;
    stage.innerHTML = '';
    ask(where, `V.fac = '${faction}'; ${code}`); drawn++;
    const svg = stage.innerHTML;
    svg.length < 3000 ? fault(where, 'nothing was drawn') : look(where, svg);
  }
  for (const part of parts) {
    // as it comes, then once with each choice of each switch
    const sets = [{}, ...(part.props || []).flatMap(p => p.of ? p.of.map(v => ({ [p.id]: v })) : p.to ? [{ [p.id]: p.to[0] }, { [p.id]: p.to[1] }] : typeof p.is === 'boolean' ? [{ [p.id]: !p.is }] : [{ [p.id]: '' }])];
    for (const given of sets) {
      const where = `part ${part.id} ${JSON.stringify(given)}, ${faction}`;
      const made = ask(where, `(() => { const box = boxOf; boxOf = () => [0, 0, 100, 100]; try { return Stage.part('${part.id}', ${JSON.stringify(given)}, '${faction}'); } finally { boxOf = box; } })()`);
      drawn++; if (made) made.svg.length < 300 ? fault(where, 'nothing was drawn') : look(where, made.svg);
    }
  }
}
// A link can carry a part's words: they have to stay words.
for (const part of parts) for (const p of part.props || []) {
  const where = `part ${part.id}, ${p.id} from a link`, made = ask(where, `(() => { const box = boxOf; boxOf = () => [0, 0, 100, 100]; try { return Stage.part('${part.id}', { ${p.id}: '<img src=x onerror=y>"\\'' }, 'uef'); } finally { boxOf = box; } })()`);
  if (made && /<img|onerror=y>/.test(made.svg)) fault(where, 'it goes into the page as markup');
  if (made) look(where, made.svg);
}
ask('the foundations', 'designValues()');
// The other way round: what the game has is drawn here, or is on the list of what isn't.
const game = path.join(__dirname, '../../data/scfa/modules/lua/ui'), listed = new Set(ask('in-game.js', '[...Object.values(IN_GAME), ...DRAWN_WITH, ...NOT_DRAWN.map(m => m.file)]'));
for (const [folder, name] of [['launcher', /(page|window)\.lua$/], ['game', /glass\.lua$/]]) for (const file of fs.readdirSync(path.join(game, folder)).filter(f => name.test(f) && f !== 'menuwindow.lua')) {
  if (!listed.has(`data/scfa/modules/lua/ui/${folder}/${file}`)) fault('the screen map', `the game has ${folder}/${file}, and design/in-game.js doesn't say whether it is drawn here`);
}
for (const file of listed) if (!fs.existsSync(path.join(__dirname, '../..', file))) fault('the screen map', `in-game.js names ${file}, which isn't there`);
// The factions' colours are written in the game as well: both have to say the same.
const palettes = fs.readFileSync(path.join(game, 'remaster/vector.lua'), 'utf8').split('local Palettes = {')[1]?.split('\n}')[0] || '', colours = ask('kit.js', 'F');
for (const faction of Object.keys(colours)) {
  const inGame = [...(palettes.match(new RegExp(`${faction} = \\{([^}]*)\\}`))?.[1] || '').matchAll(/(\w+) = '(\w{6})'/g)];
  if (!inGame.length) fault('the colours', `remaster/vector.lua of the game has no palette for ${faction} where it was`);
  for (const [, name, value] of inGame) if (colours[faction][name] !== `#${value}`) fault('the colours', `${faction} ${name} is ${colours[faction][name]} in design/kit.js and #${value} in the game's remaster/vector.lua`);
}
const ids = parts.map(p => p.id); ids.filter((id, i) => ids.indexOf(id) !== i).forEach(id => fault('the library', `two parts are called ${id}`));
for (const line of faults.slice(0, 40)) console.error(line);
if (faults.length > 40) console.error(`... and ${faults.length - 40} more`);
console.log(`${drawn} pictures of ${screens.reduce((sum, g) => sum + g.screens.length, 0)} screens, ${states} states of them and ${parts.length} parts, ${clicks} clicks, ${faults.length} faults`);
process.exit(faults.length ? 1 : 0);
