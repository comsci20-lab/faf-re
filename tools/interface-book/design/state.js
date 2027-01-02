// ---- What every file here shares: the drawing, and which screen it shows for whom. ----
// First of all files, because the timers of some can tick while a slow connection still loads the others. Until start.js
// names a screen there is none, and those timers leave it alone.
const $ = s => document.querySelector(s), svg = $('#stage');
const V = { scr: '', fac: 'uef', vb: [0, 0, 1920, 1080] };
