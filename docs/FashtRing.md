# Floresta fountain ring paint (FashtRing)

The three-lane ring round the Floresta fountain (OSM way 151530851, 42 road nodes,
3 lanes, 10.2 m, closed; a separate 34-point area copy shares the ID) now gets the
same surveyed treatment as the Viva Bahriya ring.

References: isolaBend32 photogrammetry Q_9219, Q_9231, Q_9240; parkDev30
rawBend32/over.png and firstFasht32/Q_9240.png. The footage shows a solid white
line just off the island kerb, short dense skips on both lane lines and a pale
cream, unpainted kerb with turf behind it. The game had alternating black and
white kerb blocks and generic skips missing on large sections.

## Implementation (src/Roads.cpp)

`paintVivaRing` became `paintSurveyRing`, one implementation driven by a table
of registered sites (`PaintedRing`: way ID, node count, circle fit, ordered
centimetre FNV hash, kerb colour).

| Site | Way | Nodes | Centre (x, z) | Radius | Hash | Kerb |
|---|---|---|---|---|---|---|
| Viva Bahriya | 151530026 | 25 | 723.945, -215.842 | 29.93 | 0x3cb8a544 | .84 .78 .69 |
| Floresta | 151530851 | 42 | 1205.977, 46.289 | 29.397 | 0x2ec852cf | .82 .80 .74 |

Shared guards (fail closed): closed, pearl=road, highway=secondary,
surface=asphalt, one-way, no bridge or tunnel, 3 lanes, lane width 3.4, half
width 5.1, every node at y=0 and within 0.1 m of the fit (Floresta worst 0.086 m),
and the ordered hash. Any miss returns null and the ring keeps the generic paint
and striped kerb. Viva parameters and output are unchanged.

Floresta paint: edge line 0.17 m wide at r 24.847 (0.55 m past the 24.297 kerb
line), 87 and 98 skips of 1.16 m on the lane lines at r 27.697 and 31.097. Kerb
is the Viva profile in a slightly greyer cream, turf flush with the apron back,
no lip. Generic white skips in the two divider bands are retired first.

## Checks (Linux, tests/check-fashtring.sh)

Real map: 1220 paint triangles within 34 m, all surveyed (no generic or stray
paint left), single coverage through every mouth and the seam, dash/gap lengths,
paint 10 mm over asphalt with nothing above it, no paint over iron, 840 kerb
triangles replacing the striped ones, no change outside the ring and Viva paint
identical. Budget: +48 084 bytes, total 102 294 996 (< 98 MiB).
Negatives: way ID changed, one node moved 2 cm, surface retagged: all fall back.
