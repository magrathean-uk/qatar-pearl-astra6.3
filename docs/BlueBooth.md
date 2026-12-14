# Abraj arrival kiosks (booth_L, booth_R)

`src/BlueBooth.hpp` defines `booth(Geo&, bool leftHand)` for the three Abraj entry kiosks on Al Safliya Street. It replaces the old
box-and-sill booth in `src/SignsModels.cpp`, which includes the header in place of the old function inside
`namespace pearl::signs { namespace { ... } }`. The header has no includes of its own; it relies on Geo.hpp and <cmath>.

Reference: survey frames Q_12736..12746 (12741, 12744, 12745 especially).

## Shape (template frame: ground y=0, +z faces the carriageway, +x along the road)
- Plan: bowed superellipse, half 1.30 m along the road, 0.98 m deep, exponent 3.4. Body and plinth stay within 1.455 m radial
  (limit 1.56), the fascia within 1.52 m (limit 1.75). Collision contacts (radius 1.5 m, 3 m) and placements are unchanged.
- Granite plinth 0.22 m with a chamfered top edge (Stone, world planar UV).
- Cobalt cladding: 16 upright panels, each bowed out 12 mm at its centre line, with thin dark recessed reveal joints.
- Approach end: dark recessed corner glazing (Glass, 1.02..2.72 m, 70 mm recess with jambs, head and sill) wrapping from
  the end onto the road side; an ochre upright fin on the road side at that corner.
- Far end: a recessed door on the road side with lever handle and kick plate, two louvred vents high on the end face and a
  small lamp fitting.
- Ochre fascia band 0.42 m deep, its lip sweeping from 3.55 m at the approach end to 3.85 m at the door end, soffit below;
  a smooth crown rises to a centre sail of 4.20 m, peaking towards the door end.

## Handedness
Signs.cpp turns booth_R so its local +x points back at the approaching driver and booth_L so its -x does, so the approach
end is e = leftHand ? -1 : +1. On way 618291767 (oneway, travel about east) both booths show their glazing to the driver
first and the door end last; both fronts face the carriageway.

## Budget
988 triangles and about 1410 vertices per template after welding byte-identical vertices. The Signs layer stays under its
2 MiB unique-mesh budget (1.85 MB before, 1.93 MB after).

## Tests
`tests/check-bluebooth.sh` (Linux, portable): shape, lip and sail heights, plinth, radial footprint, materials, unit normals,
winding, determinism, no ochre sill, twin budget, and world handedness on the real map. Once SignsModels.cpp includes the
header the script also checks that `makeTemplate("booth_L"/"booth_R")` is exactly this mesh. `tests/check-signs.sh` covers the
layer budgets.


## Filmed approach

Key K passes the first kiosk on the left before the arch. Twenty matched blue points from Q_12730 to Q_12738 establish its position. It uses the downstream left booth mesh and heading. The 1.55 m perimeter is checked at 16 angles against the road and open cut. The flag positions are measured from the downstream pair.

In matched daylight views the clear coat used on vehicle paint reflected the sky across the roof and hid the blue panelling. The kiosks use the satin finish of an unprinted sign panel. Their UV coordinates stay outside the sign atlas. The glass, granite and door hardware keep their own materials.
