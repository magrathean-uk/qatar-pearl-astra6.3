# Community sites and villa roofs

The [building review](continuation/Pearl-building-review.csv) lists fallback heights that warrant inspection. A mapped outline can indicate a compound, a shade structure or a sports court. Giving each of those a generic apartment façade distorts the view across the district.

The following exceptions in `src/CommunitySites.inl` use map identifiers, tags, position, outline and expected input height to detect the reviewed cases. A map update that changes the assumptions should prompt another review.

| Map way | Treatment |
| --- | --- |
| 771941770 and 771941771 | Prayer hall and adjacent minaret, checked as a pair |
| 1051624773 | Giardino sports facility with an open court, fencing and a low roof |
| 1041618363 | Gardener's nursery with a low shade structure and matching wall height |
| 771867667 and 513596531 | Substation buildings and service enclosure |
| Selected plots on Streets 180, 182 and 183 | Flat roof terraces on 31 pale-roofed villas. The red roofs and ambiguous plot retain their previous treatment. |

The aerial reference is the Qatar Centre for GIS imagery layer QATAR_2025_04_C050_PLE. See the [source credits](../assets/guide/Credits.txt). Only observed forms and estimates were carried into the model. Elevations, architectural finishes and some details are inferred. The 3.66 m nursery shade height is a modelling choice. The wall check samples every span below that height and checks the clearance at 4 m.

Run `bash tests/check-districts.sh` for geometry, wall coverage and budgets. Run `bash tools/measure/check-buildings.sh` to compare generated geometry to the input review. A difference between model peak and fallback height flags a site for visual review. It does not independently establish the actual height.
