# Slip survey: measured right-lawn hedges along Pearl Boulevard slip 162348033

Measured evidence for artists, not runtime geometry. Source: drive 23 (boulevardRoll22), raw frames
Q_7896..Q_8261, 1664x936 at 6 Hz, cameras from the boulevardRoll22 solution (path0.json, p0.npz; 0.441 px mean
reprojection in the solve). Tool: `tools/measure/slip_survey.py`; table: `docs/ref/SlipHedges.csv`;
test: `tests/check-slipsurvey.sh`.

## Frame and units

- Same setup as the lead's portoElev24.py / roadOrtho24.py (first 90 lines reproduced in `Frame`): road chain
  starting with way 162348033 (162348033, 188684803, 188684804, 162348044, 151530858, 859076963), similarity fit of
  the camera track to that chain (this run: x0 -1270.84, z0 -163.67, yaw -32.04 deg, scale 70.30).
- s: metres along the chain from the start of way 162348033. d: metres from the centreline, positive to the right of
  travel (the lawn). The camera runs at median d = -0.13.
- Heights: metres above the local road, taken as 1.6 m below the smoothed camera height (roadCam, Gaussian sigma 3
  frames). Raw distorted pixels are projected with the solve's single radial term (f 931.32, centre 832/468,
  k1 0.0098).

## Method

1. Vertical plane sweep (main result). Planes at constant d from 2.4 to 16 m (0.1 m steps). Every (s, height)
   cell is projected into each raw frame that sees it 3..28 m ahead (about 12 views). The score is leave-one-out
   windowed ZNCC across views (0.25 m by 0.5 m window). The best d per (s, height) is where the visible surface lies.
   A hedge front is a face whose d stays within 0.15 m over at least 0.3 m of height. Faces are grouped along s
   (1 m bins, at most a 3 m gap, at most a 0.5 m jump in d) and a line is fitted to d(s).
2. Horizontal plane sweep: the same scoring over heights -0.3..2.4 m for (s, d) cells on a 0.1 m by 0.08 m grid.
   This gives the lawn surface in front of each face, the lawn profile, and colour at the measured height for the
   flower search.
3. Independent checks. (a) Sparse SfM points from p0.npz inside each face run: their median height above road
   against the face top. (b) Anchors: template-matched in nearby raw frames (`cv2.matchTemplate`, NCC >= 0.8),
   undistorted and triangulated, with reprojection reported. (c) Datum: the painted edge and kerb band
   (d 1.7..2.5) has to read about 0 to +0.15 m.
4. Self-test (synthetic, numpy only): projection, distortion, undistortion, triangulation (error 2e-13 m), and the
   sweep recovering a 0.62 m plane as 0.61 m.

## Measured hedge fronts (kind=face in the CSV)

| s from-to | d front (start, end) | top above road | lawn in front | hedge above lawn | SfM top check | confidence |
|---|---|---|---|---|---|---|
| 26-30 | 7.29, 6.70 | 1.42 | 0.54 | 0.88 | 1.37 (22 pts) | medium |
| 33-41 | 5.49, 5.23 | 1.12 | 0.50 | 0.63 | 1.08 (29 pts) | high |
| 82-88 | 6.71, 6.76 | 1.27 | 0.61 | 0.66 | 1.36 (25 pts) | medium |
| 130-135 | 7.00, 6.40 | 1.45 | 0.61 | 0.84 | 1.24 (15 pts) | medium |
| 135-142 | 6.26, 6.87 | 1.35 | 0.59 | 0.76 | 0.76 (7 pts), disagrees | low |
| 365-370 | 3.28, 2.78 | 1.00 | 0.20 | 0.80 | 0.95 (50 pts) | medium; close to the kerb, probably a planter or sign base and not lawn hedge |
| 319-323 | 12.22, 11.93 | 1.77 | 1.25 | 0.52 | 2.30, disagrees | low; building-side planting |

