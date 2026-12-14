#!/usr/bin/env python3
"""Slip survey: measured right-lawn hedges and flower beds along Pearl Boulevard slip 162348033.

Offline multi-view analysis of drive 23 (boulevardRoll22, frames Q_7896..Q_8261, 1664x936, 6 Hz) using the
registered cameras in path0.json / p0.npz. Coordinates follow the lead's portoElev24.py / roadOrtho24.py setup:
world (x, y, z) in metres with y up, station s in metres along the road chain that starts with way 162348033,
lateral d positive to the right of travel, heights relative to the local road surface, taken 1.6 m below the
smoothed camera height (roadCam).

Methods
  1. Horizontal plane sweep (calibrated, raw distorted pixels): every (s, d) cell is projected at candidate heights
     into all frames that see it 3..22 m ahead; leave-one-out windowed ZNCC across views scores each height.
     The best height is a measured surface height (top of hedge, lawn, bed), with a peak score and sharpness.
  2. Independent dense correspondence check: anchor points from method 1 are template-matched in nearby raw
     frames (cv2.matchTemplate), undistorted and triangulated by least squares; the triangulated point and its
     reprojection residual are compared with the sweep result.
  3. Sparse SfM points (p0.npz) inside each hedge run give a third, feature-matched height check.

Usage
  slip_survey.py run --solutions DIR --frames DIR --out DIR [--repo DIR] [--s0 26 --s1 471]
  slip_survey.py selftest           (synthetic numerical test, numpy only)
"""
import argparse, json, math, sys, re
from pathlib import Path
import numpy as np

CAM_H = 1.6          # camera above local road (m)
RMIN, RMAX = 3.0, 28.0
DS, DD, DH = 0.10, 0.08, 0.04
D0, D1 = 1.0, 18.0
H0, H1 = -0.30, 2.40
WIN = 5              # ZNCC window in cells (0.5 m along s, 0.4 m across)


def unit(a):
    return a / np.linalg.norm(a, axis=-1, keepdims=True)


# ----------------------------------------------------------------------------------------------- generic core
def bilinear(img, uv):
    """Sample a float image at pixel-index coordinates uv (N,2); returns values and in-bounds mask."""
    h, w = img.shape[:2]
    x, y = uv[:, 0], uv[:, 1]
    ok = (x >= 0) & (y >= 0) & (x < w - 1) & (y < h - 1) & np.isfinite(x) & np.isfinite(y)
    x = np.where(ok, x, 0); y = np.where(ok, y, 0)
    x0 = np.floor(x).astype(int); y0 = np.floor(y).astype(int)
    fx = x - x0; fy = y - y0
    if img.ndim == 3: fx, fy = fx[:, None], fy[:, None]
    a = img[y0, x0] * (1 - fx) + img[y0, x0 + 1] * fx
    b = img[y0 + 1, x0] * (1 - fx) + img[y0 + 1, x0 + 1] * fx
    return a * (1 - fy) + b * fy, ok


def box(a, w):
    """Mean filter over the last two axes with an odd window (cumulative sums, edge-clamped)."""
    r = w // 2
    p = np.pad(a, [(0, 0)] * (a.ndim - 2) + [(r, r), (r, r)], mode='edge')
    c = np.cumsum(np.cumsum(p, -1), -2)
    c = np.pad(c, [(0, 0)] * (a.ndim - 2) + [(1, 0), (1, 0)])
    n0, n1 = a.shape[-2], a.shape[-1]
    s = c[..., w:w + n0, w:w + n1] - c[..., :n0, w:w + n1] - c[..., w:w + n0, :n1] + c[..., :n0, :n1]
    return s / (w * w)


def zncc_score(V, M, win=WIN):
    """V (nv,A,B) samples, M (nv,A,B) validity. Leave-one-out windowed ZNCC averaged over valid views.
    Returns score (A,B) and number of views used."""
    Mf = M.astype(np.float32)
    Vz = np.where(M, V, 0).astype(np.float32)
    n = Mf.sum(0)
    tot = Vz.sum(0)
    full = box(Mf, win) > 0.999
    sc = np.zeros(V.shape[1:], np.float32); cnt = np.zeros(V.shape[1:], np.float32)
    for v in range(V.shape[0]):
        ref = (tot - Vz[v]) / np.maximum(n - 1, 1)
        x = np.where(M[v], V[v], ref)
        mx, mr = box(x[None], win)[0], box(ref[None], win)[0]
        cxr = box((x * ref)[None], win)[0] - mx * mr
        vx = box((x * x)[None], win)[0] - mx * mx
        vr = box((ref * ref)[None], win)[0] - mr * mr
        ncc = cxr / np.sqrt(np.maximum(vx * vr, 1e-6))
        use = full[v] & (n >= 3) & (vx > 4.0)        # texture floor: grey std > 2 levels
        sc += np.where(use, ncc, 0); cnt += use
    return np.where(cnt >= 2, sc / np.maximum(cnt, 1), np.nan), cnt


def sweep(points_at, views, Hs, shape, win=WIN):
    """points_at(h) -> (N,3) world points of the cell grid at height level h (N = A*B).
    views: list of (project(P)->uv pixel-index, grey image, extra validity mask (N,) or None).
    Returns best height, peak score, sharpness, view count per cell."""
    A, B = shape
    S = np.full((len(Hs), A, B), np.nan, np.float32); Nv = np.zeros((len(Hs), A, B), np.float32)
    for k, h in enumerate(Hs):
        P = points_at(h)
        V = np.zeros((len(views), A, B), np.float32); M = np.zeros((len(views), A, B), bool)
        for j, (proj, img, extra) in enumerate(views):
            val, ok = bilinear(img, proj(P))
            if extra is not None: ok &= extra
            V[j] = val.reshape(A, B); M[j] = ok.reshape(A, B)
        S[k], Nv[k] = zncc_score(V, M, win)
    Sf = np.where(np.isfinite(S), S, -2)
    kb = Sf.argmax(0)
    best = np.take_along_axis(Sf, kb[None], 0)[0]
    # parabolic refinement
    km, kp = np.clip(kb - 1, 0, len(Hs) - 1), np.clip(kb + 1, 0, len(Hs) - 1)
    sm = np.take_along_axis(Sf, km[None], 0)[0]; sp = np.take_along_axis(Sf, kp[None], 0)[0]
    den = sm - 2 * best + sp
    off = np.where((den < -1e-6) & (km != kb) & (kp != kb), 0.5 * (sm - sp) / np.where(den == 0, 1, den), 0)
    dh = Hs[1] - Hs[0]
    hbest = Hs[kb] + np.clip(off, -.5, .5) * dh
    # sharpness: peak minus best score at least 0.2 m away
    far = np.abs(Hs[:, None, None] - Hs[kb][None]) >= 0.2
    second = np.where(far, Sf, -2).max(0)
    nv = np.take_along_axis(Nv, kb[None], 0)[0]
    hbest = np.where(best > -1.5, hbest, np.nan)
    return hbest.astype(np.float32), best.astype(np.float32), (best - second).astype(np.float32), nv


