# The Pearl | Decisions
D1 | 2026-12-12 14:19 GMT | Build the actual driveable world of The Pearl, targeting the supplied Sutro Baths film and Forza Horizon 4.
D2 | 2026-12-12 14:21 GMT | User specified C++ and a light workload on the Mac. Direct Metal on macOS, portable geometry and physics. No game editor or Blender.
D3 | 2026-12-12 14:22 GMT | docs/ref/Qanat-driver-mock.png | G: "Yes, build from this mock" | No HUD, top of dashboard. Lead may proceed without further supervision.
D4 | 2026-12-12 14:23 GMT | Original 3D geometry, OpenStreetMap geography via Geofabrik GCC 2026-12-11, nine full driving and walking references on external storage. Prioritise the measured streets, water, skyline and local character. No video backgrounds.
D5 | 2026-12-12 14:42 GMT | Adopt Street 201 for Qanat using the crossing and canal sequence. Use all nine sites in assets/spawns.txt. Keep survey widths named separately from simulation widths.
D6 | 2026-12-12 14:42 GMT | Do offline light baking under Linux. Slurm on Isambard when slots are available, Hostman otherwise. Keep the real-time Metal engine on the driving Mac.
D7 | 2026-12-12 15:01 GMT | Split collision edges along the road and reserve usable parking aisles. Key 1 now reaches 331.9 m in 60 s and crosses the canal without impact. Thirteen cars in the matching bays. Prevent selecting dead ends for the optional hands-free drive.
D8 | 15:11 GMT | Right-side displacement at a 30 degree roll should be -0.5 m. Hostman test check-metal.sh was red at +0.5 m before changes. Check in order the shared basis sign, pose-to-car conversion, and camera local transformation. A rig with identity yaw, pitch and scale isolates the first. Motion and Geo use positive clockwise roll as seen by the driver.
D9 | 15:37 GMT | Registered 162 Qanat and 184 entrance cameras. Street 201 crest +2.35 m, sunken Pearl Boulevard underpass −6.1 m. Use source heights for the two 201 m towers and measured local façades. The curved entrance structure follows the real Gewan ramp. See Survey.md.
D10 | 15:37 GMT | Traffic and collision fixtures identified a forced tight exit at Marsa Malaz, unconnected lanes, false clearance of parked cars, a collision edge stub and buildings over tunnels. Preserve all five regressions in portable tests. Keep automated steering optional.

12 Dec 15:52 GMT · Use the public Street 213 turn when the Marina Drive barrier is closed. Move the two entry points into lane centre on Street 201 and farther back on Pearl Boulevard so the towers and cable stays can be seen growing in the windscreen. Align the frontage regression with the surveyed wall.

12 Dec 15:55 GMT · Compared seven sun positions at twelve street-level views. Keep the lower western sun (-.812, .399, .428). Use softened diffuse skylight, a fine high cloud layer, warm grazing sunlight, restrained airlight and the corrected Isambard field. Maintain unobstructed foreground visibility in both directions.

12 Dec 16:04 GMT · Video 02 from 16:57 onwards independently confirms the crossing, second bridge and public turn onto Street 213. Use the later 17:21 to 18:25 stretch for the side street. The temporary construction barriers in 01 are not permanent. StreetLife builds the signs exactly once in game and during offline lighting.

12 Dec 16:37 GMT · The launch into Abraj now starts in the middle inbound lane at x -2316.39, z -381.94 on 563391868. I compared 14 starts on the service lane and main road. This one places the Pearl gantry before the twin towers, with a choice of lanes before the bridge. The video 03 checks remain on the adjacent service route. Darken tower stone, separate polished glass and improve contact in the shade.

12 Dec 16:37 GMT · AIRR calculated 2,373 reflection panoramas with the complete static geometry of the first assembly. Use the checked public Hugging Face weights for measurements only. No hosted inference credit or paid service required. Keep all driving offline.

12 Dec 16:56 GMT · The working scene contains 17,088 roadside fixtures. Stop and pan 97° to see between the canal blocks. Use stable IDs for traffic paint and a depth-tested static scene resolve to steady the railings. Surface registration in the connector includes both shaded and sunlit views.

12 Dec 17:01 GMT · The measured palazzi put all of the opening road and façades in shade under the earlier western sun. Of 21 further camera and light combinations the low summer morning light (east 0.878, up 0.413, south −0.219) gives the closest match to the approved dappled road with a readable view back. Use the same direction for both probe bakers. Keep the survey scale, since the sparse depth estimate at Abraj shortened the 146.45 m surveyed chord by 32.44 m, while the overlapping clips gave 130.52 m and 146.96 m.

12 Dec 17:28 GMT · Match the blue sky and wisps in the second drive at 16m57s. Kept the third of four sky trials across eight views. The HDR diffuse illumination and the measured solar direction stay unchanged. Keyboard takeover cancels both automated modes. Keep the cockpit free of overlays and let the app pause out of focus.

