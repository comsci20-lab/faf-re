// The design's order buttons without the caps of their hotkeys, for render.html and extract.html, which load this after
// the design. The design shows each button with a key of its own. The pages leave out its letter, as all text, and the
// empty cap stayed in the button's picture. The game draws the cap with the player's key where there is one
// (data/scfa/lua/keymap/hotkeylabelsUI.lua).
const designOrders = orders;
orders = () => {
  const designKey = key;
  key = () => '';
  try {
    return designOrders();
  } finally {
    key = designKey;
  }
};