Reading the table:
- The 130-142 face kinks: d goes 7.0 to 6.4 and back to 6.9 within 12 m. Over 26-41 the front moves 2 m closer to
  the road. Elsewhere the fronts are straight within 0.05..0.13 m RMS.
- The lawn is a berm, not flat. It stands about 0.5..0.6 m above road level in front of the measured hedges and
  rises from about 0.2..0.4 m at d 3..4 to about 0.5..0.7 m at d 6..8 over most of s 26..300
  (`lawn_profile_bins` in summary.json). Hedges sit on that berm, so they look about 1.1..1.45 m tall from the
  car and are about 0.6..0.9 m tall above their own lawn.
- Width is not measurable from the road. The camera is only about 0.2..0.5 m above the hedge tops, so the tops
  are seen edge-on and the backs are hidden. Width is left blank or set to 0.32 m, which is the grid floor and
  not a measurement.
- Absolute heights carry about +-0.1 m of datum uncertainty. The edge band reads +0.19 m (IQR 0.10..0.28), which
  is consistent with a 0.12..0.15 m kerb plus verge. Heights relative to the local lawn are free of datum bias.

## What this means for src/BoulevardGarden.hpp

- The current kLawnHedges runs sit at d 6.0..6.4. In the overlays their 0.55 m line lies on lawn in front of the
  real hedge fronts (overlay_Q_7940, overlay_Q_7966). The measured fronts run at d 6.3..7.3 (s 26..30 and
  130..142) and d 5.2..5.5 (s 33..41). Heights are 0.6..0.9 m above a lawn 0.5..0.6 m above the road.
- No low flower bed was measured at the current kLawnBeds positions (s 66/68/114/205/207/261, d 4.85..4.95).
  Those markers land on the kerb or grass edge (overlay_Q_7940). Colour candidates (kind=flowers, all marked
  candidate) cluster at s 344..355 d 5..10.5 and at s 197..199 d 8.5..12. Their measured heights of 0.5..1.8 m
  mean flowering shrubs or tree crowns, not ground beds.
- s 142..319 and 370..471: no face passed the checks. That means not measured, not proven absent. The hedges
  there stand further back (d > 10 in Q_7979 and Q_8005), where few views see them at a usable angle.

## Rejected and unreliable output

- kind=step rows are height steps from the horizontal sweep. All are marked candidate: SfM disagrees (palm crowns
  above) or nothing confirms them. Palm shadows on the berm cause most of them. Do not use them.
- The lane surface (d < 1.4) has no texture, and its reading (median 0.52 m) is noise, not a datum error.
- Anchor triangulation agrees on height (median |dh| 0.015 m) but lies along the viewing rays (|ds| 0.5 m,
  |dd| 0.3 m) and has a 5 px median reprojection. Template matches on foliage are ambiguous across the 2.4 m
  frame spacing, so anchors are reported but not used to verify runs.
- Flower search is colour only (OpenCV HSV, saturated warm or yellow) at the measured height. It misses white and
  pale flowers and does not tell flowers from coloured objects.

## Reproduce

Hostman Linux with uv (numpy, scipy, opencv-python-headless), at most 4 threads, about 3 minutes per sweep:

    python3 tools/measure/slip_survey.py run --solutions <solutions dir> --frames <frames dir> --out out
    python3 tools/measure/slip_survey.py run ... --reuse out/sweep.npz      # re-analyse only (reads vsweep.npz beside it)
    bash tests/check-slipsurvey.sh

Raw evidence (sweep.npz, vsweep.npz, summary.json, height_map.jpg, ortho_map.jpg, overlay_Q_*.jpg):
`/Volumes/4TB/dev/assets/the-pearl-qatar/builds/slipStereo24`. Overlay key: green or orange line is the measured
face top, cyan is its foot or lawn line, blue is a horizontal step, magenta is a flower candidate, red is the
current kLawnHedges line at 0.55 m and the kLawnBeds markers, white ticks are stations every 5 m at d 1.8..2.4.
