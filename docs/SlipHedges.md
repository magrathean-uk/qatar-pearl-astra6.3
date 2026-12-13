# Slip hedges: clipped hedge on the right-hand lawn of slip 162348033

Drive 23 (boulevardRoll22), Pearl Boulevard west slip, from the welcome garden past Tower 8 to the trees at s 320.
Code: `src/SlipHedges.hpp` (node table and piece maker, portable), placed by `src/BoulevardGarden.hpp` with the
kit's Abraj island hedge template (`Kit::ab[8]`). Test: `tests/SlipHedgesTest.cpp`, `tests/check-sliphedges.sh`.
Frame and units as `docs/SlipSurvey.md`: s along the slip from the start of way 162348033, d positive to the right
(the lawn), heights above the road.

## What changed

- The old `kLawnHedges` (four straight 0.70 m rows at d 6.0..6.4, 4 m pieces) are replaced by five bent runs of
  clipped deep olive hedge (tint 0.80/0.88/0.66) whose front face follows the survey, about 1.15 m deep, with tops
  1.2..1.65 m above the road and a few centimetres of deterministic wander per piece.
- The open lawn of Q_7979 (s 146..166) is kept open. From s 166 to s 320 the hedge runs well back (mean front d 9.6),
  with a measured shoulder forward to d 7 at s 238..250 and under the ficus at s 293..304.
- Every run starts and ends with a 1.2 m end piece, 0.16 m lower and 20% narrower, front face kept (chamfered end).
  Ends also bend back where the film shows it (s 142..146, s 166..170, s 250..255, s 276..282, s 304..320).
- Paths, crossings, trunks, poles and parked cars split a run: the centreline is sampled every 0.8 m and must keep
  its half width plus 0.2 m clear of every solid, 2 m off any carriageway, 0.4 m off paths, and inside the lawn ring.
  The piece on either side of a gap takes the chamfered end shape.
- The six red, white and pink ground beds (`kLawnBeds`, s 66..261, d 4.85..4.95) are removed: the survey found no
  low bed there and the overlays put the markers on the kerb or grass edge. The colour candidates at s 197..199 and
  s 344..355 are 0.5..1.8 m tall (shrubs or crowns) and are not relocated as ground beds. `kLawnBeds` stays as an
  empty table so `tests/BoulevardShoulderTest.cpp` still compiles.
- Nothing is placed at s 322 or beyond (tower gap, walk, the kerb planter at s 365..370, the fan palm lawn), nor
  behind the bridge.

## Ground

The measured lawn is a berm 0.5..0.6 m above the road; Terrain's lawn here is flat at y -0.055 (measured under every
piece by the test). A grass backing under the hedge would need a new private mesh, and the BoulevardGarden test
counts every private mesh after the bed body as an end cap, so the hedge keeps ground contact on the current surface
and reproduces the measured top lines instead: the seat is 3 cm under the lawn and the height runs from there to the
top above the road. The hedge is therefore 0.6..0.8 m taller above the turf than the real one above its berm, and
its tops match the film from the driver's eye.

## Evidence per run (front d, top above road)

| run | s | front d | top | source |
|---|---|---|---|---|
| A | 57..96 | 7.3, 6.7..6.8 | 1.27..1.30 | CSV face 82..88 (6.71..6.76, top 1.27, medium); sweep 58..66 d 7.0..7.7 |
| B | 102..146 | 7.8, 6.4, 7.0, 6.4, 6.87, back to 8.4 | 1.25..1.60 | CSV faces 130..142 (kink 7.0, 6.4, 6.87); sweep 106..110 d 6.3..7.1 high band; anchors top 1.65..1.69 at s 103..106 |
| C | 166..196 | 11.2, 9.7..10.6 | 1.30..1.42 | sweep 162..190 d 9.3..10.2 (0.85..1.25 m); Q_7979 and Q_7986 (open lawn, hedge far back, rounded west end) |
| D | 204..255 | 10.2, 9.2..9.6, 7.0, 9.0 | 1.42..1.50 | sweep 206..232 d 9.4..11.5; 238..250 d 6.6..7.6 low and 7.9..8.7 high; Q_8005, Q_8016 |
| E | 258..320 | 11.6..12.4, 9.6, 6.6..7.0, 11.2 | 1.22..1.55 | sweep 266..278 d 11.3..13.3, 282..290 d 9.1..9.8, 294..302 d 6.4..6.8; Q_8036, Q_8045 to the face at 319..323 |

Tops in C..E are not measured faces: the camera is level with them in Q_8016 (top about 1.5 m), and the sweep
anchors at s 103..106 read 1.65..1.69. The low-confidence CSV rows (135..142 and 319..323) and all candidate step and
flower rows are used only as context, not as anchors.

## Checks (tests/SlipHedgesTest.cpp, real map, against a control build with the site disabled)

- Measured anchors: s 82..88 front 6.74 +-0.25, top 1.27 +-0.12; s 130..135 front 6.70 +-0.40, top 1.45 +-0.12.
- Sweep anchors (front only): eight bands from the table above, tolerance 0.5..0.9 m.
- Signed positions: every front beyond d 5.6, none in s 148..164, none at s 323 or beyond, back within d 14.5; mean
  front over s 160..320 beyond d 9.
- Shape: tops 1.0..1.75 m, top wander between neighbours, a bend of at least 0.25 rad off the slip, at least eight
  narrowed ends.
- Ground: no hedge vertex above the ground anywhere under a piece, seat at most 0.12 m under the lawn, footprint on
  Grass or Land.
- Clearance: every lawn trunk, palm and pole at least 0.1 m outside each piece's footprint.
- Budget: no new meshes, mesh bytes not above +100 KiB, both LOD bands present, no ground beds or other low planting
  added on the open lawn.

Result on the real map: 48 pieces, 203 m, fronts d 6.40..12.4 with backs to d 13.5, tops 1.14..1.65 m, 18 narrowed ends, trunk gap
0.60 m, mesh bytes -28560 (the bed instances went), BoulevardGarden instances +398 of its 420 budget.

## Caveats

- The hedge depth (1.15 m) is a visual estimate; the survey cannot measure it from the road.
- 5 m body pieces are a budget choice (BoulevardGarden's +420 instance cap); a trunk therefore opens a gap of up to
  5 m. Shorter pieces would need that cap raised.
- Native photo checks of Q_7956, Q_7974, Q_7995, Q_8025, Q_8034 and Q_8076 are with the lead.
