// ---- Where the game draws each screen that it has: the file to open when the design and the game differ. ----
// check.js wants a file here for every screen that the map calls in the game, and that the file is there.
const IN_GAME = (() => {
  const ours = 'data/scfa/modules/lua/ui/', faf = 'data/scfa/lua/ui/'; // our own scripts, and our additions to FAF's
  const of = { launcher: 'launcher/launcher', lobby: 'room/roomview', skirmish: 'room/roomview', room: 'room/roompages', restrict: 'room/restrictglass', camp: 'launcher/campaigns', briefing: 'launcher/briefing',
    loading: 'game/loadingglass', patchnotes: 'launcher/patchnotes', rejoin: 'launcher/returnmatch', rejoinkept: 'launcher/returnmatch',
    hud: 'remaster/chrome', score: 'remaster/fpsmeter', objhud: 'game/objectivepanel', pings: 'remaster/pingart', pause: 'remaster/pingart', modes: 'game/modestrip', priority: 'game/prioglass', notices: 'game/noticeglass', transmission: 'game/transmission',
    menu: 'game/gamemenu', save: 'game/saveglass', load: 'game/saveglass', options: 'game/optionsglass', keys: 'launcher/keyspage', hotbuild: 'game/hotbuildglass', notify: 'game/notifyglass', chatset: 'game/chatsetglass',
    diplomacy: 'game/diplglass', votes: 'game/voteglass', network: 'game/netglass', rename: 'game/inputglass', confirm: 'game/quickglass', objectives: 'game/missionglass', faction: 'game/factionglass', connection: 'game/connglass',
    desync: 'game/desyncglass', end: 'game/endglass', replay: 'game/replay_timeline', effects: 'remaster/opening' };
  const additions = { tutor: 'game/tutorial', tips: 'game/tooltip', vet: 'game/unitview', chat: 'game/chat/ChatInterface' };
  const paths = (list, folder) => Object.entries(list).map(([id, name]) => [id, `${folder}${name}.lua`]);
  return { ...Object.fromEntries([...paths(of, ours), ...paths(additions, faf)]), netgraph: 'src/moho/render/PerformancePanel.cpp' };
})();

// The launcher's pages that the launcher's screen shows as its states, and windows that are drawn with another screen.
const DRAWN_WITH = ['launcher/matchpage', 'launcher/trainingpage', 'launcher/lanpage', 'launcher/chatpage', 'launcher/mapspage', 'launcher/modspage', 'launcher/unitspage', 'launcher/optionspage', 'launcher/presetwindow', 'game/savevote'].map(name => `data/scfa/modules/lua/ui/${name}.lua`);

// What the game has and the book doesn't draw yet: [its name, the game's file]. check.js wants every page and window of the
// launcher (launcher/*page.lua, *window.lua) and every window of a game (game/*glass.lua) in one of these three lists;
// a window whose file is called otherwise is added here by hand.
const NOT_DRAWN = [
  ['Launcher: news', 'launcher/newspage'], ['Launcher: events', 'launcher/eventspage'], ['Launcher: links', 'launcher/linkspage'], ['Launcher: tournaments', 'launcher/tournamentspage'], ['Launcher: contacts', 'launcher/contactspage'],
  ['Launcher: share to phone', 'launcher/phonepage'], ['Launcher: report a bug', 'launcher/bugreport'], ['The Classic look of the launcher and the room', 'launcher/classic'],
  ["Launcher: a player's profile", 'launcher/profile'], ["Launcher: this computer's profiles", 'launcher/profilewindow'], ['Launcher: saved games and replays', 'launcher/savewindow'],
  ['Launcher: report a player', 'launcher/report'], ['Launcher: reviews of a map or mod', 'launcher/reviews'], ['Launcher: upload a map or mod', 'launcher/upload'],
  ['Launcher: a room on the room server', 'launcher/roombox'], ['Launcher: no graphics card in use', 'launcher/softwarerenderer'],
  ['Leaving while a game loads', 'game/leaveload'], ['A left game that takes long to stop', 'game/leaving'], ['The benchmark and its result', 'game/benchmark'],
  ['The preview of a balance change', 'game/unitpreview'], ['Arranging the interface', 'hud/editor'],
  ['The sky of a running game', 'game/skyglass'], ['Taking your seat in a game back', 'game/rejoinglass'], ['The touch controls Griff', 'griff/griffhud'],
].map(([name, file]) => ({ name, file: `data/scfa/modules/lua/ui/${file}.lua` }));