def triangulate(centres, rays):
    """Least-squares intersection of rays (centres (n,3), unit directions (n,3))."""
    A = np.zeros((3, 3)); b = np.zeros(3)
    for c, r in zip(centres, rays):
        Pm = np.eye(3) - np.outer(r, r); A += Pm; b += Pm @ c
    return np.linalg.solve(A, b)


def undistort(q, k, it=20):
    """Invert q_d = q (1 + k |q|^2) for normalised coordinates."""
    u = q.copy()
    for _ in range(it):
        u = q / (1 + k * np.sum(u * u, axis=-1, keepdims=True))
    return u


# ------------------------------------------------------------------------------------------- lead's frame setup
class Frame:
    def __init__(self, solutions, repo):
        from scipy.optimize import least_squares
        folder = Path(solutions)
        s = {int(k[2:6]): tuple(map(np.asarray, v)) for k, v in json.loads((folder / 'path0.json').read_text()).items()}
        sys.path.insert(0, str(Path(repo) / 'tools' / 'measure'))
        from read_ways import ways
        seq = sorted(s); self.seq = seq
        C = np.stack([s[j][0] for j in seq]); R = np.stack([s[j][1] for j in seq]); K = s[seq[0]][2]
        P = C.mean(0); _, sigma, D = np.linalg.svd(C - P, full_matrices=False)
        Y = -D[-1] * np.sign(D[-1] @ R[:, 1].mean(0))
        XZ = unit(C[-80] - C[0]); X = unit(XZ - Y * (XZ @ Y)); Z = unit(np.cross(X, Y)); H = np.stack([X, Y, Z], axis=1)
        T = (C - C[0]) @ H
        self.planes = np.load(folder / 'p0.npz')
        roads = {i: np.array(q) for k, i, q, t, x, z in ways if k == 'road'}
        run = [162348033, 188684803, 188684804, 162348044, 151530858, 859076963]
        m = np.concatenate([roads[i][:-1] for i in run] + [roads[run[-1]][-1:]])
        dist = lambda z: np.cumsum(np.r_[0, np.linalg.norm(np.diff(z, axis=0), axis=1)])
        L = dist(m); self.m, self.L = m, L

        def rot(b):
            a = np.deg2rad(b); return np.array([[np.cos(a), np.sin(a)], [-np.sin(a), np.cos(a)]])

        def match(p, fs):
            a, b, d, u = p; return np.array([a, b]) + (fs[:, ::2] @ rot(d)) * u

        def loss(p):
            A = match(p, T); q, i, st = self.closest(A)
            return np.r_[(q[25:] - A[25:]).ravel(), (A[0] - [-1282, -150]) * 1.7, (A[190] - [-820, -479]) * 1.2]
        r = least_squares(loss, [-1282, -150, -25.8, 79], loss='soft_l1', f_scale=3.)
        self.fit = r.x
        A = match(r.x, T); _, _, ss = self.closest(A)
        W = H.copy(); W[:, ::2] = H[:, ::2] @ rot(r.x[2])
        self.W, self.C, self.R, self.K = W, C, R, K
        self.globe = lambda p: (p - C[0]) @ W * r.x[-1] + np.array([*r.x[:1], 1.61, r.x[1]])
        self.cloud = self.planes['pts']
        self.points = self.globe(self.cloud[:, :3])
        self.cpos = self.globe(C)
        self.tcam = self.assign(self.cpos)
        from scipy.ndimage import gaussian_filter1d
        self.ss = ss
        self.roadCam = gaussian_filter1d(self.cpos[:, 1], 3)
        self.M = [W.T @ R[i].T for i in range(len(seq))]

    def closest(self, t):
        m, L = self.m, self.L
        dx = m[1:] - m[:-1]
        w = np.sum((t[:, None] - m[:-1]) * dx, axis=-1) / np.sum(dx * dx, axis=-1)
        r = m[:-1] + np.clip(w[:, :, None], 0, 1) * dx
        q = np.linalg.norm(t[:, None] - r, axis=2).argmin(1)
        nn = np.arange(len(t))
        return r[nn, q], q, L[q] + ((L[q + 1] - L[q]) * np.clip(w[nn, q], 0, 1))

    def assign(self, A):
        pp, ix, st = self.closest(A[:, ::2]); v = self.m[ix + 1] - self.m[ix]
        side = unit(np.c_[-v[:, 1], v[:, 0]])
        return np.c_[st, np.sum((A[:, ::2] - pp) * side, axis=1), A[:, 1]]

    def follow(self, s):
        return np.stack([np.interp(s, self.L, x) for x in self.m.T], -1)

    def road(self, s):
        """Road surface y at station s: smoothed camera height minus CAM_H."""
        o = np.argsort(self.ss)
        return np.interp(s, self.ss[o], self.roadCam[o]) - CAM_H

    def worldPt(self, st, d, y):
        st = np.asarray(st, float); d = np.asarray(d, float)
        a, b = self.follow(st - .55), self.follow(st + .55)
        perp = unit(np.column_stack([a[:, 1] - b[:, 1], b[:, 0] - a[:, 0]])); q = (a + b) / 2 + perp * d[:, None]
        return np.column_stack([q[:, 0], np.broadcast_to(y, st.shape), q[:, 1]])

    def local(self, s, d, h):
        """(s, d, height above road) -> world."""
        s = np.atleast_1d(np.asarray(s, float)); d = np.broadcast_to(d, s.shape); h = np.broadcast_to(h, s.shape)
        return self.worldPt(s, d, self.road(s) + h)

    def project(self, x, i):
        """World -> raw distorted pixel-index coordinates (0-based pixel centres) in frame seq[i]."""
        f, cx, cy, k = self.K
        cam = (x - self.cpos[i]) @ self.M[i]
        z = cam[:, 2:]
        q = cam[:, :2] / np.where(np.abs(z) < 1e-9, 1e-9, z)
        uv = q * (1 + k * np.sum(q * q, axis=1, keepdims=True)) * f + [cx, cy] - 0.5
        uv[cam[:, 2] <= 1.0] = -1e4
        return uv

    def ray(self, uv, i):
        f, cx, cy, k = self.K
        qd = (np.asarray(uv, float) + 0.5 - [cx, cy]) / f
        q = undistort(qd[None], k)[0]
        return unit(np.r_[q, 1.0] @ self.M[i].T)



# ------------------------------------------------------------------------------------- vertical plane sweep
DV0, DV1, DVS = 2.4, 16.0, 0.10
HV = np.arange(-0.30, 2.0001, 0.05)


