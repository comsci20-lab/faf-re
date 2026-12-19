# lunasvg 3.5.0 patch: blur filter

Baseline: the lunasvg 3.5.0 release archive. `cmake/ScfaDependencies.cmake` applies it at configure time.

## Patch scope

lunasvg draws no SVG filters. The interface's vector panels (Updated UI visuals, `moho/ui/UiArtSvg.cpp`) need one: the glow of their light tubes is a blurred copy of a stroke. The patch reads the `filter` property in the CSS function form `blur(<number>)`, in user units, and nothing else. An element with a blur is drawn into its own canvas, grown by three blur radii, blurred with three box passes each way (close to a Gaussian of that deviation), then clipped, masked and blended as before, the order SVG gives filters.

## Files

- `source/svgproperty.h`, `svgproperty.cpp`: the `filter` property.
- `source/svglayoutstate.h`, `svglayoutstate.cpp`: `blur(...)` parsed into the layout state.
- `source/svgelement.h`, `svgelement.cpp`: the element keeps its blur.
- `source/svgrenderstate.h`, `svgrenderstate.cpp`: compositing with the blur.
