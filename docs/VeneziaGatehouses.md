# The gatehouses at Corso Venezia

Look from Street 201 towards both lions, then turn into the Corso. Two white pediments should show behind the near lion. The QANAT QUARTIER stone marker is on the paved triangle between the slips. It passes out of view on the left before the counter, notices and second pane come into view round the chamfered pier.

I used the paired comparison in `corsoShots19`, the drive stills W_2072, W_2074, W_2084 and W_2087–91, and the Qanat turn Q_4139–52 and Q_4177–81. W_2072 gives the near pair. W_2074 and Q_4152 resolve the words, centre badge and stepped coping. Q_4179 and Q_4181 give the two windows, utility notices, ochre finish, corner and metalwork. The source frames stay outside the repository.

## Fit in metres

The [lion bases](VeneziaLions.md) are the two origins. Inward is approximately (−0.771, −0.637) in XZ. Outboard is (+0.637, −0.771) at pier 1 and reversed at pier 0. The buildings stand on the local grade of −0.105 m. The marker has a separate pavement datum.

| Element | Inward | Outboard |
| --- | ---: | ---: |
| Near pair, pier 0 | 2.94 to 6.08 | −2.58 to +2.58 |
| Far counter at pier 1 | 5.10 | −4.40 to +0.55 |
| Far drive-facing window | 5.10 to 7.42 | −4.40 to −5.20 |
| Far shutter return | 2.62 to 5.10 | +0.55 |
| Splitter marker from pier 1 | −5.71 | −10.94 |

The far counter opening is 1.93 by 1.24 m, with its sill 1.08 m above grade and glass recessed 0.18 m. The corner coping projects to 4.39 m inward. The near footprint, unseen backs, angle of the side window, sign seat, colours and small hardware are estimates. I fitted the rear corners to the actual paths. The angled side window leaves the original shade tree behind it. The notices reproduce the blocks, pictograms and visible 991. The smaller text is indistinct.

## The splitter

The Q_4146–56 approach and the Q_4168–78 turn place the marker in front of the lions. The trial centre at (−295.13, −959.71) put part of the old wide foot on the seam between paving returns. The fitted centre is (−294.887, −960.039). Its long edge follows the 15.90 by 4.07 m vector along slip 1029062025. The coping measures 3.25 by 0.54 m. The nearest corner clears the mapped carriageway by 1.468 m, leaving over 1.20 m beyond the kerb. The turn arrow stays separate.

The three pavement returns vary from Y 0.141 to 0.154 m under the marker. The lower edge follows the slip's 1.5% crossfall, bedded 55 mm below the 0.147 m datum. The first level step is at Y 0.262 m and the top is at Y 1.122 m. The cut letters project from the recessed course. Following the mapped kerbs puts the name about 80 pixels left of its filmed position in Q_4152. In Q_4156 the model still shows the end of the stone while the film also shows the end of the name.

## Integration

* `VeneziaPosts.hpp` holds the plan and the round contacts. `WorldObstacles.hpp` registers them as existing Gate fixtures only with the surveyed Corso and both slips present. There is no cross-drive barrier.
* `VeneziaGatehouses.hpp` builds two shells, one shared assembly for the three shutter bays and one sign. The panel fields sit behind the bevels. The letters have extruded outlines with open counters. The near detail changes to simpler geometry at 76 m for shutters, 90 m for walls and 106 m for the sign. Matched mesh centres keep the distance bands contiguous to 500 m.
* Landscape adds the kit after the Isola and Marsa work and before the final West Garden append. A map with the Corso anchor but a moved slip keeps the template numbering stable for later sites and gets no placements or gatehouse contacts.
* The [far leaf and border](VeneziaLions.md) share the pier frame. Landscape still supplies the [rear beds and lanterns](VeneziaGarden.md). The tree change runs after thinning, before any distance bands or distant crown chunks are emitted. It checks the actual tree tips against the building clearance. Three trees conflicted at (−310.60, −959.36), (−300.94, −974.57) and (−296.71, −977.81). Their pits and trunk contacts are removed. The tree at (−296.11, −970.67) reached the corner and stood across the utility plaques. It moves with its trunk to the open strip at (−304.04, −976.37), retaining its original scale, shape and orientation.

## Portable verification

Run `bash tests/check-veneziagatehouses.sh` on Linux from the repository root. It builds the shipped map, checks mesh validity and distance bands, probes low edges at 10 cm intervals against the streets and paths, and drives the player into both buildings, the sign and the ironwork on both sides. It also checks the matched survey against a displaced slip. `bash tests/check-venezialeaf.sh` samples the actual road triangles under both marker bands, including the interior of the footprint, its camber and the height of the first exposed step.

The view check projects the actual meshes through the renderer's camera basis at 1280 by 720. It includes the near landscape, lions, ironwork and existing signs, with opaque foliage cards. It measures the visible service windows, shutters, lettering and ironwork after depth testing. The name should be legible at the left in Q_4152. No part of the marker should show from Q_4171 through Q_4179. Q_4177 and Q_4179 also check the pixel bounds of the front pane against the stills. Set `VENEZIA_VIEWS` to an existing output directory to save the PPM views. These are geometry proofs with simple lighting. Final material, shadow and cockpit review belongs in the native app.

The neighbouring checks are `check-veneziagarden.sh`, `check-lions.sh`, `check-landscape.sh` and `check-fixtures.sh`.
