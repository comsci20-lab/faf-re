// ---- The walk-through: from the launcher into a game and back, by the interface's own buttons. ----
// FL.game: what is played (null in the front end). FL.from: the screen a window lies over and goes back to. FL.ask: the
// question of the confirm dialog with what each answer does. Every screen stays reachable by itself as before.
const FL = { game: null, from: 'hud', ask: null, home: 'launcher', tx: false, timer: 0 };
const BASE = { hud: () => hud() + flowHud(), launcher: () => launcher(), lobby: () => lobby(), skirmish: () => skirmish(), briefing: () => briefing() };
const under = () => over0((BASE[FL.from] ?? BASE.hud)());
// what the battle shows on top of its panels, by what is played
const flowHud = () => (FL.game === 'tutorial' ? tutorCard() : '') + (FL.game === 'mission' && FL.tx && V.scr === 'hud' ? txSmall() : '');
const FRONT = ['launcher', 'lobby', 'skirmish', 'briefing', 'survset'];
// the open window plays its closing effect, then the next screen comes
function leave(then) { const g = $('#dlg'); if (!g || calm) return then(); g.classList.remove('draw'); g.classList.add('shut'); g.style.pointerEvents = 'none'; setTimeout(then, 150); }
const over = s => { if (BASE[V.scr]) FL.from = V.scr; go(s); };            // a window over the screen now shown
const back = () => leave(() => { FL.ask = null; go(FL.from); });          // and off it again
const swap = s => leave(() => go(s));                                     // one window gives way to another
function ask(title, text, b, act) { FL.ask = { title, text, b, act }; over('confirm'); }
function play(kind) { // the loading screen, then the battle
  FL.game = kind; FL.from = 'hud'; FL.ask = null; clearTimeout(FL.timer); go('loading');
  FL.timer = setTimeout(startGame, calm ? 300 : 2600);
}
function startGame() { clearTimeout(FL.timer); if (V.scr !== 'loading') return; FL.tx = FL.game === 'mission'; go(FL.game === 'replay' ? 'replay' : 'hud'); if (FL.tx) setTimeout(() => { FL.tx = false; if (V.scr === 'hud') render(); }, 9000); }
function endGame() { FL.home = FL.game === 'skirmish' ? 'skirmish' : 'launcher'; if (FL.game === 'mission') LN.page = 'camp'; FL.from = 'hud'; go('end'); }
function toFront(s) { FL.game = null; FL.ask = null; FL.tx = false; LN.lobby = null; go(s ?? 'launcher'); }

// ---- The room stays open while the launcher is browsed. LN.lobby is the room the player is in (host or guest): the header
// shows it, Esc and Return go back to it, and what would start another game first says so, as the engine does. ----
const LBP0 = LBP.map(p => p && [...p]);
function enterRoom(host, o = {}) {
  LBP0.forEach((p, i) => { LBP[i] = o.empty && i ? null : p && [...p]; }); LB.host = host; LB.me = 0; LB.hostName = host ? 'Draiget' : 'Kazbek_77'; LB.menu = LB.pick = LB.swap = null;
  LB.ready.clear(); if (!o.empty) [2, 4, 5, 6].forEach(i => LB.ready.add(i));
  LN.lobby = { t: o.t ?? LBTITLE, m: o.m ?? 'scmp_009', kind: o.kind ?? 0, seats: LNPLY[o.m ?? 'scmp_009'], host, joined: [], ready: 0, q: LNPL.map((p, i) => i).filter(i => i !== ME && !LBP.some(q => q?.[0] === LNPL[i][0])).slice(0, 7) };
  LN.menu = null; LN.toast = null; syncRoom();
}
function syncRoom() { const lb = LN.lobby; if (!lb) return; lb.joined = LBP.filter(Boolean); lb.ready = [...LB.ready].filter(i => LBP[i] && LBP[i][0] !== LB.hostName).length; }
function leaveRoom() { ask(LN.lobby.host ? 'Close the Lobby' : 'Leave the Lobby', LN.lobby.host ? 'Everyone in your room will be disconnected.' : 'Only you leave. The host and the others stay.', [LN.lobby.host ? 'Close it' : 'Leave', 'Stay'], [() => toFront(), back]); }
const inRoom = () => { ask('In a Lobby', 'Leave the lobby before you start another game.', ['Back to the lobby', 'OK'], [() => go('lobby'), back]); return true; };
// what would end the room: other games, and everything that starts one
const ENDS = /^(ln_tab_sk|ln_tr_(tut|sk)|ln_lan(join|addr|host)|ln_watch2|ln_hcreate|ln_mdgo|cm_(start|brief|host|film|r\d+))$/;

