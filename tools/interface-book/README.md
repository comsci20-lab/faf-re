# Interface book

The design of the game's own interface, drawn and working in a browser: its screens from the launcher to the end of a game, the parts they are made of, and the colours, signs and movements under them. It is where a screen is tried before it is built in the engine.

```
node tools/interface-book/serve.js
```

Open the address it prints. There is nothing to install: the book is plain scripts, and the same files are on [the documentation's website](https://draiget.github.io/scfa-re/interface-book/). Its font, Exo 2, comes from Google Fonts, so without a connection words have another width, and the Checks page says so.

## What is in it

| Page | What it shows |
|---|---|
| Library | Each part alone: its switches, how it looks under the pointer and pressed, each of its choices, all four factions, and the call that draws it |
| Foundations | The colours of each faction's light, metal and glass, type, signs, and how long each movement takes |
| Screen map | The screens, how far the game has each, and what the game has that isn't drawn here |
| A screen | The screen on one of 18 displays, as it opens or in another of its states (the room as a guest or an observer, the launcher's pages, a window that is open). Its buttons work and lead on to the next screen |
| Checks | Opens every screen and state on the chosen display and measures it: words that are cut, lie over other words, leave the screen or are too small, buttons that are too small or covered |

The address holds everything that is chosen around a part or screen: its switches or state, faction and display. So a link shows someone else the same. What is clicked inside a screen afterwards isn't in the address. When a state is worth a link, give it a line in `design/states.js`.

## Pictures

The game's own pictures and its Zeroes font are not ours to give away, so they are not in this repository. The book draws a simple stand-in for each unit, map and background. To see the real ones, give the server a folder with them:

```
node tools/interface-book/serve.js --art <folder>
```

A picture's file has the name that the design asks for: `u_uel0401.png` for a unit, `mp_scmp_009.png` for a map, `world.webp` and `world_blur.webp` for the battle behind the windows, `font_Zeroes.ttf` for a font. Nothing is copied from the folder.

## How it is made

| Path | What it is |
|---|---|
| `design/` | The design. Each screen and part is a function that returns SVG; `stage.html` loads them in order |
| `design/kit.js`, `design/metal.js` | What everything is drawn from: glass, light, brackets, buttons, signs, the factions' colours |
| `design/parts.js` | The library's list. A new part gets a line here |
| `design/screens-table.js`, `LISTG` in `design/flow.js` | The screens, and the screen map with how far the game has each |
| `design/states.js` | The states that a screen can be opened in |
| `design/in-game.js` | The game's file for each screen that it has, and the game's pages and windows that aren't drawn here |
| `design/art.js` | The stand-ins for pictures |
| `design/data/` | Units, maps and patch notes that the screens show |
| `book/` | The book around it. It knows the design only through `Stage` in `design/stage.js` |
| `check.js` | Draws every screen and part for every faction without a browser, and fails for a missing value, markup that doesn't close, a script that stops, a state that changes nothing, a screen of the game whose file is gone or a faction's colour that isn't the game's |

`stage.html#lobby/aeon` opens one screen alone. Words after the faction set its state, such as `stage.html#lobby/uef/guest` for a player who isn't the host; the comment at the end of each file in `design/` lists its words.

After a change run `node tools/interface-book/check.js`, then look at the Checks page.

## What it doesn't show yet

Only the game room and the patch notes have layouts of their own for small displays and for touch. Every other screen is drawn for 1920 x 1080 and scaled, with empty sides on a display of another shape. In the game, panels stand at the edges of any display. The library shows a part at rest, under the pointer and pressed, and not how it looks with the keyboard's focus or switched off. The screen map ends with the game's pages and windows that the book doesn't draw. The room has eight places, not the sixteen that the game allows. Displays are drawn without a notch, and no zoom shows them at their real size. The game doesn't read its colours and sizes from here: `check.js` only compares the factions' colours with the game's. Players, chat and games in the book are made up; a name that a real player has is there by chance.
