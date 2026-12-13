# Clipped hedge leaf material

Clipped hedges and topiary in the medians and gardens carry a real leaf tile instead of a plain rubbery body. The change covers the Abraj hedge and cones (`makeAbrajHedge`, `makeAbrajCone`), the city hedge (`makeHedge`, every LOD), the box hedge and cone topiary (`makeBoxHedge`, `makeConeTopiary`) and the clipped topiary ball and egg bodies of `makeShrub` kinds 1 and 2. Loose shrubs, bougainvillea, beds, flowers, grasses, palms, trees and every atlas cutout sprig keep their own path.

## Tile

`assets/textures/Hedge.png` is `vegetation_hedge_22.png` from the [Hedge seamless texture pack](https://opengameart.org/content/hedge-seamless-texture-pack) by Para, released under CC0. It is copied unchanged: 1024 px, opaque, seamless.

## Identification

The material enum, vertex layout, G-buffer codes and public API stay unchanged. Selected solid `Leaves` keep u in [0,1], as CONTRACT.md requires for solid leaves, and carry v = -65536 on every vertex of the triangle (`clipLeaves` in `LandscapeSmall.cpp` and `LandscapeFurniture.cpp`). The shader accepts v in (-66000, -65000), so no world-scale box UV can collide. The breeze reads a negative v as neither atlas nor solid leaf and leaves tagged bodies still, including cone crowns above 3 m.

## Renderer

`Renderer.mm` loads the tile into a private albedo slot after `Merchants` (Count+1). `TileData` grows to Count+2 entries on the CPU and GPU. The mask bit follows the Merchants bit, so the existing layers keep their indices. At load the renderer writes a softened, contrast-stretched luminance height into the alpha of the slice. The mip chain then flattens colour and relief together.

`Hedge.metal.h` (private to `Pearl.metal`) shades tagged pixels in `material`:

* World-locked projections. Flanks run u along the face and v downwards, and the top uses a turned plan. A 6th-power normal weight blends at most two of the three planes, mostly on cone flanks and shoulders. One tile spans 0.68 m, which gives leaves 3-5 cm long.
* Anti-repeat. A second layer is turned 41 degrees at 1.29× scale. The higher leaves win under a slow world field, which keeps single-tile contrast and avoids columns or diagonal bands.
* Colour mostly follows the tile’s luminance, retaining 36% of the original chroma variation. A 1.59 contrast gain about 1 is bounded to 0.085–2.7 and multiplied by (0.988, 0.56, 0.65) in linear light. The marker is reserved for solid hedges.
* Micro normals. The height step across one texel comes from two offset samples per layer, out to 55 m, and fades from 18 m. Leaves catch and lose the sun individually, on the lit top as well. Roughness is 0.70 on leaf faces and up to 0.90 in gaps, so there is no single waxy sheet.
* Cost depends on the viewing angle and the number of visible hedge pixels. A synthetic 960 × 540 close-up over 15 interleaved pairs measured 2.418 ms without the tile and 2.684 ms with it on this Mac.

The rear-view pass applies the dominant projection's colour only. Without `Hedge.png` the tagged foliage renders exactly as before. This is pixel-checked.

## Checks

* `bash tests/check-clippedhedge.sh` (portable, lane test). Every solid leaf triangle of the clipped templates is fully tagged and atlas sprigs are untouched. Other plants carry no tag. Tagged vertices have zero breeze at 3-7 m.
* `bash tests/native-hedge.sh` (Mac, hostload xcode small). Production renderer with a synthetic box hedge and cone. Exact fallback without the tile. Untagged solid Leaves are unchanged with the tile present. Detail is up at least 2.5× on the flank and lit top, with a warm olive hue, no blown white, no black gaps and the overall tone kept. World lock under a half turn and a move. No breeze on a raised tagged body (an untagged control sways). Far tone is kept. Writes `pair.png` (before | after), `cone.png`, `far.png` and `close.png`, and prints interleaved GPU medians.

## Caveats

* Absolute world coordinates in float limit sub-texel stability to about 0.4 texel at mip 0, roughly 3 km from the origin. Other ground materials have the same limit.
* A moving instance would slide through the world-locked texture. Hedges are static.
* The Qanat garden borders, Marsa Malaz arrival beds and the six planted bowls on the water court use the same tile. Thin twig cards retain their independent alpha test.

## Fitting the foliage to the drive

Video 03 at 3,212 s shows a clipped cone against the offices. At 1,920 × 1,080 the sample on the left of the video covers x 1–82 and y 613–771. The corresponding opaque face of the simulated cone covers x 95–176 at the same height. These are samples of similarly tilted leaves, not a pixel registration. The numbers use display RGB weighted by 0.2126, 0.7152 and 0.0722.

| Cone surface | Mean on 0–255 | Standard deviation |
| --- | ---: | ---: |
| Video | 46.8 | 22.0 |
| Original untextured surface | 63.5 | 4.9 |
| First texture | 61.0 | 15.8 |
| Adjusted leaf colour and scale | 46.4 | 16.7 |

The simulated cone is still smoother. The original specular reflection on upward-facing leaves joined into a continuous white strip. At the key 0 camera after 32 seconds, lowering the direct specular factor for leaves to 0.145 reduced the count above 220 from 483 to 0 in x 9–377 and y 565–652. The tile is fixed to the world. Solid geometry and twig silhouettes remain explicit.