def vertical_sweep(fr, have, image, Sg):
    """Sweep vertical planes at constant lateral offset d. For each (station, height above road) the best d is the
    lateral position of the visible surface there. A vertical face (hedge front, wall) gives the same d over a
    height span; a lawn or slope gives d changing with height."""
    seq = fr.seq; camS = fr.tcam[:, 0]
    Dv = np.arange(DV0, DV1 + 1e-6, DVS)
    nS, nH = len(Sg), len(HV)
    BD = np.full((nH, nS), np.nan, np.float32); SC = BD.copy(); SH = BD.copy(); NV = np.zeros((nH, nS), np.float32)
    for c0 in np.arange(Sg[0], Sg[-1] + DS, 10.0):
        cols = np.where((Sg >= c0) & (Sg < c0 + 10.0))[0]
        if not len(cols): continue
        SS, HH = np.meshgrid(Sg[cols], HV)
        st = SS.ravel()
        a, b = fr.follow(st - .55), fr.follow(st + .55)
        perp = unit(np.column_stack([a[:, 1] - b[:, 1], b[:, 0] - a[:, 0]])); mid = (a + b) / 2
        y = fr.road(st) + HH.ravel()
        views = []
        for i in range(len(seq)):
            if seq[i] not in have or not (c0 - RMAX - 1 < camS[i] < c0 + 10 - RMIN): continue
            ahead = st - camS[i]
            extra = (ahead >= RMIN) & (ahead <= RMAX)
            if extra.sum() < 50: continue
            views.append(((lambda P, i=i: fr.project(P, i)), image(seq[i])[1], extra))

        def pts(d):
            q = mid + perp * d
            return np.column_stack([q[:, 0], y, q[:, 1]])
        bd, sc, sh, nv = sweep(pts, views, Dv, (nH, len(cols)))
        BD[:, cols], SC[:, cols], SH[:, cols], NV[:, cols] = bd, sc, sh, nv
    return BD, SC, SH, NV


def face_runs(Sg, BD, SC, SH, NV, info):
    ok = (SC > 0.55) & (SH > 0.03) & (NV >= 3) & np.isfinite(BD)
    Bm = np.where(ok, BD, np.nan)
    bins = np.arange(Sg[0], Sg[-1], 1.0)
    faces = []
    for b in bins:
        cols = (Sg >= b) & (Sg < b + 1)
        with np.errstate(all='ignore'):
            dm = np.nanmedian(Bm[:, cols], 1); fr_ = np.mean(np.isfinite(Bm[:, cols]), 1)
        dm = np.where(fr_ >= 0.5, dm, np.nan)
        best = None
        k = 0
        while k < len(HV):
            if not np.isfinite(dm[k]): k += 1; continue
            e = k; ref = [dm[k]]
            while e + 1 < len(HV) and np.isfinite(dm[e + 1]) and abs(dm[e + 1] - np.median(ref)) < 0.15:
                e += 1; ref.append(dm[e])
            if e - k + 1 >= 6 and np.median(ref) > 2.6:
                cand = {'s': b + .5, 'd': float(np.median(ref)), 'foot': float(HV[k]), 'top': float(HV[e]), 'tall': bool(HV[e] >= 1.9)}
                if best is None or cand['d'] < best['d']: best = cand
            k = e + 1
        if best: faces.append(best)
    runs = []; cur = None
    for f in faces:
        if f['tall']: continue
        if cur and f['s'] - cur['s'][-1] <= 3.0 and abs(f['d'] - np.median(cur['d'][-5:])) < 0.5:
            for kk in ('s', 'd', 'foot', 'top'): cur[kk].append(f[kk])
        else:
            if cur: runs.append(cur)
            cur = {kk: [f[kk]] for kk in ('s', 'd', 'foot', 'top')}
    if cur: runs.append(cur)
    out = []
    for r in runs:
        s = np.array(r['s'])
        if len(s) < 3: continue
        d = np.array(r['d']); A = np.c_[np.ones_like(s), s - s.mean()]
        coef, *_ = np.linalg.lstsq(A, d, rcond=None); resid = d - A @ coef
        bend = 0.0
        if len(s) >= 6:
            A2 = np.c_[A, (s - s.mean()) ** 2]; c2, *_ = np.linalg.lstsq(A2, d, rcond=None); bend = float(np.max(np.abs(A2 @ c2 - A @ coef)))
        span = s[-1] - s[0] + 1; cover = len(s) / span
        top = np.array(r['top']); foot = np.array(r['foot'])
        out.append({'method': 'vertical', 's0': float(s[0] - .5), 's1': float(s[-1] + .5),
                    'd_front_start': float(coef[0] + coef[1] * (s[0] - s.mean())), 'd_front_end': float(coef[0] + coef[1] * (s[-1] - s.mean())),
                    'd_front_rms': float(np.std(resid)), 'width': None, 'width_iqr': None,
                    'top_above_road': float(np.median(top)), 'lawn_above_road': float(np.median(foot)),
                    'height_above_lawn': float(np.median(top - foot)), 'height_iqr': [float(v) for v in np.percentile(top - foot, [25, 75])],
                    'bend_max': bend, 'coverage': float(cover), 'bins': int(len(s)),
                    'confidence': 'medium' if cover > .6 and np.std(resid) < .25 else 'low'})
    info['vertical_faces'] = {'bins_with_face': len(faces), 'tall_bins': int(sum(f['tall'] for f in faces))}
    return out

# ------------------------------------------------------------------------------------------------ survey run
def grey(img):
    return (0.299 * img[..., 2] + 0.587 * img[..., 1] + 0.114 * img[..., 0]).astype(np.float32)


