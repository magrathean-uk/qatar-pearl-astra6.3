# Marsa Malaz water court

`MalazArrival.hpp` still takes the surveyed hotel ring. The private `MalazCourt.hpp` supplies two pairs of tree meshes, their positions and the sculpture. No change to the public API, map, landscape layer, horse site or renderer is needed.

## Fit to the drive

I used the [causeway fit](MalazBridge.md) for the film eyes. In Q_2128 and Q_2146 the trees screen most of the ground floor across the end of the causeway. Q_2170 and Q_2177 separate out the taller dates behind the lodge, the low crowns across the drive and the pairs at the water. In Q_2197 and Q_2204 the inner trunks rise alongside the top bowls. The outer ones stand behind a step of dark box. The flared base of the trunk, a round tiled pot with a clipped collar and the forked shade trees are clearest in v01-741. The former borderReal17 and borderGame17 captures show an exposed portico and the six original pots well behind the crest.

- The four foreground roots are in the cascade frame. The inner two stand at x ±3.40 m on the existing 1.12 m shelf. The second pair stand at x ±5.91 m on low tiled returns at 0.56 m, between the two wider lobes of the pool. These two returns are inferred from the film. The copper sheets, crest rim, water, six urns and their feet retain their original geometry.
- The six existing round planters keep their centres. Other pots follow the two sides of the drive and the space inland of the [watch house](MalazLodge.md). The north and south sides have different spacing to accommodate the service lanes, flags and existing landscape palms. I inferred the individual positions from the available ground and the view.
- I traced the changing widths of the K, its two sweeps and the low rail in Q_2204. Each stroke has a front, back, caps and bronze returns. The overlapping strokes have different thicknesses. The faces use warm gold Paint and the narrower edges use Metal. The 1.85 m wide sculpture rises from a charcoal pedestal whose foot sits below the water surface. It faces the bridge and reads in reverse on departure.

## Plant geometry

The detailed date has 432 staggered diamond-shaped leaf bases around a gently leaning shaft. Its 62 leaves follow circular arcs of different lengths, elevations, twist and droop. Each has eight sections, two folded halves and a raised midrib. The same atlas coordinates along the midrib and the leaf keep them together in the breeze. The distant date keeps 41 of the same feathers with wider pinnae and three sections, plus a simpler shaft.

A spreading tree has a tapered fork and 15 irregular masses with ficus and sidra sprays. The twig tips and dense interiors provide different amounts of shade. Clipped box follows the [hedge material](Hedge.md) convention. All instances use the existing leaf atlas and sun shadows. No billboard or new texture is needed.

The detailed date and spreading tree end at 138 m and 121 m respectively. The distant pairs use matching bounding centres and end with the round planters at 700 m. The urns still switch at 190 m. The sculpture shares the existing cascade draw.

## What the camera sees

`tests/check-malazcourt.sh` uses the engine view, instance transforms, distance tests and visible batches. A small CPU depth buffer measures the frontmost material in six 640 × 360 projections of the arrival layer. The default test needs only the map and checks leaf geometry before alpha testing. For the figures below I also applied the leaf atlas at the shader's 0.36 threshold, with nearest sampling at the source resolution. The baseline is the original six-palm arrival under the same cameras, crops and mask.

| Eye | Crop x, y in pixels | Old leaf cover | New leaf cover | Visible court triangles |
|---|---|---:|---:|---:|
| Q_2128 | 210–430, 161–230 | 6.4% | 35.3% | 43,594 |
| Q_2146 | 180–475, 141–233 | 6.5% | 41.8% | 100,922 |
| Q_2165 | 83–557, 85–231 | 6.7% | 55.5% | 154,158 |
| Q_2177 | 0–640, 20–224 | 6.9% | 52.2% | 127,606 |
| Q_2204 | 0–640, 0–212 | 10.7% | 72.2% | 86,230 |
| Crest | 0–640, 0–140 | 17.1% | 44.2% | 85,886 |

In Q_2146 the highest leaf in the crop rises from row 198 to 170. In Q_2177 the gold face occupies 333 pixels within a 33 × 29 pixel rectangle, close to the roughly 32 pixel width in the film. Its centre projects around 20 pixels left of the film pick because the sculpture stays centred on the existing pool pinch. At the crest it spans 85 × 75 pixels. Both the open areas inside the K and the copper below it are tested.

These are isolated geometry measurements. The other world layers, passing cars, shading, mipmaps and wind affect the final Metal frame. For optional colour previews, provide a directory containing `leaves.raw` (the existing 1254 × 1254 Leaves.png exported as row-major RGBA8), set `MALAZ_COURT_PREVIEW` to that directory and run the same script. The six PPM files go there, with `0.ppm` for the crest.

## Space and cost

With the supplied map the 20 dates and 11 spreading trees use 134,480 near triangles and 23,916 at distance. The complete arrival has 18,356 stored triangles, 1,214,304 bytes and 154,158 near triangles. The landmark check for key 7 draws 582,369 triangles in 54 batches across all landmarks.

The court test probes both distance bands at vertices, triangle centres and midpoints of longer edges. It tests the generated carriageway including junctions and four 18 cm offsets through 4.9 m above road level. The separate landmark check clips whole triangles against the tagged lanes. The minimum sampled gaps in metres are as follows.

| Feature | Gap |
|---|---:|
| Mapped lane edge | 1.087 |
| Tagged footway edge | 0.964 |
| Landscape and sign collision radii | 0.512 |
| Watch house including the original collision footprint | 1.455 |
| Parked car bounds | 7.289 |
| Flag cloth bounds in pole coordinates | 0.162 |
| Pole profile | 0.177 |
| Sign mesh bounds | 5.303 |

The pole and cloth probes use the still mesh. The foliage breeze has an 8 cm cap. All 234 arrival contact faces are accepted by Motion. The approach test covers the nominal lane and parked traffic envelopes. Moving cars and a complete native drive remain part of integration.
