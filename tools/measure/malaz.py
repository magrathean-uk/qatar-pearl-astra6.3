"""Marsa Malaz giant horse survey from the video 01 camera solve at 784-828 s.

Usage: python malaz.py HORSE_SOLUTION [MALAZ_SOLUTION]
Each solution folder holds path1.json (name -> centre C, world-to-camera R
with x right, y down, z forward, SIMPLE_RADIAL f,cx,cy,k) and p1.npz with the
sparse points (x y z r g b error). Frames are 1280x720. Horse frame Q_n.jpg is
video 01 at n/4 s; Malaz frame Q_n.jpg is n/3 s. Pixel picks below were read
from those frames by eye at 2-3x zoom; expect 2-5 px of picking noise.
Needs numpy only. Prints every measurement docs/MalazSurvey.md quotes.
"""
import json, math, sys
from pathlib import Path
import numpy as np

unit = lambda v: v / np.linalg.norm(v)


def load(root):
    root = Path(root)
    s = {int(k[2:6]): tuple(map(np.asarray, v)) for k, v in json.loads((root / 'path1.json').read_text()).items()}
    return s, np.load(root / 'p1.npz')['pts']


class Solve:
    def __init__(self, root):
        self.s, self.P = load(root)

    def ray(self, i, x, y):
        c, R, (f, u, v, k) = self.s[i]
        d = np.array([(x - u) / f, (y - v) / f]); a = d.copy()
        for _ in range(8): a = d / (1 + k * (a @ a))
        return c, unit(R.T @ np.r_[a, 1.])

    def proj(self, i, X):
        c, R, (f, u, v, k) = self.s[i]
        q = R @ (X - c); a = q[:2] / q[2]; r = 1 + k * (a @ a)
        return np.array([f * a[0] * r + u, f * a[1] * r + v])

    def tri(self, obs):
        A = np.zeros((3, 3)); B = np.zeros(3)
        for i, x, y in obs:
            o, d = self.ray(i, x, y); p = np.eye(3) - np.outer(d, d); A += p; B += p @ o
        X = np.linalg.solve(A, B)
        return X, max(np.linalg.norm(self.proj(i, X) - [x, y]) for i, x, y in obs)

    def ground(self, radius=12, tol=.03, seed=1):
        """RANSAC paving plane under the track. Returns point m and unit up."""
        C = np.array([v[0] for v in self.s.values()]); down = unit(np.mean([v[1][1] for v in self.s.values()], 0))
        X, err = self.P[:, :3], self.P[:, 6]; c0 = C.mean(0); h = (X - c0) @ down
        cand = X[(h > .2) & (np.linalg.norm((X - c0) - np.outer(h, down), axis=1) < radius) & (err < 1.5)]
        rng = np.random.default_rng(seed); best = (0, None, None)
        for _ in range(3000):
            a = cand[rng.choice(len(cand), 3, replace=False)]; n = np.cross(a[1] - a[0], a[2] - a[0])
            if np.linalg.norm(n) < 1e-9: continue
            n = unit(n) * np.sign(unit(n) @ down)
            if n @ down < .9: continue
            k = (np.abs((cand - a[0]) @ n) < tol).sum()
            if k > best[0]: best = (k, n, a[0])
        Q = cand[np.abs((cand - best[2]) @ best[1]) < tol]; m = Q.mean(0)
        n = np.linalg.svd(Q - m)[2][2]; n = n * np.sign(n @ down)
        return m, -n, len(Q), math.degrees(math.acos(min(1, n @ down)))


