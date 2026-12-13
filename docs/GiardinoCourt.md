# Giardino court on Pearl Boulevard

Way 1430847217 is the five-sided apartment building on the outside of the Viva Bahriya turn, around (777, −277) metres. The OSM extract gives 35 levels and no height. Applying the usual 3.4 m per level plus 1 m produced a 120 m glass tower. In the earlier circleVisual26 simulation at Q_8904 the tower runs off the top of the frame. The levelled film shows sky above a low ivory block.

## Height estimate

The eastCircle26 reconstruction in `vistaHomes26.txt` contains 3,956 nearby feature points, including foreground and construction work. The 95th percentile of that broad sample is 30.78 m. The separate wall samples in `gableEast26.txt` use the dominant depth within 5 m of each mapped edge, keep points within 1.8 m of that plane, and exclude heights below 1 m.

| Edge in map order | Length | Plane offset outwards | Hits | p95 | p98 |
| --- | ---: | ---: | ---: | ---: | ---: |
| West front from (745.37, −294.16) | 35.0 m | 2.9 m | 777 | 29.0 m | 30.6 m |
| East front from (766.80, −266.44) | 34.4 m | 2.2 m | 1,605 | 26.4 m | 28.8 m |
| East return from (794.44, −245.98) | 26.8 m | 2.5 m | 94 | 19.5 m | 19.6 m |

The estimated crown is **30 m** with a ground floor and six upper storeys at full height. [The Pearl's Giardino Village schedule](https://www.thepearlqatar.com/en/Inside-the-Island/Projects/List/Giardino-Village) includes G+6 among the district's low-rise plots. It gives no height for this parcel. The depth offsets inform the rectifications. Registration and construction screens make them uncertain as ground positions, so the walls stay on the five mapped edges.

## Elevations

* In `Faces26/Giardino-0-8892.jpg` the short west terraces climb to two tall green lights and a darker bronze bay. The lower stone belt sits near 9.5 m. Across the bend the belt rises one floor with an open lattice on the balcony rails.
* `Faces26/Giardino-1-8922.jpg` and levelled `Q_8904.jpg` give the central upper row, the staggered green insets and the broad cream piers. In `Q_8976.jpg` three distinct steps descend to the east. Each step runs through the roof and ends in a solid riser.
* `Faces26/Giardino-2-8999.jpg` shows horizontal galleries beside a blind end wall. The lens stretches that edge. The extent of the galleries, the bays hidden by scaffolding, the rear and the terrace depths are inferred. The permanent model omits cranes, scaffolding and planting.

## Integration and repeatability

`tools/survey.py` changes only `pearl:height` for the original 35-level way at the inferred 120 m. The source `building:levels` and coordinates stay intact. Districts uses seven levels for this corrected site even if a changed ring falls back to generic geometry. The special builder requires a single matching ring, allowing a different starting corner and winding. It takes the place of the generic walls and roof. The same shell survives both viewing distances. Repeated openings switch from recessed glazing and guards to flat panes at 360 m, with common bounds.

Apply the companion `hook.patch` to `src/Districts.cpp` before testing or baking. It includes the private header, corrects the Site level count and dispatches the single piece. No public declarations change. The horizon baker reads the map height over the entire footprint. The geometry-based passes see the actual stepped roof. Regenerate the derived lighting with the integrated map and geometry.

On Linux, `bash tests/check-giardinocourt.sh` builds the isolated court and compares whole-district budgets with the old 120 m control. The camera checks use the levelled Q_8904 and Q_8976 poses at 832 × 468. They cover the silhouette and visible glazing without Metal, other layers or baked light.

For the optional byte comparison, use the survey environment from [map.md](map.md) and the unmodified map from the same baseline as the extract.

```sh
SURVEY_PYTHON=/path/to/survey/python bash tests/check-giardinocourt.sh pearl-wide.osm.pbf pre-correction.map
```

The rebuilt file must match the shipped asset byte for byte and differ from the baseline only in the derived height of that one way. No reference frames, PBF or survey runtime are shipped.