12 Dec 17:53 GMT · Selected the fourth of five tests of angular glass response, partial blinds and shadow contrast. Calibrated the tour over eleven approach profiles in the portable engine and four native drives. At 27.9 km/h the driver can finish the glance down the canal before moving off. This only changes the optional guided drive.

12 Dec 18:05 GMT · Use the surface under the axle on ramps, including the portal transitions. Sweep the route at physics frequency. The largest measured step dropped from 27 cm to 1.1 cm. Separate the commercial vehicle silhouette and glass from the saloon fleet.

12 Dec 18:14 GMT · Keep shutter sampling depth aware. Reconstruct only relative camera motion from successive views and mask the rigid cabin. The optics comparison uses frame 105 of the turning sequence, 17.5 seconds after the start.

12 Dec 18:25 GMT · Add the tenth start on Al Safliya Street. Use keyboard 0 and preserve all nine existing numbers. Survey the UDC and Gewan frontage from the same approach as video 03.

12 Dec 18:28 GMT · The first complete CUDA files for this iteration cover 59,452,000 ground samples and 2,374 reflection viewpoints. Bake the common lighting once. Keep moving shadows, near reflections and glass in the live renderer.

12 Dec 18:33 GMT · Extending hands-free testing beyond 300 seconds exposed a strike against an Abraj tower on the first start even with no traffic. Treat this separately from standing traffic. A one-minute tour alone cannot demonstrate safe long-distance routing.

12 Dec 18:43 GMT · Use Hostman for parallel driving tests and CPU reference measurements. The 30-run, 24-worker test produced 34,553.8 m without a strike, but 12 runs spent over 45 seconds slow. The CPU test of the light grid took 284.298 s on six threads and the GH200 took 8.208 s. Keep both backends usable.

12 Dec 18:45 GMT · Keep the opening view and morning light. Add two low-sun settings with matching changes to sky, reflected buildings, shadow and distance haze. Break up parallel wave bands, reduce distant shimmer and preserve the quieter canal surface. L cycles through the three settings.

12 Dec 18:48 GMT · Provided the first self-contained Mac build and shared the driving map. Keep this as a working preview during revisions. Use a separate final app and archive with the improved geometry, optics and long-drive work.

12 Dec 18:55 GMT · The 1,800-frame 2560 × 1440 offscreen drive with the full city lighting took 28.78 seconds elapsed and 9.15 CPU seconds. GPU time was 10.64 ms at the median, 13.44 ms at p95. Use Hostman for multiple physical drives and CPU reference lighting, the Mac only for the native front end and movie export.

12 Dec 19:02 GMT · Calibrated colour and surface scale with the actual driver camera, fitted the garden, bridge and resort models and retained the morning start. Street fixtures and vehicles need windscreen-level checks in both directions as well as the aerial survey.

12 Dec 19:10 GMT · Added an all-fixture endurance trial beyond the 75 second checks. A tower strike on the island route and a blocked exit towards the mainland both need further work. Keep the human-facing claim about long tours limited until verified.

12 Dec 19:19 GMT · AIRR jobs 9313574 and 9313575 both transferred and verified on scene 055a441, including the palm canopy, mosque, Porto tower crowns, yachts and Marsa Malaz. Recheck against a 24-thread Hostman calculation. In addition to the uninterrupted drive, frame a one minute location film with ten independent real-time camera positions and original location sound.

12 Dec 19:28 GMT · Keep the daylight from lighting trial F. Fifteen views included the driver's seat, reverse approach, parked cars, exposed concrete, tree cover, the west canal and the entrance. Light now filters through the back of foliage, white panels hold detail in direct light and the indirect light is warmer. Keep fixed exposure so the sky cannot pump when driving into shade.

12 Dec 19:28 GMT · Match the reference film's 24 frames per second over sixty seconds for the island visits. Use 30 frames per second on the continuous driver route. Film visits use ten integer-length shots so every one can be reproduced through the existing camera command without a fractional-frame splice.

12 Dec 19:33 GMT · Keep the hand modelled grille, lamp clusters, aluminium wheel spokes and bumper on the Land Cruiser. The dark windshield can be seen from the chase camera and in the location film. Recheck its cabin after a glazing pass.

12 Dec 19:41 GMT · The 20 minute run per start cleared 65.4 kilometres of empty roads at all ten starts. With traffic the original seed still made contact at starts 1, 3 and 7. Separate moving clearance from routing at a queue, with independent trials. Keep the existing seeds, density and test floors.

12 Dec 19:48 GMT · Hold the vehicle on entry until throttle or automatic driving. The first, recovery and ten destination tests found unintended drift over ten seconds. All twelve now stay in place while the world runs. Keep the original behaviour of command line recordings.

12 Dec 19:50 GMT · Mute the sharpest sounds at the tables and under the palms. Keep the original 48 kHz stereo mix at -24 LUFS before adding the engine. Use captured driving sound under the second and fourth shots. Preserve the glass and water sounds in the other shots. Master each shot from the engine and copy the video stream into the finished film.

