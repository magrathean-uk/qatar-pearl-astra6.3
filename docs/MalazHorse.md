# Marsa Malaz giant horse

The walking bronze Arabian horse on the court in front of the Public House wing of the Marsa Malaz Kempinski (OSM node 7206287062). Code: [src/MalazHorse.hpp](../src/MalazHorse.hpp), placed from `marsa()` in [src/LandmarksHotels.hpp](../src/LandmarksHotels.hpp). Measurements: [MalazSurvey.md](MalazSurvey.md). Check: `bash tests/check-malazhorse.sh` (add `--preview DIR` for CPU-shaded PPM views).

## Placement

| Item | Value |
| --- | --- |
| Body centre | (-85.4, 0, -737.2), 2.0 m from the survey aisle fit (-84, -739); tolerance 3.5 m |
| Heading | yaw -2.26 rad (bearing -129 deg, tail to head), as surveyed |
| Head | head and upper neck turned 20.6 deg to the horse's left, muzzle 2.5 m off the body line |
| Plinth top | 1.15 m (survey hoof bases 1.0-1.25 m) |

The centre moved 1.4 m west and 1.8 m south of the aisle fit, towards the OSM node and the facade-plane estimate, because the surveyed spot puts the hind hoof on footway 771916808. At the adopted centre the bed kerb keeps 0.3 m from the edges of both mapped walks (771916808, 771916838), 5.6 m from the hotel footprint and 8 m from the nearest parked car.

## Sculpture

Every part is a continuous loft of shaped cross sections (superellipse with spine groove, tendon keel and hair ribs) along Catmull-Rom spines, so joints flow into each other with no capsules or spheres:

- Body 9.9 m rump to chest, belly 6.0 m, back 9.5 m, withers 10 m; sculpted relief (Gaussian displacements along the normal) for point of shoulder, shoulder blade, triceps, breast and its parting, flank hollow, point of hip, quarters, second thigh and stifle.
- Neck rises steeply and arches into a bowed head; face near vertical with muzzle 11.8 m and chin 10.9 m; jowl, cheek, eyes and nostrils modelled; ears to 15.4 m.
- Near fore lifted with the knee forward and the sole facing the rear at 2.5 m (Q_3216); off fore planted; near hind stretched back at the end of its stride; off hind reaching under the body. Knees and hocks are squarer sections, cannons carry a tendon ridge, fetlocks and pasterns step down to flared hooves.
- Three soles are flat on the plinth top (exact contact, checked); the lifted hoof is clear.
- Mane of 15 locks falling to the near side plus a forelock; tail carried high, arching back and falling to a knotted tip at 4.3 m, 10.2 m behind the body centre, with three flowing side locks.
- Surface: hammered relief from two octaves of deterministic value noise (about 9 cm and 4 cm), smaller on hair, none on horn. Mottled grey-green patina with paler verdigris in the hollows and lighter wear on upward faces; darker hooves.

## Court

Granite plinth with a plinth course and dressed cap, a cream stone kerbed bed and a low rose hedge round the plinth with red and pink blooms and hedge twig cards (near band only). The bed kerb is a closed ring of 12 barriers at hedge height.

## Budget and bands

| Mesh | Triangles | Band |
| --- | ---: | --- |
| Bronze, near | about 32,400 | 0-330 m |
| Bronze, far envelope | about 6,400 | 330-2,600 m |
| Plinth, kerb, hedge | about 750 | 0-1,500 m |
| Blooms and twigs | about 870 | 0-240 m |

Four meshes, four instances, about 1.6 MB. The far envelope is fitted to the near bounds by `Lod` so the switch at 330 m (horse under 2.5 deg tall) does not pop.

## Palms

Two palms of the resort west group stood inside the horse site ((-84.25, -733.83) under the chest and (-83.67, -742.15) under the quarters) and blocked the Q_3202 view. They now continue the facade row east of the Public House at (-66.0, -731.6) and (-62.4, -731.3), 3.5-4 m apart like the row, clear of the walk, the fence and the wall. No lamps were near the site.

## Approximations

- Survey scale carries about 5%; centre and bearing about 3.5 m and 10 deg.
- The left side and ears are never in frame; left anatomy mirrors the right and ears follow the head length (ear tips 15.4 m, above the survey's rough 13-14 m total estimate, which was not measured).
- The survey hoof points were met with the horse's own vertical plane, so lateral hoof placement (+-1.05 m) is anatomical, not measured.
- Bronze uses the Stone material with patina vertex colours: patinated bronze is matte, and Metal would darken it to about 30% albedo with mirror reflections.
- The rose hedge stands for the bougainvillea-like red and pink planting in the film; the plinth is hidden by planting in the film, so its granite dressing is a design choice.
- A handful of triangles folded inside the deepest creases (behind the flexed knee) are dropped after sculpting.
- Paving height under the court is about -0.1 m; the plinth and kerb run 0.35 m below grade so no gap shows.

## Checks (tests/MalazHorseTest.cpp)

Mesh validity and leaf-atlas guard; triangle and byte budgets; band continuity; outward winding (positive volume); height, length, belly and back against the survey; distance from every survey mark (muzzle, chin, tail tip, raised sole, hind and planted fore hoof) to the bronze under 0.9 m (measured 0.02-0.21 m); flat sole contact and nothing below the plinth top; site within tolerance; clearance to hotel, walks, carriageway and parked cars; nothing of other layers inside the bed; moved palms clear; barriers; clear sight lines and view cone from Q_3202, the west and the east documented cameras.
