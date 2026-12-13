# Nobili Palazzo 1, east court on Corso Venezia

Driving south under the [Nobili link](NobiliLink.md), look left beyond the end of the blue wing. The [black disc](TeatroPosts.md) stands in front of the recessed yellow service wall. The green bin, double door, plaques and single door lead to a projecting booth. Its small light and dark door face north. The wider three-pane window faces the road.

## Survey fit

Film 22 frames Q_8486, Q_8494, Q_8502 and the upper left of Q_8507 establish the sequence and colours. Film 02 Q_7038, Q_7042, Q_7046 and the raw Q_7047 show the booth, the side door, the roof unit and the gap behind the first wing. I used the rectification for **proportions only**. Its axes have no metric scale. The surveyed change of plane is clear, but the depths and the unseen roof layout are estimates. No imagery is packaged.

The original 25.182 m edge runs from vertex 0 to 1 of way **772099140**. Stations below increase southwards from the new north end. Extending the two oblique end walls to the recessed line gives a 25.283 m run. The main wall sits 2.550 m inside the original edge. The booth comes forward by 1.950 m, leaving its face 0.600 m inside that edge.

The first fit sat 2.96 m back. Matching the four existing roadside posts to the supplied simulator still showed that the first wing masked the bin and most of the double door. I reduced the setback and moved the openings together 1.40 m south along the run, keeping the three bay spacings and widths. This allows for the missing north edge in the rectification.

| Feature | Station in metres | X in metres | Z in metres |
| --- | ---: | ---: | ---: |
| North end on original party line | 0 | −629.139 | −621.875 |
| Front of bin envelope | 4.000 | −630.045 | −617.862 |
| Double opening centre | 5.745 | −629.061 | −616.131 |
| Single opening centre | 8.415 | −629.025 | −613.461 |
| Booth north street corner | 10.520 | −630.947 | −611.330 |
| Booth south street corner | 15.460 | −630.880 | −606.390 |
| South return | 25.283 | −628.798 | −596.594 |

## Geometry and integration

* The yellow and blue wall replaces the entire generic west elevation. Door and window reveals turn through 102 mm of shaded plaster to a dark frame. The leaves and glazing sit 148 mm back. The plaques are coloured reliefs without wording. The two-wheeled bin, sill, stone corners, cap, condenser, pipe and vent are geometry.
* The three grille axes are at 5.335, 8.425 and 11.515 m. The lower rectangular screens sit in the gold storey. The upper three have individual arch mouldings around pale blue tympana. The screens use the [Venezia](VeneziaFront.md) pierced stone pattern with a lighter backing. The blue wing retains its own kit.
* The open stone balustrade overlooks a terrace at 10.52 m. At station 14.77 the blind blue bay rises to 13.54 m. The taller wall and tiled roof resume 7.153 m inside the mapped edge, at the original first bay joint of the south elevation. The apartment wall reaches the tagged 18 m. The existing roof builder supplies the tile slope, ridge deck and flues. The remaining south bays keep their original grid and entrances.
* The two mapped palazzi share a long edge that Districts normally omits on both sides. The exposed north return fills the first step to full height and the second step above the terrace. The rest of the party wall stays internal. The neighbouring way 772373819 and its original collision line remain intact.
* Roads keeps its 240 mm kerb and 2 m pavement. The new stone-bordered forecourt starts at their back edge, 5.34 m from the road axis at Y 0.154, and rises to Y 0.186 at the thresholds. The existing terrain path runs below. No road, footway, sign, lamp or tree moves.
* Districts and Motion share a private fit and ground outline in `NobiliCourtFit.hpp`. Both require one copy each of the complete ordered footprints of the two palazzi, the east footway 772099165 and the level Corso road 256498987 with their physical tags. A failed registration leaves the original generic wall and solid in place. The vehicle stops at the wall line across closed doors, the booth walls and the bin envelope. Thin relief and handles use the supporting wall's solid. There are no new public interfaces or runtime dependencies.

The grille and balustrade kits switch at 42 and 98 m and end at 760 m. Small fittings end at 86 m. The arch mouldings and friezes simplify at 150 m and end at 435 m. The stepped shell, reveals, glazing, roof slabs, booth and forecourt remain in the district blocks. Glass uses the existing day and night window material. The vents and plaques introduce no lights or atlas entries.

## Reproduction

Run `bash tests/check-nobilicourt.sh` on Linux. The test checks reordered and damaged sites, compares fallback meshes and placements, and casts rays through the placed geometry at seven distance bands from 8 to 900 m. It combines the pavement with Terrain, Roads and Signs, checks visibility of the existing disc, drives both lanes and strikes seven positions forwards and backwards. It samples pedestrian pelvis and foot positions for 160 seconds. Its performance control changes only the east path width in memory so the original district generator handles this frontage.

Set `NOBILI_COURT_VIEW_DIR` to write six optional CPU previews. The through view approximates Q_8507 from the existing posts. The approach uses the 1.635 m driver eye. These show district geometry, terrain, road surfaces and sign meshes. They omit traffic, vegetation, the cockpit, texture atlases and Metal lighting. The native through-view and night appearance remain integration checks.

## Linux measurements

Against the generic control, Districts added **337,632 mesh bytes**, 7 meshes, 68 placements and 40 level-of-detail joins. The sum of triangles in the closest variants fell by 7,086. The approach fell from 444,857 to 439,911 opaque triangles. The peak across 80 district views fell from 699,886 to 699,620. The gate and Corso drive peaked at 632,572. These are geometry counts at 3840 × 2160. They do not measure GPU time.

The new solid leaves 3.509 m from the carriageway edge and 0.230 m from the mapped footway edge. The closest ground-floor stonework leaves 0.163 m from that footway. The nearest fixture edge is 3.811 m from the solid. The closest of 2,084 local pedestrian samples came within 1.579 m. All 14 contact runs stopped at the intended walls, booth or bin, and both 46 m lane runs were clear.

## Road clearance on the south return

Moving the front of the wall also changed where the collision code sampled its long side. That affected a service lane 18 m away. The before and after route dumps on Linux isolated the effect to lane 3855 and its connector 12510. The start of the lane moved by about 68 mm. This changed the traffic encountered during longer drives. Key 1 missed the opposing car in the bend test and key 6 stopped for 536.42 s in the 2022 traffic pattern.

The new outline includes the first original sample boundary beyond the setback. The extra point lies on the straight south return. It preserves the sampling interval on the retained section without extending any wall into the forecourt. The earlier and corrected starts of the service lane agree within 0.1 mm. The original three encounters in `tests/check-meet.sh` ran unchanged, including the head-on pass with 0.651 m of separation.

Thirteen full-world journeys with the corrected outline covered 83,709 m at 120 Hz in the Linux isolation run. The longest stop was 14.88 s. The six nose-clearance cases, Pearl Boulevard and Marsa Malaz on seed 3201, V on seeds 12345, 3201 and 2026, and G on 12345 and 3201 all finished with no impacts or sampled fleet overlaps. These are deterministic replays. Other traffic patterns can still produce queues.
