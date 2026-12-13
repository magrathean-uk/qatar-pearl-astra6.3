# Marsa Malaz giant horse

The walking bronze Arabian horse on the court in front of the Public House wing of the Marsa Malaz Kempinski (OSM node 7206287062). Code: [src/MalazHorse.hpp](../src/MalazHorse.hpp), placed from `marsa()` in [src/LandmarksHotels.hpp](../src/LandmarksHotels.hpp). Measurements: [MalazSurvey.md](MalazSurvey.md). Check: `bash tests/check-malazhorse.sh` (add `--preview DIR` for CPU-shaded PPM views, including head, chest, tail and hoof close-ups).

## Placement

| Item | Value |
| --- | --- |
| Body centre | (-85.4, 0, -737.2), 2.0 m from the survey aisle fit (-84, -739); tolerance 3.5 m |
| Heading | yaw -2.26 rad (bearing -129 deg, tail to head), as surveyed |
| Head | head and upper neck turned 20.6 deg to the horse's left, muzzle 2.5 m off the body line |
| Plinth top | 1.15 m (survey hoof bases 1.0-1.25 m) |

The centre moved 1.4 m west and 1.8 m south of the aisle fit, towards the OSM node and the facade-plane estimate, because the surveyed spot puts the hind hoof on footway 771916808. At the adopted centre the bed kerb keeps 0.3 m from the edges of both mapped walks (771916808, 771916838), 5.6 m from the hotel footprint and 8 m from the nearest parked car.

## Sculpture

Every part is a continuous loft of shaped cross sections (superellipse with spine groove, tendon keel, hair ribs and an optional twist) along Catmull-Rom spines, so joints flow into each other with no capsules or spheres. Broad lofts close with four cap rows so the cast surface carries over their ends; the barrel ends are shallow, not domed.

- Body 9.9 m rump to chest, belly 5.9 m, back 9.4 m, withers 10 m; sculpted relief (Gaussian displacements along the normal) for point of shoulder, shoulder blade, triceps, a broad breast that flows into the underside of the neck (no ball), ribs, flank hollow, point of hip, quarters, second thigh, stifle, neck ridge and jugular groove.
- Arched Arabian neck with a raised crest and a clean throatlatch. Head: broad bridged forehead, round jaw plate, facial crest, softly dished and tapering face, small muzzle with rimmed nostrils and the corner of the mouth; bulging eyes under a lid and brow ridge with a hollow below and at the temple. Short pricked ears, hollow in front, tips curving in at about 14.85 m. Muzzle 11.8 m, chin 10.9 m.
- Near fore lifted with the knee forward and the sole facing the rear at 2.5 m (Q_3216), a frog on the upturned sole; off fore planted; near hind stretched back at the end of its stride; off hind reaching under the body. Square knees with bony fronts, point of hock, flat tendoned cannons, round fetlocks with an ergot, narrow sloping pasterns. Hooves: sloping wall, a groove under a raised coronet band, heel bulbs parted by a shallow cleft.
- Three soles are flat on the plinth top (exact contact, checked); the lifted hoof is clear.
- Mane of 22 wavy S-shaped locks falling to the near side, twisting as they fall to pointed tips, nine short upright crest locks and a split forelock.
- Tail streaming back in the wind: a short dock, then a rope of 13 twisted ribbon locks (one and a half turns) that fans out to a 3.4 m deep mass in side view, twelve raking feathery side locks off its upper and lower edges, and pointed tufts that flick back and curl at the tip (4.3 m, 10.2 m behind the body centre).
- Surface, all baked into the geometry so nothing swims: broad hammered planes (two octaves of value noise), raised torn ridges of the modelling strokes stretched along the muscle lie, raised hammer facets and small pits; shallower on the head so the face stays legible; none on horn. The close band also breaks up the normals with a small fixed jitter.
- Patina from per-vertex convexity (umbrella Laplacian, merged across loft seams) and a blurred crease term: warm olive-brown oxidised bronze, grey weathering on upward faces, dark warm brown deep in creases with grey-green verdigris patches, lighter worn bronze on raised hammer marks and stroke ridges; darker horn-brown hooves with worn rims. Mean luminance about 0.38 (checked 0.22-0.45) so it reads in low light.

## Court

Granite plinth with a plinth course and dressed cap, a cream stone kerbed bed and a low rose hedge round the plinth with red and pink blooms and hedge twig cards (near band only). The bed kerb is a closed ring of 12 barriers at hedge height.

## Budget and bands

| Mesh | Triangles | Band |
| --- | ---: | --- |
| Bronze, near | about 57,700 | 0-330 m |
| Bronze, far envelope | about 7,800 | 330-2,600 m |
| Plinth, kerb, hedge | about 750 | 0-1,500 m |
| Blooms and twigs | about 870 | 0-240 m |

Four meshes, four instances, about 2.6 MB. The far envelope is fitted to the near bounds by `Lod` so the switch at 330 m (horse under 2.5 deg tall) does not pop.

## Palms

Two palms of the resort west group stood inside the horse site ((-84.25, -733.83) under the chest and (-83.67, -742.15) under the quarters) and blocked the Q_3202 view. They now continue the facade row east of the Public House at (-66.0, -731.6) and (-62.4, -731.3), 3.5-4 m apart like the row, clear of the walk, the fence and the wall. No lamps were near the site.

## Approximations

- Survey scale carries about 5%; centre and bearing about 3.5 m and 10 deg.
- The left side is never in frame; left anatomy mirrors the right. Ear tips were lowered from 15.4 m to about 14.85 m towards the distant causeway estimate of 14.6 m ([MalazBridge.md](MalazBridge.md)); the poll itself sits near 14.6 m, so the ears keep about 0.3 m above it rather than matching the estimate exactly.
- The survey hoof points were met with the horse's own vertical plane, so lateral hoof placement (+-1.05 m) is anatomical, not measured.
- Bronze uses the Stone material with patina vertex colours: patinated bronze is matte, and Metal would darken it to about 30% albedo with mirror reflections.
- The rose hedge stands for the bougainvillea-like red and pink planting in the film; the plinth is hidden by planting in the film, so its granite dressing is a design choice.
- A handful of triangles folded inside the deepest creases (behind the flexed knee) are dropped after sculpting.
- Paving height under the court is about -0.1 m; the plinth and kerb run 0.35 m below grade so no gap shows.

## Checks (tests/MalazHorseTest.cpp)

Mesh validity and leaf-atlas guard; triangle and byte budgets; ear tips 14.5-15.2 m; tail section over 1.1 m deep and 0.45 m wide; fetlock at least 1.2 times the cannon width; chest front in line with the shoulders; patina mean and spread; band continuity; outward winding (positive volume); height, length, belly and back against the survey; distance from every survey mark (muzzle, chin, tail tip, raised sole, hind and planted fore hoof) to the bronze under 0.9 m (measured 0.02-0.21 m); flat sole contact and nothing below the plinth top; site within tolerance; clearance to hotel, walks, carriageway and parked cars; nothing of other layers inside the bed; moved palms clear; barriers; clear sight lines and view cone from Q_3202, the west and the east documented cameras.
