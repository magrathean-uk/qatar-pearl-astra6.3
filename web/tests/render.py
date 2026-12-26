#!/usr/bin/env python3
"""Render native camera manifests with the production browser engine.

npm run build
python web/tests/render.py docs/continuation/cameras/compare-day.txt --width 1600 --height 900
python web/tests/render.py docs/continuation/cameras/compare-night.txt --arrival
"""
import argparse
import base64
import json
from pathlib import Path
import re
import struct
import subprocess
import time

from harness import chromium


def jobs(arguments):
    for manifest in arguments.manifests:
        for line in manifest.read_text().splitlines():
            spec = line.split('#')[0].strip()
            if not spec:
                continue
            file, shot = spec.split(maxsplit=1)
            if not re.fullmatch(r'[A-Za-z0-9._-]+\.png', file):
                raise ValueError(f'Expected a PNG basename, got {file!r}')
            if not re.search(arguments.match, file):
                continue
            if arguments.arrival:
                shot = '--arrival ' + shot
            parts = shot.split()
            seconds = float(parts[parts.index('--time') + 1]) if '--time' in parts else 0.
            # Match int(float(seconds)*120) in App.mm with 32-bit rounding.
            f32 = lambda value: struct.unpack('f', struct.pack('f', value))[0]
            yield file, shot, int(f32(f32(seconds) * 120))


def movie(path, args):
    return subprocess.Popen([
        'ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', str(args.fps),
        '-vcodec', 'png', '-i', '-', '-an', '-pix_fmt', 'yuv420p', '-c:v', 'libx264',
        '-crf', '17', '-preset', 'veryfast', '-movflags', '+faststart', str(path)
    ], stdin=subprocess.PIPE)


def render(page, job, args, log):
    file, shot, initial = job
    target = args.output / file
    if args.seconds:
        target = target.with_suffix('.mp4')
    if target.exists() and args.resume:
        return
    clip = movie(target.with_suffix('.tmp.mp4'), args) if args.seconds else None
    n = int(args.seconds * args.fps) if clip else 1
    samples = args.samples
    temporal = samples > 1 or n > 1
    start = time.monotonic()
    # The first frame is also computed when the movie starts at time zero.
    previous = 0
    try:
        for frame in range(n):
            tick = initial + round(120 * frame / args.fps)
            for sample in range(samples if frame == 0 else 1):
                reset = frame == 0 and sample == 0
                read = frame != 0 or sample + 1 == samples
                mask = 7 if reset else (0 if sample else (7 if frame % 8 == 0 else (3 if frame % 2 == 0 else 1)))
                opts = dict(shot=shot if reset else None, width=args.width, height=args.height,
                            steps=tick - previous, temporal=temporal, read=read, reset=reset,
                            quality=args.quality, water=not args.dry, shadows=mask)
                result = page.evaluate('async o => [await frame(o),lastFrame]', opts)
                previous = tick
            data, stats = result
            if not data or not data.startswith('data:image/png;base64,'):
                raise RuntimeError('Missing canvas pixels')
            png = base64.b64decode(data.split(',')[1], validate=True)
            if struct.unpack('>II', png[16:24]) != (args.width, args.height):
                raise RuntimeError('Unexpected render size')
            if clip:
                clip.stdin.write(png)
            else:
                target.write_bytes(png)
            record = dict(output=target.name, frame=frame, tick=tick, shot=shot, **stats)
            log.write(json.dumps(record, allow_nan=False) + '\n')
            log.flush()
            if frame % 24 == 0 or frame + 1 == n:
                print(f'{target.name} {frame+1}/{n} {stats["backend"]} {stats["device"]} '
                      f'{stats["distance"]:.1f} m {stats["hits"]:.0f} hits '
                      f'{time.monotonic()-start:.1f} s elapsed', flush=True)
    finally:
        if clip:
            clip.stdin.close()
            if clip.wait():
                raise RuntimeError('ffmpeg failed')
    if clip:
        target.with_suffix('.tmp.mp4').replace(target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('manifests', type=Path, nargs='+')
    parser.add_argument('--output', type=Path, default=Path('build/web-frames'))
    parser.add_argument('--match', default='.', help='Regular expression on the PNG name')
    parser.add_argument('--width', type=int, default=1280)
    parser.add_argument('--height', type=int, default=720)
    parser.add_argument('--quality', type=int, choices=[0, 1, 2], default=2)
    parser.add_argument('--samples', type=int, default=1, help='Temporal samples at first frame')
    parser.add_argument('--arrival', action='store_true', help='Apply --arrival to each camera')
    parser.add_argument('--seconds', type=float, default=0, help='Advance the world and encode MP4 per camera')
    parser.add_argument('--fps', type=int, default=24)
    parser.add_argument('--webgl', action='store_true')
    parser.add_argument('--swiftshader', action='store_true', help='Chromium software GPU for CI only')
    parser.add_argument('--browser', type=Path)
    parser.add_argument('--dry', action='store_true', help='Omit planar reflections')
    parser.add_argument('--resume', action='store_true')
    args = parser.parse_args()
    if not (0 < args.fps <= 120 and 0 < args.samples <= 64 and args.seconds >= 0 and
            0 < args.width <= 8192 and 0 < args.height <= 8192):
        parser.error('Invalid dimensions, sampling count or duration')
    if args.seconds and (min(args.seconds*args.fps, 1) < 1 or args.width%2 or args.height%2):
        parser.error('MP4 needs at least one frame and even dimensions')
    work = list(jobs(args))
    if not work:
        parser.error('No cameras matched')
    args.output.mkdir(parents=True, exist_ok=True)
    with chromium(args.swiftshader, args.browser) as (browser, origin):
        page = browser.new_page()
        page.on('pageerror', lambda e: print('Page error', e, flush=True))
        page.on('console', lambda m: print(m.type, m.text[:1500], flush=True) if m.type == 'error' else None)
        page.goto(origin + '/frame.html' + ('?renderer=webgl' if args.webgl else ''))
        page.wait_for_function('window.ready || window.failure', timeout=180_000)
        if failure := page.evaluate('window.failure'):
            raise RuntimeError(failure)
        if not args.webgl and page.evaluate('window.backend') != 'WebGPU':
            raise RuntimeError('WebGPU unavailable. Select --webgl or --swiftshader explicitly for comparison.')
        with (args.output / 'frames.jsonl').open('a' if args.resume else 'w') as log:
            for job in work:
                render(page, job, args, log)


if __name__ == '__main__':
    main()