def run(a):
    import cv2
    cv2.setNumThreads(2)
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    fr = Frame(a.solutions, a.repo)
    seq = fr.seq
    frames = Path(a.frames)
    have = {j: frames / ('Q_%04d.jpg' % j) for j in seq if (frames / ('Q_%04d.jpg' % j)).exists()}
    camS = fr.tcam[:, 0]
    info = {'fit': fr.fit.tolist(), 'K': [float(v) for v in fr.K], 'frames': len(have),
            'camera_station': {str(seq[i]): round(float(camS[i]), 2) for i in range(0, len(seq), 10)},
            'camera_d_median': float(np.median(fr.tcam[:, 1]))}
    cache = {}

    def image(j):
        if j not in cache:
            im = cv2.imread(str(have[j]))
            cache[j] = (im, grey(im))
            if len(cache) > 40: cache.pop(next(iter(cache)))
        return cache[j]

    Dg = np.arange(D0, D1 + 1e-6, DD); Hs = np.arange(H0, H1 + 1e-6, DH)
    Sg = np.arange(a.s0, a.s1, DS)
    nS, nD = len(Sg), len(Dg)
    if a.reuse:
        z = np.load(a.reuse)
        Sg, Dg = z['S'], z['D']
        res = analyse(fr, Sg, Dg, z['H'], z['score'], z['sharp'], z['nviews'], z['colour'], out, info)
        vfile = Path(a.reuse).with_name('vsweep.npz') if a.reuse else out / 'vsweep.npz'
        if a.reuse and vfile.exists():
            v = np.load(vfile); BD, VS, VH, VN = v['d'], v['score'], v['sharp'], v['nviews']
        else:
            BD, VS, VH, VN = vertical_sweep(fr, have, image, Sg)
            np.savez_compressed(out / 'vsweep.npz', S=Sg, Hv=HV, d=BD, score=VS, sharp=VH, nviews=VN)
        merge_faces(res, face_runs(Sg, BD, VS, VH, VN, info), info)
        check_anchors(fr, res, have, image, out, info)
        overlays(fr, res, have, image, out, a.repo)
        (out / 'summary.json').write_text(json.dumps(info, indent=1))
        write_csv(res, out / 'SlipHedges.csv')
        print(json.dumps({k: info[k] for k in info if k not in ('camera_station', 'anchor_check')}, indent=1)[:8000])
        return
    HB = np.full((nD, nS), np.nan, np.float32); SC = HB.copy(); SH = HB.copy(); NV = np.zeros((nD, nS), np.float32)
    COL = np.zeros((nD, nS, 3), np.uint8)
    chunk = 10.0
    for c0 in np.arange(a.s0, a.s1, chunk):
        cols = np.where((Sg >= c0) & (Sg < c0 + chunk))[0]
        if not len(cols): continue
        s_ = Sg[cols]
        SS, DDm = np.meshgrid(s_, Dg)
        base = fr.local(SS.ravel(), DDm.ravel(), 0.0)
        roadY = base[:, 1].copy()
        vi = [i for i in range(len(seq)) if seq[i] in have and camS[i] > c0 - RMAX - 1 and camS[i] < c0 + chunk - RMIN]
        views = []
        for i in vi:
            ahead = SS.ravel() - camS[i]
            extra = (ahead >= RMIN) & (ahead <= RMAX)
            if extra.sum() < 50: continue
            views.append(((lambda P, i=i: fr.project(P, i)), image(seq[i])[1], extra))

        def pts(h):
            P = base.copy(); P[:, 1] = roadY + h; return P
        hb, sc, sh, nv = sweep(pts, views, Hs, (nD, len(cols)))
        HB[:, cols], SC[:, cols], SH[:, cols], NV[:, cols] = hb, sc, sh, nv
        # colour at the measured height: median of views, nearest in range preferred
        P = base.copy(); P[:, 1] = roadY + np.nan_to_num(hb.ravel(), nan=0.0)
        cs = []
        for i in vi:
            ahead = SS.ravel() - camS[i]
            ok0 = (ahead >= 4) & (ahead <= 14)
            if ok0.sum() < 50: continue
            uv = fr.project(P, i); im = image(seq[i])[0].astype(np.float32)
            v, ok = bilinear(im, uv)
            ok &= ok0
            cs.append(np.where(ok[:, None], v, np.nan))
        if cs:
            med = np.nanmedian(np.stack(cs), 0)
            COL[:, cols] = np.nan_to_num(med, nan=0).reshape(nD, len(cols), 3).clip(0, 255).astype(np.uint8)
        print('chunk %.0f views %d valid %.2f' % (c0, len(views), np.isfinite(hb).mean()), flush=True)
    np.savez_compressed(out / 'sweep.npz', S=Sg, D=Dg, H=HB, score=SC, sharp=SH, nviews=NV, colour=COL)
    res = analyse(fr, Sg, Dg, HB, SC, SH, NV, COL, out, info)
    vfile = Path(a.reuse).with_name('vsweep.npz') if a.reuse else out / 'vsweep.npz'
    if a.reuse and vfile.exists():
        v = np.load(vfile); BD, VS, VH, VN = v['d'], v['score'], v['sharp'], v['nviews']
    else:
        BD, VS, VH, VN = vertical_sweep(fr, have, image, Sg)
        np.savez_compressed(out / 'vsweep.npz', S=Sg, Hv=HV, d=BD, score=VS, sharp=VH, nviews=VN)
    merge_faces(res, face_runs(Sg, BD, VS, VH, VN, info), info)
    check_anchors(fr, res, have, image, out, info)
    overlays(fr, res, have, image, out, a.repo)
    (out / 'summary.json').write_text(json.dumps(info, indent=1))
    write_csv(res, out / 'SlipHedges.csv')
    print(json.dumps({k: info[k] for k in info if k not in ('camera_station',)}, indent=1)[:6000])


def good(SC, SH, NV):
    return (SC > 0.55) & (SH > 0.03) & (NV >= 3)


