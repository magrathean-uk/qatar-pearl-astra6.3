"""Compare fixed camera pairs. All signed differences are render minus film."""
import argparse
import csv
import json
from pathlib import Path
from statistics import median

import numpy as np
from PIL import Image

from frames import DISTRICT, VIEWS, checked_input

CHANNELS = ("r", "g", "b", "luma")
DYNAMIC_START = 11  # Cityscapes person, rider, all vehicles (including parked cars)


def colour(rgb):
    """Quartiles in display code values. No gamma decoding or exposure correction."""
    if not len(rgb):
        return {}
    y = rgb @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
    quartiles = np.percentile(np.column_stack((rgb, y)), [25, 50, 75], axis=0)
    out = {}
    for channel, (lo, mid, hi) in zip(CHANNELS, quartiles.T):
        out.update({channel + "_p25": lo, channel + "_p50": mid,
                    channel + "_p75": hi, channel + "_iqr": hi - lo})
    return out


def coverage(mask):
    n = int(mask.sum())
    middle = mask.shape[1] // 2
    left = int(mask[:, :middle].sum())
    return dict(pixels=n, area_pct=100 * n / mask.size,
                left_area_pct=100 * left / mask[:, :middle].size,
                right_area_pct=100 * (n - left) / mask[:, middle:].size,
                left_share_pct=100 * left / n if n else None,
                right_share_pct=100 * (n - left) / n if n else None)


def boundaries(a, b):
    """Compare first/last class pixels on scanlines with support in both views."""
    result = {}
    for x, y, first, last in [(a, b, "top", "bottom"), (a.T, b.T, "left", "right")]:
        common = x.any(0) & y.any(0)
        result[first + "_lines"] = int(common.sum())
        if not common.any():
            continue
        for edge, direction in [(first, 1), (last, -1)]:
            delta = (y[::direction].argmax(0) - x[::direction].argmax(0))[common]
            result[edge + "_bias_px"] = np.median(delta) * direction
            result[edge + "_mae_px"] = np.abs(delta).mean()
    return result


def compare(real, sim, a, b, labels, view):
    valid = (a < DYNAMIC_START) & (b < DYNAMIC_START)
    area = int(valid.sum())
    paired, hits, unions = [], 0, 0
    for i, name in enumerate(labels[:DYNAMIC_START]):
        x, y = (a == i) & valid, (b == i) & valid
        common = x & y
        nx, ny, overlap = int(x.sum()), int(y.sum()), int(common.sum())
        union = nx + ny - overlap
        row = dict(view=view, label=name, train_id=i, valid_px=area,
                   real_px=nx, sim_px=ny, intersection_px=overlap, union_px=union,
                   iou=overlap / union if union else None,
                   dice=2 * overlap / (nx + ny) if union else None,
                   area_bias_pp=100 * (ny - nx) / area if area else None)
        if overlap:
            rc, sc = colour(real[common]), colour(sim[common])
            for key in rc:
                if key.endswith(("_p50", "_iqr")):
                    row["real_" + key] = rc[key]
                    row["sim_" + key] = sc[key]
                    row["delta_" + key] = sc[key] - rc[key]
            row["rgb_mae"] = np.abs(real[common].astype(np.int16) - sim[common]).mean()
        row.update(boundaries(x, y))
        paired.append(row)
        hits += overlap
        unions += union
    scores = [r["iou"] for r in paired if r["iou"] is not None]
    frame = dict(view=view, valid_pct=100 * area / valid.size,
                 excluded_pct=100 * (1 - area / valid.size),
                 pixel_agreement=hits / area if area else None,
                 mean_iou=np.mean(scores) if scores else None,
                 micro_iou=hits / unions if unions else None)
    return paired, frame


def write_csv(dest, rows):
    keys = dict.fromkeys(key for row in rows for key in row)
    with dest.open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=keys)
        writer.writeheader()
        for row in rows:
            writer.writerow({k: round(float(v), 6) if isinstance(v, (float, np.floating)) else v
                             for k, v in row.items()})


def fmt(value, signed=False):
    if value is None:
        return "·"
    return f"{value:+.1f}" if signed else f"{value:.1f}"


def mid(rows, key):
    numbers = [r[key] for r in rows if r.get(key) is not None]
    return median(numbers) if numbers else None


