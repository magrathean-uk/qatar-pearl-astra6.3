# Marsa Malaz bridge lodge

Film 01 frames 2158, 2165 and 2170 show the full frontage. The closer 2177 and 2182 views resolve the glass return, paired sill courses, rounded coping, open ribs and turned stonework. By 2194 the view has moved to the water court. The [causeway fit](MalazBridge.md) gives the site coordinates. The matched rc16bmac lodgeSun17 captures show the former three-storey house in this position.

## Fit and ownership

Districts recognises one closed building, way 771916806, by all five corners within 8 cm. It normalises winding and start corner, builds the lodge once and skips the generic façade and roof. A changed footprint or a split way falls back to normal district generation.

The two front corners and the short return beside the approach follow the map. The nominal edge of service way 771943328 cuts 31 cm into the original rear corner. Its rounded junction with the ring reaches x = −148.29 m. I set the two back corners of the visible wall at (−148.94, −651.43) and (−148.89, −654.45) to clear the junction and allow for the overhang. Motion retains the original map footprint.

The front has a 2.60 m window with two mullions, a 15.4 cm recess and a deeper 23.6 cm door reveal on the right. The wall stops at the openings. Glass also returns around the sides. The cornice projects 18.5 cm and the coping reaches 3.608 m. Nine pairs of curved ribs spring from an oval ring. The crown axis is 26 cm west of the reconstructed centre to fit the narrower roof. The brass tip reaches 5.062 m. Both levels of detail leave open diamonds through the crown.

## Shoreline

The picked pier positions fall on the footways. Terrain already places an iron rail and stone posts at the water's edge. I put the two 6.6 m cream runs along the inland edges of paths 771916808 and 1040937441. The finial piers sit at (−157.98, −667.75) on the left and (−156.10, −654.92) on the right. Both rails extend away from the carriageway. The path between the two rail lines stays open. Both runs are solid to the car over their full 6.97 m, 2.9 m or more from the carriageway of Street 202. The existing quay rail and the separate longitudinal causeway treatment remain with their owning layers.

## Portable checks

The Linux test lane discovers `tests/check-malazlodge.sh`. It checks the isolated real way and the full district, material and mesh validity, distance transitions, glass depth, open sight lines through both versions of the crown, and absence of the old upper floors. It probes the generated junction at indexed vertices and at four 25 cm offsets, and separately measures clearances to tagged streets, paths and the signs and landscape collision footprints. The placement checks also bound both runs in bridge coordinates. Crown detail changes at 143 m and the shared balustrade at 118 m. Both end at 960 m.
