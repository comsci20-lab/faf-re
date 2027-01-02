// ---- The states a screen can be opened in, besides the one it starts with: [the words of its address, what it is called]. ----
// The book offers them above a screen and keeps the chosen one in its address. check.js draws each and wants it to differ
// from the screen's start.
const SCREEN_STATES = {
  launcher: [['list', 'Games as a list'], ['filters', 'Filters open'], ['sort', 'Sorting open'], ['hov2', 'A game under the pointer'], ['host', 'Hosting a game'], ['hosted', 'In a room of your own'], ['watch', 'The battle alone'],
    ['mm', 'Matchmaking'], ['tr', 'Training'], ['lan', 'LAN'], ['chat', 'Chat'], ['lb', 'Leaderboards'], ['rp', 'Replays'], ['vault', 'Vault: maps'], ['vault/vt1', 'Vault: mods'], ['units', 'Units'], ['set', 'Settings'],
    ['acct', 'Account menu'], ['bell', 'Notifications'], ['srv', 'Server menu'], ['paused', 'Away from FAF’s lobby'], ['modern', 'The modern look'], ['modern/list', 'The modern look, as a list']],
  lobby: [['guest', 'As a guest'], ['guest/rdy', 'As a guest who is ready'], ['observer', 'As an observer'], ['empty', 'Alone in a new room'], ['menu3', 'A player’s menu open'], ['pick0', 'Choosing a colour'], ['swap1', 'Swapping two players'], ['hot3', 'A player under the pointer'],
    ['tipr2', 'A rating explained'], ['legend', 'What the name colours mean'], ['steam', 'Inviting Steam friends'], ['surv', 'A survival game']],
  room: [['opt', 'Game options'], ['mod', 'Mods'], ['pre', 'Presets']],
  skirmish: [['surv', 'A survival game']],
  patchnotes: [['better', 'Coloured by what a change does'], ['card4', 'Further down']],
  rejoin: [['p2p', 'A game between players'], ['back1', 'Coming back: 1 of 3'], ['back2', 'Coming back: 2 of 3'], ['back3', 'Coming back: 3 of 3'], ['late', 'Almost too late'], ['out', 'Too late'], ['cant', 'It can’t be rejoined']],
  fafreturn: [['ffkept', 'Put off for later']],
  hud: [['perf', 'The FPS graph open']],
  transmission: [['big', 'The large picture']],
  netgraph: [['cs', 'On a game server'], ['steam', 'Over Steam'], ['l0', 'Level 0'], ['l1', 'Level 1'], ['l3', 'Level 3'], ['stall', 'A player who lags']],
  options: [['tab1', 'Interface'], ['tab2', 'Video'], ['tab3', 'Sound']],
  confirm: [['b1', 'One button'], ['b3', 'Three buttons']],
  desync: [['inreplay', 'In a replay']],
  survhud: [['wave', 'A wave is here'], ['closing', 'The last seconds before a wave']],
  end: [['page0', 'Standard'], ['page1', 'Chart'], ['page3', 'Dual'], ['dd', 'Choosing a statistic']],
  replay: [['exp', 'The events view open'], ['exp/graph', 'The events view with the graph'], ['nospoil', 'Without what is to come'], ['scan', 'All of it read ahead']],
};
