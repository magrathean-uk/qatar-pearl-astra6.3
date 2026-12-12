# The Abraj arrival

This updates the entrance described in [Landmarks.md](Landmarks.md). Keep the existing calls to `buildDistricts(scene,map)` and `buildLandmarks(scene,map)`. There are no new resources, draw passes or per-frame calls. Rebuild both translation units and include the new meshes when refreshing static lighting. The production camera, road geometry, traffic, collision data and map extract are unchanged.

## What the film fixes

I compared preview 7 with video 03, using [the road manifest](AbrajRoad.md) and the [survey calibration](Survey.md). At 3196 the tower marks sit above bands of silver glazing, with the lettered bridge caps in front. By 3204 the bridge cuts across the tall lower glazing. At 3208 the two low buildings already show distinct silhouettes. The short lens brings the wings into the edges of the picture at 3212 and 3216. These are Al Safliya and Street 100 views. Key 2 takes the separate through carriageway towards the trench.

The table gives the screen measurements I used. Coordinates are pixels in the provided 1280 × 720 film frames. Each frame number is four times the second. The building heights below are estimates in metres above the simulation datum.

| Control | 3208 | 3212 | 3216 |
| --- | --- | --- | --- |
| East corner of upper UDC offices | 805,343 | 883,249 | Outside frame |
| Top left of UDC nameplate | Partly hidden | 859,345 | 1084,131 |
| West roof corner of the green screen | Partly hidden | 312,409 | 125,332 |
| East roof corner of the green screen | Partly hidden | 372,433 | 262,383 |

To recover a direction, subtract the optical centre (640,360), divide by 860.55 and undo the radial coefficient −0.17094 by successive substitution. Rotate the resulting ray by the measured pose. I used crossings of horizontal bearings and intersections with the mapped street walls to estimate station and height. The side views constrain wall depth better than the distant approach. For example the UDC nameplate ends are about 54 and 89 m along the mapped frontage from the west. The top of the plate is around 31 m. The cooling screen gives front roof corners near (−1536,24,−248) and (−1498,24,−240). These estimates include several metres of uncertainty, particularly near the edge of the lens. Only tests use the reference cameras.

## Geometry and ownership

* **Tower 121 and UDC** retain the two 201 m crowns, all 42 occupied levels and the west and boulevard lettering. I located the shafts from the raised west marks at about 116 m, allowing for the depth of the bow. The original centres came from the bounding boxes of the irregular ground lots. The upper axes move approximately 14 m east relative to preview 7. The sign-level fit also moves 121 about 5 m south and UDC about 9 m north. The tower axes remain within their mapped lots. The ground floors taper independently to clear service way 1051187101 and the roundabout. The curved head, louvres and glazing bands at 14.37, 28.62 and 40.07 m meet the first setback at 46.7 m. The stone thresholds and skirts share the lobby profile. The UDC doors use the raised western end of `abraj::forecourt`. The north service street stays at zero.
* **539858477** carries the north offices. Deep mullions, shaded glass, a tall dark return and a roof trellis replace the generic grid. The long frontage steps down from the 43 m link through two setback office floors to the eastern end. The frontage is recessed at ground level to clear spur 1320404497.
* **489891797** carries the UDC wing. The lower shell follows the mapped rear returns. Its front rises through 10.42, 17.26, 24.06 and 31.51 m to the setback offices at 43.16 m and a 47.62 m link. I followed the door and louvre bays, the timber roof shade, the blue displays and the curved glass showroom. The red panel uses a plain sign surface and raised UDC, المتحدة للتنمية and UNITED DEVELOPMENT CO. lettering. The tower and the flat panel share the same UDC outlines. The plinth descends with the forecourt while floor lines remain level. The eastern return stays inside the bend of 617706982.
* **1033229107** is the separate District Cooling building directly beyond the north wing. Its visible corner is the green screen in the film. The rear corners remain mapped. The outer screen and stone frame extend forward from the industrial footprint to the measured front, with a glazed base beneath the fins. The office and retail wings retain their own ends and the intervening side road stays open.
* **Gewan** keeps the mapped 1034237765 arc, deck stations 78 and 190 m, four foundations supplied by Roads and all 80 stays. I used the different GEWAN and جيوان cap faces visible in the 4K frames, shortened the lower shoes, opened the low arch and added the small light housings, radial relief cuts and transverse brackets. Twenty bracket pairs and ten square centre lights hang from the existing −0.95 m soffit. There is no second deck. The new brackets reach about 0.35 m below the old underside. The earlier road-only clearance figure excludes them.

