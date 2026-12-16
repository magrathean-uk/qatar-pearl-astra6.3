# Progress towards 95% road coverage

**Bahriya baseline · 14 December 2026.** On the estimated island network excluding service and restricted roads, the long drives passed within 10 m of **51.85%** of the centreline length. Reaching 95% on the same measure takes about **22.61 km** of additional distinct coverage. This measures proximity to test drives. Visual completeness and successful lane traversal need separate checks.

| Scope | Mapped km | Near the 60 runs | Coverage | Gap to 95% | Extra km to 95% |
| --- | ---: | ---: | ---: | ---: | ---: |
| Island estimate excluding service roads and access marked private, no or customers | 52.40 | 27.17 km | 51.85% | 43.15 points | 22.61 |
| Island estimate including all road types | 89.26 | 29.89 km | 33.48% | 61.52 points | 54.91 |
| Entire game map, including mainland approaches | 159.85 | 36.08 km | 22.57% | 72.43 points | 115.77 |

The [visual plan](The-Pearl-realism-plan.pdf) and [test-drive map](evidence/Bahriya-test-drives.pdf) use the **entire game map**. Service roads and private drives count there. A missing access tag leaves access uncertain. The island estimate is a working boundary for this project, not a surveyed district border.

## Where to drive next

Filter the [road audit](Pearl-road-audit.csv) by the first column. These six street names span 65 records, 9.54 km of mapped centreline and 7.84 km outside the test sample. Numbers use the full-map audit, so recheck each segment against the chosen target before counting gains.

| Group | Street | First check |
| --- | --- | --- |
| A | Street 200 | Drive both sections and check corner buildings on the way back. |
| B | Hayr Al Khirregana | Split the 53 records into connected runs, including marina entrances and parking ramps. |
| C | Streets 180, 182 and 183 | Approach from Street 181, then check allowed turns, signals and crossings. |
| D | Ras Bu Al Rubbi | Drive the villa turning head in both directions and check frontage and beach boundaries. |

The [building review](Pearl-building-review.csv) lists 445 of 1,096 footprints without a tagged height or level count. The first 48 have a mean vertex position within 50 m of a shortlisted centreline. Some already have custom models. Prioritise visible façades, confirm heights and retain the original map tags.

## Recalculate the figures

[Coverage.csv](evidence/Coverage.csv) contains one row per road, keyed by OpenStreetMap way ID. The three column pairs in metres are the full map, the estimated island and the filtered island. Sum both columns of the selected pair before dividing. For example, from the repository root run

```sh
awk -F, 'NR>1 {m+=$6; n+=$7} END {printf "%.2f%% covered, %.2f percentage points and %.2f km to 95%%\n", 100*n/m, 95-100*n/m, (0.95*m-n)/1000}' docs/continuation/evidence/Coverage.csv
```

To reproduce the spatial analysis or extend it on a later build, use the following method.

1. Read [the map](../../assets/pearl.map) using its [format](../map.md). Keep each way tagged `pearl=road`, restoring its last-to-first span when the closed flag is set. The local coordinates are metres east (x) and south (z).
2. Group [99,600 positions](evidence/Tracks.csv) by platform, start and seed. Join seconds 1 through 1,660 within each of the [60 drives](evidence/Drives.csv). Never join different runs. Keep the T, I and J checks separate from this baseline.
3. Split each nonzero road span and each track step into `ceil(length / 0.75)` equal pieces. Sample their midpoints. Count a road piece once, weighted by its length, when any track midpoint is within 10 m in the x,z plane. Compare the full-map totals with [road classes and distance bands](evidence/Road-proximity.csv).
4. The island estimate retains road midpoints with `x > -1775`, `z >= -1200` and `(x >= -925 or z >= -680)`. Exclude the approach and outer-link way IDs `1034237764`, `1034237765`, `1050980426`, `901746793`, `901759315`, `1050980418` and `1122246704`. Moving the western cut from −1,800 to −1,700 m gives roughly 51.8% on the filtered network.
5. For the filtered island, also remove `highway=service` and `access=private|no|customers`. Retain the same boundary and filters for comparisons. If the map changes, publish a new denominator alongside this one.

On future runs, log the actual way, segment, lane, direction and level. Parallel lanes and stacked roads can both appear close to one drive. Mark intended turns passed, blocked, excluded or awaiting evidence. Record the reason for exclusions and report any incidents. Preserve the old tracks so changes can be compared.

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). The positions are from the simulator.
