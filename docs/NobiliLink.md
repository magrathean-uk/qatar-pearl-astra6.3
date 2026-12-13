# Nobili to Teatro, Corso Venezia

Southbound, cross the canal beside Restaurant Row on 256498983. The cream pedestrian link crosses 256498987 just beyond the joint. It runs between Nobili Palazzo 1 on the east (772373819) and Teatro Palazzo 4 on the west (912649427).

## Registration

[Drive 22 at 47:02](https://www.youtube.com/watch?v=3_aMOYazBf8&t=2822) shows the approach, the pierced balustrade and the passing underside. I used Q_8456, 8461, 8464, 8466, 8469, 8471, 8474, 8476 and 8479, the rail and span crops, the Venezia aerial and the supplied camera triangulation. The existing native views at Q_8448, 8465 and 8471 are approximate viewpoints. No imagery is shipped.

The camera fit uses 19.25 m as its scale. It gives roughly 2.4 m between piers and about 2.6 m between the survey lens and the centre underside. The absolute elevation, shallow crown, depth, hidden reverse face, bearings, lantern profiles and small soffit lights are interpretations. Both street faces use the visible approach's proportions.

| Feature | Model in metres |
| --- | --- |
| Terminal post axes | x −648.585 and −629.335 |
| North and south fascia planes | z −644.82 and −640.34 |
| Eight equal bays | 2.40625 each, 4.48 deep |
| Panel underside at the station lines | y 3.92 at either end, 4.07 at the crown |
| Solid front band and total to rail top | 1.15 and 1.72 |

The west wall stops at (−648.71, −641.56), behind the leading edge. The landing returns south into the building and bears on its last 1.2 m of overlap. The east landing extends through the slanting frontage. Neither has a foot on the street or pavement. Districts retains both buildings.

## Construction

`buildLandmarks` appends the kit only when both road traces, their shared junction, the canal bridge tag and the two supporting façade edges match the [map](map.md). Both bearings must lie inside the closed 17- and 6-vertex building rings. Removing any of the four ways, duplicating a way, moving a frontage or cropping either outline suppresses the link. Recheck the fit if a new map resamples these ways or adds a surveyed grade.

Each span is rolled to its chord. The paired solid parapets carry mitred limestone panels, a projecting fillet, thirteen turned balusters per side and a moulded handrail. Square posts stay vertical and continue as ribs across the soffit. Between the ribs, ten courses of bevelled blocks sit over recessed mortar with a half-block stagger. Alternate posts carry dark lanterns on both sides. The shades and small underside lenses use the existing emissive `Lamp` material. They do not register extra landscape street lights. Stone, concrete and metal use the existing material paths.

The bays, rib pairs and lanterns share three pairs of meshes. Their distance bands meet at 54 m with common bounding centres. The second band retains openings, panel relief and lantern silhouettes to 430 m. Two fitted end pieces stay in both bands. The link uses no dynamic objects, barriers, new shaders or runtime assets.

## Portable verification

Run `bash tests/check-nobililink.sh` on Linux. It damages copies of the site, measures both distance bands from transformed triangles, clips the underside to the kerb lines, checks bearing contact and compares the full landmark build with a control missing the road identifier. Set `NOBILI_VIEW_DIR` to a directory to add nine CPU views with both mapped buildings, both roads and nearby streetlights. These omit terrain, the remaining city, textures, shadow maps and Metal lighting. The 100 m view uses a narrow field of view for inspection.

The kit adds 582,840 bytes of vertex and index data across eight meshes and 52 placements. The detailed geometry has 63,482 placed triangles and the distant geometry has 7,362. Both leave 4.007 m over the level carriageway. The lowest light lens is 3.866 m above the road datum outside the carriageway.

The site requires the surveyed 3.75 m minimum over the crossing. The existing `tests/LandmarksTest.cpp` clearance check instead requires 4.90 m over the full length of 256498987. The local interval from z −646 to −639 contains the entire link, including its projecting trim.
