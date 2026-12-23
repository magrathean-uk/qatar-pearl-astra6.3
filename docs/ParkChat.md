# Park conversation on the eastern lawn

Drive 23, Q_9064 to Q_9074. Four adults stand talking on the park grass above the green cycle lane, right of the outgoing Pearl Boulevard leg (EastLawn s 2467.10, right d 15.65). The positions come from five moving cameras in setChat32.txt; people33.jpg and Q_9072 show the group. No video faces or new models are used: the four are existing StreetLife standing people with existing outfits.

| Who (survey) | Outfit | x, z (m) | Moved | Scale | Role |
| --- | --- | --- | ---: | ---: | --- |
| White thobe | 0 white thobe | 942.52, -140.96 | 0 | 1.03 | speaking |
| Dark suit | 4 navy polo (nearest dark dress) | 941.66, -140.71 | 0 | 0.98 | listening |
| Second white thobe, behind | 1 cream thobe | 942.21, -139.74 | 0 | 1.01 | replying |
| Pale shirt, dark trousers | 3 white shirt, dark trousers | 941.08, -139.98 | 0.33 m | 0.96 | listening |

The triangulated pale shirt stood 0.61 m from the suit, so it steps back 0.33 m to give shoulder room. The centre spacing is 0.90 to 1.74 m. Each person faces the middle of the group, turned 0.12 to 0.26 rad off it. All stand at y = -0.055 on the grass.

## Integration

src/ParkChat.hpp is header-only. `parkchat::members(map)` returns the four, or nothing unless the site control matches. This requires park way 1033522181 (closed, leisure=park, 22 points, first vertex at 869.43, -95.99), Pearl Boulevard leg 151530016 (secondary, 14 points, vertex 8 at 963.72, -147.72), each member inside the park ring and each at least 14 m from the road line. StreetLife adds them as standing people after the Medina standers and before the walkable sweep (three lines). They are appended last, so other people's animation seeds are unchanged.

Animation is the shared standing pose: feet planted, small sway, light arm gestures for the two talkers. The gesture rate is shared by every StreetLife stander. Only the phase differs, set by the person's index. On the supplied map the four are people 106 to 109. Speaker gesture correlation over 41 to 60 s is -0.43, and sway phases differ by at least 1 rad.

## Checks

Run `bash tests/check-parkchat.sh` in a Linux stage with src/, the test, tests/check-streetlife.sh, tests/StreetLifeTest.cpp and assets/pearl.map. It builds Terrain, Roads, Landscape and StreetLife and checks the following:

- TerrainField is Grass at -0.0550 under every 0.45 m disc, with a 0 mm spread. The ground mesh under each person is Grass at -0.0550.
- There is no paving within 0.6 m and no carriageway, trench, building or water.
- The nearest Landscape trunk, lamp or bench is 4.88 m clear. No static triangle lies within 0.36 m of a centre between 6 cm and head height.
- The nearest other pedestrian is 540.9 m away over 0 to 120 s.
- Feet drift at most 0.024 m (sway) and soles sit on the ground. Headings are fixed.
- The test checks distinct outfits, varied scales, separation of at least 0.86 m and movement of no more than 4 m.
- A moved park vertex, a shortened boulevard leg, a missing leisure tag or an empty map removes the group, including after a StreetLife rebuild.

With `--adjacent` the script then runs tests/check-streetlife.sh.

The tree the cameras placed at 944.08, -139.85 is not in the Landscape layer; nothing stands within 4.88 m of the group in the scene.