def analyse(fr, Sg, Dg, HB, SC, SH, NV, COL, out, info):
    import cv2
    ok = good(SC, SH, NV) & np.isfinite(HB)
    info['valid_fraction'] = float(ok.mean())
    # datum check: the painted edge line and kerb band (d 1.7..2.5) is textured road surface and must sit at h 0.
    # The lane itself (d < 1.4) is near-textureless asphalt and is reported only to show it is not measurable.
    band = (Dg > 1.7) & (Dg < 2.5); lane = Dg < 1.4
    Hok = np.where(ok, HB, np.nan)
    info['road_check'] = {'edge_band_median_h': float(np.nanmedian(Hok[band])),
                          'edge_band_iqr': [float(v) for v in np.nanpercentile(Hok[band], [25, 75])],
                          'edge_band_cells': int(np.isfinite(Hok[band]).sum()),
                          'lane_median_h_unreliable': float(np.nanmedian(Hok[lane]))}
    Hm = np.where(ok, HB, np.nan)
    bins = np.arange(Sg[0], Sg[-1], 1.0)
    prof = []
    for b in bins:
        cols = (Sg >= b) & (Sg < b + 1)
        with np.errstate(all='ignore'):
            p = np.nanmedian(Hm[:, cols], axis=1)
            frac = np.mean(np.isfinite(Hm[:, cols]), axis=1)
        p = np.where(frac >= 0.4, p, np.nan)
        prof.append(p)
    prof = np.array(prof)   # (nbin, nD)
    hsv = cv2.cvtColor(COL, cv2.COLOR_BGR2HSV).astype(np.float32)
    green = (hsv[..., 0] > 30) & (hsv[..., 0] < 90) & (hsv[..., 1] > 60) & (hsv[..., 2] > 40)
    rows = []
    Vv = hsv[..., 2]
    darkgreen_px = (hsv[..., 0] > 28) & (hsv[..., 0] < 95) & (hsv[..., 1] > 50)
    for bi, b in enumerate(bins):
        p = prof[bi]
        cols = (Sg >= b) & (Sg < b + 1)
        gfrac = green[:, cols].mean(1)
        vmed = np.median(Vv[:, cols], 1)
        gd = Dg[np.where((gfrac > 0.5) & (Dg > 1.8))[0]]
        grass = float(gd[0]) if len(gd) else float('nan')
        lawnsel = (Dg > 2.6) & (Dg < 5.0) & (gfrac > 0.5)
        lawnV = float(np.median(vmed[lawnsel])) if lawnsel.sum() >= 5 else float(np.median(vmed))
        dark = np.mean(darkgreen_px[:, cols], 1) * (vmed < 0.8 * lawnV)
        lp = {('d%.0f' % d): (float(p[np.argmin(np.abs(Dg - d))]) if np.isfinite(p[np.argmin(np.abs(Dg - d))]) else None)
              for d in (3, 4, 5, 6, 7, 8, 10)}
        row = {'s': b + .5, 'grass': grass, 'lawn_profile': lp, 'runs': []}
        k = int(np.searchsorted(Dg, 2.6))
        n = len(Dg)
        while k < n - 12:
            fr_ = p[max(0, k - 12):k - 3]; bh = p[k + 2:k + 10]
            if np.isfinite(fr_).sum() >= 3 and np.isfinite(bh).sum() >= 4:
                lf, hb_ = np.nanmedian(fr_), np.nanmedian(bh)
                if hb_ - lf >= 0.28 and np.mean(dark[k:k + 8] > 0.3) >= 0.5:
                    top = float(np.nanpercentile(p[k:k + 12], 85))
                    back = float('nan')
                    for j in range(k + 4, min(n - 4, k + 50)):
                        q = p[j:j + 4]
                        if np.isfinite(q).sum() >= 2 and np.nanmedian(q) < top - 0.25:
                            back = float(Dg[j]); break
                    row['runs'].append({'front': float(Dg[k]), 'back': back, 'top': top, 'lawn_front': float(lf)})
                    k += 12 if not np.isfinite(back) else max(4, int(round((back - Dg[k]) / DD)))
                    if len(row['runs']) >= 3: break
                    continue
            k += 1
        rows.append(row)
    info['lawn_profile_note'] = 'height above road (m) of the measured surface at lateral d, median per 1 m station bin; in profiles.npy'
    # group first (nearest) run per bin into hedge runs
    hed = []
    cur = None
    for r in rows:
        if r is None or not r['runs']:
            continue
        h0 = [x for x in r['runs'] if x['front'] < 12.5 and x['top'] - x['lawn_front'] < 1.6]
        if not h0: continue
        x = h0[0]
        if cur and r['s'] - cur['s'][-1] <= 3.0 and abs(x['front'] - np.median(cur['front'][-5:])) < 0.7:
            for key in ('s',): cur[key].append(r['s'])
            for key in ('front', 'back', 'top', 'lawn_front'): cur[key].append(x[key])
        else:
            if cur: hed.append(cur)
            cur = {'s': [r['s']], 'front': [x['front']], 'back': [x['back']], 'top': [x['top']], 'lawn_front': [x['lawn_front']]}
    if cur: hed.append(cur)
    runs = []
    for h in hed:
        s = np.array(h['s'])
        if s[-1] - s[0] < 3.0 or len(s) < 3: continue
        fr_ = np.array(h['front']); bk = np.array(h['back']); tp = np.array(h['top']); lf = np.array(h['lawn_front'])
        A = np.c_[np.ones_like(s), s - s.mean()]
        coef, *_ = np.linalg.lstsq(A, fr_, rcond=None)
        wv = bk - fr_
        wv = wv[np.isfinite(wv)]
        resid = fr_ - A @ coef
        A2 = np.c_[A, (s - s.mean()) ** 2]
        c2, *_ = np.linalg.lstsq(A2, fr_, rcond=None)
        bend = float(np.max(np.abs(A2 @ c2 - A @ coef))) if len(s) >= 6 else 0.0
        span = s[-1] - s[0] + 1
        cover = len(s) / span
        conf = 'high' if cover > .7 and np.std(resid) < .2 and len(s) >= 8 else ('medium' if cover > .5 else 'low')
        runs.append({'s0': float(s[0] - .5), 's1': float(s[-1] + .5), 'd_front_start': float(coef[0] + coef[1] * (s[0] - s.mean())),
                     'd_front_end': float(coef[0] + coef[1] * (s[-1] - s.mean())), 'd_front_rms': float(np.std(resid)),
                     'width': float(np.median(wv)) if len(wv) >= 3 else None, 'width_iqr': [float(v) for v in np.percentile(wv, [25, 75])] if len(wv) >= 3 else None,
                     'width_seen_fraction': float(len(wv) / len(s)),
                     'top_above_road': float(np.median(tp)), 'height_above_lawn': float(np.median(tp - lf)),
                     'height_iqr': [float(v) for v in np.percentile(tp - lf, [25, 75])],
                     'lawn_above_road': float(np.median(lf)), 'bend_max': bend, 'coverage': float(cover), 'bins': int(len(s)),
                     'confidence': conf})
    info['hedge_runs'] = runs
    gr = np.array([r['grass'] for r in rows if r is not None and np.isfinite(r['grass'])])
    info['lawn_profile_bins'] = [{'s': r['s'], **r['lawn_profile']} for r in rows[::5]]
    info['grass_edge_d'] = {'median': float(np.median(gr)) if len(gr) else None,
                            'iqr': [float(v) for v in np.percentile(gr, [25, 75])] if len(gr) else None}
    # flowers: saturated non-green colour on the lawn side, clear of the carriageway
    Hh, Sx, Vx = hsv[..., 0], hsv[..., 1], hsv[..., 2]
    warm = ((Hh < 18) | (Hh > 135)) & (Sx > 85) & (Vx > 90)
    yellow = (Hh >= 18) & (Hh <= 34) & (Sx > 120) & (Vx > 140)
    fl = (warm | yellow) & (Dg[:, None] > 2.6) & np.isfinite(HB)
    fl = cv2.morphologyEx(fl.astype(np.uint8), cv2.MORPH_OPEN, np.ones((2, 2), np.uint8))
    n, lab, st, cen = cv2.connectedComponentsWithStats(fl, connectivity=8)
    flowers = []
    for q in range(1, n):
        area = st[q, cv2.CC_STAT_AREA] * DS * DD
        if area < 0.25 or area > 30: continue
        ys, xs = np.where(lab == q)
        c = COL[ys, xs].mean(0); hh = hsv[ys, xs, 0].mean()
        name = 'yellow' if hh >= 18 and hh <= 34 else ('orange-red' if hh < 12 else ('pink-magenta' if hh > 135 else 'red-orange'))
        hgt = np.nanmedian(HB[ys, xs])
        flowers.append({'s': float(Sg[xs].mean()), 'd': float(Dg[ys].mean()), 's_len': float(np.ptp(Sg[xs]) + DS),
                        'd_len': float(np.ptp(Dg[ys]) + DD), 'area': float(area), 'colour': name,
                        'bgr': [int(v) for v in c], 'height': float(hgt),
                        'measured_fraction': float(np.mean(ok[ys, xs]))})
    info['flowers'] = flowers
    np.save(out / 'profiles.npy', prof)
    figures(Sg, Dg, HB, ok, COL, runs, flowers, out)
    return {'runs': runs, 'flowers': flowers, 'rows': rows, 'Sg': Sg, 'Dg': Dg, 'HB': HB, 'ok': ok}