12 Dec 20:03 GMT · Keep the scene in the native C++ engine. The 24 fps pilot established ten uninterrupted shots with one hard cut between them, and 1,440 frames in total. Move the closing camera away from the passing roof. Save the multiple locations and the uninterrupted drive as separate films.

12 Dec 20:10 GMT · Retain the Land Cruiser's driver and interior through the curved rear glass. The narrow pavement on Street 100 can accommodate single-file walkers only. Follow the verge around hedges and keep their soles on the pedestrian surface. Preserve all traffic and both camera modes.

12 Dec 20:20 GMT · Preserve the first 6,676 ways wherever possible, complete the six which hit the eastern crop and append additional features deterministically. Rebuild street and surface illumination on the extended footprints. Keep the ten existing starts. The eastern private spurs are part of the virtual environment.

12 Dec 20:21 GMT · The twenty-minute drive comparison now has zero contact events over 54,248.6 m at normal traffic density. Five holds remain. Resolve yield dependencies at their source and test both the original and additional seeds. Keep the same collision reporting and route selection.

12 Dec 20:26 GMT · Use the low-sun panorama for early and late views. The material was chosen against identical positions under six candidate skies. All 47 portable checks passed on Hostman before extending the map. The larger street-lighting field keeps 2.1484375 m spacing and adds transfer to the eastern causeway. Use the same lighting for play and export.

12 Dec 20:30 GMT · Tests from an elevated eastern camera exposed a false white band between the sea and West Bay. Compare atmosphere on the same views, then fill the missing distant shoreline from the outer survey. Keep the on-road look and the shape of the bay.

12 Dec 20:36 GMT · Deliver the first minute-long 24 fps island film and 30 fps continuous drive as separate cuts with actual in-engine sound. Keep the original reviewed cuts available alongside later masters.

12 Dec 20:52 GMT · Recheck the same sixteen camera pairs against the same SegFormer model on Hostman. Median road overlap is now 78.0% at Qanat and 91.1% at Abraj. This measures frame alignment and segmentation, not image realism.

12 Dec 20:56 GMT · In the Qatar Centre for GIS image the first access road does not move the main centreline. Omit only the non-junction coordinate shared with a plot boundary. Hold the same line follower to its normal 1.5 m limit on the entire drive. Error at the junction is 0.27 m, down from 2.45 m. No road departures or impacts over 2,224 m.

12 Dec 20:57 GMT · Respect the actual mainland under West Bay and Lusail. The native A/B renders exposed a crack mask where the coastal guide wanted soft sediment. Use two scales of low-frequency noise and track the broad underwater banks against the public aerial photographs.

12 Dec 20:58 GMT · Keep Qanat as the default. A dedicated I shortcut can now use the completed eastern causeway without modifying the canal tour. A light breeze should affect plant tips only. Test both through the existing engine.

12 Dec 21:05 GMT · The eastern channel appears open at a 1,075 m view distance even though the car can cross the bridge. Inspect the mesh bounds and both visibility ranges. Keep a fixed camera sweep on either side of the gap as the reference for the fix.

12 Dec 21:14 GMT · The worst pause in the driver sample fell to 16.6 seconds after junction protection and controlled reversing. A separate traffic-to-traffic test exposed overlapping cars away from the player, outside the previous scope. Keep both diagnostics, including remote cars. Count initial and persistent overlaps separately.

12 Dec 21:22 GMT · Freeze the Isola preview with independent I and T controls and a refreshed island map. Do not replace either earlier preview with a changed executable. The east drive stops in the surveyed location. The circle at the tip still needs its own paved surface.

12 Dec 21:27 GMT · Video 03 shows the Abraj topiary and the taller group of palms at the island. Match five angles before retaining the change. Keep all drivers and all traffic counts. From the south side, limit the distant hotel work to the correctly identified Al Qassar buildings and use the St Regis elevation for their visible neighbour.

12 Dec 21:30 GMT · Of eleven point features tagged as turning circles only 1643270449 at Isola Dana has an unambiguous large circular paved pad in the Qatar aerial survey. The others include slips, parking courts, miniature aprons and roads stopping at future building plots. Keep their distinct surfaces.

12 Dec 21:37 GMT · Place the two barrier ends and two road signs at the Gewan fork from the calibrated approach. Use the actual split visible in the film to constrain its width and keep the through road fixed. Use the four trunk locations observed on Street 201 to recover the line of the lawn.

12 Dec 21:45 GMT · Recheck moving vehicles apart from player collisions. Across 131.39 km and thirty starts with traffic there were no overlapping pairs. Focus the next pass on automatic turn placement at six corners where the tyres still went beyond the road.

12 Dec 21:54 GMT · Use the turning circle for surface grip as well as rendering. A parked car at either end of the timing test has to be able to drive both left and right U-turns within the kerb without recovery. Distinguish the 838 berthed craft from the two underway and keep their hulls visible on long views.

