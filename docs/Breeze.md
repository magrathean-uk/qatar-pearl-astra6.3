# Breeze

Subtle onshore sea breeze for living foliage, applied in the vertex stage only. Source: `src/Breeze.metal.h`, wired into every vertex path of `src/Pearl.metal` through `breezed()`: `packedSceneVertex` and `packedRecessVertex` (main view, the first also for the rear-view/cabin mirror render), `packedMirrorVertex` (water reflection), `packedSunVertex` (sun cascades) and `packedTopVertex` (local overhead map). No static world, mesh, asset format or renderer change.

## A/B switch
First line of `src/Breeze.metal.h`: `#define PEARL_BREEZE 1`. Set it to 0 and rebuild the shader library; `pearlBreeze` then returns zero for every vertex and the arithmetic compiles out.

## What moves
Only material Leaves, within 200 m of the eye (full motion inside 130 m, smooth fade to zero at 200 m, where 8 cm is about half a 1080p pixel). Trunks, petioles (Bark), buildings, signs, HUD, cockpit and everything else are untouched.

Masks come from the existing UV conventions (docs/CONTRACT.md):
- Branch atlas cards (u in [2,3]): along-leaf fraction from the quadrant's bottom edge (root, anchored) to its top edge (tip), amplitude rising as along^1.5. Lateral fraction from the card centre column adds flutter at pinna edges. Per-kind scale: date palm frond 1.0, ficus and sidra twigs 0.8, hedge sprigs 0.35.
- Solid Leaves (u,v in [0,1]): 0.6 v^2, only above a 3 m crown height (fan palm blades: v 0.05 at the petiole to 0.95 at the segment tips). Clipped hedges, box and cone topiary, shrubs and ground cover below 3 m stay still. Solid Leaves with u >= 4 never move.
- Height weight ((y-0.2)/7)^0.75 on absolute world height: nothing at ground level, full on 7 m crowns.

Motion is a pure function of absolute world position, instance anchor and absolute scene time (`ViewData.eyeTime.w`):
- Gust envelope: bands about 60 and 130 m long advected downwind at 3.2 m/s and bent across the wind, so rows of palms meet gusts at different times.
- Lean downwind (from the north-east, travelling south-west) scaled by the gust, plus a 0.45 Hz sway whose phase comes from the instance anchor (each instanced plant differs) and a gentle along-frond lag.
- Fine 1.9 and 3.1 Hz flutter, mostly vertical, stronger at pinna edges and in gusts.
- Total length hard-capped at 8 cm. No random numbers, hashes of frame counters or camera terms; every pass and view computes the same pose for a world vertex.

## Measured (tests/native-breeze.sh, Metal, M3 Pro)
Date palm frond tip at 9 m: peak 50 mm, mean 19 mm over a minute; mid-frond 18 mm; ficus tip 40 mm; sidra at 1 m 8 mm; hedge sprig at 1 m 3.5 mm; fan blade tip at 12 m 27 mm, its petiole end 0.07 mm. Largest frame step 2.7 mm at 60 fps, 6.7 mm at 24 fps; vertices 5 cm apart separate by at most 1.1 mm; 40,000 random leaf vertices over two hours stay under the 80 mm cap; CPU and GPU agree within 0.001 mm.

Run: `hostload run --pool xcode --wait 180 --strict --label pearl-native-breeze -- bash tests/native-breeze.sh`. The script reads the vertex function names from `Renderer.mm`, looks each one up in the compiled library and checks that all four vertex bodies still call `breezed()`.

## Known approximations
- Normals are not rotated with the displacement (at most 8 cm on multi-metre leaves).
- Temporal resolve treats foliage as static world: no per-vertex motion vectors. Reprojection of moving tips is off by at most a few millimetres per frame; in a fully stationary view history accumulates up to 0.95, so the fastest flutter is slightly softened (roughly 0.3 s exponential lag at 60 fps).
- Shadows: sun cascades and the overhead map are rendered every frame by the current renderer, so they sway with the leaves; nothing is cached or rebuilt for this. If cascades are later cached, leaves will move up to 8 cm against a still shadow.
- Chunk-merged far plants share one anchor, so their sway phase differs only through the spatial terms.
- Solid Leaves lumps (crown cores) above 3 m move a few millimetres; they sit inside crowns.
- Float precision: scene times beyond about an hour quantise flutter phase by about 0.05 rad (sub-millimetre).
- Distance fade depends on the eye (130 to 200 m), where motion is sub-pixel.
