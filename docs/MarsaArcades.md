# Via Marsa Arabia court

The two original pairs of arches beside the [passage](MarsaPortal.md) now continue round the court. Six new openings on each side follow the changing street tangent. On the right, the Médilux pavilion turns the corner between LOFT and the first pair. On the left, SHIRVAN MÉTISSE and شيرفان ميتيس occupy the two bays beside the original wing.

## Survey fit

The measurements use the [bridge frame](MarsaSpan.md). Station increases towards St Regis. Positive offset is on the driver's right. All dimensions below are metres above or relative to the street datum.

| Feature | Station | Offset | Height |
| --- | ---: | ---: | ---: |
| Médilux left and right corners | −44.044 to −51.552 | +20.833 to +25.939 | 17.41 at coping |
| Recessed pavilion roof and parapet | | | 18.375 and 18.859 |
| Keyhole surround and narrow light | −47.798 at centre | +23.386 at centre | 5.446 at head, 9.453 at slot centre |
| Restaurant spiral pier, setting out point | −49.398 | −25.463 | 10.07 at capital |
| New arch soffit and crown | | | 12.538 and 13.438 |
| Return cornice | | | 16.24, rising to 16.96 at the north wing |
| North and south ends | −77.45 and −88.26 | −28.62 and +23.24 | 16.41 at the terminal piers |

I used the supplied film 01 frames Q_4974 to Q_5025, especially the large Q_4989, Q_4995 and Q_5001 crops, the three survey tables and the matched twoWings20 views. The consistent high points and the mapped end corners set the envelope. The individual arch picks vary in depth. I fitted shared springers and a continuous cornice through the return, keeping the original two wing transforms. The far bends, room layouts, carved motifs and stroke outlines are interpretations. The tablet reads MEDILUX with ميدي لوكس above it. Both names use the [portal shopfront](MarsaShopfront.md) pen with folded metal returns at close range.

## How it fits into the district

[MarsaPortal.hpp](../src/MarsaPortal.hpp) recognises consecutive corners on the two 8 m retail footprints only when the central portal is present. The fitter accepts either winding and a rotated start vertex. Four north edges on 489870263 and six south edges on 489870261 give way to the new fronts. The nested Zabarjad shop, 1245834920, also projected through the fourth south bay. Its four covered edges tuck behind the gallery and its back edge stays in place. An incompatible overlapping shop restores the standard south frontage. An absent shop needs no cuts.

Only the intermediate roof corners move behind the gallery. The map, endpoint connections, vertex order and seed indices stay intact. The 8.035 m balcony finish covers the old roof along the tapered ends. The front and rear edges of the roof share mitres at every pier. A curved parapet joins the straight arch chords and the ends turn down into the lower retail buildings.

[MarsaArcades.hpp](../src/MarsaArcades.hpp) is private to the portal builder. The openings, café and boutique doors, spiral shafts, chamfered piers, terminal lancets, bronze lamps and carved screen tiles share meshes. Arch and door instances scale only across each bay. The shop glass is 2.72 m behind the setting out line. The primary meshes use the portal's 112 m and 319 m distance transitions. The screen loses its bevels at 112 m. Its simplified pattern and the wall lights end at 212 m. The far band keeps the roof, arch depth, rail, keyhole and slot. There are no changes to the rendering interface, road model or resources.

## Portable verification

Run `bash tests/check-marsaarcades.sh` on Linux. An optional existing directory argument receives twelve 1920 × 1080 PPM views of the district geometry. They use the supplied camera poses and a depth buffer. The previews show flat interior tints and omit native lighting, traffic and vegetation.

The test failed on the original model at Q_4986 with zero visible pixels on all four lines. On the revised district, the following numbers count frontmost sign pixels, Latin then Arabic. The Latin half of the restaurant passes out of the left edge by Q_5001.

| View | MEDILUX | Shirvan Métisse | District triangles | Batches |
| --- | ---: | ---: | ---: | ---: |
| Q_4986 | 199 / 285 | 269 / 224 | 259,220 | 432 |
| Q_4989 | 228 / 318 | 308 / 288 | 258,824 | 437 |
| Q_4995 | 278 / 441 | 431 / 356 | 260,609 | 442 |
| Q_5001 | 399 / 575 | 0 / 474 | 248,335 | 436 |

In a separate projection with terrain, roads and landscape, a street lamp crosses the Médilux tablet at Q_4995. The tablet still shows 200 Latin and 264 Arabic pixels in that view. Q_4989 and Q_5001 give a clear view. The lamp stays at its original position.

The four-footprint comparison retained 384 unaffected placements with identical mesh data and transforms. It found none of the 102 displaced shop placements left in the new fronts. The geometry checks cover all twelve bays, the shoulder joints, soffits, deck, roof, glazing, alternating stones, open railings, spiral cuts, lanterns and inscriptions. They also exercise missing, changed, split and reordered map inputs.

| Eye station | Active triangles reaching the court west of station −41 | Minimum clearance beyond the circular lane |
| --- | ---: | ---: |
| −89 | 76,188 | 3.349 m |
| −238 | 18,389 | 3.349 m |
| −527 | 4,168 | 3.583 m |

Clearance uses a conservative separating plane for each low triangle against the mapped 6.2 m wide roundabout. The separate passage check retained 5.36 m headroom across both lanes and the shared 11.84 m opening. The original shopfront checks retained the LOFT and GRILL fittings, 38 atlas fascias and 12 blade signs.

The full district layer rose from 107,238,288 to 108,438,192 mesh bytes. In the 80-view district check, the 4K peak rose from 692,742 to 694,182 triangles and from 786 to 795 batches. These are geometry counts. Native frame times and lighting require an integrated capture.