12 Dec 22:01 GMT · Keep the Street 201 palm survey separate from the pavement changes so the new trunks can be checked independently. Test the road finish in all sixteen calibrated views and at both low and high sun. Retain the sunlight on the water and commercial frontage.

12 Dec 22:06 GMT · Preserve dry stone and reflected sky around the marina. Select the reduced asphalt highlight from the matched 16-view material test. Keep the road roughness and colour variation visible from the moving eye.

12 Dec 22:10 GMT · All 40 long drives remained on the road after the lane corrections, with no impacts over 197.01 km. Test the independent near-coordinate spawn at Isola as well. Its heading can put the driver at the back of a short service stub.

12 Dec 22:14 GMT · The live grass along the east kerb on Street 201 replaces a made-up path. Test both ends of the actual stone walk and absence of old paving on the closed section. Keep the parking survey independent of vehicle modelling.

12 Dec 22:21 GMT · Fit the low arcades in front of the first three Porto Arabia towers to the filmed quayside. Use the 49 distinguishable Piers A and B hulls as a plan and compare the result against the orthophoto before extending that work.

12 Dec 22:30 GMT · Keep the photographic fan crown variant with a deeper droop and wider blades after three paired native captures. Use the derived blade normal for the pleat. The 13 villa rings supply closed gates as well as render geometry. Test every gate under power.

12 Dec 22:46 GMT · Move the Gewan split to the measured site. The longer ramp moves the approaching van off the through road. Extend the key 0 proximity test to 90 seconds and keep testing a close encounter. Hostman reproduced two late queues with no vehicle overlap, so retain them as regression cases.

12 Dec 22:57 GMT · Retain the new canal ripples after six lighting trials. Use an aerial trace for the west basin and keep the central waterway open. Show positions and evidence side by side in the harbour study.

12 Dec 23:02 GMT · Under power 39 of 40 crosswise starts escaped from the four elevated or ramp ways on the 7f307ca map. Ten further starts were on an open causeway road and must stay open. Supply vertical faces from the actual road mesh to Motion, including their own bottom and top at both ends. Preserve the street beneath an elevated deck.

12 Dec 23:07 GMT · Use the paired finial and cornice measurements from video 01 for the permanent Corso Venezia lions. Keep the public left turn. The construction screens and contraflow in the film are temporary.

12 Dec 23:12 GMT · Put the H key on the optional humid morning and keep clear sky as default. Across seven Qanat pairs, haze reduced the median sky brightness difference from 17.8 to 1.8 on a 255-point scale. Across the entrance sequence its tendency to lighten the façades is too strong for the sky in the other film. Keep each of the three sun positions independently selectable.

12 Dec 23:16 GMT · Looked down on the two unobstructed Gewan exit sections. Both lie on the open merge after the parapets end. Keep them as open-road checks and exercise the other 38 both ways. Include ten lateral starts over the open causeway as controls. A new 100-run check distinguishes free travel from hitting the drawn wall. The full scene matrix also needs the same wall faces.

12 Dec 23:24 GMT · Keep all four lion piers solid. With 8,622 active sloping wall sections and the other static fixtures, 30 Hostman traffic drives covered 131.1 km. No player contacts or overlapping cars, longest stationary period 14.30s.

12 Dec 23:31 GMT · Start 12 m further back on the Street 201 lane, giving the driver a view of the cross street and the row of loading bays seen in the film and the agreed framing. Tested nine starts with 50 Qanat drives each on Linux. Moving back 10, 11.5 or 14 m triggered a queue with some delays. The selected 12 m and five other variants cleared all 50 cases. Keep the previous survey cameras fixed.

12 Dec 23:33 GMT · Compared six lighting variants with matched views in Qanat and Abraj. On a clear morning reduce short-path extinction and the broad solar halo, preserve more blue in the sky and recover long-range atmospheric perspective across water. Keep both low sun settings and the H setting unchanged. The junction delays, full offset matrix and fixtures passed with the new default start.

12 Dec 23:39 GMT · Checked the new recessed garage frontages head-on and at an angle and the rebuilt footbridges from the game camera, including the low waterline in 4K. The gateposts need a second planting pass. The island by the first right turn has an exposed edge and a missing strip of turf. Reserve these two fixes independently.

12 Dec 23:43 GMT · Keep the two Marsa Malaz camera solves separate. The main reconstructions register 171 and 176 views with mean reprojection error 0.435 and 0.378 pixels. Discard the isolated three-frame and four-frame solutions with implausible optics. Establish metric anchors before placing the horse.

12 Dec 23:46 GMT · Verify the driver guide against the actual app controls and measured timing. Include H on the revised map and controls list. The new start moves the full canal view to 20.5 seconds. Place the reproducible chart source alongside the map reader.

12 Dec 23:52 GMT · Include landmark geometry when testing full-world drives. Roads supply 8,622 active wall faces and Marsa Malaz adds 60 around the drop-off. All ten starts now record the same 8,682 active faces as the app. The 30-run matrix covered 131,321 m without player contacts or sampled vehicle overlaps. Closest player clearance was 0.148 m. The 0.002 m minimum between traffic envelopes is a near touch, so this result alone does not establish comfortable spacing.

