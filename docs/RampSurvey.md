# Gewan split on Al Safliya Street

There are two nearby splits in video 03. The taper between Al Safliya Street and the ramp leading to Gewan is on the driver's right, across the dark strip. On the left a slip joins the through carriageway, marked with white hatching.

The surveyed camera at 3196 s has already passed the end of the separation island on the right. The original map placed the beginning of the new road ten metres ahead of this car. As a result the rendered driver could see straight up the ramp through the space where the metal barrier and a cream wall belong.

## Locations from parallax

The observations in [the survey script](../tools/measure/gateway.py) are frame indices or measurements in the original 1280 by 720 images. The table uses the same 184 calibrated camera poses and tower anchors as the existing entrance survey. Coordinates are in metres. The table includes the local correction from the camera in [AbrajRoad](AbrajRoad.md) at 3196 s, +0.86 east and −2.97 south. Use the road height model for placement. The absolute height in the survey depends on normalising the mean eye height along the track.

| Feature | Frames | Survey X, Z | Local X, Z | Max residual |
| --- | --- | --- | --- | ---: |
| Foot of blue traffic sign | 12772 to 12780 | −1996.58, −266.78 | −1995.72, −269.75 | 2.0 px |
| Round face above the same foot | 12772 to 12780 | −1996.25, −266.59 | −1995.39, −269.56 | 1.0 px |
| Landward yellow reflector | 12776 to 12784 | −1980.71, −262.10 | −1979.85, −265.07 | 2.1 px |
| Seaward yellow reflector | 12772 to 12782 | −1982.94, −253.85 | −1982.08, −256.82 | 1.1 px |
| Speed post on the promenade side | 12772 to 12780 | −1993.95, −258.01 | −1993.09, −260.98 | 4.5 px |

The two reflector centres are 8.55 m apart. The island post sits 15.8 m behind the first guardrail end along the direction of travel. The common translation preserves those dimensions. These controls and the [Qatar Centre for GIS](https://services.gisqatar.org.qa/server/rest/services/Imagery/QatarSatelitte_WGS84/MapServer) plan indicate an earlier, smoother divergence. The spacing of side studs and the outer lane width can be assessed in adjoining frames. Keep the through road and its approaching traffic steady. The island should separate only after the split and the cream walls start at the barriers. The planting on the right sits above the general terrain where the road climbs.

All positions are artist measurements for the driving scene. Their residuals describe reprojection within this footage and do not quantify absolute surveying accuracy.