// Clicks; true when handled. It runs before the screens' own handlers.
function flowClick(id) {
  if (svClick(id)) return true;
  const k = +id.replace(/\D/g, ''), s = V.scr;
  // the room under the launcher
  if (LN.lobby && s !== 'lobby') {
    if (ENDS.test(id) || (id === 'ln_vhost' && !LN.lobby.host)) return inRoom();
    if (id === 'ln_join' || id === 'ln_b_join' || id === 'cm_join') { ask('Switch Games', LN.lobby.host ? 'Close your lobby and join this game? Everyone in your room will be disconnected.' : 'Leave this lobby and join the other game?', [LN.lobby.host ? 'Close and join' : 'Leave and join', 'Stay'], [() => { enterRoom(false); go('lobby'); }, back]); return true; }
    if (id === 'ln_lclose') { leaveRoom(); return true; }
    if (/^ln_(way\d|srv_)/.test(id) || id === 'ln_a_swap' || id === 'ln_a_logout') { LN.menu = null; ask('In a Lobby', 'Leave the lobby before starting another session or changing accounts.', ['Back to the lobby', 'OK'], [() => go('lobby'), back]); return true; }
  }
  if (id === 'lb_ln') { if (!LN.lobby) enterRoom(LB.host); syncRoom(); go('launcher'); return true; }
  // the launcher
  if (id === 'ln_quit') { ask('Quit', 'Leave the game and go back to Windows?', ['Quit to desktop', 'Stay'], [() => toFront(), back]); return true; }
  if (/^cm_/.test(id)) return campClick(id);
  if (id === 'ln_tab_sk') { go('skirmish'); return true; } if (id === 'ln_tab_camp') { LN.page = 'camp'; render(); return true; }
  if (id === 'ln_tab_tr' || id === 'ln_tab_lan') { LN.page = id.slice(7); render(); return true; } if (id === 'ln_nav_units') { LN.page = 'units'; LN.menu = null; render(); return true; }
  if (id === 'ln_tr_tut') { play('tutorial'); W.tut = 0; return true; } if (id === 'ln_tr_sk') { go('skirmish'); return true; }
  if (/^ln_lan\d/.test(id)) { W.lan = k; render(); return true; } if (id === 'ln_lanjoin' || id === 'ln_lanaddr') { enterRoom(false); go('lobby'); return true; } if (id === 'ln_lanhost') { enterRoom(true); go('lobby'); return true; }
  if (/^ln_uf\d/.test(id)) { W.ufac = k; W.usel = UD.u[RSHOW.find(i => UD.u[i][1] === k && /l040/.test(UD.u[i][0]))][0]; SBS.lunit = 0; render(); return true; } if (/^ln_un_/.test(id)) { W.usel = id.slice(6); render(); return true; }
  if (id === 'ln_join' || id === 'ln_b_join') { enterRoom(false); go('lobby'); return true; }
  if (id === 'ln_watch2') { play('replay'); return true; }
  // the game room
  if (id === 'lb_exit') { ask('Leave the Game', (LB.host ? 'You host this game: it closes for everyone in it.' : 'Leave this game room?') + ' Or keep your place and look around in the launcher.', ['Leave', 'Launcher', 'Stay'], [() => toFront(), () => { flowClick('lb_ln'); }, back]); return true; }
  if (id === 'lb_go') { LN.lobby = null; play('mp'); return true; }
  // a guest who is ready: the host starts the game a moment later
  if (id === 'lb_ready' && !LB.host && LB.me >= 0 && !LB.ready.has(LB.me)) { clearTimeout(FL.host); FL.host = setTimeout(() => { if (V.scr !== 'lobby' || LB.host || !LB.ready.has(LB.me)) return; LN.lobby = null; play('mp'); }, 3500); }
  if (/^lb_m\d/.test(id)) { if (k === 3) over('restrict'); else { W.room = ['map', 'opt', 'mod', '', 'pre'][k]; over('room'); } return true; }
  // skirmish, co-op, campaign
  if (id === 'sk_go') { play('skirmish'); return true; } if (id === 'sk_opts') { W.room = 'opt'; over('room'); return true; } if (id === 'sk_back') { go('launcher'); return true; }
  if (id === 'bf_back') { LN.page = 'camp'; go('launcher'); return true; } if (id === 'bf_go' || id === 'bf_sk') { play('mission'); return true; } if (id === 'bf_pp') { W.play = !W.play; render(); return true; } if (id === 'bf_log') { W.log = !W.log; render(); return true; } if (/^bf_d\d/.test(id)) { W.diff = k; render(); return true; } if (/^bf_f\d/.test(id)) { W.fac = k; V.fac = ['uef', 'aeon', 'cybran'][k]; render(); return true; }
  if (id === 'w_ld') { startGame(); return true; }
  // the battle: the top menu, chat, the mission's list, the tutorial
  if (id === 'tab_menu') { over('menu'); return true; } if (id === 'tab_hands') { if (s === 'diplomacy') back(); else over('diplomacy'); return true; } if (id === 'tab_pause') { go(s === 'pause' ? 'hud' : 'pause'); return true; }
  if (id === 'ch_cfg') { FL.from = 'hud'; swap('chatset'); return true; }
  if (id === 'tx_log' || id === 'ob_log' || /^ob_g\d/.test(id)) { W.objTab = id === 'tx_log' ? 1 : 0; if (/^ob_g/.test(id)) W.obj = k; FL.from = 'hud'; go('objectives'); return true; }
  if (id === 'tu_next') { toFront(); return true; }
  if (id === 'nt_score') { endGame(); return true; } if (/^md_/.test(id)) { endGame(); return true; }
  // the game menu
  if (/^gm\d$/.test(id) || id === 'gmc') {
    if (id === 'gmc') { back(); return true; }
    if (k === 0) swap('save'); else if (k === 1) swap('load'); else if (k === 2) swap('options'); else if (k === 3) swap('keys'); else if (k === 4) swap('notify'); else if (k === 5) { W.room = 'opt'; swap('room'); }
    else if (k === 6) { ask('Restart Game', 'Start this game again from the beginning?', ['Restart', 'Keep playing'], [() => play(FL.game ?? 'skirmish'), back]); }
    else if (k === 7) { ask('End Game', 'Are you sure you\u2019d like to quit?', ['Quit', 'Save first', 'Keep playing'], [endGame, () => swap('save'), back]); }
    else if (k === 8) { ask('Exit to Windows', 'Leave the game and go back to Windows?', ['Quit to desktop', 'Keep playing'], [() => toFront(), back]); }
    return true;
  }
  if (/^qd_b\d/.test(id) && FL.ask) { const f = FL.ask.act[k]; if (f === back) back(); else leave(f); return true; }
  if (/^ob[123]$/.test(id)) { if (id !== 'ob3') back(); return true; }
  if (id === 'ds_ok' || id === 'ch_x' || id === 'nc_close' || id === 'in_ok' || id === 'in_cancel' || id === 'hb_close' || id === 'cn_quit') { FL.from = 'hud'; if (id === 'cn_quit') toFront(); else back(); return true; }
  if (id === 'es_exit') { toFront(FL.home); return true; }
  // the new windows
  if (/^w_/.test(id)) return winClick(id, k);
  return false;
}
function winClick(id, k) {
  if (id === 'w_x' || id === 'w_x2' || id === 'w_ok' || id === 'w_go') { back(); return true; }
  if (V.scr === 'restrict' && restrictClick(id, { shiftKey: W.shift })) { render(); return true; }
  if (/^w_f\d/.test(id)) { W.files = k; W.name = SAVES[k][0]; } else if (id === 'w_mine') W.mine = !W.mine;
  else if (id === 'w_save') { const at0 = SAVES.findIndex(f => f[0] === W.name); if (at0 >= 0) { ask2('Save Game', `\u201c${W.name}\u201d is there already. Replace it?`, ['Replace', 'Cancel'], [back, () => swap('save')]); return true; } SAVES.unshift([W.name, 'scmp_009', 'Seton\u2019s Clutch', '2026-12-24 18:30', 'Draiget']); W.files = 0; back(); return true; }
  else if (id === 'w_load') { leave(() => play(/^Mission/.test(SAVES[W.files]?.[2] ?? '') ? 'mission' : 'skirmish')); return true; }
  else if (id === 'w_del') { if (!SAVES[W.files]) return true; const here = V.scr; ask2('Delete', `Move \u201c${SAVES[W.files][0]}\u201d to the recycle bin?`, ['Delete', 'Keep it'], [() => { SAVES.splice(W.files, 1); W.files = 0; go(here); }, () => swap(here)]); return true; }
  else if (/^w_cc/.test(id)) { const [i, j] = id.slice(4).split('_').map(Number); W.chat.col[Object.keys(W.chat.col)[i]] = j; } else if (/^w_cs/.test(id)) W.chat.sw[k] = !W.chat.sw[k]; else if (/^w_cm/.test(id)) W.chat.mute.has(k) ? W.chat.mute.delete(k) : W.chat.mute.add(k);
  else if (/^w_cb/.test(id)) { if (k === 1) W.chat = CHC0(); else if (k >= 2) { back(); return true; } }
  else if (/^w_ot/.test(id)) W.objTab = k; else if (/^w_o\d/.test(id)) W.obj = k;
  else if (/^w_nc_/.test(id)) W.nt[id.slice(5)] = !W.nt[id.slice(5)]; else if (/^w_nt_/.test(id)) tgSet(W.ntOff, id.slice(5)); else if (id === 'w_nr') W.ntOff.clear();
  else if (id === 'w_kh') { swap('hotbuild'); return true; } else if (V.scr === 'keys' && /^w_k/.test(id)) { if (!keysClick(id, { again: KB.last === id })) return false; KB.last = id; }
  else if (/^w_op_/.test(id)) { const [i, q] = id.slice(5).split('_').map(Number), o = LBOPT[i], L = OPTV[i] ?? [o[1]]; o[1] = L[(L.indexOf(String(o[1])) + q + L.length * 2) % L.length]; o[2] = 1; if (o[0] === 'Crash Protection' && o[1] === 'On') { const old = LBP.filter(p => p && LBNOCP.has(p[0])).map(p => p[0]); if (old.length) lbSay(`Crash Protection is off in this game. These players’ games can’t run it: ${old.join(', ')}.`); } }
  else if (/^w_rt_/.test(id)) W.room = id.slice(5); else if (/^w_mp/.test(id)) W.rmap = k; else if (id === 'w_none') return true; else if (/^w_md/.test(id)) tgSet(W.mods, k); else if (/^w_pr/.test(id)) W.pre = k;
  else if (/^w_fp/.test(id)) { W.fac = k; V.fac = ['uef', 'aeon', 'cybran'][k]; } else if (id === 'w_fgo') { back(); return true; }
  render(); return true;
}
const tgSet = (set, v) => set.has(v) ? set.delete(v) : set.add(v);
function ask2(title, text, b, act) { FL.ask = { title, text, b, act }; swap('confirm'); } // a question over the same base
function dragSlider(e, el) { const [x, w, a, b] = el.dataset.r.split(',').map(Number), v = Math.round(a + Math.min(1, Math.max(0, (pt(e)[0] - x) / w)) * (b - a)), key = el.dataset.wsl; if (W.chat[key] !== v) { W.chat[key] = v; render(); } }
// Esc closes what is open, or opens the game menu in a battle; Enter opens the chat; F10 the menu.
function flowKey(e) {
  if (e.target.closest?.('button,select')) return false; if (V.scr === 'keys' && keysKey(e)) return true; const s = V.scr, game = s === 'hud' || s === 'pause';
  if (e.key === 'Escape') { if (s === 'launcher') { if (!LN.lobby || LN.menu || LN.fopen || LN.hostOpen || LN.cl != null) return false; go('lobby'); return true; } if (FL.ask && s === 'confirm') { const a = FL.ask.act; const f = a[a.length - 1]; f === back ? back() : f(); } else if (game) over('menu'); else if (s === 'loading') startGame(); else if (s === 'lobby') flowClick('lb_exit'); else if (s === 'skirmish') go('launcher'); else if (s === 'briefing') flowClick('bf_back'); else if (s === 'end') flowClick('es_exit'); else if (s === 'replay') over('menu'); else back(); return true; }
  if (e.key === 'Enter' && s === 'hud') { over('chat'); return true; } if (e.key === 'F10' && (game || s === 'replay')) { over('menu'); return true; }
  return false;
}
// ---- The list of screens: everything the design has, and whether the game has it already. ----
const LISTG = [
  ['Before a game', [['launcher', 'Launcher', 1], ['lobby', 'Game room', 1], ['room', 'Map, options, mods, presets', 1], ['restrict', 'Unit restrictions', 1], ['skirmish', 'Skirmish: the game room, alone', 1], ['camp', 'Campaign, alone and with others', 1], ['briefing', 'Briefing', 1], ['loading', 'Loading', 1], ['patchnotes', 'Patch notes', 1]]],
  ['Battle', [['hud', 'Battle panels', 1], ['score', 'Scoreboard and FPS', 1], ['objhud', 'Mission objectives', 1], ['tutor', 'Tutorial highlight and mission question', 1], ['tips', 'Tooltips', 1], ['vet', 'Veterancy', 1], ['pings', 'Pings', 1], ['modes', 'Mode strip', 1], ['priority', 'Target priority', 1], ['notices', 'Notices', 1], ['pause', 'Paused', 1], ['transmission', 'Transmission', 1], ['netgraph', 'Net graph (now the performance panel\u2019s Network tab)', 1]]],
  ['Windows in a game', [['menu', 'Game menu', 1], ['save', 'Save game', 1], ['load', 'Load game', 1], ['options', 'Options', 1], ['keys', 'Key bindings', 1], ['hotbuild', 'Hotbuild', 1], ['notify', 'Notify management', 1], ['chat', 'Chat', 1], ['chatset', 'Chat settings', 1], ['diplomacy', 'Diplomacy', 1], ['votes', 'Votes', 1], ['network', 'Network', 1], ['rename', 'Input dialog', 1], ['confirm', 'Question', 1], ['objectives', 'Mission log', 1], ['faction', 'Faction choice', 1], ['connection', 'Lost connection', 1], ['desync', 'Desync', 1]]],
  ['Survival', [['survhud', 'Survival battle', 0], ['survend', 'Survival result', 0]]],
  ['After', [['end', 'End of game', 1], ['replay', 'Replay bar', 1], ['effects', 'Show and hide effects', 1]]]];
function jump(k) { FL.ask = null; FL.tx = false; if (k === 'coop' || k === 'campaign' || k === 'camp') { LN.page = 'camp'; k = 'launcher'; } if (FRONT.includes(k)) { FL.game = null; go(k); return; }
  if (k === 'room' || k === 'restrict') { FL.game = null; FL.from = 'lobby'; go(k); return; } if (k === 'loading') { play('skirmish'); return; }
  if (k === 'objhud' || k === 'objectives' || k === 'faction') { FL.game = 'mission'; FL.from = 'hud'; go(k === 'objhud' ? 'hud' : k); return; } if (k === 'tutor') { FL.game = 'tutorial'; W.tut = 0; go('hud'); return; }
  FL.from = 'hud'; FL.game = FL.game ?? 'skirmish'; go(k); }
