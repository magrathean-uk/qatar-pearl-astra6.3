# Pearl Boulevard eastbound slip merge

Eastbound from the Porto gateway the one-lane service slip 162348033 (the film's right-hand lane) runs beside the two-lane Pearl Boulevard 151542337. Both cross the canal on their own mapped decks, 188684803 and 151530854, then land on 188684804 and 151530855 and join where the three-lane 162348044 begins (−819.89, −478.91). The mapped centrelines are 12.8 m apart at x −1010 and 7.6 to 7.9 m apart over the canal, which leaves a 2.1 to 2.8 m gap between the inner road edges on the deck.

The generic build drew two kerbed carriageways and two bridges with a cream parapet, fascia and walk on both inner edges, so a wall stood in the live road at Q_8130 and the camera anchor (−859.056, −457.446) fell into open air between the decks. Survey frames Q_8040 to Q_8148 and `mergeClose22.jpg` show one asphalt surface: the planted divider ends at a kerbed nose, two long white lines enclose hatched chevrons, close to a pair of solid lines across one deck with parapets only on the outside, and the lanes merge on the landing.

## Road construction

`BoulevardMerge.hpp` is private to `Roads.cpp`. It checks all seven ways (vertex counts, anchor nodes, shared nodes, class, lanes, widths, bridge and layer tags) and that the slip chain carries 162348033, 188684803 and 188684804 with traffic and the boulevard chain carries its three ways in one direction (it is stored against traffic). Any mismatch leaves the generic road.

* Nose: the first slip section past x −1010 and the boulevard section closest abeam. The inner kerbs and walks run up to it; a 0.24 m kerb across the nose faces the hatched asphalt. West of it the planted divider is unchanged.
* From the nose on, the inner edge of both carriageways has no kerb, walk, gore, parapet, barrier face or far skirt. Outer kerbs, walks, parapets and rails are untouched.
* One asphalt sheet zips the two inner road edges together on their own section vertices, so it neither overlaps nor leaves a seam with either road. It ends where the slip chain is trimmed for the junction, 2.2 m before the edges meet, against the junction patch. Its triangles also enter the public footprint (`onCarriageway`).
* Over the canal a soffit runs from the slip centreline to the boulevard centreline 0.95 m under the deck, closing the joined deck between the two outer half soffits.
* Far band: the same sheet 2 cm lower and 0.3 m wider into both roads, the soffit, and every deck section kept in the far ribbon.
* Deck profile: Motion drives each bridge way on 8 m samples joined linearly; the generic deck used the smoothstep curve on 3 m sections, up to 72 mm off. Both deck ways now take Motion's profile at every section.
* Paint: from the nose the generic inner edge lines stop. Two solid 15 cm lines start on them and close linearly to a pair 0.44 m apart about the middle of the joined surface at the deck, which holds across the deck and the landing. Diagonal 40 cm chevrons every 6 m fill the hatched area on the approach while it is wider than 1.4 m. The generic lane dashes of 162348044 follow the junction. All paint goes through the usual drape.

No map, Motion, traffic, lane or public API changes. The marina service road 151536596 and the westbound carriageway are not touched.

## Linux measurements

Run `bash tests/check-boulevardmerge.sh` from the project root. It builds the real map twice, the generic baseline negating 188684803 in memory.

| Check | Before | After |
| --- | ---: | ---: |
| Cross sections slip to boulevard, deck at 0.25 m and approach from x −998 at 0.5 m (416, 78,638 samples) | 33,202 open, 38 raised | 0 open, 0 raised, 0 steps over 2 cm, 0 doubles |
| Same, far band | | 6 open samples (under 0.1 %) |
| Barrier faces between the carriageways on the deck | 34 | 0 |
| Outer parapets sampled on both deck edges | 42/48 | 42/48 |
| Q_8130 anchor | no deck | one deck at 0.455 m, nothing raised, on carriageway |
| Motion lanes on the two decks within 2 cm, centre (362) | 276 off | 51 off |
| Same, tyres ±0.806 and ±0.818 m (1,448) | 1,104 off | 204 off |
| Approach, landing and merge lanes in the site within 2 cm, centre / tyres | 29 / 112 | 22 / 88 |
| Far band under every lane sample | | 0 missing |
| Neighbouring traffic samples in the site (72,104) | | 0 regressions |

* Paired solid lines found on all 52 deck sections; both taper lines continuous on every approach section, 495 of them crossing a chevron. 2,412 paint triangles seated on asphalt.
* With the [slip profile](BoulevardShoulder.md) held at its generic width, every triangle outside the site box (x −1045 to −805, z −505 to −320) is byte-identical to the generic build, including the boulevard divider kerb wear west of the nose.
* Road meshes go from 102,018,852 to 101,943,204 bytes.
* Fallbacks: a shifted boulevard deck, a changed lane count, a removed bridge tag and a missing 162348044 each give the generic mesh exactly; the seven-way partial map keeps the fixture.

`check-hayrtaper`, `check-laneflare`, `check-roadpaint` and `check-roads` also pass.

## Open

* 51 centre and 204 tyre deck samples stay 2 to 7 cm off Motion, near the deck ends where Motion's lane paths blend into the level approaches. Not traced further in this slice.
* The map gap stays 2.1 to 2.8 m on the deck, so the painted pair sits in the middle of a wider joined surface; the real pair is closer to the boulevard lanes.