## Limits

The comparison uses original procedural geometry throughout. The changing adverts are represented by static blue and violet light panels with geometric motifs. The hand-drawn bilingual inscriptions, construction of the hidden returns, roof equipment, clearances between glass and trim, rib pitch and individual fixtures are interpretations. There is no portrait, footage, imitation body copy or added approach planting. The mapped deck still overlaps the top of the 3208 view later than in the film, by about 7 m of travel. The underside treatment leaves that registration alone. The comparison cameras omit radial distortion, which accounts for part of the remaining edge displacement. A new native capture with the complete world is still needed to judge Metal reflections, vegetation occlusion and shadows.

## Integration checks

The Linux test lane discovers `tests/check-podium.sh` through `tests/run.sh`. To run just the relevant scripts from the checkout with the same Hostman runner, use the following command.

```sh
~/dev/records/hostman/bin/hostman-run the-pearl-qatar -- bash -c '
    set -e
    bash tests/check-podium.sh
    bash tests/check-districts.sh
    bash tests/check-landmarks.sh
    bash tests/check-abraj.sh'
```

The podium check builds each of the three parcels in isolation, validates mesh winding and bounds, and tests low triangles against the full widths of nearby drivable road segments with 0.12 m lateral margin. It checks the front sill against the changing forecourt height, the two tower thresholds against their different grades and the lights against the local bed. The landmark regression separately clips the towers and bridge to the road clearance volumes. The route regression checks the existing Motion graph, including the trench and ramp. It does not use the new façades as collision input. Off the mapped carriageways the original building collision outlines can differ from the fitted glass and trim.

For the portable geometry comparison, run the same helper with `--get build/podium -- bash -c 'PODIUM_VIEW_DIR=build/podium bash tests/check-podium.sh'`. This adds Roads and writes the nine rectilinear 1280 × 720 PPMs, a through-lane view and a closer oblique look at the UDC fascia. The normal check uses the CPU depth buffer at 640 × 360 to verify the visible coloured surfaces from 3208, 3212 and 3216 with both towers and the curved span present. It omits unrelated city layers and Metal lighting. The eight surveyed positions of the west lettering use the separate distorted projection. The largest centre error was 9.57 px in the supplied frames. These measurements use the frames that informed the fit.

## Measured cost

The counts below are from the focused Linux runs on this map. Bytes count stored vertices and indices once. Draw counts use the production visibility and distance tests in the opaque pass. They exclude shadows, frame time and the other world layers.

| Scope | Before | With the fitted entrance |
| --- | ---: | ---: |
| Districts, stored mesh bytes | 85,482,288 | 85,781,580 |
| Districts, maximum triangles over 72 views | 571,559 | 571,798 |
| Districts, maximum batches over 72 views | 624 | 621 |
| Landmarks, stored mesh bytes | 12,252,000 | 12,589,968 |
| Landmarks, 3196 triangles | 306,538 | 302,822 |
| Landmarks, 3204 triangles | 288,274 | 294,044 |
| Landmarks, Key 2 test view triangles | 260,666 | 263,644 |

The three fitted Districts parcels together use 1,792,056 bytes in 11 meshes and 271 instances. Their peak is 26,010 visible triangles across the nine comparison poses, falling to 8,660 from the actual Key 2 start. The louvres, cooling fins and pergola blades are instanced. The fine grilles end at 190 to 220 m, pergolas at 295 m, fins at 405 m and secondary trim at 440 m. Geometry behind each screen remains in the permanent shell. The near and distant counts use the same placement and visibility code as the application.
