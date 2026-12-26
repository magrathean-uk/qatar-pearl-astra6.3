# Community sites and villa roofs

The [building review](continuation/Pearl-building-review.csv) lists fallback heights that warrant inspection. A mapped outline can indicate a compound, a shade structure or a sports court. Giving each of those a generic apartment façade distorts the view across the district.

The following exceptions in `src/CommunitySites.inl` use map identifiers, tags, position, outline and expected input height to detect the reviewed cases. A map update that changes the assumptions should prompt another review.

| Map way | Treatment |
| --- | --- |
| 771941770 and 771941771 | Prayer hall and adjacent minaret, checked as a pair |
| 1051624773 | Giardino sports facility with an open court, fencing and a low roof |
| 1041618363 | Gardener's nursery with a low shade structure and matching wall height |
| 771867667 and 513596531 | Substation buildings and service enclosure |
| Selected plots on Streets 180, 182 and 183 | Flat roof terraces on 28 matching villas. The red roofs and ambiguous plot retain their previous treatment. |

The aerial reference is the Qatar Centre for GIS imagery layer QATAR_2025_04_C050_PLE. See the [source credits](../assets/guide/Credits.txt). Only observed forms and estimates were carried into the model. Elevations, architectural finishes and some details are inferred. The 3.66 m nursery shade height is a modelling choice. The wall check samples every span below that height and checks the clearance at 4 m.

Run `bash tests/check-districts.sh` for geometry, wall coverage and budgets. Run `bash tools/measure/check-buildings.sh` to compare generated geometry to the input review. A difference between model peak and fallback height flags a site for visual review. It does not independently establish the actual height.

The 26 December check found geometry for all 48 nearby sites. Six had roof peaks more than two metres from the fallback. Across all 445 entries without measured heights, 441 had individual geometry and four had a shared or suppressed footprint. The generated comparison is in `build/review/buildings-nearby.csv` and `build/review/buildings-untagged.csv`.

## Waterfront villas in the browser

The aerial view exposed two rows of unmapped homes. The browser landmark pass adds 18 north-western beach villas on Gewan and 14 around the southern coves. The centres and orientations in `web/CoastalVillas.hpp` follow the aerial reference. The two-storey floor plans, cladding, balconies, rooftop services and pool details are modelled estimates. They share six instanced meshes. The existing 13 red-roofed houses on Street 151 are separate.

The additions are visual, with no change to navigation or the original map file. Recheck the plots after updating the map. Run `bash tests/check-coastalvillas.sh` to verify mesh winding, lot separation, dry land and clearance from road centrelines and other mapped buildings.