12 Dec 23:54 GMT · Compare four moving cameras around the new first six seconds of the Land Cruiser run. Keep the lower arc that starts over the garden island and crosses the bonnet line as the camera rises up the lane. Integrate only the tested keyframes and sun direction. Total film length, location sound cues and the uncut driving controls stay the same.

13 Dec 00:04 GMT · Keep the new Street 201 kerb geometry. The same 347,995 driveway samples find no jumps over 25 mm, against 1,528 before. The isolated five-centimetre terrain edge beyond the kerb check remains a separate item.

13 Dec 00:08 GMT · Use the second Marsa Malaz camera solve to correct the single-storey gatehouse and lamps. The distant horse muzzle is 11.77 m above the paving, close to the 11.7 m from the near solve. Keep the near survey for its plan position.

13 Dec 00:09 GMT · Export mesh keys from the exact Mac object files and use 20 Hostman threads for their visibility. The first explicit compiler path missed the SDK headers. Setting the macOS SDK and using the system driver exported the native meshes. The 128-direction run took 9.812 s in the baker. Every one of the 1,904 mesh records matched and all 131,922 excluded vertices stayed neutral.

13 Dec 00:15 GMT · Use Para's 22 leaf tile with a 68 cm repeat for shaped hedges. The footage sample measured 46.8 mean display brightness. The first surface measured 63.5, the adjusted one 46.4. Broaden the distribution of leaf reflections so that a grazing view no longer joins the entire hedge top into one white highlight.

13 Dec 00:52 GMT · Use six pairs of surveyed offsets on the rebuilt Marsa Malaz walk. The merged trial failed first on lamp one because the original test looked only for a paver surface. The new check measures each of 17 foot centres and 16 points round every base against the emitted walk. Clearance to the raised edge is at least 0.14 m. The five on the bend use the actual kerbs. The first horse passed its focused Hostman test after its worker's 25 minute whole-suite run timed out.

13 Dec 00:52 GMT · Keep the 0.45 indirect shade strength. Compared three stronger settings and two fill adjustments using fixed building masks. None improved both the seven Qanat and nine Abraj targets. The 1,912-mesh bake took 9.885 s on 20 Hostman threads. The M3 Pro ran 780 frames in each of four 2560 × 1440 trials in off, on, on, off order. The two lit runs took 26.42 s wall time and 11.76 CPU seconds. Median GPU times were 9.154 and 9.144 ms, p95 10.793 and 10.707 ms. These are in-engine tour measurements, including launch for the process times.

13 Dec 00:52 GMT · Place two nose-in saloons before the shuttle, as filmed from 860 to 869. The prior row fails the new check. Both paint bands, positions, bay and van tests passed on Hostman. An independent height trace found up to 153 mm of empty space below the neighbouring hedge. Use the new bank and measured lights there. The separate denser road review found 418 of 643,645 stations without an asphalt hit and 165 of 85,873 painted triangles outside the preferred height band. Inspect both groups at street height.

13 Dec 01:11 GMT · Second Qanat light survey. Register 288 daytime views, film 02 at 4 Hz from 1001 seconds, with the two pairs of pedestrian beacons used on the first drive. Hostman returned 71,121 points and mean reprojection error 0.522 px. Exclude frame 4126 from colour measurements after the free eye landed inside moving traffic. Trial 20 uses the ratio of the CC0 sky channels for daylight detail. Median absolute sky brightness error on the other 15 views fell from 7.9 to 4.0 on the 0 to 255 scale. These are fitted observations. A held-out route matters too.

13 Dec 01:11 GMT · The independently integrated road pass found 86,807 painted triangles with asphalt support at the centre, none sunken or floating. A separate quarter-metre survey still found 418 centre samples without asphalt and 784 off the expected height by over 60 mm. The tyre exercise sampled both sides of the lane at 2,429,298 points. Exclude missing raised surfaces when the roadway is underground. The largest grass overlap east of Abraj runs through both sides of Street 110 at way 135192319. Use the through lanes and side planting seen in the aerial view, then open the paired drives below building 489870262. No new map textures enter the build.

13 Dec 01:32 GMT · The second survey with 288 registered frames on Street 201 led to the new daylight sky, broader palm skirts and twin Marina Quartier booms. Independent overlapping runs at the St Regis crossing registered 174 and 183 frames. The bridge road height estimate is 2.73 m against the generic 4.7 m crest. Keep these camera fits for direct before and after captures, use the observed profile for both directions of travel, and give both roads one deck. Phase 17x stages the Roads.cpp join privately while the Street 110 worker owns the file.

13 Dec 02:09 GMT · Approved Qanat driver treatment retained with no HUD. Shared Via Marsa Arabia surface and 14 shelters follow 183 solved cameras. The crest is 2.73 m high, the west divider starts at 9 m and the first disc centre measures 1.49 m high. Two compilers produce identical vehicle topology after normalising triangle index order. The survey of the next 202 frames reaches a forecourt 12.45 m higher than the landing. Approve a scoped uphill profile, distinct forecourt and gardens. Hold the candidate single traffic graph outside main while route stops and regressions are unresolved.

