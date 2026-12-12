# Coastal water colour

Open Gulf water takes its colour from a baked 2D coastal guide instead of one uniform mint tint: turquoise over the shelf next to reclaimed edges and beaches, teal over the mid shelf and a restrained teal-cobalt offshore, with pale sand banks where the aerials show them. It is art direction, not surveyed bathymetry. Waves, glitter, shadowing, SSR, the reflection pass, lighting and atmosphere are unchanged; only the albedo in `material()` case `Water` changes.

## Asset

`assets/sky/shore.rg8`, 13,762,592 bytes: a 32-byte header (`PSHORE01`, uint32 version 1, width 3072, height 2240, float32 x0 -4220, z0 -3420, cell 2.56 m) then row-major RG8, row 0 at z0 (north), column 0 at x0 (west). It covers x [-4220, 3644) and z [-3420, 2314), which contains the street-shade field and the terrain box. The format lives in `src/Shore.hpp`; the shader hard-codes the same grid and the loader accepts only an exact match.

- R shelf: 0 open water, 1 bare sand showing through. Land texels are 1, so filtering at the waterline leans pale.
- G enclosure: 0 open Gulf, 1 canal, marina basin, narrow reclaimed channel or inland water.

## Generator

`tools/coast/bake.cpp` (portable C++20, about 2 s, deterministic): `shore-bake <pearl.map> <out.rg8> [preview.ppm]`.

1. Classifies every texel centre with the Terrain layer's own `TerrainField`, so it follows the rendered coastline, beaches, canal cuts, lagoons and pools exactly.
2. Exact Euclidean distance transforms to land and to beach.
3. Shelf: armoured and reclaimed edges `.55 exp(-d/70) + .45 exp(-d/380)`; beaches shelve wider, `exp(-d/150)`; widths vary 0.62-1.52x along the coast with a 1.4 km value noise, so contours never read as rings round the island.
4. The [Qatar Centre for GIS](https://services.gisqatar.org.qa/server/rest/services/Imagery/QatarSatelitte_WGS84/MapServer) aerial shows a deep band running past Isola Dana. Two bright edges meet south of the islands at approximately (2885, 1650) metres. A softened angular bank, edge noise and mottled sand suggest the same change of water colour. The northern flats and the reef use broader shapes. This is a visual interpretation of colour boundaries. The dataset contains no measured depth or copied aerial texture.
5. Enclosure: 32 rays to 1.6 km from each water cell of a 4x coarser grid; mean free run below 0.16 is enclosed, above 0.36 open. Canal and inland texels are always enclosed.
6. 5 x 5 blur (enclosure averaged over water only).

The committed asset was baked with GCC on Linux from the 6,712 ways in the supplied map. Rebake whenever the coastline changes.

```sh
c++ -std=c++20 -O2 -Isrc tools/coast/bake.cpp src/Terrain*.cpp src/Roads.cpp src/Map.cpp -o shore-bake
./shore-bake assets/pearl.map assets/sky/shore.rg8
```

## Runtime

`src/ShoreMetal.hpp` `pearl::shore::load(device, resourceDir, texture)` validates and uploads one RG8Unorm texture (13.8 MB, no mips; the field is smooth). On any failure it returns false and the renderer binds the 1x1 placeholder, which `pearlShoreValid` reports as off: the previous sea colour, exactly. `Renderer.mm` binds it at fragment texture 6 of the g-buffer pass only.

`src/Shore.metal.h`: `pearlShore(field, xz)` samples the guide and fades to open Gulf within 800 m outside the grid; `pearlShoreColour(shelf, plume, grain)` maps it to linear albedo with soft sediment plumes from the existing world-space noise (two extra samples on rotated axes plus the existing 160 m shoal sample). Enclosed water mixes back to the previous colour, so canals, marina, fountains, pools, lagoons and the shallow beach pools keep their look, and the street-shade shelter darkening still applies after it. The new cost is three texture samples per water pixel in the G-buffer.

Before/after: `PEARL_SHORE=0` skips the load and renders the previous uniform sea.

## Sources

Colour anchors and bank positions from the aerial references listed below (local study copies, not shipped):

- view0.jpg: shutterstock 1739872013 via tripbucket.com (Gewan crescent, pale bank to the south-east, cobalt offshore).
- view1.jpg: piqsels public-domain photo oekmp (island south coast, teal shelf).
- view3.jpg: stworld.jp Doha (Lusail flats north-east, reef patches between island and crescent).

Values are held well below the references' saturation; sky reflection and haze in the lighting pass carry the rest.

## Checks

- `tests/check-shore.sh` (lane test, Linux): bakes twice and compares bytes, header and bounds rejection, open-water probes, enclosed canals, pale beach edges and shelf falling with distance from land, on the fresh bake and the committed asset.
- `tests/native-shore.sh` (Mac): compiles `Pearl.metal` and `Renderer.mm`, loads the asset, rejects missing, empty, truncated and mismatched files, compares GPU samples with the file, checks the outside fade and the placeholder, and writes `shore-albedo.png` (top-down albedo, old sea swatch top-left).

## Enclosed water viewed from street level

Four views from the walking film (04 at 123, 198, 228 and 453 seconds) show very dark green reflections under the wall and a much brighter open reach. The first material doubled the white sky on smooth water. Six native comparisons with the same camera positions and light were judged at water level, from the bridge, on the quay, between the Porto yachts and from the air. The selected response cuts the extra diffuse sky contribution as the surface becomes mirror-like, lowers the amplitude of the shorter waves in enclosed water and keeps suspended colour when looking down. The wave and light settings use sky visibility and surface roughness across the map. There is no named viewpoint test or image overlay.

In one opening frame from the canal pass the mean of the bottom strip, from 2 to 97.7 percent across and 77.8 to 98.5 percent down, went from RGB (53, 74, 78) to (35, 55, 53). In a sample below the bridge at 228 s it was (30, 49, 46). The two cameras are at different heights. This is a check on colour, not a calibrated view match. The same strip between the Porto yachts stayed at (72, 104, 102). All numbers refer to 1536 by 864 simulator output or the ungraded source frame.
