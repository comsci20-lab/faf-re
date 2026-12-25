# Rivers: sloped water, flow and falls

A water body of a map ([WATER_BODIES.md](WATER_BODIES.md)) can be a river: its surface follows a centreline downhill, it has a flow direction, and its falls stop everything that moves on the ground or the water.

Off by default: `sim_FixRivers` (with `sim_FixWaterBodies`). With it off a `River` body is a flat lake at its `Elevation`, or is left out without one. The switch changes the simulation, so every player of a game needs the same setting. A game that records its sim fixes (`Options.ScfaSimFixes`, [PEER_FEATURES.md](PEER_FEATURES.md) `SimFixRecord`) carries the setting into its replay; an older replay doesn't, and needs the same setting to play.

## Map format

In `ScenarioInfo.WaterBodies`:

```lua
{
    River = {
        -- downstream order; Level is the surface at the point, HalfWidth half the channel's width there
        Points = {
            { 200, 100, Level = 48.0, HalfWidth = 6 },
            { 230, 140, Level = 46.5, HalfWidth = 7 },
            { 260, 150, Level = 40.0, HalfWidth = 7, Fall = true, Below = 33.5 }, -- 40.0 above the lip, 33.5 below it
            { 300, 200, Level = 32.0, HalfWidth = 9 },
        },
        Steps = 8,       -- straight pieces per span, 1 to 32
        Margin = 2,      -- units of level field kept beyond the half width, 1 to 16
        FlowScale = 1.0, -- drawing only: multiplies the speed of the flow
    },
    Elevation = 40.0,    -- the flat lake's level while rivers are off
    Deep = 25, Abyss = 15,
}
```

A river that breaks a rule is skipped with a line in the log. The rules:

- 2 to 256 points;
- levels that never rise downstream;
- `HalfWidth` 1 to 64;
- at most 16 falls and none at the ends;
- a `Fall` of at least 0.75;
- levels within 500 of each other;
- a rectangle of at most a quarter of the map and 4M vertices;
- a centreline that is not endless for its width.

## Derivation (`src/moho/sim/WaterRivers.cpp`)

Done once as the map loads, with `+ - * /` and `sqrt` in a fixed order, so every machine and architecture gets the same bytes (the tests hold golden checksums). Nothing of it is saved: a loaded game derives it again from the map.

1. The points become a polyline: an open Catmull-Rom spline, `Steps` pieces per span. A `Fall` breaks it: the span before it ends at `Level`, the span after it starts at `Below`.
2. Every height-field vertex takes the nearest piece whose channel (the half width) holds it, else the nearest whose margin does. Its level is linear along the piece, stored in steps of 1/128.
3. A vertex is water when a channel holds it and the ground is below its level. An earlier body of the list keeps the vertices it has.
4. A cell is a fall when two of its corners are water of this river and their levels differ by 0.75 or more. That is about 0.75 of drop per unit of way along the map's axes and 0.53 on a diagonal, so steep water blocks without a `Fall` point too; the log names such places.

## What it changes in the simulation

- The level of the water at a place (`STIMap::GetWaterElevationAt`, `GetWaterElevationAtVertex`) is the river's there. Everything that asks for it follows.
- Rays meet the sloped surface (`SurfaceIntersection`): the line is followed in half-unit steps up to the ground, then bisected.
- A footprint on a fall has no movement capability (`OccupancyCapsOfFootprintAt`, `OCCUPY_MobileCheck`), and `GetTerrainType` reports a blocking type there, so FAF's navigation mesh agrees. Aircraft are not affected.

## What draws differently

The tessellator and the cartographic colours use the river's range of levels. A river is never the mirror plane of the planar reflection: it reflects the sky.

## Drawing

All of it is render only. Files in `src/moho/terrain/water/`.

- **Surface** (`WaterBodySurfaces`): a river is drawn as its own mesh, 2 x 2 unit blocks whose vertices carry the level of their place. `water2.fx` keeps those heights (`PatchWaterRivers`). Direct3D 9 does not take the patch and shows a river as one flat plane at its highest level.
- **Flow** (`RiverFlow`): one texel per block with the direction and speed (from the slope and the depth) and how white the water is. The water's normal maps scroll along it in two phases, and steep or shallow fast reaches are white. FAF's water and the detailed water (`PatchWaterDetailRivers`) draw it with the same functions. `ren_River`, `ren_RiverFlow` and `ren_RiverFoam` change it in the running game.
- **Banks** (`WaterBanks`, `ren_WaterBanks`): the edge of a lake or a river is where its level meets the ground, per pixel, instead of the outline of the 2 x 2 blocks. Its mesh grows over the pits beside it (up to 8 cells, never over the sea or another body). Only the picture: the simulation's water is not larger. The sea is unchanged.
- **Waterfalls** (`Waterfall`, `WaterfallPlan`, `ren_Waterfalls`): a curtain of streaks along the arc the water falls, splash, mist and spray particles and foam sources, within a budget per frame that the falls in view share.

## Tests

`WaterRiversTests.cpp` (`scfa_water_rivers_tests`), `WaterBodiesMapTests.cpp` (`scfa_water_bodies_map_tests`), `RiverFlowTests.cpp`, `WaterBankTests.cpp` and `WaterfallTests.cpp`. In the game: `tools/scenarios/1p-waterrivers-main.yaml` (on), `1p-waterrivers-off.yaml` (off), `2p-waterrivers-sync.yaml` and `2p-waterrivers-x86-vs-x64.yaml` (two clients), on the map `tools/scenarios/water-rivers/make_map.py` writes.