def merge_faces(res, faces, info):
    """Attach the horizontal-sweep evidence to each vertical face run: the top surface just behind the face and
    the lawn just in front, read from the height map, and the matching horizontal step run if any."""
    Sg, Dg, HB, ok = res['Sg'], res['Dg'], res['HB'], res['ok']
    Hm = np.where(ok, HB, np.nan)
    for f in faces:
        cols = (Sg >= f['s0']) & (Sg < f['s1'])
        dmid = .5 * (f['d_front_start'] + f['d_front_end'])
        with np.errstate(all='ignore'):
            behind = np.nanmedian(Hm[(Dg > dmid + .25) & (Dg < dmid + .9)][:, cols])
            front = np.nanmedian(Hm[(Dg > dmid - 1.0) & (Dg < dmid - .3)][:, cols])
        f['h_sweep_top'] = None if not np.isfinite(behind) else float(behind)
        f['h_sweep_front'] = None if not np.isfinite(front) else float(front)
        hits = [r for r in res['runs'] if r.get('method', 'horizontal') == 'horizontal' and r['s1'] > f['s0'] and r['s0'] < f['s1']
                and abs(.5 * (r['d_front_start'] + r['d_front_end']) - dmid) < 0.6]
        f['horizontal_match'] = len(hits)
        if hits and hits[0]['width'] is not None: f['width'] = hits[0]['width']; f['width_iqr'] = hits[0]['width_iqr']
        f['top_agree'] = bool(f['h_sweep_top'] is not None and abs(f['h_sweep_top'] - f['top_above_road']) < 0.25)
        # the face foot is the lowest consistently resolved height of the face, often above the true base (soft foliage,
        # plants in front); the lawn level in front comes from the horizontal sweep, which sees the lawn at a usable angle
        f['face_foot_above_road'] = f['lawn_above_road']
        if f['h_sweep_front'] is not None and f['h_sweep_front'] < f['top_above_road'] - 0.15:
            f['lawn_above_road'] = f['h_sweep_front']
            f['height_above_lawn'] = f['top_above_road'] - f['h_sweep_front']
    for r in res['runs']: r.setdefault('method', 'horizontal')
    res['runs'] = faces + res['runs']
    info['hedge_runs'] = res['runs']


def nD_(Dg):
    return len(Dg)


