"""Select only the two measured stretches. No video decoding or ML on the Mac."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import signal
import sys
import tarfile

TIMES = {"q": (290, 294, 300, 304, 310, 314, 318),
         "e": (3188, 3196, 3199, 3200, 3202, 3204, 3208, 3212, 3216)}
FPS = {"q": 3, "e": 4}
DISTRICT = {"q": "qanat", "e": "abraj"}
VIEWS = [f"{route}{t}" for route, times in TIMES.items() for t in times]
# One additional registered frame per clip gives each window a measurable baseline.
CONTEXT = {"q": (310, 300), "e": (3204, 3196)}


def source(route, frame):
    width = 4 if route == "q" else 5
    return f"survey/{DISTRICT[route]}-photogrammetry/frames/Q_{frame:0{width}d}.jpg"


def batches(dense):
    for route, times in TIMES.items():
        rate = FPS[route]
        yield route + "_keys", [t * rate for t in times]
        if dense:
            # 3 Hz has no half frames. Alternate two and one frame hops.
            for i, start in enumerate((times[0], times[-1] - 15)):
                frames = [start * rate + (j * rate + 1) // 2 for j in range(31)]
                yield route + f"_{i}", sorted(frames + [CONTEXT[route][i] * rate])


def select(mode, renders):
    if mode == "seg":
        for view in VIEWS:
            yield f"real/{view}.jpg", source(view[0], int(view[1:]) * FPS[view[0]])
            yield f"sim/{view}.png", f"{renders}/{view}.png"
    else:
        for name, frames in batches(mode == "dense"):
            for frame in frames:
                yield f"depth/{name[0]}{frame}.jpg", source(name[0], frame)


def pack(root, mode, renders, stream, bundle=False):
    paths = {name: root / rel for name, rel in select(mode, renders)}
    if sum(p.stat().st_size for p in paths.values()) > 64 * 1024**2:
        raise ValueError("Selection exceeds the 64 MiB per-upload limit")
    manifest = {}
    with tarfile.open(fileobj=stream, mode="w|") as tar:
        if bundle:
            for file in ("airr.sh", "da3.txt", "depth.py", "fetch.py", "frames.py", "geometry.py",
                         "measure.py", "prepare.sh", "seg.txt", "segment.py", "test_vision.py"):
                tar.add(Path(__file__).with_name(file), arcname="src/" + file, recursive=False)
        prefix = "input/" if bundle else ""
        for name, path in paths.items():
            if not path.is_file() or path.is_symlink():
                raise ValueError(path)
            data = path.read_bytes()
            member = tarfile.TarInfo(prefix + name)
            member.size, member.mode = len(data), 0o600
            tar.addfile(member, io.BytesIO(data))
            manifest[name] = dict(path=str(path.relative_to(root)), sha256=hashlib.sha256(data).hexdigest())
        data = json.dumps(manifest, indent=2).encode()
        member = tarfile.TarInfo(f"{prefix}{mode}.json")
        member.size, member.mode = len(data), 0o600
        tar.addfile(member, io.BytesIO(data))
    print(f"Packed {len(paths)} selected stills", file=sys.stderr)


def checked_input(root, mode):
    manifest = json.loads((root / f"{mode}.json").read_text())
    if set(manifest) != set(dict(select(mode, ""))):
        raise ValueError("Incomplete or unexpected selection")
    for name, row in manifest.items():
        if hashlib.sha256((root / name).read_bytes()).hexdigest() != row["sha256"]:
            raise ValueError(f"Input hash mismatch for {name}")
    return manifest


if __name__ == "__main__":
    signal.signal(signal.SIGPIPE, signal.SIG_DFL)
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    parser.add_argument("mode", choices=["seg", "dense", "keys"])
    parser.add_argument("--renders", default="builds/preview3/survey")
    parser.add_argument("--bundle", action="store_true", help="Include the offline Linux scripts")
    args = parser.parse_args()
    pack(args.root, args.mode, args.renders, sys.stdout.buffer, args.bundle)
