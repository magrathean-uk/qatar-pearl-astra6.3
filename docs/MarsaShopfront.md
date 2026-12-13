# Via Marsa Arabia shopfronts

The approach from Street 110 has one bilingual LOFT fascia on the driver's right. The Latin name is over the inner bay of that shop, with a smaller pale-edged repeat over the recessed entrance. The Arabic لوفت is over the outer bay. The shop across the road has an undecorated grey band. The three illuminated circles and the GRILL board face Street 110 only.

## Fitting the two frontages

I compared Q_5010, 5019, 5022, 5027, 5031, 5038 and 5042 with the four supplied Metal views. The two loftTie18 sheets and origShop18 show the red dash, black letter returns and spiral column. Q_5027 shows the second set of letters just inside the doorway. Q_5038 and origGate18 resolve the lines and gold work above the carriageway. The wide19d comparison sets the scale against the whole approach.

Metres follow the [bridge datum](MarsaSpan.md). Station increases towards the water and positive offset is right on approach. Heights use the street datum.

| Feature | Station | Offset | Height |
| --- | ---: | ---: | ---: |
| LOFT including dash | −37.775 | +13.706 | 6.35 |
| Centre of limestone shaft | −39.792 | +16.074 | At fascia level |
| لوفت | −41.615 | +18.356 | 6.35 |
| GRILL | −29.769 | 0 | 10.89 |
| RESTAURANT | −29.741 | 0 | 10.50 |
| Pair of gold monograms | −29.747 | ±3.81 | 11.24 |

The right loggia sits 1.49 m further back than before. I moved the covered corner of its adjoining roof into the outer jamb because it cut through the 8 m balustrade in projection. Both shop signs follow the same 0.69 radian splay. I used the supplied +18.36 m Arabic offset in preference to the individual pick at +20.34 m in loftMarks18.txt. Its station follows from the angle of the fascia.

The timber board projects 2.13 m beyond the round windows. The old deep lintel hid most of the second line from a 1.635 m eye. The new mounting face puts the centre of GRILL within 1 cm of the −29.77 m station and 10.88 m height in the tie list. Both gold devices share the board. I used the supplied spelling غريل above GRILL and a small مطعم below RESTAURANT. The dotted letterforms, red V, folded gold outlines, THE VILLAGE lettering, joinery, lattice and colours are hand-drawn approximations. No brand imagery or fonts are loaded.

## Materials and distances

The existing district builder fits the private geometry in `MarsaPortal.hpp` and `MarsaShopfront.hpp`. Both loggias share the arches, balustrade, spiral stonework and door assembly. Only the approach pier mesh carries the tenant lettering, transformed to match the right wing. There are no new placements, renderer calls or public interfaces.

- The plain Sign faces sit on metal returns. LOFT stands 77 mm proud of the board, GRILL 78 mm and the smaller capitals 50 mm. The red accents and ivory letters use the same daylight and night shading as other plain signs.
- The lower Facade panes use the [Merchants](Merchants.md) room selection. Warm tint, inset glass, narrow iron mullions, timber cheeks and brass pulls surround each entrance. Only the round fanlights and small recessed downlights use Lamp in these fittings. The surveyed amber wall lanterns and passage lighting are unchanged.
- Within 112 m the secondary lines, interior repeat, ironwork, fine fluting and fanlight grilles are present. The middle band keeps both raised primary names, the red accents, gold devices, glazed rooms and a coarser lattice. From 319 m only the main fascia surfaces, round lights and architectural forms remain. Each group uses its existing bounds for distance selection.

## Linux checks

`bash tests/check-marsashopfront.sh` builds the complete district layer from `assets/pearl.map`. It projects the actual placed letter faces into each line and casts from the lane through the largest triangle of each letter. It checks the order, spacing, relief, Arabic dots, unmarked opposite tenant, room materials and the lattice. Both near positions at stations −58 and −108 see all ten RESTAURANT letters and both THE VILLAGE lines. Stations −211 and −439 exercise the two remaining distance bands.

The four unchanged regression checks passed against the same source and map.

| Linux check | Result |
| --- | --- |
| MarsaPortal | 5.36 m minimum clearance across the 11.84 m opening and both lanes. All 44 roof probes passed. |
| MarsaPortal, isolated gate | 3,545,184 bytes, 32 meshes, 69 placements, 24 distance joins. At 52, 198 and 505 m the visible bands contain 48,234, 14,232 and 2,646 triangles. The 14 driver views peak at 50,410 triangles and 20 batches. |
| Districts | 106,458,588 bytes and 134,320 placements. Peak of 689,243 triangles and 778 batches over 80 views. |
| Shopfronts | All 38 existing fascia fittings, 12 projecting signs and six sightlines retained. |
| PortalLights | Four clear green signals, eight unlit lenses, four dark backs, open crossing, continuous handrails, three cones, ten lit and 14 unlit ceiling panels. |

The portable projections use flat tints to check shape and sightlines. Final sunlight, night exposure, interior textures, foliage and traffic still need the lead's integrated Metal views.
