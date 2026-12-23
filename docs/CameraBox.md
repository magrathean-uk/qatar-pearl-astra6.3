# Fixed camera bounds

The existing 4K Districts test on Linux peaked at 706,875 opaque triangles on
8772e8f. The same 80 spawn views peak at 632,093. The test still enforces its
700,000 limit. No mesh, LOD band, camera sample or shader changed.

## Why a draw can be dropped

The renderer still builds the sphere from **all** mesh vertices, including
unindexed LOD anchors. It keeps the same centre, radius and distance tests.
The new test runs only after a fixed main-camera sphere hit whose centre lies
outside a plane. A box containing any part of the frustum can pass this test,
even when none of its corners project inside the screen.

The three padding bytes in `Bounds` hold half extents in units of radius/128,
rounded up. `bounds` uses the larger distance to either end of each local
axis. `place` multiplies that vector by the componentwise absolute value of
the actual scaled rotation, then rounds up again in world units. This includes
negative and unequal scales. A rotated box corner can reach roughly √3 radii.
An unrepresentable or all-zero box falls back to the sphere. `Bounds` remains
20 bytes and `Placement` remains 96. No per-frame box array is built.

For a plane with outward normal `n`, the most the box can reach back into
view is `dot(abs(n), halfSize)`. The centre must be strictly further outside
than that support plus a float guard. The guard includes absolute world and
eye translations because Metal adds the local vertex to an eye-relative
translation. Side planes also allow the current jitter at the maximum
absolute vertex depth, bounded by `abs(centreDepth) + radius`. This covers
the full range from unjittered glass to fully jittered walls in one mesh.

## Native dependencies

- A single Water, Leaves, Paint, RoadMark, Asphalt or unknown vertex keeps
  the sphere for the whole mesh. This preserves water detection, Breeze,
  Medina spray, clip depth bias and the aggregate road pipeline selection.
- Packed positions are full floats. Passenger and traffic glass change
  varyings after clip projection. Shop tint indices stay in the source
  placements. Each accepted draw gets its own eye translation and static
  or dynamic tag, in the original mesh order.
- Dynamic draws, cabin mirrors, rear views, water reflections, sun cascades
  and overhead shadows retain the sphere. An off-camera building can still
  cast a shadow or appear in water. Callers can keep using `bounds`, `place`
  and `Visibility::collect` as before. Manually supplied spheres need no box.
- The two distant sun cascades also drop a sphere narrower than one shadow
  texel (`View::castsShadow`). It could only leave unsteady specks there.

## Portable checks

Run `bash tests/check-camerabox.sh` for boundaries, mixed passes, jitter and
signed transforms. The optional `--districts` and `--city` modes use the map
and all 80 spawn cameras at 3840 × 2160. For each omitted draw the test
projects every original vertex through the GPU rows. All vertices must miss
the same clip plane at both extremes of jitter coverage. Surviving rows must
be a byte-identical subsequence. Reflection and all four shadow lists must
match the sphere-only run exactly.

To compare CPU time, set `CAMERA_BOX_BASELINE` to a directory containing the
old `RenderScene.hpp` in the Linux stage. Both binaries link the same scene
objects and time `Visibility::collect` over seven sweeps after a warm-up.
The timing excludes loading, sorting fixed placements, verification and
rasterisation. Run the unchanged `bash tests/check-districts.sh` separately
for the spawn, Street 201 and Gate/Corso budgets.

## Hostman measurements, 13 December 2026

At the old Corso Venezia peak, four of six instances of mesh 125 survived.
The two off-screen bays account for 40,440 of the 74,782 triangles saved.
Median Districts collection time went from 2.178 to 1.833 ms per view.
The Districts sweep removed 2,841 placements. All 1,453,262 vertices checked
on those draws passed the common-plane test. Street 201 peaked at 590,473
triangles across 24 views and the Gate/Corso sweep peaked at 609,721.

With all static city layers and parked vehicles (263,535 placements), the
median CPU collection time per view went from 4.218 to 3.681 ms on this
Hostman run. Across the 80 views, all 3,625 removed placements passed the
same test on 2,345,078 vertices. The full-city opaque peak went from
3,644,236 to 3,631,657 triangles. The 700,000 budget applies to Districts
alone. The timing excludes moving traffic and can vary with host load.
Metal image comparison is a separate native check.

## Native frame comparisons, 13 December

On the M3 Pro I held the preview scene, traffic, mirrored views, shader and frame times fixed and rebuilt the app with the old and new RenderScene.hpp. Both passes used the 3622ff6 renderer with recess lighting off. The control used the earlier bounds from 9cc3592. The preview reused existing static scene objects. All [26 pairs of 1920 × 1080 PNGs](CameraBounds-shots.csv) matched byte for byte, including night, water, street and raised cameras. This comparison covers the visibility change on that scene. It predates the new Bahriya arcades.

I ran the old, new, new and old builds in that order, then repeated the night and 4K sets in the opposite order. The [24 runs](CameraBounds-runs.csv) cover 4,896 frames. These are medians of each run’s median CPU submission and GPU time in milliseconds. The last column uses median elapsed frame rate including stalls.

| Scene | CPU before → after | GPU before → after | Frames/s before → after |
| --- | ---: | ---: | ---: |
| Gateway 1440p | 1.927 → 1.627 | 12.650 → 12.452 | 63.72 → 64.39 |
| Gateway 2160p | 2.273 → 1.744 | 21.607 → 21.514 | 39.54 → 39.23 |
| Venezia 1440p | 1.904 → 1.597 | 13.089 → 13.137 | 61.91 → 62.58 |
| Venezia 1440p at night | 1.848 → 1.547 | 9.724 → 9.693 | 78.81 → 78.31 |

The change saves CPU time in these samples. GPU cost and elapsed frame rate vary in both directions. Two new-build runs saw CPU p95 above 60 ms. Both remain in the table. Use the packaged build for in-game rates.

The subsequent Linux check with the new Bahriya arcades reached 631,973 opaque triangles and 900 batches at peak across the 80 Districts views. The arcade test now counts triangles in the same opaque draw list. Its independent occlusion views still use their original, wider sphere test.