13 Dec 02:37 GMT · Hostman completed 40 drives on tree 42659f0 with the St Regis grade and one copy of each public ring, 207.2 km over ten simulated hours. No recorded hits, fixture contacts or off-road time. Longest hold 20.5 s, key 3 seed 451. Separate pre-correction diagnosis found light corner grazes invisible to the counters in the earlier candidate. The fix accounts for the oncoming Cruiser when a short connecting lane fans out. The first key 0 encounter is now 91.84 s. Keep the original 90 s distance test plus a 125 s encounter. Independent full-fleet matrix running. The 202 film poses all landed on rendered roads. Arrival height RMS 2.15 cm with camera offset at 1.23 m. Rebuild the two gardens, podium and facade from this coordinate system. The falcon top is at 22.32 m and the plinth front at 14.94 m. Reclassify false planting on exposed tunnel approaches.

13 Dec 03:21 GMT · Add J to drive the simulated LC300 from Hayr Umm Al Shawaheen through the bridge and up to the St Regis falcon. Hostman tested this 598 m line with the 13 valet cars on the revised hotel plan, 96 full traffic runs apart from five controls, 0 hits or failed drives, tightest moving car 0.210 m. The original clearance fixture assumed all parking at ground level, so test every wheel against the measured court as well. Test and fade the driver's upward glance to zero before the last bay. The Mac repeats X −599.375, Z 65.014, Y 12.450 after 597.695 m. A falcon surface trial cut Q5281 mean absolute error across the measured brightness, colour and detail samples from 21.6 to 4.6. Ground-level bronze signed with paired UVs. The Mac dashboard and approved HUD-free direction remain unchanged.

13 Dec 03:42 GMT · Open Marina Way 30 through the mapped terrace rather than drive through a wall. Integrate the shared-junction release. Hostman at af7cedc gave 207.122 km on the 40 controls without a hold beyond 20.5 seconds. The 60 holdouts drove 308.424 km, clearing the original six, but start 2 with seed 2004 now deadlocks at 176 s (388 to 301 to pilot and back to 388). Fix the general queue cycle. The separate 30-drive contact audit covered 139.181 km with no impacts or overlapping vehicles, minimum traffic clearance 11 mm, and all 96 hotel arrivals passed. Ground checks reveal 2,243 garage cars over a mismatch between the generic building floor and parking model plus 21 visible lot conflicts. Check what is visible before changing the population.

13 Dec 03:59 GMT · At 2b02c12 all 118 portable checks passed without compiler warnings. On the 6,610 main-network paths labelled public, the windscreen sweep at 1.56 m and offsets −0.806, 0 and +0.806 m improved from 49 hits to zero after Lusail, Marina 30 and the portal rebuild. Terrain included in the new 524,529 travel segments. That still leaves 923 segment hits on services and the smaller networks. Across the main 557,287 interval centres, 487 have no nearby road material recognised by the strict height probe, 532 are over 61 mm off grade and 239 have something raised. The 14 multistorey garages house the 2,243 cars above the wrong ground plane. Their actual entries need louvred parking floors in place of the default shop windows. Night grid now counts 6,593 emitters because 64 former pole positions were cleared for vehicle access. N and --night pass their manifest tests. The lighting shader is outstanding.

13 Dec 04:18 GMT · Street 110 colour fit C uses the six windows of calibrated dashcam samples. Hostman rejected the old western surface on both lanes. New plaza and Marsa inlays each passed, then I checked 37 matched Metal views. The arrival still needs wider paving, short grass and lower kerbs by the shopfronts. The small bridge island is with the landing worker.

13 Dec 04:34 GMT · Integrated the garage geometry, moving beams, hotel barrier and queue release. Before I removed 440 basement cars from the Qanat courtyards the six-seed Hostman run covered 311 km in 60 drives with no contact and a 26 s worst stop. Repeat the same roads with the corrected lots. Crew, kerbs and night lighting are in separate hands.

13 Dec 05:17 GMT · Street 110 now has measured clear widths and the photographed work crew. Match Q_5006 to Q_5010 with the walking gardener on the dark course, a 40 cm change of line inside the lane and the cone on the flush shoulder. Replaying 96 arrival patterns passed. The full-map pedestrian check caught two crossings by one walker. Sampling the route every 50 ms removed the crossing and all 508,800 samples now pass. Hostman found 0 unsupported tyres and 0 over 20 mm among 14,840 on 3,710 stationary vehicles, plus 0 substantial body intrusions across 7,420 inset boxes.

13 Dec 05:43 GMT · Porto tower lanes and Street 110 stone integrated in 6f9d905. Hostman retested 264 different J traffic patterns including the first two sets. The four earlier failures now reach the hotel. One previously passing layout, 144171462, obstructed the upper approach near 537 m and goes to a separate fix. Defer promotion of the app until that is resolved. On Mac 21 native controls passed and the other two passed after a temporal fixture rename and clipping the chart measurement to the viewport. No thresholds changed.

