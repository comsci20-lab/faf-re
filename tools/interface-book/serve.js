// Shows the book on this computer, and can put real pictures in place of the drawn ones.
//   node tools/interface-book/serve.js [--port 8490] [--art <folder>]
// In the folder a picture's name is its file's name: u_uel0401.png, mp_scmp_009.jpg, world.webp. A font is font_<name>.ttf.
// Nothing is copied from there, so the game's own pictures stay out of the repository.
const fs = require('node:fs'), http = require('node:http'), path = require('node:path');
const given = name => { const at = process.argv.indexOf(name); return at > 0 ? process.argv[at + 1] : undefined; };
const port = Number(given('--port') || 8490), art = given('--art') && path.resolve(given('--art'));
const kinds = { html: 'text/html', js: 'text/javascript', css: 'text/css', svg: 'image/svg+xml', png: 'image/png', jpg: 'image/jpeg', jpeg: 'image/jpeg', webp: 'image/webp', ttf: 'font/ttf', woff2: 'font/woff2' };
if (art && !fs.existsSync(art)) { console.error(`There is no folder ${art}`); process.exit(1); }

const pictures = () => Object.fromEntries(fs.readdirSync(art).filter(f => /\.(png|jpe?g|webp|svg)$/i.test(f)).map(f => [f.replace(/\.\w+$/, ''), encodeURIComponent(f)]));
const fonts = () => fs.readdirSync(art).filter(f => /^font_\w+\.(ttf|woff2)$/.test(f)).map(f => `\n@font-face { font-family: ${/^font_(\w+)/.exec(f)[1]}; src: url("../art/${f}"); }`).join('');

http.createServer((request, response) => {
  const send = (kind, body) => { response.writeHead(200, { 'content-type': `${kinds[kind] || 'application/octet-stream'}; charset=utf-8`, 'cache-control': 'no-store' }); response.end(body); };
  const missing = () => { response.writeHead(404); response.end('There is no such page.'); };
  let name;
  try { name = decodeURIComponent(new URL(request.url, 'http://localhost').pathname); } catch { return missing(); }
  if (name.endsWith('/')) name += 'index.html';
  if (art && name === '/art/index.js') return send('js', `const ART_FILES = ${JSON.stringify(pictures())};`);
  // The name is joined to its folder first and has to still be inside it, so `..` leads nowhere.
  const inside = (folder, rest) => { const file = path.join(folder, rest); return file.startsWith(folder + path.sep) && fs.existsSync(file) && fs.statSync(file).isFile() ? file : null; };
  const file = (art && name.startsWith('/art/') && inside(art, name.slice(5))) || inside(__dirname, name);
  if (!file) return missing();
  send(path.extname(file).slice(1).toLowerCase(), name === '/design/fonts.css' && art ? fs.readFileSync(file, 'utf8') + fonts() : fs.readFileSync(file));
}).listen(port, '127.0.0.1', () => console.log(`The interface book: http://127.0.0.1:${port}/`));