def summarise(dest, labels, classes, paired, frames):
    lines = ["# Matched driving views", "",
             "All shifts are render minus film. Positive image shifts go right or down.",
             "Area is a percentage of the full frame. Y′ is display luma on 0–255. "
             "Contrast is the interquartile range of Y′. RGB shifts use the same display units.",
             "IoU and colour shifts use static pixels only. Colour shifts require at least "
             "1,000 overlapping class pixels per pair. Dynamic classes have only separate frame measurements.",
             "Rows show medians across views. A dot means insufficient support.", ""]
    totals = []
    for group, district in [("", "Both routes"), *DISTRICT.items()]:
        group_frames = [r for r in frames if r["view"].startswith(group)]
        lines += [f"## {district.title()} ({len(group_frames)} pairs)", "",
                  f'Median static pixel agreement {fmt(100 * mid(group_frames, "pixel_agreement"))}%, '
                  f'mean-class IoU {fmt(100 * mid(group_frames, "mean_iou"))}%, '
                  f'excluded area {fmt(mid(group_frames, "excluded_pct"))}%.', "",
                  "| Class | Film % | Sim % | IoU % | Pairs for colour | ΔR | ΔG | ΔB | ΔY′ | Δcontrast |",
                  "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
        for name in labels:
            rows = [r for r in classes if r["label"] == name and r["view"].startswith(group)]
            matches = [r for r in paired if r["label"] == name and r["view"].startswith(group)]
            strong = [r for r in matches if r["intersection_px"] >= 1000]
            real = [r for r in rows if r["source"] == "real"]
            sim = [r for r in rows if r["source"] == "sim"]
            areas = [mid(src, "area_pct") for src in (real, sim)]
            iou = mid(matches, "iou")
            row = dict(route=group or "all", label=name, real_area_pct=areas[0],
                       sim_area_pct=areas[1], iou=iou, colour_pairs=len(strong))
            changes = []
            for key in ["r_p50", "g_p50", "b_p50", "luma_p50", "luma_iqr"]:
                for prefix in ["real_", "sim_", "delta_"]:
                    row[prefix + key] = mid(strong, prefix + key)
                changes.append(fmt(row["delta_" + key], True))
            for edge in ("left", "right", "top", "bottom"):
                row[edge + "_bias_px"] = mid(strong, edge + "_bias_px")
            totals.append(row)
            cells = [name, *map(fmt, areas), fmt(100 * iou if iou is not None else None),
                     str(len(strong)), *changes]
            lines.append("| " + " | ".join(cells) + " |")
        lines.append("")
    lines += ["## Individual cameras", "", "| View | Excluded % | Agreement % | Mean IoU % |",
              "|---|---:|---:|---:|"]
    for frame in frames:
        lines.append(f'| {frame["view"]} | {frame["excluded_pct"]:.1f} | '
                     f'{100 * frame["pixel_agreement"]:.1f} | {100 * frame["mean_iou"]:.1f} |')
    lines += ["", "SegFormer can confuse synthetic geometry and materials. A missing label is not "
              "proof of missing geometry. Exposure, tone mapping, radial distortion and camera "
              "registration can all alter the measured differences. See docs/Vision.md for definitions."]
    (dest / "summary.md").write_text("\n".join(lines) + "\n")
    write_csv(dest / "routes.csv", totals)


def measure(inputs, out):
    meta = json.loads((out / "segmentation.json").read_text())
    labels = meta["labels"]
    if meta["inputs"] != checked_input(inputs, "seg"):
        raise ValueError("Masks came from a different input set")
    classes, paired, frames = [], [], []
    for view in VIEWS:
        rgb, ids = [], []
        for side, ext in (("real", "jpg"), ("sim", "png")):
            image = Image.open(inputs / side / f"{view}.{ext}").convert("RGB")
            mask = Image.open(out / "masks" / side / f"{view}.png")
            if mask.mode != "L" or image.size != mask.size or mask.getextrema()[1] >= len(labels):
                raise ValueError(f"Invalid mask for {side}/{view}")
            pixels, array = np.asarray(image), np.asarray(mask)
            for i, name in enumerate(labels):
                region = array == i
                classes.append(dict(view=view, source=side, label=name, train_id=i,
                                    width=image.width, height=image.height,
                                    **coverage(region), **colour(pixels[region])))
            rgb.append(np.asarray(image.resize((1280, 720), Image.Resampling.LANCZOS)))
            ids.append(np.asarray(mask.resize((1280, 720), Image.Resampling.NEAREST)))
        rows, scores = compare(*rgb, *ids, labels, view)
        paired.extend(rows)
        frames.append(scores)
        print(view, "agreement", scores["pixel_agreement"], flush=True)
    write_csv(out / "classes.csv", classes)
    write_csv(out / "pairs.csv", paired)
    write_csv(out / "frames.csv", frames)
    summarise(out, labels, classes, paired, frames)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("inputs", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    measure(args.inputs, args.out)