13 Dec 06:23 GMT · Freeze the Marsa review at eeef259 against Isola d68081c. One fresh cross-provider reviewer, up to 65 turns and 35 minutes on Claude 4 with no paid overage. Check player controls, asset loading, the new Metal buffers and post-Isola traffic. Hold high findings for correction and a focused recheck. Others go to the deferred list.

13 Dec 06:32 GMT · Marsa review passed across 262 commits. Hostman computed all 127 light layers, 20,348,928 reflection samples and 2,137,934 recess samples. Mac native and native-test and 24 platform fixtures passed. F1 fixed in the controls page. Track F2 for hardware-free input coverage of J and N plus a single command for the Metal fixtures, and F3 for daytime fallback after a night pipeline error. The bundled app always includes the baked fields. The comparison on seven Qanat cameras improved the foliage metric from 29.38 to 27.57. Keep the calibrated broadleaf shader. The covered Viva drives and further asset work follow this frozen app.

13 Dec 07:15 GMT · Hostman passed all 139 portable fixtures on 9b95df3. The second Street 201 survey locates the marker on the island, wash palms across the service opening, warning sign and temporary garden screening. Medina now has three fountain groups and two adjoining covered galleries. The portal of Souq Al Medina faces the fountain across road 251387765. Work from the rooftop court opening, the dome and the arcaded frontage visible in film 05 at 338 seconds. An exact whole-mesh comparison in 6ab7a1a found 145 district copies totalling 4,631,592 bytes. Keep every placement and the original vertex bytes on the first occurrence. Repair the western Abraj Street exit where the 25 cm lane survey shows paving over 15.5 m of path 1839.

13 Dec 07:38 GMT · Merged the exact mesh pass at dfe7c16. Hostman joinReuse20b includes assets/spawns.txt missing in the first staging. District tests and reuse passed with 147 duplicates removed, 109,606,452 to 104,941,284 bytes, 135,087 instances, 80 views at peak 753 batches, 4.98 ms median one-off. The 30 unmodified 1280 by 720 cameras of wallPrime20 are byte-identical in wallReused20. Use the freed 4.67 MB to bring surveyed site outlines closer to film.

13 Dec 09:00 GMT · Recorded the 48-hour GitHub survey with eight new Astra projects, timestamps and file-level sources. No code, models or third-party vehicles imported. Gateway indexing passed 38 identical native sunny, dusty and night views. Splash animation and optional night pipeline failure injection both passed on the integrated native renderer. Fixture density in Key 1 predates the indexing change and is being fixed separately.

13 Dec 09:17 GMT · Four new stone beds in two pairs frame the Medina splash court, with six candidate tree positions. Linux checked the survey and seams. Hostman road recheck after the two slip repairs puts centreline misses at 315 of 557,287 and raised obstructions at 107, down from 415 and 176. Gate 8fcaf05 measured 105,055,164 bytes in Districts and 32,118,876 bytes in Landmarks. Use the latter for the northern Marina Drive loop, preserving a separate collision boundary and measured access gaps.

13 Dec 10:37 GMT · Film 22 supplied 612 distinct positions in two independent camera solves, 42 frames in common. Ground the long Corso Venezia pass at the road bends and bridge crests as the unconstrained joint solution drifts vertically. The two zebras on Street 201 agree across all three films. Testing the two blue elevations on 45 separate frames after the survey fit. Street 201 tests, Clock Garden, clock water, apartments and 49 marked bays integrated.

13 Dec 11:16 GMT · The Nobili site keeps 4.90 m clearance outside the five-metre crossing strip and 3.90 m within. Both visible bands measured 4.00663 m minimum on the road. Use the eight-span camera registration for the crossing only. A separate 216-view drive through the same site solved with 31,234 points and 0.645 px mean error. Approved mock still governs gameplay. The 92a29df geometry change passed all 30 Mac checks and frees 128.72 MB at this revision. See MetalMemory.md. Two Al Safliya and Abraj approaches now keep their turning lanes. Coverage samples missing carriageway fell to 227 centre and 1,397 tyre positions. Four Porto jets pass 36 Metal checks with 20 controls. Their artwork and landscaping are in their respective worktrees.

13 Dec 11:33 GMT · Hostman c4ed2ff passed 168 portable checks with no warnings in 776 seconds. Three measured north entrance parts are together. Four illuminated-letter jets and three distant lagoon plumes are separate installations. On Corso Venezia restore both surveyed facades, the street rail, paint and the gold disc from films 02 and 22. The two sight lines show which side is blue. Preserve the approved HUD-free driver view.

