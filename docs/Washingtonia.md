# Street 201 Mexican fan palms

The east verge in Q_4080, Q_4083 and Q_4086 has a few upright, partly closed leaves above a deep skirt. In W_2037 individual pleats run into hanging strips with daylight between them. The old model left gaps through the centre, with broad pointed teeth, exposed spokes and a bright orange tuft. I used the near palm in Q_4083 for the overall profile and Q_4086 and W_2037 for the lower leaves and trunk.

## Construction

Only the Washingtonia branch of `makePalm` uses `Washingtonia.hpp`. The trunk follows the existing bend, taper and flared foot. Uneven raised rings catch the light. The existing bark tile wraps with its grain across the stem and its knots drifting around it. The collar closes over the stalk bases. Each stalk has a capped end extending 12 mm past its blade root in template space, even at the far level.

Six layers run from the upright spear to the spent leaves under the skirt. Four smaller fans fill the heart at close range. Each blade shares one root and one pleated arc. The raised tips can curl again at an intermediate fold. Older tips hang in narrow strips, some splitting part way down. Adjacent faces contribute to each shared normal, while a pointed end uses its own triangle normal. Solid Leaves stay within the unit UV square, with V from 0.05 at the stalk to 0.95 at the tip for `Breeze.metal.h`.

The main stalk layout consumes the same seeded sequence at every distance. The petioles shorten asymmetrically across the lean. Fewer leaves, wider fused cores and softer pleat contrast at range limit fine detail as it falls below a pixel. The three levels have 42, 30 and 16 attached blades. The near trunk uses ten sides in place of twelve. The far trunk uses three longitudinal sections in place of four. Placement, limewash, materials, distance bands and the shared distant chunk are unchanged.

## Measurements

The table uses the four surveyed stems in [VergeTrees.md](VergeTrees.md), in approach order. Reach is the mean of the two horizontal half-spans in the template axes after scaling, as in `check-fanrow.sh`. Clearance is the minimum projected margin of the whole mesh against the Street 201 carriageway over all three levels, at rest.

| Stem | Near top (m) | Previous reach (m) | New reach (m) | Lowest leaf (m) | Clearance (m) | Near tips |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| First | 8.85 | 2.556 | 2.452 | 4.605 | 1.290 | 1,129 |
| Beacon | 7.95 | 2.506 | 2.500 | 4.042 | 0.247 | 1,132 |
| Limewashed | 8.20 | 2.127 | 2.200 | 4.196 | 0.382 | 1,113 |
| Fourth | 9.30 | 2.630 | 2.623 | 4.729 | 0.206 | 1,132 |

The fourth crown previously reached 0.679 m over the road. Its new margin exceeds the 0.08 m displacement cap. The alternate levels keep the tops within 0.085 m of the survey. On this WestGarden baseline, the landscape went from 36,636,444 to 36,530,712 unique mesh bytes, leaving 169,448 bytes below 35 MiB. Every fan mesh also uses fewer triangles than its predecessor.

## Reproducing the checks

Run `bash tests/check-washingtonia.sh` on Linux with the real map. It checks attachment, UVs, colour, shared roots, pointed tips, road clearance, dimensions and per-mesh budgets. It checks each triangle against all three corner normals at rest and at six times with the shared breeze code.

A 128-sample horizontal cut measures leaf coverage across the middle 70% of the crown width, 24% of the way up from the lowest leaf. The first palm rose from 82% to 98% coverage while its skirt extended 0.69 m lower. The fourth measured 88% against 89% before, on a skirt extending 0.46 m lower. This single cut supplements visual inspection. The Linux CPU comparisons use the approach cameras, approximate daylight, a shadow depth map and the existing bark albedo. Metal lighting, fine-edge shimmer in motion and the final in-car view still need the native integration pass.
