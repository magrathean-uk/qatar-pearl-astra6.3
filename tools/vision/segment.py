"""Run offline SegFormer on original stills, preserving native-size train IDs."""
import argparse
import json
import os
from pathlib import Path
import platform
import time

import numpy as np
from PIL import Image
import torch
from torch.nn import functional as F
from transformers import SegformerForSemanticSegmentation

from fetch import MODELS
from frames import checked_input, VIEWS


def metadata(model, device):
    repo, revision, weights = MODELS[model]
    return dict(model=repo, revision=revision, digests=weights,
                device=torch.cuda.get_device_name() if device == "cuda" else platform.machine() + " CPU",
                torch=torch.__version__, slurm_job=os.getenv("SLURM_JOB_ID"))


@torch.inference_mode()
def run(inputs, out, device):
    start = time.monotonic()
    manifest = checked_input(inputs, "seg")
    weights = Path("weights/seg")
    model = SegformerForSemanticSegmentation.from_pretrained(weights, local_files_only=True).eval().to(device)
    cfg = json.loads((weights / "preprocessor_config.json").read_text())
    mean = torch.tensor(cfg["image_mean"], device=device)[:, None, None]
    std = torch.tensor(cfg["image_std"], device=device)[:, None, None]
    labels = [model.config.id2label[k] for k in range(19)]
    if labels[10:14] != ["sky", "person", "rider", "car"]:
        raise ValueError("Unexpected Cityscapes class IDs")
    meta = metadata("seg", device)
    meta.update(labels=labels, inputs=manifest, network_wh=[1280, 720])
    out.mkdir(parents=True, exist_ok=True)
    (out / "segmentation.json").write_text(json.dumps(meta, indent=2))
    print(meta["device"], "starting", len(manifest), "images", flush=True)
    for view in VIEWS:
        for side, ext in (("real", "jpg"), ("sim", "png")):
            image = Image.open(inputs / side / f"{view}.{ext}").convert("RGB")
            w, h = image.size
            if w * 9 != h * 16:
                raise ValueError(f"Unexpected field of view aspect ratio for {view}")
            # Both sources see the same 16:9 grid. Never stretch to a square.
            rgb = image.resize((1280, 720), Image.Resampling.BILINEAR)
            x = torch.tensor(np.asarray(rgb), device=device).permute(2, 0, 1).float() / 255
            logits = model(((x - mean) / std)[None]).logits
            logits = F.interpolate(logits, size=(h, w), mode="bilinear", align_corners=False)
            ids = logits[0].argmax(0).byte().cpu().numpy()
            dest = out / "masks" / side
            dest.mkdir(parents=True, exist_ok=True)
            Image.fromarray(ids).save(dest / f"{view}.png")
            print(view, side, ids.shape, f"{time.monotonic() - start:.1f}s", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("inputs", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--device", choices=["cpu", "cuda"], required=True)
    args = parser.parse_args()
    run(args.inputs, args.out, args.device)