13 Dec 13:04 GMT · The 11 December OSM extract remains the shipped map. OpenFreeMap contributed a useful comparison with its older November tiles but no dependable missing heights. The Corso Venezia junction now has a field-fitted tower, rails and roadside furniture, a rough estimate of the Teatro extension from two independently reconstructed drives is being checked at driver height. 22b returned 176/177 from Linux. The sole test treated a rail as solid masonry. The replacement requires both a matching lower edge and actual metal or pier coverage, including negative checks. Night pans reduced measured shimmer by 45% with fine detail loss. Optional daylight B measured 34.68 to 11.67 sky RGB error on 25 stops. Integrated f469bef passed all 33 native fixtures. The two guided starts reproduce the measured manual --pose and --demo settings, timed for 240 s each on Linux before gate and merge changes.

13 Dec 13:36 GMT · The two approach starts reproduce all twelve native reference frames byte for byte. Drawing the two Pearl Boulevard lanes on one deck removes the central obstruction seen at Q8130. On 33 paired views the tagged iron pass removed the blue flash in all 25 affected views under the 35-level blue excess screen test. V uses the estimated 3.91 m Teatro return. The generic planting pass reserves another 400 instances and leaves the Porto footprint to its site pass. The merged layer measures 64,525 instances and 36,651,888 mesh bytes. Preserve all earlier visual budgets. Retest full Linux and Metal after the tower glass and apron patches.

13 Dec 13:57 GMT · Camera fits are for measurement. Keep V and G fully driven, no overlays. Measured 55 pairs of slip markings at about 4.5 metres across. Carry both the new Teatro taper and the cast iron tags. The original link test now follows the taper to its actual square-cut ends. Linux taperProof23 passes after the combined build. Hold the new local ground and recess light bake until the courtyard and final roadside planting have landed.

13 Dec 15:02 GMT · Freeze the Venezia review at d15ecd7 against Marsa eeef259. One fresh cross-provider reviewer, up to 65 turns and 35 minutes on Claude 4 with no paid overage. Check player controls, asset loading, the new Metal buffers and post-Marsa traffic. Hold high findings for correction and a focused recheck. Others go to the deferred list.

13 Dec 15:55 GMT · The d15ecd7 film passed its export checks. The integrated review found no high or medium blocker. Defer possible softening of distant static night pixels in temporalResolve under PEARL_PANE_HISTORY. Corrected the shot count in 611669a. Hold the standalone Venezia build for real Mac driving. Measure prolonged circling in addition to time stopped. V and 6 cleared the original junctions. The subsequent service loop proved the odometer can advance for kilometres while going nowhere. Keep the approval for the dashboard and no HUD, with the lead planning, measuring and integrating and the named accounts handling the code. Merge graphics after the traffic build is pinned. For the next district pass, 25 matched 2048 by 1152 Mac captures were byte identical with recess shading off after removing 10,300 fully enclosed quads. The previous bake misses the 84 changed meshes so rebake the new geometry before judging the lit result.

13 Dec 18:03 GMT · Keep the street geometry and lighting as G’s priority. Accept ordinary colour differences between videos. The film source survey is in Peter-Cpp-research.md and Peter-GitHub-activity.csv. The first aggregate shader costs 1.42 ms in Venezia and 1.64 ms on the gateway at 2560 × 1440 in the alternating native runs. Keep it in trials while finding a cheaper material path. The 98577ff traffic snapshot completed 48 half-hour drives on Mac and Linux without a contact, but separate fork and queue test cases still need correction. The additional forkpace reservation reflects a rejected duplicate brief marker. Only the corrected job ran.

13 Dec 18:25 GMT · Freeze the Venezia traffic review at 0c4eb45 against Venezia film d15ecd7. One fresh cross-provider reviewer, up to 65 turns and 35 minutes on Claude 1 with no paid overage. Check manual and guided driving, intersection safety, blocked turns, lamp placement, motion and test realism. Hold high findings for correction and a focused recheck. Others go to the deferred list.

13 Dec 18:34 GMT · Venezia release candidate 0c4eb45 is byte for byte the tested source in checkHold26 and gateV26. The 48 endurance drives (24 per architecture at 1,860 seconds) covered 336,083 m on Linux and 335,239 m on Apple Silicon. No contacts or time off road. Maximum time below the speed threshold was 26.9 s and 45.2 s respectively. The two 45.2 s stops were at different junctions. Their cause has not yet been established. The fresh d15ecd7..0c4eb45 review found no high issue. Defer the overly cautious cross-approach forecast for drivers with a distant leader, P toggle memory, circleMeter wait attribution and the start 7 and LaneSupply bounds to a separate batch. Keep this release frozen while the portable and native fixtures finish.

13 Dec 19:22 GMT · Keep the dry aggregate material in its separate daylight pass. Two batches of 16 timed drives on the same Venezia streets gave 41.33 and 40.35 fps at 4K on the M3 Pro. See Road-surface-test.md. The controller uses a 50 s estimated signal cycle at Street 181. Hold integrated release for Linux key 9/3201 deadlock and G/3201 impacts found at 28e4fed. All 24 matching M3 Pro journeys cleared both failure points. Defer colour fine tuning, prioritise the real approach buildings, gardens and traffic.
