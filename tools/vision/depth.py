"""Offline DA3 nested forward pass without the 3D export dependencies."""
import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import subprocess
import time

import numpy as np
from PIL import Image
from safetensors import safe_open
import torch

from fetch import MODELS, verify
from frames import FPS, batches, checked_input
from geometry import LENSES, calibration, centres, report, validate
from segment import metadata

WIDTH, HEIGHT = 448, 252  # Exactly 16:9 and both divisible by the 14-pixel patch size.


@contextmanager
def checkpoint(in_memory):
    repo, revision, files = MODELS["da3"]
    filename = "model.safetensors"
    if not in_memory:
        yield Path("weights/da3") / filename
        return
    # CPU fallback has little disk space. Use one anonymous RAM file for this process only.
    with os.fdopen(os.memfd_create("pearl-da3"), "w+b") as stream:
        url = f"https://huggingface.co/{repo}/resolve/{revision}/{filename}?download=true"
        subprocess.run(["curl", "-q", "-fsSL", "--connect-timeout", "20", "--max-time", "1200",
                        url], stdout=stream, check=True)
        path = Path(f"/proc/self/fd/{stream.fileno()}")
        if not verify(path, *files[filename]):
            raise ValueError("DA3 weight verification failed")
        print("Verified DA3 LFS SHA256", files[filename][1], flush=True)
        yield path


def load_model(device, in_memory):
    from depth_anything_3.cfg import create_object
    from omegaconf import OmegaConf

    config = json.loads(Path("weights/da3/config.json").read_text())["config"]
    # The unused Gaussian-splat export branch imports the large 3D visualisation stack.
    del config["anyview"]["gs_adapter"], config["anyview"]["gs_head"]
    model = create_object(OmegaConf.create(config))
    print("Constructed nested network", flush=True)
    with checkpoint(in_memory) as path, safe_open(path, framework="pt", device="cpu") as file:
        state = {k.removeprefix("model."): file.get_tensor(k) for k in file.keys()
                 if not k.startswith(("model.da3.gs_head.", "model.da3.gs_adapter."))}
        # The HF format stores tied tensors only once and names the aliases in its metadata.
        for alias, original in (file.metadata() or {}).items():
            key = original.removeprefix("model.")
            if key in state:
                state[alias.removeprefix("model.")] = state[key]
        model.load_state_dict(state, strict=True)
    return model.eval().to(device)


def images(inputs, route, frames, device):
    pixels = []
    for index in frames:
        image = Image.open(inputs / "depth" / f"{route}{index}.jpg").convert("RGB")
        if image.size != (1280, 720):
            raise ValueError("Unexpected survey image dimensions")
        pixels.append(np.asarray(image.resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)))
    x = torch.tensor(np.stack(pixels), device=device).permute(0, 3, 1, 2).float() / 255
    mean = x.new_tensor([0.485, 0.456, 0.406])[:, None, None]
    std = x.new_tensor([0.229, 0.224, 0.225])[:, None, None]
    return ((x - mean) / std)[None]


@torch.inference_mode()
def predict(model, x, route, frames):
    sky = []

    def record_sky(module, inputs, output):
        sky.append((output.sky[0] >= 0.3).cpu().numpy())

    hook = model.da3_metric.register_forward_hook(record_sky)
    try:
        torch.manual_seed(0)
        with torch.autocast(x.device.type, dtype=torch.bfloat16, enabled=x.is_cuda):
            output = model(x, infer_gs=False, ref_view_strategy="saddle_balanced")
    finally:
        hook.remove()
    if output.is_metric != 1 or output.scale_factor <= 0:
        raise ValueError("Nested model did not return metric scale")

    def array(key):
        return output[key][0].float().cpu().numpy()

    focal, radial = LENSES[route]
    f = focal * WIDTH / 1280
    k = np.array([[f, 0, WIDTH / 2], [0, f, HEIGHT / 2], [0, 0, 1]])
    w2c = array("extrinsics")[:, :3, :4]
    values = dict(depth_m=array("depth"), confidence=array("depth_conf"), sky=sky[0],
                  intrinsics=array("intrinsics"), extrinsics=w2c, camera_centres_m=centres(w2c),
                  frame_ids=np.asarray(frames), seconds=np.asarray(frames) / FPS[route],
                  survey_K=k, survey_k1=np.array(radial), metric_scale=np.array(output.scale_factor))
    anchors, scale = calibration(route, values["seconds"], values["camera_centres_m"])
    scaled = w2c.copy()
    scaled[:, :, 3] *= scale
    values.update(survey_scale=scale, anchor_s=anchors, survey_extrinsics=scaled,
                  survey_depth_m=values["depth_m"] * scale)
    validate(values)
    return values


def run(inputs, out, mode, device, in_memory):
    start = time.monotonic()
    manifest = checked_input(inputs, mode)
    out.mkdir(parents=True, exist_ok=True)
    meta = metadata("da3", device)
    revision = subprocess.check_output(["git", "-C", "da3", "rev-parse", "HEAD"], text=True).strip()
    chunks = dict(batches(mode == "dense"))
    meta.update(inputs=manifest, chunks=chunks, code_revision=revision, grid_wh=[WIDTH, HEIGHT],
                world_to_camera=True, scale="DA3 nested metric", seed=0, reference="saddle_balanced")
    (out / "depth.json").write_text(json.dumps(meta, indent=2))
    model = load_model(device, in_memory)
    print(meta["device"], "weights loaded", time.monotonic() - start, flush=True)
    done = []
    for name in sorted(chunks, key=lambda k: not k.endswith("_keys")):
        frames = chunks[name]
        print("Running", name, len(frames), flush=True)
        x = images(inputs, name[0], frames, device)
        values = predict(model, x, name[0], frames)
        np.savez_compressed(out / f"{name}.npz", **values)
        done.append(name)
        report(out, done)
        print(name, values["depth_m"].shape, "elapsed", time.monotonic() - start, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("inputs", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--device", choices=["cpu", "cuda"], required=True)
    parser.add_argument("--mode", choices=["keys", "dense"], required=True)
    parser.add_argument("--in-memory", action="store_true")
    args = parser.parse_args()
    run(args.inputs, args.out, args.mode, args.device, args.in_memory)
