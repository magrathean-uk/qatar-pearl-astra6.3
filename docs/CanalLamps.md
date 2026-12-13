# Canal lamps: Street 201 over the Qanat

Film 01 (Q_0882..Q_0924) drives north over the Qanat crest on ways 256499053, 256498981 and 256499042. Tall black
single standards line the west pavement; the east verge carries no lamp between the surveyed pair at z -794 and the
second crossing. The simulator had continued the key 1 street-lantern rhythm (18 m) up the east verge of the rise and
had no lamp on the west pavement. `src/CanalLamps.hpp` replaces that one lamp run.

## Survey

`builds/scripts/measureLampShare25.py` triangulates the lantern heads a..e from 4..9 frames each (0.7..3.7 px mean
residual) and reports each as a station along its way, measured northbound, and a lateral offset (negative left).

| Head | Way | Station (m) | Solved offset (m) | Placed offset (m) | Foot y (m) | Glass over deck (m) |
|---|---|---|---|---|---|---|
| a | 256499053 | 178.57 | -6.14 | -4.54 | 1.353 | 7.48 |
| b | 256498981 | 6.97 | -7.14 | -4.54 | 2.301 | 7.48 |
| c | 256498981 | 33.98 | -7.24 | -4.54 | 2.406 | 7.48 |
| d | 256499042 | 16.14 | -5.96 | -4.54 | 1.772 | 7.48 |
| e | 256499042 | 38.37 | -5.78 | Garden201 standard, -5.83 at s 37.24 | -0.105 | (Garden201) |

The solved offsets carry the film's known lateral drift and land on or beyond the parapet (its face is 5.74 m from
the centreline). Each head is therefore centred on the rendered west pavement band: road half width 3.10 m, kerb
0.24 m, half of the 2.40 m residential pavement. The foot sits on the crest paving at the centreline grade plus the
Roads pavement top (0.124 m) and crossfall (1.5 %). The glass centre is 7.48 m above that deck.

The standard is the causeway lantern (`MalazLanterns.hpp`), the same tall single black standard Garden201 uses for
the west pavement further on, scaled to put its glass centre (7.625 m) at 7.48 m (scale y 0.981). Without the causeway
kit the single street lantern is stretched to the same glass height, as in Garden201. Contact radius 0.17 m.

Head e is the near west standard Garden201 already places 1.13 m from the solve, on the lower paving outside the
parapet where the deck comes down. CanalLamps never adds e; a lamp within 5 m of a head (Garden201Test's single
contact radius) counts as that head.

The low path lantern in garden 1035999942 (pLantern, s 17.02, d +11.00 on 256499042) solved 4.25 m east of walk
772666895. It stands beside the walk at the path-furniture offset (half width 1.0 + 0.9 m) on the side of the solve,
2.35 m from it, on the lawn at -0.055 m: the park lantern stock, glass 3.69 m above the lawn.

## Removed

The two inferred street lanterns on the east verge of the rise, (-359.96, -828.05) and (-356.89, -835.53), lose their
instances, contacts and night pools. Removal matches the street-lantern stock between z -800 and crossing B, east of
the kerb and within 6.3 m of the rise ways 256499053 and 256498981. The surveyed street and path lanterns at z -794,
the crossing fixtures (StreetLife) and the garden lamps stay. On the descent (256499042) Garden201 already removes the
generic east lamps by seat and keeps them as its fallback, so CanalLamps leaves that way alone.

## Order and hookup

`canallamps_place::place(c)` runs in `landscape::pack::populate` right after `garden201::place`, before the Corso,
clock garden, Medina, Nobili and boulevard sites, so no earlier placement changes. It reuses the shared lamp meshes
(no new mesh). Parked cars supplied through `landscapeAvoid` win: a car within 2.2 m of a head leaves it empty.
The hookup patch includes the header with `PEARL_CANALLAMPS_PLACE` beside `BoulevardLamps.hpp`.

## Tests

`bash tests/check-canallamps.sh` on Linux (`--related` adds the verge, verge clearance, landscape and Garden201
checks; export `VERGE_MIN_GREEN=9900`). It checks each placed head against an independent projection (station and
lateral within 5 cm), the foot ring on the visible Pavers within 13 mm, the night source exactly 7.48 m over the deck,
two LOD bands with no low geometry on a carriageway, Garden201's standard as e, no contact, mesh or pool left at the
two removed seats and no lamp on the east verge of the crest, the surveyed pair at z -794, the path lantern on Grass
clear of the walk, no two lamps within 3 m round the crest, Motion keeping all six contacts clear of parked cars, a
reserved car emptying head b, and a deterministic rebuild.

Two older expectations encoded the inferred placement and were narrowed: `VergeTest` now requires exactly the two
surveyed lamps in the park patch (was 3..5 including the rhythm); `LandscapeTest`'s crest check still refuses lamps
in the west parapet but accepts a foot wholly on the pavement between kerb (3.34 m) and parapet face (5.74 m).

## Open

- Garden201's e glass is 9.03 m absolute, 8.2 m over the deck, against film 01's 7.65 m. Left as Garden201 owns it.
- The key 1 left lantern at s 151.34 on 256499053 (-381.49, -796.58) coincides with the survey's "base" head (8.02 m
  glass) but remains the short street lantern; it is outside this run.
