# Beach Centrale on Pearl Boulevard

The eastbound view along Street 100 puts the water park on the right, opposite two apartment buildings in Giardino Village. The December 2026 map labels this patch as a park. The simulator originally filled it with grass, trees and palms. The pool occupies part of the park, leaving the paths and lawn along the road open.

## Reference views

- [World Driving Tours, drive 23](https://www.youtube.com/watch?v=waqy2Q2jYVs&t=1518s) supplies the driver's approach. The grey post with a parking restriction, pink paving, flower bed and green lane pass the window before the bright green fence, the small entrance hut, the canopy and the taller tiled roof. The local survey numbers frames at six per second. Q_9102 to Q_9144 cover this approach.
- [Qatar's orthophoto at the pool](https://services.gisqatar.org.qa/server/rest/services/Imagery/QatarSatelitte_WGS84/MapServer/export?bbox=51.55918072,25.36946741,51.56170442,25.37141724&bboxSR=4326&size=1700,1313&imageSR=4326&format=jpg&transparent=false&f=image) gives the plan, the shape at each end of the basin and the width of the grass verge. The [park outline](https://www.openstreetmap.org/way/1033522181) and the [eastbound carriageway](https://www.openstreetmap.org/way/151530016) register the site on the map.
- [ILoveQatar's poolside photograph](https://www.iloveqatar.net/guide/living/kid-friendly-free-beaches-outdoor-playgrounds-parks-doha) looks back towards the street across the shallow pad. The order of the blue twin slides, curled flumes and outside runs is reversed relative to the driving view.
- The [opening aerial from ILoveQatar](https://www.iloveqatar.net/qatar2022/news/the-pearl-and-gewan-islands-get-ready-to-welcome-world-cup-fans-doha-qatra) and [The Peninsula's 13 November 2022 coverage](https://thepeninsulaqatar.com/article/13/11/2022/the-pearl-island-gets-ready-to-welcome-world-cup-fans) show the circular pool, shade sails, play tower and deck furniture. The opening aerial shows a flat roof. The later driving view and the overhead image agree on the terracotta roof and roadside screening, so the model follows the later views.

The reference photographs and footage stay outside the game. The meshes, surfaces, screen fabric and textures are drawn by the simulator.

## Survey control

The map origin is longitude 51.55°, latitude 25.37°. World x runs east, z south and y up. In the park, u points along the boulevard and v points into the venue. The axes rotate by 41.8° in the x,z plane about the dark tank at x 1068.82, z −28.99. The values below come from projecting the same features across overlapping views. Residuals measure image alignment in the 1664 × 936 camera solve. They do not establish absolute surveying accuracy.

| Feature | Views | x | z | y | Largest reprojection residual |
|---|---:|---:|---:|---:|---:|
| Tank | 5 | 1068.82 | −28.99 | 10.05 | 2.3 px |
| Amber canopy | 4 | 1063.53 | −30.46 | 8.02 | 1.4 px |
| Entrance hut roof | 2 | 1047.36 | −57.42 | 4.37 | 0.3 px |
| Main roof | 2 | 1089.55 | 7.11 | 6.81 | 0.4 px |
| Parking disc centre | 6 | 1021.75 | −101.63 | 1.96 | 1.1 px |

The projected fence corner differed by as much as 22.5 px and the low pipe by 20.2 px. Neither controls the perimeter. The deck follows the overhead outline, with the tank as its anchor. The road runs near v −33 and the street fence near v −12. Positions close to the kerb use the game pavement for lateral alignment because the camera solution drifts outwards. The parking disc is at station 2558.51 m on the eastbound axis.

## What the reconstruction estimates

The pool floor depth, the unseen sides of the two buildings, the distribution of loungers and the exact curves of individual slides are estimates. The shallow water, planted area, public path and terrace are separate surfaces. The green screen is opaque in the renderer. The closed gate and perimeter stop vehicles. The simulation models the road and the view into the park. It has no swimming mode.

The positional checks are in [PoolSite.hpp](../src/PoolSite.hpp). [ParkPool](ParkPool.md) covers the deck, floor, water and ground queries. [PoolClear](PoolClear.md) removes trees and collision shapes inside the footprint. [PoolFence](PoolFence.md) covers the screen, gate and barriers. [PoolClub](PoolClub.md) describes the rooflines, openings, shade and furniture. [EastWalk](EastWalk.md) and [ParkPetals](ParkPetals.md) cover the public promenade outside the fence.