# Horse segment picks, (frame, x, y) in 1280x720 pixels.
HORSE = {
    'muzzle': [(3196, 1035, 62), (3202, 911, 60), (3208, 739, 52), (3216, 345, 25)],
    'chin': [(3196, 1020, 82), (3202, 892, 82), (3208, 725, 75), (3216, 320, 47)],
    'tailTip': [(3184, 707.5, 350), (3196, 352.5, 352.5), (3202, 200, 345)],
    'tailArch': [(3184, 872.5, 97.5), (3196, 530, 87.5), (3202, 390, 75)],
}
# Hooves, seen against the flowerbed, met with the body plane rather than triangulated.
FEET = {
    'hindHoofBase': [(3196, 550, 507), (3202, 395, 512)],
    'frontHoofBase': [(3196, 1035, 505), (3202, 907, 507), (3216, 305, 530)],
    'raisedHoofSole': [(3196, 940, 430), (3202, 812, 432), (3216, 205, 460)],
}
# Parked cars, hub centres of the near-side wheels. Kia: plate 258917.
CARS = {
    'kiaFront': [(3196, 559, 631), (3202, 394, 654), (3208, 122, 672)],
    'kiaRear': [(3196, 818, 640), (3202, 671, 656), (3208, 440, 687)],
}
KIA_ROOF = [(3202, 671, 449), (3196, 818, 449)]  # roof edge straight above the rear hub
# Map: Marsa Malaz Kempinski footprint way 10705010, west wing edge 81 runs
# from its NE end to its SW end. OSM node 7206287062 "Giant horse".
EDGE = (np.array([-82.25, -729.11]), np.array([-90.74, -719.34]))
OSM_HORSE = np.array([-84.0, -737.0])
CAM_EYE = (1.2, 1.5)  # passenger phone eye height bounds in a car, metres


def bearing(v):  # world (x east, z south) -> yaw, 0 north, positive clockwise
    return math.degrees(math.atan2(v[0], -v[1]))


def ransac_line(xy, tol, seed, minlen=.8, iters=3000):
    rng = np.random.default_rng(seed); best = (0, None, None)
    for _ in range(iters):
        i, j = rng.choice(len(xy), 2, replace=False); d = xy[j] - xy[i]
        if np.linalg.norm(d) < minlen: continue
        d = unit(d); n = np.array([-d[1], d[0]]); k = (np.abs((xy - xy[i]) @ n) < tol).sum()
        if k > best[0]: best = (k, d, xy[i])
    k, d, p = best; sel = np.abs((xy - p) @ np.array([-d[1], d[0]])) < tol
    c = xy[sel].mean(0); d = np.linalg.svd(xy[sel] - c)[2][0]
    return c, d, sel


