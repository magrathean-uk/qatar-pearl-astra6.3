# Shop interiors

Build `Renderer.mm` and `Pearl.metal` together. The app already copies `assets/textures/Merchants.png` into its resources. The renderer loads this optional 4×4 sheet into an extra sRGB albedo slice. The corresponding bit follows `Facade` in the private texture mask. The material enum, G-buffer IDs, mesh format and external API stay unchanged. The extra 1024² slice costs about 5.33 MiB including mips.

## Placement

The existing district kit places one static bay per instance. Its two lower-quadrant `Facade` panes face local +Z on opposite sides of X=0. Some hotel arcades reuse one quadrant on both sides. Upload checks the actual triangles before allowing a split by local X. A window crossing the origin uses its original quadrant to select one member of the pair.

At upload, the placement along the frontage and the offset of that frontage choose a pair from the [room catalogue](Art.md#retail-interiors). The stride contracts for narrow bays. Each of the sixteen rooms appears twice in the sequence, at least seven steps apart. One seed varies order, crop, orientation and exposure. Near and middle models sharing a placement get the same choice.

Visibility rewrites the fourth tint component and translates each draw into its own eye space. A private index in the cached static placement carries the original RGB and room pair through that step. Before upload of each draw list the renderer restores the exact RGB, with a packed bank value above 1 in the fourth component. Zero and one keep their existing meanings for moving and ordinary static objects. The vertex shader passes a flat room key. Changing the camera, sorting, clipping or switching to the rear or reflected eye cannot reassign a shop.

## Glass

The camera ray moves the contents slightly behind the existing glass, with a shaded return where it crosses the opening. Small warm highlights come from the artwork. Normal, roughness, material, reflection and lighting calculations stay intact. The waterfront uses the reflected ray for this same albedo lookup. The rear camera uses its own ray.

The loader extends the clean edges of each 256² cell before mip generation. The sampler protects both contributing mip footprints and stops at level 8, one texel per room. Derivatives only affect filtering. A missing or undecodable sheet falls back to the original lower quadrants. Residential panes retain the original curtains and blinds. Moving instances use their original textures. A future mesh combining several complete shop bays in a single instance would share one pair.

## Native check

Run `bash tests/native-merchants.sh` on the Mac. It enters the hostload Xcode pool, builds under `$CLEAN_DEV_BUILDS` and prints its output directory. It uses the production renderer with synthetic geometry, no app or island build. To enable Metal validation, set `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1` for that command.

The colour chart checks all sixteen identities over 42 panes, uniqueness within five adjacent test bays, two detail bands, three camera positions per group, coarse mips, reversed submission order, a rotated single window, centre-mirror identity and the motion of a marker behind the glass. The real sheets exercise fallback selection, residential parity, moving instances and the water reflection. Compare `legacy.png`, `retail.png`, `oblique.png` and `water.png` in the output directory. The script reports interleaved CPU submit and GPU medians for the two texture packs at 960×360 with temporal resolve and optics disabled. Timing is diagnostic on a shared Mac.
