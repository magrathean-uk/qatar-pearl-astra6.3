# The Pearl map comparison

13 December 2026 · Native driving world · Doha, Qatar

**Keep the 11 December OpenStreetMap extract.** It has the raw junction nodes, centreline tags and building identities needed for driving. [OpenFreeMap](https://openfreemap.org/) is a useful second view of the same underlying map. I checked the actual tiles for this site. No extra network service runs in the simulator.

## What is in the world

[Geofabrik’s GCC extract](https://download.geofabrik.de/asia/gcc-states.html) supplies the 11 December streets and footprints. The current offline asset holds 1,866 road segments and 1,096 building footprints, plus 16 building parts and 115 distant outlines. The 159.85 km total counts each centreline once, including closing spans, separately mapped carriageways, service roads, private roads and mainland approaches. It is a measure of mapped geometry. It does not imply that every road is open to cars.

## How much does the second source add?

I read the [OpenFreeMap tile index](https://tiles.openfreemap.org/planet) and decoded the 12 tiles at the published maximum zoom of 14, release `20261122_124456_pt`. The local comparison uses the 11 coast polygons marked as separate from the mainland in the simulator, with a 3 m margin for near-shore labels and tile rounding. This includes the offshore islands and some land around the approach. The illustration focuses on The Pearl. The full world extends farther west.

| Check | Result |
| --- | --- |
| Points of interest inside this boundary | 766, including 256 named |
| Same OpenStreetMap object type and number in the December map | 763 of 766 |
| Place labels with a corresponding object | 6 of 6 |
| Building area common to the two masks | 995,135 m² of 1,002,654 m² in the simulator, about 99.25% |
| Footprints in this boundary without tagged height or floor count | 387 of 973 |
| OpenFreeMap display heights for those 387 | 386 at 5 m, one at 8 m |

The source ID comparison separates nodes, ways and relations. I decoded the numerical suffix in this release and checked the unmatched objects against their individual histories. The building area is the union of filled ground polygons clipped to the same boundary. For each missing height I intersected the footprint with display polygons and used the height covering the largest fraction, always at least half. Adjoining buildings can share a display polygon. This comparison cannot establish a surveyed roof height.

## What changed beside Alhambra Street

A single [7 December edit in Medina Centrale](https://www.openstreetmap.org/changeset/192946433) accounts for the three extra entries in the November tiles. The [print shop](https://www.openstreetmap.org/node/8537891842/history), [Lord of the Wings](https://www.openstreetmap.org/node/8465442079/history) and [Al Arrab Cafe & Flowers](https://www.openstreetmap.org/node/8537891843/history) were deleted from the map. That edit also moved the [Eleven Green pin](https://www.openstreetmap.org/node/14296302252/history) 23.3 m east and south. A map edit alone does not establish when a business changed premises or closed.

## Checks on independent height sources

* [GlobalBuildingAtlas](https://github.com/zhu-xlab/GlobalBuildingAtlas) has free [height estimates](https://huggingface.co/datasets/zhu-xlab/GBA.LoD1) and [building polygons](https://huggingface.co/datasets/zhu-xlab/GBA.ODbLPolygon). I checked the sector `e050_n30_e055_n25` and transformed the polygons from Web Mercator into the simulator’s local metres. Of 3,969 shapes in the expanded working box, the easternmost centroid was at x = −1,423 m. None covered central Qanat. Of the 387 footprints with no tagged heights, 35 overlapped an Atlas footprint with an intersection over union of at least 0.55. The estimates failed basic checks against the known western towers.
* The European Commission’s [GHS-OBAT Qatar file](https://jeodpp.jrc.ec.europa.eu/ftp/jrc-opendata/GHSL/GHS_OBAT_GLOBE_R2024A/GHS_OBAT_CSV_GLOBE_R2024A/V1-0/GHS_OBAT_CSV_QAT_E2020_R2024A_V1_0.zip) gives a coarse 2020 height estimate. Of 848 single-centroid matches with an area ratio from 0.68 to 1.42 in the full world, the highest estimate was just 11.11 m. Both entrance towers returned 2.5 m. Their independently established height is about 201 m. This makes the file unsuitable for the skyline.
* Neither estimate was imported. Keep using the two driving approaches, aerial control points and measured sight lines to adjust the visible buildings. Map data alone cannot supply façade depth, street furniture, window tint or lighting.

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), ODbL 1.0. Tiles © [OpenFreeMap](https://openfreemap.org/) and [OpenMapTiles](https://openmaptiles.org/). Height checks credit Zhu et al., GlobalBuildingAtlas, and the European Commission Joint Research Centre, GHS-OBAT R2024A.
