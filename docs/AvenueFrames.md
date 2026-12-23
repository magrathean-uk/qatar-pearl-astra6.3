# Pearl Boulevard garden frames

Four independent cream surrounds stand on garden 1036003536, to the right of slip 162348033. The positions are in metres. The centre is halfway between the feet at the lawn surface. Station s follows the slip and d increases towards the service road. Yaw is the engine's rotation of the left-to-right chord, with local +Z facing the driver.

| Drive 23 detection | Centre (X, Y, Z) | s | d | Width × height | Blue width × crown height | Yaw |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 0 | −1113.95, −0.055, −247.75 | 168.423 | 22.505 | 1.94 × 3.10 | 1.38 × 2.765 | 42.1° |
| 6 | −1051.74, −0.055, −293.32 | 245.202 | 22.193 | 2.20 × 3.10 | 1.56 × 2.765 | 52.6° |
| 8 | −1032.64, −0.055, −311.82 | 271.536 | 18.506 | 4.05 × 2.55 | 2.97 × 2.175 | 46.3° |
| 10 | −914.00, −0.055, −410.00 | 425.516 | 11.541 | 3.30 × 3.45 | 2.40 × 3.135 | 44.7° |

## Interpreting the film

The Drive 23 front and edge crops, blueCrop25 and Q_7975, Q_8009, Q_8023, Q_8089 and Q_8094 show the square spring shoulders, fine raised rim and dark inner return. The opaque blue carries no visible lettering. The final panel has a short opening underneath. Its shape also supplies the hidden bottoms of the first three. The plain cream back and 0.326 m overall depth are estimates.

The outer chords in boards25 give the first three widths and bearings. Differences between fitted stone tops and blue heads in archTri25b suggest about 0.31, 0.43 and 0.49 m of headroom. The two fits use different sight lines. The model uses 0.335, 0.335 and 0.375 m based on the visible proportions. The hedges hide the lower edges, so total heights are approximate. Each foot continues 45 mm below the triangle surface. The surveyed absolute Y values include a difference in ground level from the simulator.

Detections 9 and 10 follow the same arch past one date palm. The last stone fit has the highest residual (4.23 pixels). Its centre at s 427.78 and the blue fit at s 423.03 bracket the adopted centre. The view past the palm and the proportions in Q_8089 and Q_8094 guided the 3.30 m width and 3.45 m height. Its face is about 10° off the reverse slip bearing.

## Fit to the built scene

An initial conservative box 0.36 m deep at each fitted position found three conflicts. At 0 a low tree crown crossed the box, so the centre moved 0.80 m towards approaching traffic. At 6 and 8 the service pavement overlapped by 1.05 and 0.86 m. Shifts of 1.25 and 1.05 m along the respective chords towards the slip leave the complete returns on grass. The last centre needed no further shift.

Minimum clearances below are conservative horizontal distances in metres from a rectangle enclosing the entire frame. The test projects each nearby triangle onto the two frame axes and its own edge normals. The paving column includes every Roads triangle. The planting column includes trunks, hedge bodies, palm skirts and leaf cards in all Landscape distance bands up to frame height. The building bound subtracts the frame half-diagonal from the closest mapped footprint distance.

| Detection | Asphalt | All paving | Palm trunk radius cleared by | All planting | Buildings |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0 | 4.263 | 2.021 | 8.930 | 0.153 | 36.000 |
| 6 | 2.432 | 0.192 | 0.497 | 0.280 | 27.379 |
| 8 | 2.435 | 0.195 | 4.893 | 1.071 | 25.822 |
| 10 | 5.001 | 2.761 | 4.444 | 3.776 | 23.983 |

Landmarks calls the builder once after PortoWelcome. The two tall frames share one mesh. The wide and final frames each have their own proportions. The exact slip, boulevard, garden, service road and nearest building traces plus the containing island identify the site. The existing Stone and Paint materials provide the limestone and glossy panel. Each frame is solid to the car: a closed slab as wide as the stone and as deep as its rim. No texture or shader changes.

Run `bash tests/check-avenueframes.sh` on Linux. It probes 63 points per footprint against Terrain triangles, checks closed geometry, registration, approach, clearance and Landmarks cost. Set `AVENUE_VIEW_DIR` for optional CPU crops with the Terrain, Roads and Landscape layers. The test rasteriser draws whole leaf cards and uses approximate light.

The four placements use 105,264 bytes of vertex and index data across three closed meshes of 516 triangles each. The branch built 36,980,040 bytes of Landmarks geometry. The blue showed in 11 of 12 approach crops at 34, 24 and 16 m before each station. At 16 m before frame 0, a palm trunk covered the inset. These are aimed crops from the driver's eye position. Native lighting and the complete drive belong to the integration pass.
