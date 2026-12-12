"""Anonymous pinned downloads. Refuse incomplete, changed or stale files."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess

# Git blob IDs for the small files and SHA256 LFS object IDs for the weights.
MODELS = {
    "seg": ("nvidia/segformer-b5-finetuned-cityscapes-1024-1024",
            "2c6f153e4c23c229e2fa2b188eb250607e030cd8", {
                "config.json": (1682, "6247577400977c0cc90c45413bc2a19202fda0bc"),
                "preprocessor_config.json": (273, "dfa4e7371b9bc2eb461bb526ea3722a49430ce30"),
                "pytorch_model.bin": (338896453, "bdefc7b5bf4b548d347e6bcbe3ab1a0ff4370047211ae9e56c9e53dfb1f78033"),
            }),
    "da3": ("depth-anything/DA3NESTED-GIANT-LARGE",
            "8615eefb62f2db4f8d6ebaa59160086981672829", {
                "config.json": (3113, "0c9ba5b7641a989502f845180f03b09c632f8f09"),
                "model.safetensors": (6759558100, "8899faf998dedbc230261ab736fa57015280727399429122d44d4f9e7aac2ddd"),
            }),
}


def verify(path, size, digest):
    if not path.is_file() or path.stat().st_size != size:
        return False
    if len(digest) == 40:
        return hashlib.sha1(f"blob {size}\0".encode() + path.read_bytes()).hexdigest() == digest
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest() == digest


def fetch(model, config_only=False):
    repo, revision, files = MODELS[model]
    root = Path("weights") / model
    root.mkdir(parents=True, exist_ok=True)
    for name, (size, digest) in files.items():
        if config_only and len(digest) == 64:
            continue
        path = root / name
        if not verify(path, size, digest):
            part = root / (name + ".download")
            url = f"https://huggingface.co/{repo}/resolve/{revision}/{name}?download=true"
            subprocess.run(["curl", "-q", "-fsSL", "--retry", "2", "--connect-timeout", "20",
                            "--max-time", "900", "-o", str(part), url], check=True)
            if not verify(part, size, digest):
                raise ValueError(f"{name} size or digest mismatch")
            os.replace(part, path)
        print("Verified", path, size, digest, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("model", choices=MODELS)
    parser.add_argument("--config-only", action="store_true")
    args = parser.parse_args()
    fetch(args.model, args.config_only)
