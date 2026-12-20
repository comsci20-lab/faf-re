# ui-textures

Draws the engine's own interface textures from the design and packs them into `scfa-ui.nx2`, which the build puts next to the executable and the engine mounts at `/scfa` (`cmake/ScfaUiTextures.cmake`). The Windows executable also carries them inside, in `scfa.nx2` (`cmake/ScfaDataArchive.cmake`), which a release ships alone. Nothing made here is kept in the repository.

What the archive holds:

- `textures/ui/remaster/<faction>/...`: the battle interface for Options > Interface > Remastered UI look, under the names and sizes of the game's own textures, so the layout code places them as it places the originals (`data/scfa/modules/lua/ui/remaster/remaster.lua` looks them up while the option is on).
- `textures/ui/remaster/<faction>/frames/` and `modules/lua/ui/remaster/framespec.lua`: panels drawn at any size (the replay bar's glass, buttons and chips, windows), as fixed corners and stretchable strips that `remaster/frame.lua` lays out.
- `textures/ui/launcher/logo_<size>.dds`: the project's logo (`docs/images/logo.png`) for the launcher.

## Needs

Python 3 with Pillow and NumPy (`python -m pip install pillow numpy`), and Chrome or Chromium (`CHROME` names it when it isn't in a usual place). `python build.py --check` says what is missing. The CMake option `SCFA_UI_TEXTURES` is `AUTO` (make it when these are there), `ON` (stop the configure without them) or `OFF`.

## Files

| File | What |
|---|---|
| `design/` | The approved design: its SVG drawing code (`kit.js` palettes, shared parts and icons, `metal.js` windows and buttons, `screens.js` battle panels, `replay.js` the replay bar, `endscore.js`, `app.js`, `page.html`). Copied from the design's sources; change the design there and copy it again |
| `render.html`, `render.py` | Draw the design's screens in headless Chrome on a transparent page, as layers: every button in one state, faces without icons, icons alone, bars empty or full, or a list of frames |
| `maps/hud.json` | Which game texture covers which rectangle of the battle screen, with its size (and the sizes of skins whose original differs) and the files of its states. Made by `map_from_dump.py` from a control dump of the running game at 1920x1080 and UI scale 1.25, where the design's coordinates and the game's agree |
| `maps/frames.json` | The panels drawn at any size: a design expression of `X, Y, W, H`, a sample size, and how it is cut into fixed and stretched parts |
| `build.py` | Renders the layers per faction, cuts each texture from its rectangle (where rectangles overlap the smaller one owns the pixels), scales it to the game file's size, writes 32-bit DDS (`dds.py`) and packs the archive |

The textures are 32-bit, not DXT5 as most of the game's interface: block compression smeared the thin light tubes the design is made of.

## Running it

```
python tools/ui-textures/build.py                       # every map, into tmp/ui-textures
python tools/ui-textures/build.py frames                # only the frames
python tools/ui-textures/build.py --out DIR --archive scfa-ui.nx2
python tools/ui-textures/map_from_dump.py dump.txt hud_uef hud <game gamedata> <FAF gamedata>
```

A new battle part of the design needs its folder in `map_from_dump.py`'s `FOLDERS`, a fresh dump and the map made again. A part the game draws itself (text, unit pictures, the minimap) is left out of every layer in `render.html` (`NEVER`, `CONTENT`, `HIDE`, `HOLES`).
