"""Independent scale checks against the published survey, in metres."""
from itertools import combinations

import numpy as np

from measure import write_csv

# East, south from docs/Survey.md. These poses are withheld from both model branches.
SURVEY = {
    "q": {290: (-389.34, -743.64), 294: (-382.41, -773.86),
          300: (-366.90, -819.42), 310: (-329.11, -896.71)},
    "e": {3196: (-1992.8, -272.5), 3204: (-1850.3, -238.7)},
}
LENSES = {"q": (1560.5, -0.0045), "e": (860.6, -0.171)}


def centres(w2c):
    """World-to-camera [R|t] maps a camera centre to zero."""
    return np.linalg.solve(w2c[:, :3, :3], -w2c[:, :3, 3:4])[:, :, 0]


def calibration(route, times, positions):
    """Use the longest time baseline, leaving intermediate survey poses out of the fit."""
    fixed = SURVEY[route]
    lookup = dict(zip(times, positions, strict=True))
    available = fixed.keys() & lookup.keys()
    if len(available) < 2:
        raise ValueError("Need two registered camera centres for scale")
    a, b = min(available), max(available)
    predicted = np.linalg.norm(lookup[b] - lookup[a])
    if predicted < 1e-6:
        raise ValueError("Degenerate trajectory")
    return np.array([a, b]), np.linalg.norm(np.subtract(fixed[b], fixed[a])) / predicted


def spans(name, times, positions):
    fixed = SURVEY[name[0]]
    lookup = dict(zip(times, positions, strict=True))
    anchors, scale = calibration(name[0], times, positions)
    rows = []
    for a, b in combinations(sorted(fixed.keys() & lookup.keys()), 2):
        reference = np.linalg.norm(np.subtract(fixed[b], fixed[a]))
        distance = np.linalg.norm(lookup[b] - lookup[a])
        rows.append(dict(batch=name, start_s=a, end_s=b, survey_xz_m=reference,
                         da3_3d_m=distance, error_m=distance - reference,
                         error_pct=100 * (distance / reference - 1),
                         fit="anchor" if (a, b) == tuple(anchors) else "check",
                         survey_scale=scale, rescaled_m=distance * scale,
                         rescaled_error_pct=100 * (distance * scale / reference - 1)))
    return rows


def validate(values):
    n, h, w = values["depth_m"].shape
    if not 1 < n <= 32 or values["confidence"].shape != (n, h, w) or values["sky"].shape != (n, h, w):
        raise ValueError("Invalid depth, confidence or sky dimensions")
    if values["intrinsics"].shape != (n, 3, 3) or values["extrinsics"].shape != (n, 3, 4):
        raise ValueError("Invalid camera dimensions")
    if not all(np.isfinite(array).all() for array in values.values()):
        raise ValueError("Non-finite output")
    if np.any(values["depth_m"] <= 0) or np.any(np.diff(values["seconds"]) <= 0):
        raise ValueError("Invalid depth or timestamp order")
    if np.any(values["intrinsics"][:, (0, 1), (0, 1)] <= 0):
        raise ValueError("Invalid focal length")
    R = values["extrinsics"][:, :, :3]
    if not np.allclose(R @ R.transpose(0, 2, 1), np.eye(3), atol=1e-3) or np.any(np.linalg.det(R) <= 0):
        raise ValueError("Camera rotation is not proper")
    if "survey_scale" in values:
        scale = values["survey_scale"]
        if scale <= 0 or not np.allclose(values["survey_depth_m"], values["depth_m"] * scale):
            raise ValueError("Incorrect survey depth scale")
        if not np.allclose(centres(values["survey_extrinsics"]),
                           centres(values["extrinsics"]) * scale, atol=1e-4):
            raise ValueError("Incorrect survey camera scale")


def report(out, names):
    rows, cameras = [], []
    summary = ["# Depth and pose cross-check", "",
               "Each batch has its own coordinates. Raw metric estimates have no fitted "
               "trajectory scale. Reference spans are horizontal chords from docs/Survey.md. "
               "DA3 spans are 3D chords, including any inferred height change.", "",
               "The separate rescaled arrays use the first and last registered centres in each batch. "
               "Their anchor rows match by construction. Only check rows test the fit at other times. "
               "Abraj has just two registered positions here, so there is no independent scale check.", "",
               "| Batch | Start s | End s | Survey m | DA3 m | Error m | Error % | Fit | Scale | Rescaled error % |",
               "|---|---:|---:|---:|---:|---:|---:|---|---:|---:|"]
    for name in names:
        with np.load(out / f"{name}.npz", allow_pickle=False) as data:
            values = dict(data)
        validate(values)
        p = centres(values["extrinsics"])
        rows.extend(spans(name, values["seconds"], p))
        for i, t in enumerate(values["seconds"]):
            K, T = values["intrinsics"][i], values["extrinsics"][i]
            useful = ~values["sky"][i]
            if not useful.any():
                raise ValueError("No non-sky pixels")
            row = dict(batch=name, seconds=t, frame=values["frame_ids"][i],
                       x_m=p[i, 0], y_m=p[i, 1], z_m=p[i, 2],
                       fx_px=K[0, 0], fy_px=K[1, 1], cx_px=K[0, 2], cy_px=K[1, 2],
                       survey_f_px=values["survey_K"][0, 0],
                       median_depth_m=np.median(values["depth_m"][i][useful]),
                       median_confidence=np.median(values["confidence"][i][useful]),
                       sky_pct=100 * (1 - useful.mean()), survey_scale=float(values["survey_scale"]))
            row.update({f"w2c_{r}{c}": T[r, c] for r in range(3) for c in range(4)})
            cameras.append(row)
    for r in rows:
        summary.append("| {batch} | {start_s} | {end_s} | {survey_xz_m:.2f} | {da3_3d_m:.2f} | "
                       "{error_m:+.2f} | {error_pct:+.1f} | {fit} | {survey_scale:.4f} | "
                       "{rescaled_error_pct:+.1f} |".format(**r))
    summary += ["", "The model predicts its own intrinsics. survey_K and radial k1 are independent lens "
                "measurements scaled to this grid. Sky depth and confidence use placeholders. "
                "Use the sky mask before any unprojection. Independent chunks can drift in scale, "
                "orientation and origin. Raw confidence is not a probability."]
    write_csv(out / "trajectory.csv", rows)
    write_csv(out / "cameras.csv", cameras)
    (out / "summary.md").write_text("\n".join(summary) + "\n")
