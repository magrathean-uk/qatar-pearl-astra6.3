# West Bay, Katara and Lusail

The east12 west and end stills showed West Bay over open water. The old terrain
pass extended every clipped edge 6 km in a straight line. That missed the turn
of the bay and stretched the tips of Al Safliya and Al Aaliya out to sea.

## Integration

`buildTerrainStats` appends the private `FarCoast.hpp` meshes when both western
corners of the registered mainland are present. The call also runs through
`buildTerrain`. No extra map load, renderer hook or public API is needed. The
normal terrain totals include the mesh bytes and far chunks. The coast is visual
only. `TerrainField`, water, roads, driving and the existing Districts skyline
stay as before.

The survey puts 110 of the 115 skyline rings outside the main chart. The other
five stand on the existing Lusail ground. The outer mesh meets the far chart at
y = −0.305 m and reaches −0.105 m over 32 m. Only real shore edges descend to
the water. Each 1.6 km tile has local coordinates, one opaque mesh and one
instance. Its distance band starts at zero so a nearby camera can still see the
next piece of an island. The 27 km upper limit keeps even the far corners of the
16 km sea square in range from the chart. Frustum culling uses each mesh bound.

## Survey and simplification

Data © OpenStreetMap contributors, [ODbL 1.0](https://www.openstreetmap.org/copyright).
The generated coordinates are a derivative database under the same licence.
Geofabrik GCC states, 11 December 2026. The input is the same
`pearl-wide.osm.pbf` as [the registered chart](map.md), SHA-256
`6a78c4a05bb895694b3e7d6401da6a500c100453848c243b72b61b5ac0283fa2`.

* The extract retains complete coast ways through relation membership. They
  reach the sea square beyond the building survey. The generator uses
  `survey.land_polygons` and the existing local WGS84 projection, with east +x
  and south +z. It subtracts the chart (−4200, −3300) to (3600, 2300) and
  mapped canals and larger inland waters. The coastline includes the sandy
  island tails and Qetaifan channels. Offshore reef polygons stay submerged.
* Shore points use centimetres and 1.5 m topology-preserving simplification.
  The generator compares the entire join against the chart and verifies
  coverage of every skyline polygon. Constrained triangulation preserves
  holes. Three edge bits per triangle select the exposed banks and walls.
* Buildings come from the inner 15.5 × 17.6 km survey window. Small footprints
  are prioritised along the approach and in the two skyline groups. The bake
  excludes elevated parts, the interchange detail zone and mapped buildings
  and skyline IDs. It checks simplified outlines against dry land, existing
  footprints, roads, paths, shore and scenery reservations, and rejects
  overlaps between new blocks. Only missing buildings extend inside the chart.
* The 2,648 outlines include 326 tagged heights, 993 derived from mapped levels
  and 1,329 inferred from building use and size. Untagged heights are capped at
  12 m below 500 m² and 18 m otherwise. Infill is below 90 m. Stone tones,
  coping and occasional rooftop plant rooms are inferred. These fit within
  the footprint and total height. The simple blocks carry no collision or
  close-up facade detail.

## Rebuild

Run at the repository root with the survey Python (3.12, osmium 4.4.0,
Shapely 2.2.0 and GEOS 3.14.1). The second invocation only compares bytes.
The game consumes the compiled header and needs none of these packages.

```sh
export OSMIUM_POOL_THREADS=2 OPENBLAS_NUM_THREADS=1
nice -n 15 "$SURVEY_PYTHON" -I tools/horizon/coast.py "$WIDE_PBF"
nice -n 15 "$SURVEY_PYTHON" -I tools/horizon/coast.py "$WIDE_PBF" --check
```

## Portable checks

`tests/check-farcoast.sh` builds actual terrain on the shipped map. It checks
nine pairs of land and water probes against unsimplified shoreline crossings,
island tips, four canal interiors, open Gulf and inland points. It compares
frame intervals to the chart at centimetre precision, pairs every interior
edge, checks every tile with `Geo::validate`, tests roof support and samples
the existing roads and buildings. All 115 skyline rings have land beneath
every vertex. A partial fixture gets no distant city.

With the [Al Qassar resort elevations](AlQassar.md), the same 231 tiles
use 60,107 triangles and 5.89 MiB for vertices and indices. The Linux tests
check the 6 MiB limit for this layer and the 55 MiB limit across the terrain.
The Metal views from the southern edge of the island and from the bay show the
winged domes, paired towers and drum against the West Bay skyline.

Run the terrain, farcoast, farhotel, districts and isola checks on Linux.
