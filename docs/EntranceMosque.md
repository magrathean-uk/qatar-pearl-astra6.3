# Hamad bin Jassim bin Jaber Al Thani Mosque

`buildDistricts(scene,map)` builds the ensemble once when the three building polygons of OSM relation 13892996 are present. The header uses Districts' existing shared bounds for distance variants. Rebuild Districts and include it in the next lighting bake. No new calls, textures or runtime resources are needed.

## Registration

[UDC's December 2023 opening announcement](https://udcqatar.com/en/Media-Room/Press-Releases/2023-27-12-Inauguration-of-Hamad-bin-Jassim-bin-Jaber-Al-Thani-Mosque-at-The-Pearl-Island) gives the New Baroque design, roundabout setting and heights. The extract retains its construction tag and 10 m default. The model takes 47.30 m and 63.77 m as the two finial heights above street level.

* Two 19-point rings share a cut through the circular opening at (−1292.56, −11.11). Their outer corners give four vaulted ends. The three-light front runs from (−1290.37, −40.01) to (−1313.24, −32.71) facing north-north-west. The lead cap spans about 25 m. Its 96 raised seams share the roof skin.
* The eastern rectangle is the lower court, about 35 by 42 m. Its north-west corner locates the shaft at (−1266.66, −34.73), on the left from Street 100. The two rows of arcades recede behind the end piers. The eastern ground-level detail stays inside the mapped outline where the perimeter pedestrian path already overlaps it. Motion retains the original map polygons.
* The photographed clock and jets stand inside roundabout pond 446414603. The location (−1322, −158) within that pond, the clock height and the jet pattern are estimates. The hands and jets are static. Terrain supplies the water. No new fixtures stand on a traffic lane or footpath.

I used video 02 at 114, 119, 124, 129 and 130.3 seconds and video 03 from 3220 to 3255 seconds. The paired crops of [The Peninsula photograph](https://thepeninsulaqatar.com/article/28/12/2023/new-mosque-at-the-pearl-island-unveils-baroque-style-architecture-in-qatar) inform the arched glazing, grille, cornices, gallery and clock. The back elevations, screening, rib spacing and depths are inferred. All geometry is procedural.

## Portable check

Run the two relevant scripts on the Linux test lane from the checkout.

```sh
~/dev/records/hostman/bin/hostman-run the-pearl-qatar -- bash -c '
    set -e
    bash tests/check-entrance-mosque.sh
    bash tests/check-districts.sh'
```

The first script checks mesh validity, duplicate triangles, clearances, three foundations, trim, dimensions and distance joins. Four film picks at 832 × 468 give a maximum tip error of 3.78 pixels with the [survey lens](Survey.md) and estimated road poses. The same frames informed placement. The six CPU views isolate this parcel and the clock at driver height. Set `MOSQUE_VIEW_DIR` to an existing directory to save them as PPMs. They omit traffic, vegetation, other buildings and Metal lighting.

The complete ensemble stores 2,111,760 bytes across 21 meshes and 56 instances. The focused check counts all triangles in range before frustum culling, including the clock behind the camera. That gives 52,960 nearby and 6,732 from the Abraj start. Fine trim ends at 540 m and each structural pair switches at 790 m with one shared centre.