def horse(root):
    S = Solve(root); s = S.s
    m, up, nin, tilt = S.ground()
    C = np.array([s[k][0] for k in sorted(s)]); cam_h = (C - m) @ up
    print(f'ground plane: {nin} paving points, {tilt:.2f} deg from mean camera down; camera height {cam_h.mean():.4f} +- {cam_h.std():.4f} units')
    T = {k: S.tri(v) for k, v in {**HORSE, **CARS}.items()}
    hgt = lambda X: (X - m) @ up

    # Kia roof: closest point of the roof ray to the vertical through the rear hub.
    hub = T['kiaRear'][0]; roofs = []
    for i, x, y in KIA_ROOF:
        o, d = S.ray(i, x, y)
        A = np.array([[1, -up @ d], [up @ d, -1]]); t, _ = np.linalg.solve(A, [(o - hub) @ up, (o - hub) @ d])
        roofs.append(hgt(hub + t * up))
    wb = np.linalg.norm(T['kiaFront'][0] - T['kiaRear'][0]); roof = np.mean(roofs); hubh = (hgt(T['kiaFront'][0]) + hgt(T['kiaRear'][0])) / 2
    est = {
        'Kia wheelbase as Sonet 2.500 m': 2.5 / wb,
        'Kia wheelbase as Seltos 2.610 m': 2.61 / wb,
        'Kia roof above hub, 1.64-0.33 m': 1.31 / (roof - hubh),
        f'camera {CAM_EYE[0]} m eye': CAM_EYE[0] / cam_h.mean(),
        f'camera {CAM_EYE[1]} m eye': CAM_EYE[1] / cam_h.mean(),
    }
    for k, v in est.items(): print(f'scale {k}: {v:.3f} m/unit')
    meas = [est['Kia wheelbase as Sonet 2.500 m'], est['Kia wheelbase as Seltos 2.610 m'], est['Kia roof above hub, 1.64-0.33 m']]
    sc = float(np.mean(meas)); dsc = max(max(meas) - sc, sc - min(meas), .05 * sc)
    print(f'adopted scale {sc:.2f} +- {dsc:.2f} m/unit (camera eye then {sc * cam_h.mean():.2f} m)')
    for k, (X, r) in T.items():
        print(f'pick {k}: height {hgt(X) * sc:.2f} m, worst reprojection {r:.1f} px, views {len({**HORSE, **CARS}[k])}')

    # Local horizontal frame: fw = horizontal forward of frame 3202, rt to its right.
    R2 = s[3202][1]; fw = unit(R2[2] - up * (R2[2] @ up)); rt = np.cross(fw, up)
    loc = lambda X: np.c_[(X - m) @ rt, (X - m) @ fw, (X - m) @ up] * sc
    X = S.P[:, :3]; rgb = S.P[:, 3:6] / 255; err = S.P[:, 6]; L = loc(X)
    sat = (rgb.max(1) - rgb.min(1)) / (rgb.max(1) + 1e-6)
    mz, tt = loc(T['muzzle'][0][None])[0], loc(T['tailTip'][0][None])[0]
    mid = (mz + tt) / 2
    near = (np.linalg.norm(L[:, :2] - mid[:2], axis=1) < 12) & (err < 2)
    grey = near & (sat < .28) & (L[:, 2] > .8)
    c, ax, sel = ransac_line(L[grey, :2], .6, 3)
    if ax @ (mz - tt)[:2] < 0: ax = -ax
    perp = np.array([-ax[1], ax[0]])
    Hp = L[grey][sel]; a = (Hp[:, :2] - c) @ ax; b = (Hp[:, :2] - c) @ perp
    body = (a > -9) & (a < 10) & (np.abs(b) < 1.8); Hp, a, b = Hp[body], a[body], b[body]
    print(f'horse cloud: {len(Hp)} grey points within 1.8 m of the body line')
    print(f'  along body axis 1-99%: {np.percentile(a, 1):.2f} to {np.percentile(a, 99):.2f} m; height 1-99.5%: {np.percentile(Hp[:, 2], 1):.2f} to {np.percentile(Hp[:, 2], 99.5):.2f} m')
    for lo in np.arange(-8, 9, 2.0):
        q = (a >= lo) & (a < lo + 2)
        if q.sum() > 5:
            print(f'  slice {lo:+.0f}..{lo + 2:+.0f} m: n {q.sum()}, surface heights 2-98% {np.percentile(Hp[q, 2], 2):.2f}-{np.percentile(Hp[q, 2], 98):.2f} m, near side offset {np.median(b[q]):+.2f} m')
    feats = {k: loc(T[k][0][None])[0] for k in HORSE}
    for k, p in feats.items():
        print(f'  {k}: along {(p[:2] - c) @ ax:+.2f} m, across {(p[:2] - c) @ perp:+.2f} m, height {p[2]:.2f} m')
    # Feet: single rays met with the vertical plane of the body line (depth from the cloud).
    def on_plane(i, x, y):
        o, d = S.ray(i, x, y); ol = loc(o[None])[0]; dl = np.array([d @ rt, d @ fw, d @ up])
        return ol + dl * (-((ol[:2] - c) @ perp) / (dl[:2] @ perp))
    for k, obs in FEET.items():
        q = np.array([on_plane(*o) for o in obs]); a_ = (q[:, :2] - c) @ ax
        print(f'  {k} on body plane: along {a_.mean():+.2f} m (spread {np.ptp(a_):.2f}), height {q[:, 2].mean():.2f} m (spread {np.ptp(q[:, 2]):.2f}), views {len(obs)}')
    lowp = L[near & (sat < .28) & (L[:, 2] > .3) & (np.abs((L[:, :2] - c) @ perp) < 2.5) & (np.abs((L[:, :2] - c) @ ax) < 8)]
    print(f'  lowest grey points beside the body (feet, plinth): 1/5/10% heights {np.round(np.percentile(lowp[:, 2], [1, 5, 10]), 2)} m')
    # Head-top bound: the topmost image row above the muzzle at the muzzle's depth.
    tops = []
    for i, x, y in HORSE['muzzle']:
        o, d = S.ray(i, x, 0); cc, R, _ = s[i]; depth = (R @ (T['muzzle'][0] - cc))[2]
        tops.append(hgt(o + d * depth / (R @ d)[2]) * sc)
    print(f'  head top lower bound (frame top edge at muzzle depth): {max(tops):.2f} m')

    # Facade behind: pink points 2.5-18 m up, beyond the horse from the camera.
    cam2 = loc(s[3202][0][None])[0]
    pink = near.copy(); pink[:] = False
    far = (np.linalg.norm(L[:, :2] - mid[:2], axis=1) < 25) & (err < 2) & (L[:, 2] > 2.5) & (L[:, 2] < 18) & (sat > .15) & (rgb[:, 0] > rgb[:, 2] + .08)
    beyond = ((L[:, :2] - mid[:2]) @ unit(mid[:2] - cam2[:2])) > 2
    fc, fd, fsel = ransac_line(L[far & beyond, :2], .4, 5, minlen=3)
    fn = np.array([-fd[1], fd[0]])
    if fn @ (cam2[:2] - fc) < 0: fn = -fn  # normal toward the camera
    dist = (c - fc) @ fn
    ang = math.degrees(math.atan2(ax @ fn, ax @ fd))
    print(f'facade line: {fsel.sum()} points; horse axis vs facade {math.degrees(math.acos(abs(ax @ fd))):.1f} deg; body line {dist:.2f} m in front of facade at the cloud centre')

    # World: facade = map edge 81, its outward normal points NW, toward the camera.
    e = unit(EDGE[1] - EDGE[0]); en = np.array([e[1], -e[0]])
    if en @ (OSM_HORSE - EDGE[0]) < 0: en = -en
    # local (rt,fw) -> world (x,z): rotate so fd->+-e and fn->en.
    # A local (rt, fw) vector of bearing atan2(rt, fw) gets world bearing + b0.
    b0 = math.radians(bearing(en)) - math.atan2(fn[0], fn[1])
    Mrot = np.array([[math.cos(b0), math.sin(b0)], [math.sin(b0), -math.cos(b0)]])
    along_osm = (OSM_HORSE - EDGE[0]) @ (Mrot @ fd)
    hc_w = lambda p: Mrot @ (p[:2] - c)  # offsets from horse centre
    # Place the horse centre on its measured offset from the facade, along-edge at the OSM node.
    centre = EDGE[0] + along_osm * (Mrot @ fd) + dist * en
    print(f'OSM node {OSM_HORSE} is {(OSM_HORSE - EDGE[0]) @ en:.1f} m off edge 81 and {along_osm:+.1f} m along it from its NE end')
    print(f'world horse body centre (OSM along-edge, measured offset): x {centre[0]:.1f} z {centre[1]:.1f}')
    print(f'horse heading (tail to head, body line) bearing {bearing(Mrot @ ax):.0f} deg; muzzle bearing from centre {bearing(Mrot @ ((feats["muzzle"][:2]) - c)):.0f} deg')
    print(f'facade outward normal bearing {bearing(en):.0f} deg, edge bearing NE->SW {bearing(e):.0f} deg')
    # Independent check: the camera track against the mapped parking aisles.
    from read_ways import ways
    aisles = [np.array(p) for kind, i, p, t, x, z in ways if t.get('highway') == 'service' and abs(x + 105) < 40 and abs(z + 760) < 40]
    track = np.array([centre + hc_w(loc(s[i][0][None])[0]) for i in sorted(s)])
    def seg_dist(q):
        best = np.full(len(q), 1e9)
        for p in aisles:
            for a_, b_ in zip(p[:-1], p[1:]):
                d = b_ - a_; t = np.clip(((q - a_) @ d) / (d @ d), 0, 1); best = np.minimum(best, np.linalg.norm(q - a_ - t[:, None] * d, axis=1))
        return best
    grid = {(sa, sn): np.median(seg_dist(track + sa * (Mrot @ fd) + sn * en)) for sa in np.arange(-6, 6.1, 1.5) for sn in np.arange(-6, 6.1, 1.5)}
    (sa, sn), best = min(grid.items(), key=lambda kv: kv[1])
    ok = [k for k, v in grid.items() if v < best + .5]
    print(f'track to mapped service aisles: median {grid[(0.0, 0.0)]:.1f} m as placed; best {best:.1f} m at {sa:+.1f} m along, {sn:+.1f} m out from the facade; within 0.5 m of best: along {min(k[0] for k in ok):+.1f}..{max(k[0] for k in ok):+.1f}, out {min(k[1] for k in ok):+.1f}..{max(k[1] for k in ok):+.1f}')
    alt = centre + sa * (Mrot @ fd) + sn * en
    print(f'aisle-fit horse body centre: x {alt[0]:.1f} z {alt[1]:.1f} ({np.linalg.norm(alt - centre):.1f} m from the facade placement, {np.linalg.norm(alt - OSM_HORSE):.1f} m from the OSM node)')
    print(f'facade placement is {np.linalg.norm(centre - OSM_HORSE):.1f} m from the OSM node; engine yaw for a model facing -z: {math.radians(bearing(Mrot @ ax)):.3f} rad')
    centre = alt  # adopted: agrees with the OSM node and the driven aisles
    print('adopted world points (aisle-fit centre; y above the paving):')
    for k, p in {'bodyCentre': np.r_[c, 0.], **feats}.items():
        w = centre + hc_w(p); print(f'  {k}: x {w[0]:.1f} y {p[2]:.1f} z {w[1]:.1f}')
    for k, obs in FEET.items():
        q = np.mean([on_plane(*o) for o in obs], 0); w = centre + hc_w(q); print(f'  {k}: x {w[0]:.1f} y {q[2]:.1f} z {w[1]:.1f}')
    print('validation eyes (--eye x y z yaw pitch, --vfov', f'{math.degrees(2 * math.atan(360 / s[3202][2][0])):.1f}):')
    for i in (3140, 3172, 3184, 3202, 3216, 3240, 3290):
        if i not in s: continue
        p = loc(s[i][0][None])[0]; f3 = s[i][1][2]; fl = np.array([f3 @ rt, f3 @ fw]); w = centre + hc_w(p)
        print(f'  Q_{i} t={i / 4:.2f}s: --eye {w[0]:.1f} {p[2]:.2f} {w[1]:.1f} {bearing(Mrot @ fl):.1f} {math.degrees(math.asin(f3 @ up)):.1f}')
    return dict(scale=sc, dscale=dsc)


def malaz(root):
    """Approach segment 695-752 s: straightness and stop, no map tie yet."""
    s, _ = load(root); ks = sorted(s); C = np.array([s[k][0] for k in ks]); R = np.array([s[k][1] for k in ks])
    up = -unit(R[:, 1].mean(0)); f0 = unit(R[0][2] - up * (R[0][2] @ up)); r0 = np.cross(f0, up)
    T = np.c_[(C - C[0]) @ r0, (C - C[0]) @ f0]
    run = [k for k in range(len(ks)) if ks[k] <= 2175]  # 695-725 s, before the forecourt stop
    d = unit(T[run[-1]] - T[0]); off = T[run] @ np.array([-d[1], d[0]])
    print(f'approach: {len(ks)} cameras, f {s[ks[0]][2][0]:.0f} px; 695-725 s run {np.linalg.norm(T[run[-1]]):.2f} units, max lateral wander {np.ptp(off):.3f} units; then {np.linalg.norm(T[-1] - T[run[-1]]):.2f} units in the last 27 s')


if __name__ == '__main__':
    if len(sys.argv) < 2: sys.exit(__doc__)
    horse(sys.argv[1])
    if len(sys.argv) > 2: malaz(sys.argv[2])
