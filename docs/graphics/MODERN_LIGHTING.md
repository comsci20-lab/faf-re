# Modern lighting

Options > Video > Modern lighting (`modern_lighting`, console `ren_ModernLighting`). Off by default and in the Original, Balanced and Enhanced presets, on in High. Direct3D 11, 12 and Vulkan.

## What changes

FAF's `mesh.fx` and `terrain.fx` light in display values. The albedo is used as stored (gamma encoded), the sun's colour is multiplied by the map's light multiplier in the same space, and the shadow side is lit by tuned terms (`shadowFill`, `sunAmbient`, a "shadow correction" that dims the environment). The result is written to an 8-bit target, where bright sunlit surfaces clip.

With modern lighting on, units (`PBR()` of mesh.fx, all four factions' high-fidelity shaders) and ground (`CalculateLighting` and `PBR()` of terrain.fx: TTerrain, TTerrainXP, the Terrain2xx/3xx shaders and the decals) light in linear light:

| Term | Classic | Modern |
|---|---|---|
| Albedo | as stored | decoded (power 2.2) |
| Sun | `sunDiffuse * lightMultiplier`, gamma | decoded sun colour times the multiplier times `ren_ModernSun`; Lambert plus a GGX highlight (Smith visibility, Schlick fresnel) |
| Shadow side, units | env cube level 5 dimmed by the shadow correction, plus half the ambient | env cube at `ren_ModernSkyMip` (decoded) plus the map's fill and ambient colours, times `ren_ModernSky` and the occlusion; what faces down takes the ground's light (`scfaGroundLight`) in place of the cube's floor |
| Shadow side, ground | `ShadowFillColor * (1 - light)` | the map's fill and ambient colours (decoded, brighter on what faces up) plus the sky's light from the map's environment cube (`scfaSkyLight`), times `ren_ModernSky` and the occlusion |
| Reflection, units | env cube at the roughness level, halved, plus 0.15 of the ambient | env cube at `roughness * ren_ModernSkyMip`, weighted by an analytic environment response, times `ren_ModernReflection` |
| Output | as computed, 8-bit | times `ren_ModernExposure`, a filmic curve (the ACES fit) unless the HDR frame's own curve follows, encoded again |

The ground's effect has no environment cube (it is at its 16-sampler limit). The engine reads the cube the terrain's `<default>` environment names once per map (`SkyIrradiance.cpp`) and sets it as `scfaSkyLight`, times `ren_ModernGroundSky`. Of each of the six faces it reads the smallest level of at most 16 texels, or a 32x32 grid of the full level for a cube without a mip chain, as most stock cubes are (about 20 ms once per map for a 512 DXT cube). The texels are decoded to linear light, and the upper half-sphere is weighted by the cosine to level ground and by each texel's solid angle. The log says "Modern lighting: the sky's light on the ground from ...". A cube the reader can't decode (DX10 header, BC4-7) leaves the ground the map's colours only, with a warning.

The ground's light under units comes from the map's preview picture, read as the map loads (`MapGroundColour.cpp`): the mean colour of its land texels in linear light (water left out), divided by the exposure, since the preview shows the ground as lit and exposed. While snow lies it turns toward snow white (`Weather::SnowCover`). A normal facing straight down takes all of it, a side face half (as a wall sees half ground), an upward face none. Metal mirrors it too where its reflection points below the horizon, with an edge that is softer the rougher the surface; `ren_ModernGroundBounce` scales it, 0 keeps the cube's floor. A map without a preview keeps the cube.

What is not changed: props and trees (`NormalMappedPS`, see `ren_PropsGgx`), wrecks, the medium and low fidelity shaders, water, particles and the sky. Dynamic lights keep working: on units they are their own pass; on the ground the dynamic lights patch puts its lights over the modern result, as it does over the classic one.

## How it is built

`src/moho/render/lighting/ModernLightingPatch.cpp` patches the effect text when it is loaded (`CD3DEffectTechnique.cpp`), after the props material and water level patches and before the shadow filter and dynamic lights patches. mesh.fx keeps a function named `PBR()` with the same signature (the old body is renamed `ScfaClassicPBR`). Terrain.fx keeps every line of both lighting functions and gets one line before each result. So every anchor the later patches look for is still there; `tests/lighting/ModernLightingPatchTests.cpp` checks that on FAF's stock effects (`SCFA_STOCK_FX_DIR`). The compiled effects carry the cache tag `.modern2`. Switching the option rebuilds both effects (`ApplyModernLightingLive`, called once a frame from `WRenViewport`).

## Switches

| Console | Default | What |
|---|---|---|
| `ren_ModernLighting` | 0 | 1 builds mesh.fx and terrain.fx with the patch |
| `ren_ModernSun` | 1.4 | the sun's strength |
| `ren_ModernSky` | 1.1 | the sky's strength (diffuse light and reflection) |
| `ren_ModernExposure` | 0.75 | exposure before the curve |
| `ren_ModernReflection` | 0.7 | share of the highlight and reflection kept |
| `ren_ModernFill` | 0.5 | share of the map's shadow fill colour |
| `ren_ModernAmbient` | 0.5 | share of the map's ambient colour (times its multiplier) |
| `ren_ModernSkyMip` | 7 | the env cube's level that lights units from all sides |
| `ren_ModernGroundSky` | 1 | share of the environment cube's sky light in the ground's shadow side |
| `ren_ModernGroundBounce` | 1 | strength of the ground's light on what faces down (units); 0 keeps the environment cube's floor |

All but the first are live (effect parameters `scfaModernLight`, `scfaModernLight2`, set once a frame).

## The Ultra level of the Graphics preset

Options > Video > Graphics preset > Ultra turns every addition on at its best look, short of the two costliest levels:

- modern lighting;
- ambient occlusion High;
- the wave simulation with foam and wakes;
- water quality High with reflections, caustics and detailed water;
- the near shadow cascades;
- shadow filtering High (not Ultra's 4096 map);
- TAA with medium sharpening (FXAA off);
- the film colour grade (`ren_Grade 2`);
- 16x texture filtering;
- soft particles High;
- atmosphere and wide bloom;
- dynamic lights High (not Ultra);
- on a card that traces rays, the ray-traced water reflections and bounce light.

The rows options.lua adds outside the engine's table follow it too: HDR (Film), ray-traced ambient light and the computed sky with clouds. Balanced stays the preset a new profile starts on (`src/moho/render/VisualPreset.cpp`, `DeviceClass.cpp`).
