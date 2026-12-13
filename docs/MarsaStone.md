# Street 110 running bond

The survey found a median width of 100 mm in 72 patches and a median length of 205 mm in 53. [MarsaStone.metal.h](../src/MarsaStone.metal.h) uses a nominal 100 × 200 mm pitch with the long side towards the bridge. Adjacent courses start half a block apart. Q_4986 shows dark joints continuing across the slate channel. Q_4969, Q_4975, Q_4997 and Q_5005 show patches of much lighter shoulders. By Q_5020 the road has faded to terracotta.

## Extent

The shader projects the camera and the interpolated eye-relative position separately onto the [bridge axes](../src/MarsaGrade.hpp), in float metres. One grid continues across both directions, chunk boundaries, the straight and the throughabout.

* On level, static Asphalt, the rose tint from [MarsaPlaza.hpp](../src/MarsaPlaza.hpp) selects the relaid road. The mask follows the western transition from s = −228 to −219 m, includes the mapped ring centred at (−65.551, −2.221) and ends at the common section at −38.60 m. Neutral road aggregate stays on the original path.
* [Street 110](Street110.md) channels have a separate signature. They are Concrete at +5 mm with UV equal to (s,d). The transverse runs at −199 and −144 m cut the bond at both edges. Each set of three strips shares a single slate mix so a colour step cannot split a block.
* RoadMark, Pavers and Tile retain their own finishes, including the [arch inlay](MarsaPaving.md) and the crescent islands. The CPU mesh, contact material, collision height, texture arrays, buffer layouts and temporal classification are unchanged.

## Surface and light

The material replaces the generic aggregate after the atlas and normal-map operations. It blends the existing tint with a dusty pink to terracotta colour ramp, retaining some of the tyre and border tint while suppressing the old broad bands. The tyre paths follow the kerb taper. The existing filtered noise fields vary compaction, powder, mineral flecks and small deviations of each shared joint. Block coordinates determine the face tint, tilt, shoulder depth and roughness.

The relief is a shading effect. A 3–5 mm sand joint sits between opposing bevel normals. The shader integrates each strip over its projected pixel width before combining the shoulders. Along-road and cross-road widths filter independently. Once the course is unresolved its staggered ends also fade. The rear view uses the same grid with neutral grain because its compact pass has no noise tile.

On polished lips, the existing shadowed GGX response approaches the stone setting. That adjustment is limited to the surveyed area below 0.63 roughness. Ordinary Asphalt has a minimum of 0.641. No extra light, geometry, texture fetch or render pass is needed.

## Native check

Run `bash tests/native-marsastone.sh` on the Mac. It takes the small Xcode slot, builds the production Metal library and a control with just the Marsa stone hooks removed, and renders local road patches with the real renderer, sky and road textures. Images and binaries go to a fresh directory under `$CLEAN_DEV_BUILDS`. The test uses eight temporal samples per still. At 1 mm per pixel it checks the longitudinal joints and compares alternating end joints with the opposite phase. The driver view also checks directional light, shade, camera motion, chunk changes and unaffected controls.

On an M3 Pro at 1440 × 720, the measured half-contrast widths were 4 mm on the avenue, 3 mm on the ring, 3 mm on the cross drain and 4 mm on the edge channel. Near longitudinal joint contrast rose from −0.13 to 35.67 on a 0–255 luma scale. At 4.2 m/s the worst frame-mean absolute error in the distant reprojected patch was 1.08 in morning light and 1.18 with a low sun over 12 steps each. Splitting a continuous slab at a different local origin changed mean luma by 0.014 in absolute terms.

These measurements cover isolated surfaces. The complete streetscape, calibrated camera poses, final 4K film and frame cost remain integration checks.
