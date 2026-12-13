# The north end of Marina Drive

A daylight drive through Qanat shows three tall fans behind the barrier and a white stepped villa between them. They also appear from the other drive, in warm evening light. The original road extract supplies the roundabout and the northern residential loop but omits several buildings and the strip of clipped planting inside the loop. The simulator previously showed bare sand on both sides of that road.

## Reproducing the plan

The [Qatar GIS image](https://services.gisqatar.org.qa/server/rest/services/Imagery/QatarSatelitte_WGS84/MapServer/export?bbox=51.54690002,25.37864338,51.55071538,25.38166744&bboxSR=4326&size=1576,1249&imageSR=4326&format=jpg&transparent=false&f=image) is a 1,576 by 1,249 pixel WGS84 export. Its bounding rectangle is 384 m by 335 m centred on model x −120, z −1125. The lack of an acquisition date limits what can be inferred about building completion. The western plot appears unfinished in that image. Comparison with the drives supports finished light façades to the east.

I sampled the two straight stretches, the bend at the northern end and the small roundabout of ways 1035752408 and 1320148234. I fitted a translation by robust least squares on 11 observations with 1.65 m soft L1 scaling. The residual RMS distance to the centreline is 0.79 m. This is a measure of alignment, not a guarantee of building accuracy. The centre of the image and both axes remain fixed. The correction offsets are 2.304 m east and 0.662 m north.

For original pixel coordinates starting at the top left, x = (u + 0.5) × 384 / 1576 − 312 + 2.304 and z = (v + 0.5) × 335 / 1249 − 1292.5 − 0.662. The [outline table](ref/MarinaDrive.csv) records approximate roof edges, access lines, lot limits, planting and paving. Roof corners, visible shadows and masonry may differ by metres. The table supports placement of the scene, not cadastral use. Heights and hidden elevations need judgement. The cut lines record the entrances visible in the aerial image, not obstacles across the lanes. Keep the street and the western arm of the roundabout navigable.

## View from the gates

Five observations in the daylight camera solve at frames 4156, 4160, 4163, 4166 and 4168 triangulate three fan tips. The figures are sensitive to distance along the ray. Surveying their crowns in the evening camera solve places the same group within the centre of roundabout 256499047. The different tip heights also reflect canopy growth and camera registration. Use the carriageway edge and clear trunk space as the limits.

| Fan | Daylight tip x, y, z in metres | Pixel RMS | Evening tip x, y, z in metres | Pixel RMS |
| --- | --- | ---: | --- | ---: |
| Left | −238.34, 10.45, −1011.35 | 0.93 | −243.70, 7.52, −1007.36 | 1.54 |
| Centre | −233.73, 10.74, −1008.85 | 0.78 | −236.22, 8.56, −1009.13 | 1.55 |
| Right | −230.99, 10.05, −1007.27 | 1.10 | −234.41, 7.78, −1006.35 | 2.43 |

The white villa has square recesses, a pronounced parapet and a stair tower. The roof on the far eastern shore projects between the palms in both camera solves. The images resolve broad volumes there. Thin frames and stone joints are interpretations at driving distance. Nothing shown in this study changes the vehicle’s route or the default view.
