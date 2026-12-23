# Street 201 opening island

The opening camera looks across the island between the two east drives on Street 201 (256499053). Each old verge strip ended with its own 224 mm grass wall. Offsetting a strip round the short kerb radius also folded the bank back across the island. A piece of the rose footway and an open seam remained between the end of a curve and the straight stone.

## Geometry

Roads now takes the stone backs of drives 771916793 and 771916794, the four returns and the three adjacent street runs as the boundaries of the grass. The ends of each curved kerb use the corresponding road tangent. The island uses a single set of shared grass vertices, a shallow shoulder under the chain posts and a fall to the existing walk. The original verge and the approach to the ramp share their terminal rows with the new grass. The bank toe meets the flat garden at −55 mm. No extra face is laid flat on that garden.

The path is the original two-metre ribbon of 771916787 at −18 mm. Each of the four kerb crossings follows the path edges on that side of the drive. The stone drops over two metres and falls to the path level across its top. At the southern bend, the grass follows the outside facet of Terrain's path joint and the inside intersection of the two strips. East of the walk the grass finishes at the garden boundary. The last stones meet the lower compound paving at −105 mm. The 50 mm change in ground level has a closed stone end.

The surface uses the garden's Grass material, world UV scale, lawn colour, noise seeds and spatial frequency. Area-weighted normals smooth the shared turf vertices. The map guard in `src/DrivewayTurf.hpp` checks the surveyed street, drive widths, shared walk nodes and garden edge. If it fails, the ordinary verge stays. An edge row missing later leaves the verge there open and adds the build note `driveway turf 771916793 and 771916794 not built`. Recheck these when replacing the map. This header is private to Roads. No shared interface, runtime asset, map, route, gate, object or Terrain change is needed.

## Linux mesh comparison

I compared the original `Roads.cpp` at `01a27f4` and the revised mesh with the same shipped map, Terrain, StreetLife fixtures and sample coordinates on Hostman. The test reconstructs world-space triangles from the near meshes, with markings and distant duplicates excluded. Larger counts on the stone rows reflect extra knots at the walk and garden edge.

| Measurement | Original | Revised |
| --- | ---: | ---: |
| Steep grass or paver faces | 69 | 0 |
| Kerb samples with a gap or wrong material | 100 of 612 | 0 of 852 |
| Overlapping road surfaces on the 347,995-point grid | 4,860 | 0 |
| Flat coincident samples | 1,910 | 0 |
| Rose paving samples | 155 | 0 |
| Height changes over 25 mm per 50 mm grid step | 1,528 | 0 |
| Largest garden grid step | 249.31 mm | 20.42 mm |
| Low or missing island grass | 3,881 of 9,204 | 0 of 9,204 |
| Lowest island sample | −105 mm | 127.7 mm |
| Grass at x −381, z −763 | 125.31 mm | 128.21 mm |
| Walk steps over 10 mm per 25 mm sample | 27 | 0 |
| Largest step on the walk | 141.99 mm | 2.00 mm |
| Road mesh bytes | 101,642,556 | 101,631,300 |

Each of the 74 raised kerb segments has exactly one matching grass edge. The 12 mm probes either side of the stone backs differ from the rim by at most 5.62 mm, including the fall to the lower paving. All 1,956 access lane samples found asphalt. All 2,601 pale path hits kept the original elevation. The 8,878 exported collision faces had the same coordinate digest before and after (`e85eabec13a190c7`).

**Separate Terrain observation.** Beyond the walk at the start of the ramp, x −363.9637, z −780.0334, one grid point has −105 mm paving between patches of −55 mm grass. Terrain alone, Terrain with original Roads and Terrain with revised Roads give the same result. This is outside the driveway lawns. The regression checks the point remains free of road surfaces. A Terrain pass can inspect the garden cut there.

## Reproduction and visual checks

`tests/run.sh` discovers `tests/check-drivewayturf.sh`. For a focused run on the Linux test lane use the project's Hostman runner with `bash tests/check-drivewayturf.sh --fixtures`. The optional fixture pass links StreetLife with the same no-op Signs entry as the existing StreetLife test. The seven chain posts and one bin sit at most 4.76 mm into the turf. All 16 pedestrian samples matched the combined surface within 25 mm.

The Hostman runs of drivewayturf, lawnstrip, parkgrade, roads, roadfaces, fanrow, eastgarden, streetlife and roadspan passed with the existing thresholds. I ran the focused checks individually because the unfiltered test lane runs every project check.

Re-render the following native views after integration. Use Q_0869 and Q_0871 for the return and post line and v02-1017 for the pale walk and separate lanes.

- `opengame16/k1` at the actual start, particularly the grass below the black and gold post just right of centre.
- `patch16/hole00`, `hole10`, `hole20`, `hole30` and `hole50` across the former square cut. Check the stone backs at a grazing angle.
- `ginspect16/lay2`, `stem`, `stem2` and `lay4` for both drive returns, the southern strip, the walk and the hand-off to the graded verge.
