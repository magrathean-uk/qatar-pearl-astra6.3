#!/bin/bash
# Run from the private pearl-vision working directory on Linux.
set -euo pipefail
umask 077
src="$(cd "$(dirname "$0")" && pwd)"
[[ $(uname) == Linux && ${PWD##*/} == pearl-vision ]] || exit 2
export TMPDIR="$PWD/tmp" UV_CACHE_DIR="$PWD/cache" UV_HTTP_TIMEOUT=540
export PIP_CACHE_DIR="$PWD/cache-pip" PYTHONNOUSERSITE=1 XDG_CACHE_HOME="$PWD/cache"
mkdir -p "$TMPDIR" "$UV_CACHE_DIR"
case $(uname -m) in
    aarch64)
        uv="$PWD/bootstrap/bin/uv"
        torch='https://download-r2.pytorch.org/whl/cu126/torch-2.9.1%2Bcu126-cp311-cp311-manylinux_2_28_aarch64.whl#sha256=a1641ad5278e8d830f31eee2f628627d42c53892e1770d1d1e1c475576d327f7'
        vision='https://download-r2.pytorch.org/whl/cu126/torchvision-0.24.1-cp311-cp311-manylinux_2_28_aarch64.whl#sha256=6b2623f609a879c0c644e306d9cba7fe15ba13a992f8cbcaabc5cb0c62424717'
        ;;
    x86_64)
        uv="$(command -v uv)"
        torch='https://download-r2.pytorch.org/whl/cpu/torch-2.9.1%2Bcpu-cp312-cp312-manylinux_2_28_x86_64.whl#sha256=7417d8c565f219d3455654cb431c6d892a3eb40246055e14d645422de13b9ea1'
        vision='https://download-r2.pytorch.org/whl/cpu/torchvision-0.24.1%2Bcpu-cp312-cp312-manylinux_2_28_x86_64.whl#sha256=48ff40694812292f1f75cddb517f9eef224a2e8388798a0aa191e27bf159fc5d'
        ;;
    *) exit 2 ;;
esac
[[ -x "$uv" ]] || python3 -m pip install --target bootstrap uv
[[ -x env/bin/python ]] || "$uv" venv --python "$(command -v python3)" env
install_args=(pip install --no-progress --python env/bin/python)
case ${1:-seg} in
    seg)
        python3 "$src/fetch.py" seg
        "$uv" "${install_args[@]}" "$torch" "$vision" numpy==1.26.4 pillow==11.3.0 \
            transformers==4.57.1 huggingface_hub==0.36.0 safetensors==0.6.2
        ;;
    da3|da3-memory)
        if [[ $1 == da3-memory ]]; then
            python3 "$src/fetch.py" da3 --config-only
        else
            python3 "$src/fetch.py" da3
        fi
        revision=3d835ec1a5802d64a8b8b15f817a1ab54809bfe4
        if [[ ! -d da3/.git ]]; then
            git init -q da3
        fi
        if ! git -C da3 rev-parse --verify HEAD >/dev/null 2>&1; then
            git -C da3 fetch --depth=1 https://github.com/ByteDance-Seed/Depth-Anything-3.git "$revision"
            git -C da3 checkout -q --detach "$revision"
        fi
        [[ $(git -C da3 rev-parse HEAD) == "$revision" ]]
        "$uv" "${install_args[@]}" numpy==1.26.4 einops==0.8.1 omegaconf==2.3.0 addict==2.4.0
        ;;
    *) exit 2 ;;
esac
"$uv" pip freeze --python env/bin/python > packages.txt
