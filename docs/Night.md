# Gulf night

Start with `--night` or press **N**. The existing `Frame.night` defaults to false. Changing it resets accumulated colour, jitter and shutter history, including when the sun is unchanged. The renderer propagates `ViewData.pad0` bit 10 to both the main and rear views. Golden sky and haze keep bits 8 and 9. At night haze increases extinction and the sky stays dark.

## Integration

Rebuild `Renderer.mm` and `Pearl.metallib` together. There is one new fragment entry point, `nightOcclusion`, selected in place of `occlusion` in the existing half-resolution pass. The two entry points inline the same kernel so the compiler can drop the unused shadow direction. Night skips the three solar raster passes. The overhead height and colour pass remains active. The shared CPU visibility code still collects the solar lists, which are cleared before copying visible instances to Metal.

`NightMetal.hpp` owns the renderer's immutable Metal buffers. On each scene upload it calls `pearl::render::collectNightLights(scene)` once and copies the four [collector outputs](NightLights.md) directly. An empty scene, a draw before upload or a failed light allocation uses a shared 32-byte zero record in all four slots. A zero-sized grid returns an empty cell before indexing. Drawing and toggling reuse these buffers.

| Fragment buffer | Data | Stride in bytes |
| --- | --- | ---: |
| 3 | One constant `NightGrid` | 32 |
| 4 | Device array of `NightEmitter` | 32 |
| 5 | Device array of `NightRange` | 8 |
| 6 | Device array of `RenderUInt` emitter indices | 4 |

The consumers are `nightOcclusion`, `lighting`, `rearMaterial` and `waterfront`. Vertex buffer 3 retains its existing uses. The shared passes receive valid bindings by day and skip the night lookup. No public header, scene format, texture or app option changed.

## Lighting

The E06 street and quay views guided the warm pools, dark gaps between lanterns and glints on dry paving. E08 guided the mix of dark and occupied panes and the broken reflections below them. The sky falls from a low city glow towards navy overhead. The west and south-west carry more light than the open Gulf. These are artistic settings, including the occasional cooler tall lamp.

- `night::pools` looks up the absolute world position in the 12 m grid. It visits every listed head, checks its horizontal radius and applies softened inverse-square falloff, a downward bias and a smooth cutoff. The collected energy already includes the mounting height. Both twin pendants share the centre. The pale glass around a modelled bulb lights up too, since it hides the bulb itself.
- `night::dominant` selects one nearby lamp per half-resolution receiver. Its share of the local light limits the contact shadow. The overhead trace stops short of the metal shade and the short screen ray catches small contacts. The depth filter accounts for the slope of the road. Local occlusion, the optional ground field and baked recesses still shape the scene. Shadows are approximate, especially on overlapping decks and under tall canopies. Lamp contact fades between 29 and 48 m.
- `night::shade` combines the pool, ambient light and material response before `night::air`. This is the extension point for future incident vehicle lighting. Static lights stay separate from moving geometry. The interior keeps a faint grazing sheen, the sign atlas retains its lettering, and the emitter pass respects existing vehicle and instrument colours. There is no camera light.
- `night::paneKey` uses the shared first corner of each static Geo quad in world metres. Tagged cabin glass and moving objects are excluded. `night::window` preserves the shop and curtain imagery. Residential panes use a 23.5% occupancy threshold and the office subset uses 38%. Wider glass strips use metre UVs for bays and filtered clusters at long range. Pinlights stay on geometry. The pattern can change where a mesh swaps individual panes for a different distant strip. On Glass and Facade only, G-buffer colour alpha bit 5 indicates that RGB stores half the linear window radiance. Other materials retain their recess encoding.
- `sceneSky`, rear views and clipped waterfront use the night palette. `develop` retains screen-space reflections, the overhead fallback and the water reflection, bypasses daylight probes and rolls bright sources into a fixed night shoulder. The existing two diffusion scales provide bloom. `PEARL_OPTICS_LIGHT=0` still disables it.

## Native check

Run `MTL_DEBUG_LAYER=1 bash tests/native-night.sh` on a Mac with Metal. It takes the small xcode slot unless already held, compiles the production shaders and Objective-C++ renderer and writes the fixture and PNGs under `$CLEAN_DEV_BUILDS`. It uses a 640 × 360 shared target, a 1.635 m eye and synthetic geometry. One resource directory contains the metallib alone. A second links the existing facade, merchant, sign and sky assets.

The checks cover the uploaded bytes, empty and replaced grids, toggle history in both directions, a moving lamp between uploads, stationary and translated views, a painted obstruction, foliage, the cockpit silhouette, signs, shops, the mirror and reflected quay. The boxes isolate light response. For integration, check the actual driver's view on Street 201, the boulevard and the marina, including a turn through the pools and both N transitions. The full fleet, city frame time, moving headlight cones, architectural accents and dedicated hotel lighting are outside this fixture.
