# Astra 6.3 city and driving projects on GitHub

**The Pearl, Qatar  ·  48 hours ending 13 December 2026 at 08:50:18 GMT**

For a moving driver’s view, start with the glass and road surfaces in Forest Drive, Tokyo’s window filtering and Shibati’s recessed façades. The Shanghai project is particularly useful for recognising waterfront buildings by their outline.

## Eight new repositories

I searched public GitHub repositories and commit messages, then checked the source trees, creation dates and the authors’ credits. Every entry below was created between 11 December 08:50:18 and 13 December 08:50:18 GMT. The linked revision also falls in the window. Each model attribution comes from the project. I inspected the code without running these projects. The suggestions describe how we can use the techniques in The Pearl.

### [Forest Drive Bench](https://github.com/ammosu/forest-drive-bench/tree/4fd1e312564a6c31eaa8a58f567c478bda0cb93b)

ammosu/forest-drive-bench  ·  Created 12 Dec 10:53  ·  [Revision 13 Dec 08:35](https://github.com/ammosu/forest-drive-bench/commit/4fd1e312564a6c31eaa8a58f567c478bda0cb93b)  ·  [Astra credit](https://github.com/ammosu/forest-drive-bench/blob/4fd1e312564a6c31eaa8a58f567c478bda0cb93b/README.md#L21)

A C++ and Vulkan comparison with a dedicated Astra 6.3 Persistent run. The rendered film is an offline test. [Windscreen](https://github.com/ammosu/forest-drive-bench/blob/4fd1e312564a6c31eaa8a58f567c478bda0cb93b/runs/gpt-6.3-astra-persistent/shaders/glass.comp#L4-L46) · [Outdoor metering](https://github.com/ammosu/forest-drive-bench/blob/4fd1e312564a6c31eaa8a58f567c478bda0cb93b/runs/gpt-6.3-astra-persistent/shaders/meter.comp#L33-L53) · [Asphalt](https://github.com/ammosu/forest-drive-bench/blob/4fd1e312564a6c31eaa8a58f567c478bda0cb93b/runs/gpt-6.3-astra-persistent/shaders/road.glsl#L10-L50).

Calculate faint glass reflections in the Land Cruiser’s coordinate frame. As the sun moves across the windscreen, a clean central sweep should remain visible. Meter against the street, keeping the dark dashboard out of the exposure calculation.

### [Tokyo Night Flight](https://github.com/libraz/tokyo-nightflight/tree/5cb7c63a8de8903fbe1d0a69de5fb9859bcca719)

libraz/tokyo-nightflight  ·  Created 12 Dec 07:01  ·  [Revision 12 Dec 18:26](https://github.com/libraz/tokyo-nightflight/commit/5cb7c63a8de8903fbe1d0a69de5fb9859bcca719)  ·  [Astra credit](https://github.com/libraz/tokyo-nightflight/blob/5cb7c63a8de8903fbe1d0a69de5fb9859bcca719/README.md#L13)

An interactive night flight over real Tokyo using PLATEAU and OpenStreetMap. [Window filtering](https://github.com/libraz/tokyo-nightflight/blob/5cb7c63a8de8903fbe1d0a69de5fb9859bcca719/src/city-shaders.ts#L69-L76) · [Light pools](https://github.com/libraz/tokyo-nightflight/blob/5cb7c63a8de8903fbe1d0a69de5fb9859bcca719/src/ground/roads.ts#L128-L147) · [Shop spill](https://github.com/libraz/tokyo-nightflight/blob/5cb7c63a8de8903fbe1d0a69de5fb9859bcca719/src/ground/roads.ts#L322-L338).

At a grazing angle the thin vertical dividers disappear before the floors do. Filter each separately to keep Porto Arabia’s towers stable in motion. Extend shop light across adjoining paving at night.

### [Shanghai Bund](https://github.com/qingxi2020/shanghai-bund-threejs/tree/f3dd2be06bb9bc1b1b1109b53ca89c5352fc3dea)

qingxi2020/shanghai-bund-threejs  ·  Created 13 Dec 06:50  ·  [Revision 13 Dec 06:50](https://github.com/qingxi2020/shanghai-bund-threejs/commit/f3dd2be06bb9bc1b1b1109b53ca89c5352fc3dea)  ·  [Astra credit](https://github.com/qingxi2020/shanghai-bund-threejs/blob/f3dd2be06bb9bc1b1b1109b53ca89c5352fc3dea/README.md#L11)

An offline waterfront with weather, wandering cameras and a one-minute film. [Waterfront architecture](https://github.com/qingxi2020/shanghai-bund-threejs/blob/f3dd2be06bb9bc1b1b1109b53ca89c5352fc3dea/src/heritage.js#L66-L110) · [Clock tower](https://github.com/qingxi2020/shanghai-bund-threejs/blob/f3dd2be06bb9bc1b1b1109b53ca89c5352fc3dea/src/heritage.js#L40-L64).

Set bay width, number of floors, parapet profile and roofline per landmark. Use a shared material library for the surrounding buildings. Compare one route from multiple viewpoints to catch flattened silhouettes.

### [Shibati, Chongqing](https://github.com/magicgh/shibati/tree/8a44166d8c2d6629eb6058c324bb0095234a7ef0)

magicgh/shibati  ·  Created 12 Dec 09:40  ·  [Revision 12 Dec 20:20](https://github.com/magicgh/shibati/commit/8a44166d8c2d6629eb6058c324bb0095234a7ef0)  ·  [Astra credit](https://github.com/magicgh/shibati/blob/8a44166d8c2d6629eb6058c324bb0095234a7ef0/README.md#L125)

A walk through a historic neighbourhood at pedestrian height. [Window bays](https://github.com/magicgh/shibati/blob/8a44166d8c2d6629eb6058c324bb0095234a7ef0/src/facade.js#L22-L53) · [Gates](https://github.com/magicgh/shibati/blob/8a44166d8c2d6629eb6058c324bb0095234a7ef0/src/facade.js#L54-L80) · [Balconies](https://github.com/magicgh/shibati/blob/8a44166d8c2d6629eb6058c324bb0095234a7ef0/src/facade.js#L112-L127).

Give each Qanat frontage a measured rhythm of recessed windows, rails, screens and doors. At road speed, shadows under those edges do more than a brighter colour.

### [Kowloon Walled City](https://github.com/duliangkuan/kowloon-walled-city/tree/84c9aa4c61c6c795b46c8cb3e442e1101cd46636)

duliangkuan/kowloon-walled-city  ·  Created 12 Dec 06:45  ·  [Revision 12 Dec 06:59](https://github.com/duliangkuan/kowloon-walled-city/commit/84c9aa4c61c6c795b46c8cb3e442e1101cd46636)  ·  [Astra credit](https://github.com/duliangkuan/kowloon-walled-city/blob/84c9aa4c61c6c795b46c8cb3e442e1101cd46636/README.md#L4)

A research-led reconstruction with separate lighting for close alleys. [Baked lighting](https://github.com/duliangkuan/kowloon-walled-city/blob/84c9aa4c61c6c795b46c8cb3e442e1101cd46636/src/bounce.js#L6-L29) · [Light injection](https://github.com/duliangkuan/kowloon-walled-city/blob/84c9aa4c61c6c795b46c8cb3e442e1101cd46636/src/bounce.js#L48-L62) · [Surface weathering](https://github.com/duliangkuan/kowloon-walled-city/blob/84c9aa4c61c6c795b46c8cb3e442e1101cd46636/src/atlas.js#L4-L23).

A broad city field handles roofs. Spend the denser lighting budget around occupied arcades, shop windows and gate recesses. Compare shadowed corners from across the street before increasing the whole island’s resolution.

### [BUPT Xitucheng, Beijing](https://github.com/limit-coding/bupt-xitucheng-3d/tree/5f6d4aadcd92a22cfbddce0c0e2b98639cdff01c)

limit-coding/bupt-xitucheng-3d  ·  Created 13 Dec 07:13  ·  [Revision 13 Dec 06:54](https://github.com/limit-coding/bupt-xitucheng-3d/commit/5f6d4aadcd92a22cfbddce0c0e2b98639cdff01c)  ·  [Astra credit](https://github.com/limit-coding/bupt-xitucheng-3d/blob/5f6d4aadcd92a22cfbddce0c0e2b98639cdff01c/README.md#L4) · [Co-credit](https://github.com/limit-coding/bupt-xitucheng-3d/blob/5f6d4aadcd92a22cfbddce0c0e2b98639cdff01c/README.md#L57)

A first-person mapped campus. The author credits both Astra 6.3 and Gemini. [Footprint clearance](https://github.com/limit-coding/bupt-xitucheng-3d/blob/5f6d4aadcd92a22cfbddce0c0e2b98639cdff01c/src/scene/campusScene.js#L16-L39) · [Extruded buildings](https://github.com/limit-coding/bupt-xitucheng-3d/blob/5f6d4aadcd92a22cfbddce0c0e2b98639cdff01c/src/scene/campusScene.js#L457-L496).

Probe recesses in the actual building outline before placing palms and street furniture. A single bounding rectangle loses the walkable space inside a colonnade.

### [Heliostat and Meridian](https://github.com/nbonamy/3d/tree/d5c87b9fe84c108dcc5d61a1918a75f33d35ca1c)

nbonamy/3d  ·  Created 12 Dec 17:33  ·  [Revision 12 Dec 22:52](https://github.com/nbonamy/3d/commit/d5c87b9fe84c108dcc5d61a1918a75f33d35ca1c)  ·  [Astra credit](https://github.com/nbonamy/3d/blob/d5c87b9fe84c108dcc5d61a1918a75f33d35ca1c/README.md#L50)

A lighting study of interactive scenes with baked surface lighting and volume data. [Atlas and grid](https://github.com/nbonamy/3d/blob/d5c87b9fe84c108dcc5d61a1918a75f33d35ca1c/engine/renderer.js#L35-L54).

Keep high-frequency contact shade on surfaces and use a lower-resolution grid for moving cars, people and vegetation. Check the transition at a bridge or covered hotel entrance.

### [Manhattan traffic](https://github.com/mustafaakben/NYC-traffic-simulation/tree/289a35c12a04a8fb692c5c072220c8609758e1ab)

mustafaakben/NYC-traffic-simulation  ·  Created 12 Dec 16:47  ·  [Revision 12 Dec 16:57](https://github.com/mustafaakben/NYC-traffic-simulation/commit/289a35c12a04a8fb692c5c072220c8609758e1ab)  ·  [Astra credit](https://github.com/mustafaakben/NYC-traffic-simulation/blob/289a35c12a04a8fb692c5c072220c8609758e1ab/README.md#L50)

A small C++ traffic study. The author credits Astra for modelling and testing signal plans. [Queue clearance](https://github.com/mustafaakben/NYC-traffic-simulation/blob/289a35c12a04a8fb692c5c072220c8609758e1ab/traffic/model.cpp#L206-L222) · [Signal phases](https://github.com/mustafaakben/NYC-traffic-simulation/blob/289a35c12a04a8fb692c5c072220c8609758e1ab/traffic/model.cpp#L21-L40).

Before a long car enters a junction, account for the space it will need beyond the crossing. Check that fixing one queue leaves a gap for the side street. Measure abrupt braking as well as throughput.

## Three recent updates to an older driving simulator

OpenStreetDrive is excluded from the eight new repositories. These three individual changes fall inside the same 48 hours and each commit credits GPT-6.3 Astra. They provide the closest street-level driving comparison.

- [12 Dec 17:42 · Driver view and parked cars](https://github.com/BrendanH18/OpenStreetDrive/commit/7ab7b21205819bbe7f3a68afdd8e08e4c1c30e46). Choose the detail for each parked vehicle independently, including its cost in reflections and shadows. Test the same crossing in daylight and at night.
- [13 Dec 03:16 · Route guidance](https://github.com/BrendanH18/OpenStreetDrive/commit/5cea8b9b3ce1cb2515966787e0e98a1a5330bcd1). Check when drivers can recognise a turn. The Pearl’s default driver view stays free of a HUD.
- [13 Dec 05:45 · Kitsilano and other Canadian streets](https://github.com/BrendanH18/OpenStreetDrive/commit/b3546c24ae12dc13f34a5f431b467c1cb6e6350d). Group distant scenery and street furniture while keeping near shop rows specific to each district. The author reports 407 to 299 draw calls for the first dry frame at the high setting. Those figures apply to their renderer.

## The two posts

I could not verify a public source link for Kevin Guaman’s Quito Free Roam or [Micky’s Toronto post](https://x.com/Rasmic/status/2131520704545968635). Other projects with those city names have different authors or lack a model credit. I also excluded projects that only used Astra in the title.
