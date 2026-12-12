# Land Cruiser 300 VXR exterior

`vehicles::buildCar(1)` generates the exterior in metres. The nose faces local
−Z. The 4.95 × 1.98 m footprint, 2.85 m wheelbase, 0.395 m rolling radius,
driver eye and cockpit are unchanged. Style 4 still uses the full-size SUV loft.

## Shape and fit

The local Toyota survey photographs `landcruiser-04`, `05`, `11` and `12`
guide the front, three-quarter, side and rear shapes. The stage 9 Mac images
`grade9/H/front`, `positions9b/road00` and `road07` show the previous fit.
The geometry is hand-shaped from those views. No photograph ships with the car.

* `VehiclesLC.inl` builds the bonnet, shoulders, wheel openings, doors and roof.
  Longitudinal distances start at the front bumper. The rolled wing meets the
  bonnet channel and the door crease at the A-pillar. The arch lip turns inwards
  to a dark wheel well. Separate rubber seals and chrome strips frame the panes.
* `VehiclesLCDetails.inl` builds both ends. The four grille blades, vertical
  vents, shelf, lower mouth and fog lamps sit in recessed openings. Each headlamp
  contains three projectors, a chrome brow and a light guide that turns up at
  the wing. The rear has a pressed plate pocket, wraparound lamps and a high
  stop strip beneath the spoiler. The brake overlay uses the existing
  `kBrake + 1` mesh and `setPlayerBraking` path.
* `cruiserWheel` in `Vehicles.cpp` builds one outward-facing wheel. The tyre
  has a curved sidewall, three drainage channels and staggered shoulder blocks.
  Six pairs of dished spokes join the hub to a 20-inch rim. The rotor spins
  with the wheel. The calliper sits in the body trim, so it stays upright and
  does not swivel with the front wheel. This keeps the existing instance layout.

## Passenger glass

The current opaque `Glass` material uses curved surfaces and vertex tint for
edge falloff and seat shadows. It does not reveal the cockpit. A future surface
pass can identify only the clear openings in the near LC300 trim and its
parked copy by requiring `mat == Glass` and one of these inclusive U ranges.
Subtract the start of the range to recover local U. V runs from 0 at the top
to 1 at the bottom.

| Surface | U | Direction of increasing U |
| --- | --- | --- |
| Windscreen | 1024 to 1025 | Vehicle left to right |
| Six side panes | 1026 to 1027 | Front to rear, restarting on each pane |
| Rear screen | 1028 to 1029 | Vehicle left to right |

The black borders, pillars, sunroof, lamp lenses, exterior mirrors and distant
mesh use ordinary UVs. The three cockpit mirror ranges on `Chrome` stay separate.
No shader, shared header or texture change is needed.

## Mesh cost and checks

| Mesh | Triangles |
| --- | ---: |
| Paint | 5,596 |
| Trim | 12,066 |
| One wheel | 5,132 |
| Parked trim including four wheels | 32,594 |
| Optional brake overlay | 124 |
| Complete near car before braking | 38,190 |
| Complete distant car | 1,288 |

Traffic switches to the single distant mesh at 60 m by default. Parked cars
switch at 110 m. The distant mesh retains the roof profile, glass divisions,
grille bars, light guides and wheel centres.

Run the two focused checks from the checkout on the Linux test lane.

```sh
hostman-run the-pearl-qatar --src "$PWD" --name pearl-lc -- bash tests/check-lc.sh
hostman-run the-pearl-qatar --src "$PWD" --name pearl-vehicles -- bash tests/check-vehicles.sh
```

The LC check validates all six meshes and probes the nearest surfaces from
the front, rear and above. This catches buried optics, blocked intakes, hidden
plates, missing brake lights and a flattened bonnet. It also checks the glass
markers, tyre and rim profiles, calliper clearance and distant silhouette.
Set `LC_VIEW_DIR` on the Linux side to write seven optional PPM views using
the repository's software rasteriser. They show fit and occlusion. Check the
final reflections and lighting in the native Metal build.