def figures(Sg, Dg, HB, ok, COL, runs, flowers, out):
    import cv2
    strip = int(round(112 / DS))
    hm = np.clip((np.nan_to_num(HB, nan=-1) + .3) / 1.8 * 255, 0, 255).astype(np.uint8)
    hc = cv2.applyColorMap(hm, cv2.COLORMAP_TURBO); hc[~ok] = (hc[~ok] * .25).astype(np.uint8)
    for name, im in (('height', hc), ('ortho', COL.copy())):
        im = im[::-1].copy()   # d increasing upwards
        im = cv2.resize(im, (im.shape[1], im.shape[0] * 5 // 4), interpolation=cv2.INTER_NEAREST)
        sy = im.shape[0] / len(Dg)
        Y = lambda d: int(round((len(Dg) - 1 - (d - Dg[0]) / DD) * sy))
        X = lambda s: int(round((s - Sg[0]) / DS))
        for r in runs:
            col = (0, 255, 0) if r['confidence'] == 'high' else ((0, 200, 255) if r['confidence'] == 'medium' else (0, 0, 255))
            cv2.line(im, (X(r['s0']), Y(r['d_front_start'])), (X(r['s1']), Y(r['d_front_end'])), col, 1)
            if r['width']: cv2.line(im, (X(r['s0']), Y(r['d_front_start'] + r['width'])), (X(r['s1']), Y(r['d_front_end'] + r['width'])), col, 1)
        for f in flowers:
            cv2.circle(im, (X(f['s']), Y(f['d'])), 6, (255, 0, 255), 1)
        for s in np.arange(np.ceil(Sg[0] / 5) * 5, Sg[-1], 5):
            L = 10 if s % 10 == 0 else 4
            cv2.line(im, (X(s), im.shape[0] - 1), (X(s), im.shape[0] - 1 - L), (255, 255, 255), 1)
            if s % 10 == 0: cv2.putText(im, '%d' % s, (X(s) + 2, im.shape[0] - 3), 0, .35, (255, 255, 255), 1)
        for d in range(2, 15, 2):
            cv2.putText(im, 'd%d' % d, (2, Y(d)), 0, .3, (255, 255, 255), 1)
            cv2.line(im, (0, Y(d)), (6, Y(d)), (255, 255, 255), 1)
        parts = [im[:, k:k + strip] for k in range(0, im.shape[1], strip)]
        wpad = strip
        parts = [np.pad(p, ((0, 6), (0, wpad - p.shape[1]), (0, 0))) for p in parts]
        cv2.imwrite(str(out / ('%s_map.jpg' % name)), np.vstack(parts), [cv2.IMWRITE_JPEG_QUALITY, 90])


def check_anchors(fr, res, have, image, out, info):
    """Independent check: template-match anchor points (hedge front-top, flower centres) across raw frames and
    triangulate them; compare with the sweep result and report reprojection residuals."""
    import cv2
    seq = fr.seq; camS = fr.tcam[:, 0]
    anchors = []
    for ri, r in enumerate(res['runs']):
        for s in np.linspace(r['s0'] + 1, r['s1'] - 1, 4):
            d = r['d_front_start'] + (r['d_front_end'] - r['d_front_start']) * (s - r['s0']) / max(r['s1'] - r['s0'], 1e-3)
            anchors.append(('hedge_front_top', s, d + .25, r['top_above_road'], ri))
    for f in res['flowers']:
        anchors.append(('flower', f['s'], f['d'], f['height'], -1))
    out_rows = []
    for kind, s, d, h, ri in anchors:
        X = fr.local(s, d, h)
        cand = [i for i in range(len(seq)) if seq[i] in have and 6 <= s - camS[i] <= 18]
        if len(cand) < 3: continue
        ref = cand[len(cand) // 2]
        u0 = fr.project(X, ref)[0]
        g0 = image(seq[ref])[1]
        r_ = 12
        x0, y0 = int(round(u0[0])), int(round(u0[1]))
        if not (r_ + 40 < x0 < g0.shape[1] - r_ - 40 and r_ + 40 < y0 < g0.shape[0] - r_ - 40): continue
        tpl = g0[y0 - r_:y0 + r_ + 1, x0 - r_:x0 + r_ + 1]
        if tpl.std() < 6: continue
        cs, rs, used = [fr.cpos[ref]], [fr.ray(np.array([x0, y0], float), ref)], [(seq[ref], x0, y0, 1.0)]
        for i in cand:
            if i == ref: continue
            u = fr.project(X, i)[0]; g = image(seq[i])[1]
            S = 20
            xa, ya = int(round(u[0])), int(round(u[1]))
            if not (r_ + S < xa < g.shape[1] - r_ - S and r_ + S < ya < g.shape[0] - r_ - S): continue
            win = g[ya - r_ - S:ya + r_ + S + 1, xa - r_ - S:xa + r_ + S + 1]
            mres = cv2.matchTemplate(win, tpl, cv2.TM_CCOEFF_NORMED)
            _, mv, _, ml = cv2.minMaxLoc(mres)
            if mv < 0.8: continue
            xm, ym = xa - S + ml[0], ya - S + ml[1]
            cs.append(fr.cpos[i]); rs.append(fr.ray(np.array([xm, ym], float), i)); used.append((seq[i], xm, ym, float(mv)))
        if len(used) < 3: continue
        P = triangulate(np.array(cs), np.array(rs))
        rep = [float(np.hypot(*(fr.project(P[None], seq.index(j))[0] - [x, y]))) for j, x, y, _ in used]
        loc = fr.assign(P[None])[0]
        out_rows.append({'kind': kind, 'sweep': [round(float(s), 2), round(float(d), 2), round(float(h), 2)],
                         'triangulated': [round(float(loc[0]), 2), round(float(loc[1]), 2), round(float(P[1] - fr.road(loc[:1])[0]), 2)],
                         'views': len(used), 'reproj_px_mean': round(float(np.mean(rep)), 3), 'ref_frame': seq[ref], 'run': ri})
    info['anchor_check'] = out_rows
    if out_rows:
        dd = np.array([[r['triangulated'][k] - r['sweep'][k] for k in range(3)] for r in out_rows])
        info['anchor_check_summary'] = {'n': len(out_rows), 'median_abs_ds_dd_dh': np.median(np.abs(dd), 0).round(3).tolist(),
                                        'reproj_px_median': float(np.median([r['reproj_px_mean'] for r in out_rows]))}
    # SfM sparse points inside each run
    loc = fr.assign(fr.points)
    hgt = fr.points[:, 1] - fr.road(loc[:, 0])
    good_pts = fr.cloud[:, 6] < 2.5 if fr.cloud.shape[1] > 6 else np.ones(len(loc), bool)
    for r in res['runs']:
        sel = good_pts & (loc[:, 0] > r['s0']) & (loc[:, 0] < r['s1'])
        dmid = (r['d_front_start'] + r['d_front_end']) / 2
        sel &= (loc[:, 1] > dmid - .2) & (loc[:, 1] < dmid + (r['width'] or 1.0) + .2)
        r['sfm_points'] = int(sel.sum())
        r['sfm_height_median'] = float(np.median(hgt[sel])) if sel.sum() >= 3 else None
    # verification: a run is kept as measured only when an independent method agrees with the sweep
    for ri, r in enumerate(res['runs']):
        ach = [a for a in out_rows if a['run'] == ri and a['reproj_px_mean'] < 2.0
               and abs(a['triangulated'][2] - a['sweep'][2]) < 0.2 and abs(a['triangulated'][1] - a['sweep'][1]) < 0.4]
        sfm_ok = r['sfm_points'] >= 5 and r['sfm_height_median'] is not None and abs(r['sfm_height_median'] - r['top_above_road']) < 0.4
        r['anchors_agree'] = len(ach)
        votes = int(sfm_ok) + int(len(ach) >= 2) + int(r.get('top_agree', False) or r.get('horizontal_match', 0) > 0)
        r['votes'] = votes
        r['verified'] = bool(votes >= 2 if r['method'] == 'horizontal' else sfm_ok or len(ach) >= 2)
        if r['method'] == 'vertical':
            r['confidence'] = ('high' if r['coverage'] > .6 and r['d_front_rms'] < .15 and r['bins'] >= 5 else 'medium') if r['verified'] else 'low'
            continue
        if not r['verified']: r['confidence'] = 'candidate'
        elif r['confidence'] == 'medium' and sfm_ok and len(ach) >= 2: r['confidence'] = 'high'


def overlays(fr, res, have, image, out, repo):
    import cv2
    seq = fr.seq; camS = fr.tcam[:, 0]
    txt = (Path(repo) / 'src' / 'BoulevardGarden.hpp')
    cur_h, cur_b = [], []
    if txt.exists():
        t = txt.read_text()
        m = re.search(r'kLawnHedges\[\] = \{(.*?)\};', t, re.S)
        if m: cur_h = [tuple(map(float, re.findall(r'[-0-9.]+', q))) for q in re.findall(r'\{([^{}]+)\}', m.group(1))]
        m = re.search(r'kLawnBeds\[\] = \{(.*?)\};', t, re.S)
        if m: cur_b = [tuple(map(float, re.findall(r'[-0-9.]+', q)))[:2] for q in re.findall(r'\{([^{}]+)\}', m.group(1))]
    picks = []
    for target in list(range(40, 470, 30)):
        c = [i for i in range(len(seq)) if seq[i] in have and abs(camS[i] - (target - 12)) < 2]
        if c: picks.append(c[0])
    for i in picks:
        im = image(seq[i])[0].copy()

        def poly(ss, d, h, col, th=1):
            P = fr.local(ss, d, h); uv = fr.project(P, i)
            okp = (uv[:, 0] > -500) & (uv[:, 0] < 2200) & (uv[:, 1] > -500) & (uv[:, 1] < 1500)
            pts = uv[okp]
            if len(pts) >= 2: cv2.polylines(im, [np.round(pts).astype(np.int32)], False, col, th, cv2.LINE_AA)
        s_here = camS[i]
        for s in np.arange(np.ceil((s_here + 3) / 5) * 5, s_here + 40, 5):
            P = fr.local([s, s], np.array([1.8, 2.4]), 0.0); uv = fr.project(P, i)
            cv2.line(im, tuple(np.round(uv[0]).astype(int)), tuple(np.round(uv[1]).astype(int)), (255, 255, 255), 2)
            cv2.putText(im, 's%d' % s, tuple(np.round(uv[1]).astype(int) + [4, 0]), 0, .45, (255, 255, 255), 1)
        for (s0, s1, d) in cur_h:
            a0, a1 = max(s0, s_here + 3), min(s1, s_here + 45)
            if a1 > a0: poly(np.linspace(a0, a1, 40), d, .55, (0, 0, 255), 1)
        for (s, d) in cur_b:
            if s_here + 3 < s < s_here + 45:
                uv = fr.project(fr.local(s, d, 0.1), i)[0]; cv2.drawMarker(im, tuple(np.round(uv).astype(int)), (0, 0, 255), cv2.MARKER_TILTED_CROSS, 14, 2)
        for r in res['runs']:
            a0, a1 = max(r['s0'], s_here + 3), min(r['s1'], s_here + 45)
            if a1 <= a0: continue
            ss = np.linspace(a0, a1, 60)
            df = r['d_front_start'] + (r['d_front_end'] - r['d_front_start']) * (ss - r['s0']) / max(r['s1'] - r['s0'], 1e-3)
            if r['method'] == 'vertical':
                poly(ss, df, r['lawn_above_road'], (255, 255, 0), 2)
                poly(ss, df, r['top_above_road'], (0, 255, 0) if r['verified'] else (0, 140, 255), 2)
            else:
                poly(ss, df, r['top_above_road'], (255, 120, 0) if r['verified'] else (120, 120, 120), 1)
                continue
            if r['width']: poly(ss, df + r['width'], r['top_above_road'], (0, 255, 255), 1)
        for f in res['flowers']:
            if s_here + 3 < f['s'] < s_here + 45:
                uv = fr.project(fr.local(f['s'], f['d'], f['height']), i)[0]
                cv2.circle(im, tuple(np.round(uv).astype(int)), 9, (255, 0, 255), 2)
        cv2.putText(im, 'Q_%04d  cam s=%.1f  face: green top (verified) / orange (unverified), cyan foot; blue step; magenta flower; red current code'
                    % (seq[i], s_here), (10, 24), 0, .5, (255, 255, 255), 1, cv2.LINE_AA)
        cv2.imwrite(str(out / ('overlay_Q_%04d.jpg' % seq[i])), im, [cv2.IMWRITE_JPEG_QUALITY, 88])


def write_csv(res, path):
    lines = ['# Measured right-lawn features along slip 162348033 (drive 23, boulevardRoll22). s: station m from way start;',
             '# d: lateral m, positive right of travel; heights m above local road (camera 1.6 m above road). See docs/SlipSurvey.md.',
             'kind,s0,s1,d_front_s0,d_front_s1,width,top_above_road,height_above_lawn,lawn_above_road,d_rms,bend_max,coverage,sfm_points,sfm_height,anchors_agree,confidence,colour'] + ['# face: vertical plane sweep (front face, foot and top); step: horizontal sweep height step. candidate = no independent agreement, do not use.']
    for r in res['runs']:
        lines.append(('face' if r['method'] == 'vertical' else 'step') + ',%.1f,%.1f,%.2f,%.2f,%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%s,%d,%s,' % (
            r['s0'], r['s1'], r['d_front_start'], r['d_front_end'], '' if r['width'] is None else '%.2f' % r['width'], r['top_above_road'], r['height_above_lawn'],
            r['lawn_above_road'], r['d_front_rms'], r['bend_max'], r['coverage'], r['sfm_points'],
            '' if r['sfm_height_median'] is None else '%.2f' % r['sfm_height_median'], r['anchors_agree'], r['confidence']))
    for f in res['flowers']:
        conf = 'candidate'   # colour classification only; no independent geometric check
        lines.append('flowers,%.1f,%.1f,%.2f,%.2f,%.2f,%.2f,,,,,,,,,%s,%s' % (
            f['s'] - f['s_len'] / 2, f['s'] + f['s_len'] / 2, f['d'] - f['d_len'] / 2, f['d'] + f['d_len'] / 2, f['d_len'], f['height'],
            conf, f['colour']))
    Path(path).write_text('\n'.join(lines) + '\n')


# ---------------------------------------------------------------------------------------------- self test
def selftest():
    """Synthetic check of projection, undistortion, triangulation and the plane sweep height recovery."""
    rng = np.random.default_rng(3)
    f, cx, cy, k = 931.3, 832.0, 468.0, 0.0098
    tex_k = rng.normal(size=(40, 2)) * 6.0; tex_p = rng.uniform(0, 6.3, 40)

    def tex(x, z):
        return 128 + 60 * np.tanh(np.sum(np.sin(np.outer(x, tex_k[:, 0]) + np.outer(z, tex_k[:, 1]) + tex_p), 1) / 3)
    # cameras moving along +z at height 1.6, looking along +z, tilted 8 degrees down; y up
    cams = []
    t = np.deg2rad(8)
    Rw = np.array([[1, 0, 0], [0, -np.cos(t), -np.sin(t)], [0, -np.sin(t), np.cos(t)]])  # rows: right, down, look
    Rw[1] = np.cross(Rw[2], Rw[0])
    for zc in np.arange(0, 12.1, 2.4):
        cams.append((np.array([0.0, 1.6, zc]), Rw))

    def project(P, c):
        C, Rr = c; cam = (P - C) @ Rr.T; q = cam[:, :2] / cam[:, 2:]
        uv = q * (1 + k * np.sum(q * q, 1, keepdims=True)) * f + [cx, cy] - .5; uv[cam[:, 2] <= .5] = -1e4; return uv

    def ray(uv, c):
        C, Rr = c; q = undistort(((uv + .5 - [cx, cy]) / f)[None], k)[0]; return unit(np.r_[q, 1] @ Rr)
    # 1. triangulation round trip
    X = np.array([[6.5, 0.7, 18.0], [8.0, 0.1, 22.0], [5.2, 1.2, 16.0]])
    err = 0
    for x in X:
        cs = [c[0] for c in cams[:4]]; rs = [ray(project(x[None], c)[0], c) for c in cams[:4]]
        err = max(err, np.linalg.norm(triangulate(np.array(cs), np.array(rs)) - x))
    assert err < 1e-6, err
    # 2. render plane y=htrue, sweep heights, recover
    htrue = 0.62
    W, Hh = 640, 360
    fs = f * W / 1664
    imgs = []
    for c in cams:
        u, v = np.meshgrid(np.arange(W) + .5, np.arange(Hh) + .5)
        qd = np.c_[(u.ravel() * 1664 / W - cx) / f, (v.ravel() * 1664 / W - cy + (936 - Hh * 1664 / W) / 2 * 0) / f]
        q = undistort(qd, k)
        d = unit(np.c_[q, np.ones(len(q))] @ c[1])
        tt = (htrue - c[0][1]) / np.where(np.abs(d[:, 1]) < 1e-6, -1e-6, d[:, 1])
        P = c[0] + d * tt[:, None]
        val = np.where(tt > 0, tex(P[:, 0], P[:, 2]), 0)
        imgs.append(val.reshape(Hh, W).astype(np.float32))
    sx = W / 1664
    Sg = np.arange(16, 20, .1); Dg = np.arange(5.0, 9.0, .08)
    SS, DDm = np.meshgrid(Sg, Dg)
    base = np.c_[DDm.ravel(), np.zeros(SS.size), SS.ravel()]

    def pts(h):
        P = base.copy(); P[:, 1] = h; return P
    views = [((lambda P, c=c: (project(P, c) + .5) * sx - .5), im, None) for c, im in zip(cams, imgs)]
    Hs = np.arange(-0.3, 1.5, DH)
    hb, sc, sh, nv = sweep(pts, views, Hs, SS.shape)
    okm = np.isfinite(hb) & (sc > .5)
    med = float(np.median(hb[okm]))
    assert okm.mean() > .5, okm.mean()
    assert abs(med - htrue) < 0.04, med
    # 3. box filter equals brute force mean
    a = rng.normal(size=(1, 9, 11)); bf = box(a, 3)
    assert abs(bf[0, 4, 5] - a[0, 3:6, 4:7].mean()) < 1e-9
    print('selftest ok: triangulation err %.2e m, sweep height %.3f m (true %.2f), valid %.2f, score %.2f' % (
        err, med, htrue, okm.mean(), float(np.median(sc[okm]))))


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd', required=True)
    r = sub.add_parser('run')
    r.add_argument('--solutions', required=True); r.add_argument('--frames', required=True)
    r.add_argument('--out', required=True); r.add_argument('--repo', default=str(Path(__file__).resolve().parents[2]))
    r.add_argument('--s0', type=float, default=26.0); r.add_argument('--s1', type=float, default=471.0)
    r.add_argument('--reuse', help='analyse an existing sweep.npz instead of sweeping')
    sub.add_parser('selftest')
    a = ap.parse_args()
    if a.cmd == 'selftest': selftest()
    else: run(a)
