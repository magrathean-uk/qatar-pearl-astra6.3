# Wheel contact on the Qanat crossings

All heights are in metres. Motion still selects a road tier from the previous height, distance and segment overrun. Only after this selection, a wheel on either graded canal crossing uses the detailed road stations. This keeps an unrelated upper or lower road reachable. Traffic lanes, steering, the surveyed heights, the wheel travel limit and the road barriers are unchanged.

## Why the tyres moved

At Street 201 (-365.24, -819.46), the sloping street and a garden driveway both qualify for the shoulder search. The driveway runs across the slope. Projecting onto it costs no longitudinal overrun, and its lower elevation fits the lagging hint. The old query returned 0.8948 with a 0.91 hint and 1.2064 with a 1.23 hint. The emitted asphalt is 1.2065 in both distance bands. Losing the driveway candidate abruptly on ascent caused the step. Elsewhere in the two T junctions the generic polygon triangulation also connected the lower driveway directly across a wheel track, cutting up to 0.136 off the through grade.

Corso Venezia is way 256498983 at the V start. Its 44.18 m smoothstep used six linear intervals for motion and fifteen for the detailed surface. At (-639.52, -697.79) the six-interval curve gave 0.1151 and the asphalt 0.0544. Both rays reproduce this peak. The old measurement also included a coarse ribbon hidden at driving distance. At the south joint that ribbon can be 0.043 above the near surface.

## Measurement

`tools/measure/tyre_gap.sh` uses the same instance distance test as RenderScene, from the measurement frame's eye to the transformed mesh bounds centre. The CPU ray still includes raised paint, excludes overhead surfaces more than 0.6 above the tyre and does not simulate GPU visibility. `mesh all LODs` retains the old unrestricted player ray. `mesh pre-hit` ends before the first impact. The older `player clean` measures against Motion and resumes a second after a hit, so it can include stalled frames.

The forced Street 201 script overrides the driver's throttle to target 50 km/h on a 40 km/h road. Its baseline had five hits and ended stationary before the crest. The pre-hit seated sample alone gave p95 0.059 and maximum 0.312. Including the stalled tail reduced p95 to 0.007. Use complete normal crossings for acceptance.

## Fit and coverage

The two driveway openings now triangulate from a point on the through street's outer asphalt strip at the junction height. This keeps the lower corners outside the wheel tracks and preserves each existing mouth and return. A perimeter visibility check rejects a folded fan. The road query stores only non-flat spans of the four through ways, sampled once during graph construction. Each bend shares a transverse cut between neighbouring spans. The 3 m panel limit matches Roads. No scene mesh lookup, per-query allocations or changes to lane subdivision are needed.

`bash tests/check-canaldeck.sh` builds Roads and Motion on the production map. The independent rays check the actual near asphalt at 5 cm spacing beneath both tracks in both lanes, then include the paint when measuring the lowest emitted seated tyre vertex. The drives use ordinary unmodified autopilot at 120 Hz with road barriers, parked cars and no moving traffic. A separate stacked-road control places an 8 m road across each actual bridge and checks both tiers and reinitialisation.
