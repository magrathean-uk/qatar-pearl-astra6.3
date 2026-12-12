# The two arrivals

The camera solves used to fit the [Abraj ramp](RampSurvey.md) and [west loading strip](QanatParking.md) also give scale to the permanent arrival landmarks. Run [gateway.py](../tools/measure/gateway.py) with the video 03 solution and [qanat.py](../tools/measure/qanat.py) with the video 01 solution. Each pixel record uses a 1,280 by 720 source frame. Each bundle of sight lines is fitted in three dimensions before converting to scene metres. The figures below are estimates of feature locations, not geographic control points.

## Corso Venezia

| Feature | X east | Y up | Z south | Views |
| --- | ---: | ---: | ---: | ---: |
| Near lion crown | −305.20 | 7.19 | −956.25 | 6 |
| Near pier cornice | −305.12 | 5.22 | −956.62 | 7 |
| Far lion crown | −292.24 | 7.19 | −972.16 | 10 |
| Far pier cornice | −292.32 | 5.15 | −972.11 | 10 |

The head and cornice positions were chosen separately. The heights agree closely across the pair. The animal and plinth together occupy about two metres above the coping. The piers stand roughly 20 metres apart, framing the public turn at Street 201. Temporary barriers in the video change which lane the driver could use at that date.

## Al Safliya Street

The fork fit shifts the reconstructed points 0.86 m east and 2.97 m north. The plan locations below include that shift. The y column is a relative guide only. Use the road surface beneath the individual post to seat its base.

| Feature | X east | Y up | Z south | Views |
| --- | ---: | ---: | ---: | ---: |
| First promenade finial | −2023.95 | 9.21 | −270.12 | 5 |
| Second promenade finial | −1992.60 | 9.51 | −259.33 | 6 |
| Tall median finial | −1999.68 | 12.11 | −286.27 | 6 |
| Maroon flag, pole foot | −1956.63 | 0.77 | −258.72 | 6 |
| First orange panel, pole foot | −1908.17 | 1.24 | −247.00 | 5 |
| Second orange panel, top left | −1861.06 | 6.41 | −235.43 | 6 |

The promenade pendants sit about two metres in from the poles. On the planted side of the ramp the maroon flag is about 2.4 m long. The bright panel further along is about three metres high. The second panel is partly occluded by a row of temporary cones and the bridge approach. Only points visible in multiple frames were retained.
