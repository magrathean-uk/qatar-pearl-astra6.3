#!/usr/bin/env python3
"""Run synthetic open-field and single-building checks against the compiled baker."""
import pathlib, subprocess, sys, tempfile
W, H = 3648, 2656
X0, Z0, CELL = -4200.0, -3400.0, 7837.5 / W

def sample(data, x, z):
    ix, iy = int((x - X0) / CELL), int((z - Z0) / CELL)
    assert 0 <= ix < W and 0 <= iy < H
    i = 4 * (iy * W + ix)
    return tuple(data[i:i+4])

def bake(exe, root, name, ways):
    mapfile, output = root / (name + '.map'), root / (name + '.rgba8')
    mapfile.write_text('PEARLMAP 1\norigin 51.55 25.37\ncount %d\n' % len(ways) + ''.join(ways) + 'END\n')
    subprocess.run([exe, str(mapfile), str(output)], check=True)
    data = output.read_bytes()
    assert len(data) == W * H * 4
    return data

def main():
    if len(sys.argv) != 2:
        raise SystemExit('usage: test.py path/to/bake')
    with tempfile.TemporaryDirectory(prefix='pearl-streets-test-') as d:
        root = pathlib.Path(d)
        a = bake(sys.argv[1], root, 'empty', [])
        assert sample(a, 0, 0) == (255, 0, 0, 255)
        assert sample(a, -4000, -3000) == (255, 0, 0, 255)
        del a
        way = 'W 1 1 4 3\nP 0 -20 40 -20 40 20 0 20\npearl\tbuilding\npearl:height\t40\npearl:min_height\t0\n'
        east = way.replace('W 1 ', 'W 2 ').replace('P 0 -20 40 -20 40 20 0 20', 'P 3200 -20 3240 -20 3240 20 3200 20')
        a = bake(sys.argv[1], root, 'box', [way, east])
        edge = sample(a, 3196, 0)
        assert 0 < edge[0] < 250 and edge[1] > 0 and edge[3] < 100, edge
        open_sky = sample(a, -1000, 0)
        near = sample(a, -4, 0)
        inside = sample(a, 1, 0)
        print('open', open_sky, 'near', near, 'inside', inside, flush=True)
        assert open_sky == (255, 0, 0, 255)
        assert 0 < near[0] < 250 and near[1] > 0 and near[2] > 0 and near[3] < 100
        assert abs(inside[0] - near[0]) < 60 and inside[3] == 0
        assert sample(a, 0, 0)[0] > 0
        north = sample(a, 20, -24)
        assert abs(north[0] - near[0]) < 30, (near, north)
        mid = sample(a, -20, 0)
        del a
        taller = bake(sys.argv[1], root, 'taller', [way.replace('pearl:height\t40', 'pearl:height\t80')])
        high = sample(taller, -20, 0)
        assert high[0] < mid[0] and high[1] > mid[1], (mid, high)
        print('synthetic open sky, azimuth symmetry, height ordering, occlusion, bounce, contact and wall extension passed')
if __name__ == '__main__': main()
