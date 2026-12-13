# Street 201 west parapet

The northbound driver passes the first planter against the blue flats and the second against the ochre end wall. The left-hand 500 × 400 px lower crops of Q_0895, 0897, 0899 and 0900 show the first pier. Q_0906, 0907, 0910 and 0912 show the second. The pale clay, flared lip, raised seam, deep coping shadow and splayed foot are most apparent in Q_0899 and Q_0912.

## Placement

The survey gives stations 0.74 and 40.01 m from the southern end of way 256498981. The map stores this way north to south. Project the centre of the built parapet onto the axis from south to north and interpolate there. This also gives the footway level, bearing and grade at each seat. The survey's lateral offsets would put the planters beyond the simulated rail. The centres here are about 5.90 m west of the axis, halfway through the 0.32 m wall. The approaching and departing wall rows extend onto the neighbouring ways.

## Section

The proportions below are estimates from the street views. Heights start at the local footway.

| Part | Shape and dimensions |
| --- | --- |
| Stone box | 1.96 m along the rail and 0.84 m across. A 58 mm flare at the foot dies out 0.20 m up. The lower courses follow the grade. |
| Coping | Level from 1.13 to 1.235 m. The rolled edge projects 86 mm over the shaft. |
| Empty planter | A buff terracotta taper with a bead 0.218 m above the bed. Outside diameter 0.628 m at the lip, rim height 1.85 m. The inside returns to a floor 55 mm above the bed. |

The upright projects 0.26 m past the existing wall face. Its four rendered edges supply the four vertical road contact faces from the top of the batter to the underside of the coping. The low flare stays below the vehicle step height. The existing wall continues through the masonry. Both round tubes terminate inside the returns. The surviving posts keep their original spacing.

The two graded shafts use road detail chunks. The level coping and vessel share one instanced mesh in the road builder. Only Stone and Stucco are used. No change to the public API, road profile, east rail, lamps or apartment meshes.

## Portable check

Run `bash tests/check-canalpiers.sh` on Linux with the shipped map. The test samples the indexed surfaces for the batter, coping, seam, rim, cavity and adjacent tubes. It checks the two stations against the wall, the contact edges, mesh sharing and the road memory limit. The lead checks the full street with the native renderer.
