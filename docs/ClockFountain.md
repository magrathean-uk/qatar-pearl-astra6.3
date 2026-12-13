# Pearl Boulevard clock and spray

This replaces the estimated clock and static ring in [EntranceMosque.md](EntranceMosque.md). The [camera survey](ClockBasin.md) and its [twenty targets](ref/ClockBasin.csv) give the layout. The distant heads partly hidden in the film follow the survey's estimated spacing.

## Installation

`buildDistricts` already places the entrance ensemble when all three mosque polygons are present. It now furnishes the raised pond only when the closed water way 446414603 matches the 27-point survey and contains the entire clock and all sixteen spray footprints. Terrain supplies the water at +0.245 m and the coping at +0.325 m. The clock adds no water surface, planting, collision geometry or simulation state.

The axis is (−1317.5, −154.0). Engine yaw −0.192 rad takes local +X east and slightly north. The stone top extends from −7.25 to +7.25 m across and −3.00 to +5.40 m along local +Z. Its lip is 0.20 m above the water. A low rectangular brass step carries the clipped octagonal base and fluted shaft. One casting repeats four times around the head. The cream dials are centred at +12.45 m, with fixed hands based on Q_4791, raised Roman numerals, bezels and paired scrolls. The finial ends at +14.75 m.

## Water

Three shared meshes rise 2.62, 2.78 and 2.93 m above the pond. The [Medina](MedinaSpray.md) flight equation gives the vertical trajectory. An estimated 0.525 m downwind displacement builds quadratically from a vertical launch. As the water slows, the stem broadens and breaks into separate droplets. Equal intervals of flight time concentrate the spray near the summit. Foam tips and broken ripple arcs pick up the delayed glints at the landing. Spray ends at 116 m and the clock at 840 m.

The existing vertex animation reads static Paint with U from 3300 to 3302.25. The extra interval accommodates flight plus ripple travel. V keeps the shared Jet, Drop, Foam and Ripple encodings. The original world position must lie within one metre of an outlet and between +0.23 and +3.30 m. The five original pools and the splash court keep their own intervals and bounds. The same travelling highlights, local movement and normal changes run in the existing draw paths. No frame update or extra render pass is needed.

## Checks

On Linux run `bash tests/check-entrance-mosque.sh` with the map and CSV. The fixture measures the emitted geometry against the CSV, verifies flight times and clearances, tries missing and malformed ponds, and checks that all sixteen jets register in one depth-buffered view from the southern approach. Set `MOSQUE_VIEW_DIR` to an existing directory for the isolated CPU projections. They omit Terrain, foliage and Metal lighting. The Districts budget check is `bash tests/check-districts.sh`.

On Mac run `hostload run --pool xcode --size small --strict -- bash tests/native-medinaspray.sh`. This exercises the production vertex code on the GPU. Compare the integrated driver views against Q_4773, Q_4791, Q_4800, Q_4818 and Q_4827 with time advancing.
