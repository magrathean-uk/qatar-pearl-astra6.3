# Road LOD handoff and the Ras Saihan bridge

Owner files: `src/Roads.cpp`, `tests/RoadSpanTest.cpp`, `tests/check-roadspan.sh`. No renderer, Motion, map, atlas or ABI change.

## The fault
The renderer keeps an instance while the 3D distance from the eye to its *bounds centre* lies in `[nearD, farD)`
(`RenderScene.hpp` `place`/`collect`). Road detail was cut into 120 m chunks drawn to 1100 m, the far LOD into 480 m chunks
drawn from 1012 m. The two meshes covering one point have different bounds centres, up to about 340 m apart, so the fixed
88 m overlap left holes: the detail chunk centre already past 1100 m while the far chunk centre was still inside 1012 m.
At 1075 m from the Ras Saihan bridge the whole middle of the deck and the causeway west of it vanished (nearfar13 d1075,
rand13 channel). It was systemic: the general sweep found 9294 uncovered point views across the map before the fix.

## The fix
* Far chunks are 240 m (was 480 m), aligned to the 120 m detail grid, which halves the centre offsets.
* Each detail chunk gets its own `farD = far nearD + max |detail centre - far centre| + 2 m` over every far chunk whose
  footprint overlaps it (triangle inequality): whenever a far chunk covering a point is culled for being too close, the
  detail chunk covering the same point is still inside its range. No gap is possible for any eye position, any road.
  Far nearD stays 1012 m, so the far LOD never comes closer than before (nearest drawn far surface 870 m in the test,
  717 m with 480 m cells); no close-range z-fighting.
* Bridges keep a cheap far version: footway, outer face including the parapet height, and soffit on both sides, set
  0.1 m inside the detail fascia and 3 cm under the detail footway so the two LODs do not fight in the overlap band.

Numbers (real map): meshes 1655 -> 1796 (far 66 -> 207 small chunks); detail farD 1100 -> mean 1183, max 1279 m;
geometry 96.2 -> 96.6 MB (far 5.96 -> 6.28 MB), under the 98 MB budget; points drawn by both LODs 3.25% -> 5.79% of
in-view samples (the old figure also had holes).

## Ras Saihan bridge 251205915
118 m, smoothstep deck cresting at 2.95 m, below the 3.2 m generic pier cutoff, so it had no supports. From the udc12
satellite (causeway-deck) and view0: solid deck, three paired outer piers at 1/4, 1/2, 3/4 showing as knuckles on both
edges, ledges, pale abutments, water between the piers.
* Pilasters: tapered cream concrete, 0.56 x 1.1 m at the sea bed (-2.7 m) to 0.8 x 1.7 m at the top, standing on the
  fascia line outside the parapet and rising 5 cm over the parapet top with a pale cap slab; a pale string ledge at deck
  level. A far copy of each pilaster (faces only).
* Crosshead: shallow shaded concrete beam under the soffit joining each pair, kept 1.2 m above the sea line.
* Abutments: pale wall from the sea bed to just under the asphalt at each end, 0.55 m wider than the deck each side.
* Fascia banding: a cornice under the parapet and a darker drip band at the soffit edge, both sides.
* Existing parapet, white rail on posts and half soffits are unchanged. Nothing enters the carriageway envelope; no
  collision or driving elevation change. Other bridges keep their generic piers (y >= 3.2 m) unchanged.
* Sea line assumed at -1.5 m (StreetLife kSea).
* Built once after all chains, from deck rows gathered across chains; positions and deck height come from the way
  polyline and `wayHeight`, so a junction-trimmed chain end cannot shift a pier or abutment (a Linux-only miss of the
  west abutment came from extrapolating a trimmed end).

## Checks (tests/check-roadspan.sh, lane test)
Emulates `collect` exactly on the built road layer (render::place, render::bounds, View frustum, start2/end2):
* 63106 asphalt samples (one per 5 m cell) plus the Ras Saihan deck every 2 m at three lateral offsets; each must be
  covered at deck height (|dy| < 0.15 m, so grade is checked too) by an instance the renderer would draw.
* Cameras: the 16 nearfar13 shots, rand13 channel, span; a ring round the bridge at 16 distances 300..2200 m, 8
  azimuths, 2 elevations; a sweep of 24 targets anywhere on the map at 500, 1075 and 1500 m. 346 cameras, 2.16 M views.
* Before the fix: d1075 166 uncovered (102 on the deck), channel the same, ring 2715, sweep 9294. After: 0.
* Asserts the far LOD is never drawn within 500 m of the eye, LOD double draw under 25%, budget under 98 MB.
* Ras Saihan: detail and far piers reach the sea at 1/4, 1/2, 3/4 on both sides and stay under 1.4 m above the deck,
  open water under the soffit at 1/8, 3/8, 5/8, 7/8, abutments at both ends, no structure face in the 3 m lane envelope
  up to 4.5 m, far deck sides present.

## Caveats
* Points with no far surface at all (junction aprons, islands and other detail-only pieces, 4341 samples) still end at
  their own detail range; that is not a handoff, and the cameras skip them. The count is a ceiling (`kFarless`), so a
  street or chunk that loses its far mesh fails, with the emptiest 60 m cells listed.
* Markings (650 m) and decals (260 m) keep their fixed ranges.
* Visual check here was a software render only; the native comparison is the lead's.
