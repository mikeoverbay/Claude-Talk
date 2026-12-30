# Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
"""Paints the skins of the 3D head: skins/<name>_color.png (alpha: how glossy) and skins/<name>_bump.png (direction of the surface, x and y). All by program, on the processor.
First make_head.py.   python paint_skins.py [glass metal] [size]"""
import os, sys, numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); from head_shape import smooth, bump
m = np.load(os.path.join(here, "..", "build", "head", "mesh.npz")); size = [int(a) for a in sys.argv[1:] if a.isdigit()]; S = size[0] if size else 2048; names = [a for a in sys.argv[1:] if not a.isdigit()] or ["glass", "metal"]
A = np.array; P, T, UV = m["p"].astype(float), m["t"], m["uv"]; skin, nh = int(m["skin"]), int(m["head"]); Z = S / 2048
# ---- corners and what belongs to them: place, light, lips (0 outer line .. 1 edge), lids, along, ear ----
n = np.zeros_like(P); f = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); [np.add.at(n, T[:, i], f) for i in range(3)]; n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
def pack(p, n, s, lip=-1., lid=-1., along=0., ear=0.): k = len(p); return np.c_[p, n, s, np.broadcast_to(lip, k), np.broadcast_to(lid, k), np.broadcast_to(along, k), np.broadcast_to(ear, k)]
V = [pack(P, n, m["shade"])]; V[0][skin:, 10] = 1; V[0][skin:skin + int(m["ear"]), 9] = m["er"]; U = [UV]; tris = [T]; at = len(P)
def grid(a, rows, cols, turn):
    r, c = np.meshgrid(np.arange(rows - 1), np.arange(cols if turn else cols - 1), indexing="ij"); i = a + r * cols + c; j = a + r * cols + (c + 1) % cols; return np.concatenate([np.stack([i, i + cols, j + cols], -1).reshape(-1, 3), np.stack([i, j + cols, j], -1).reshape(-1, 3)])
N = 28; top = np.arange(N + 1); low = np.r_[0, 56 - np.arange(1, N), N]; mid = (UV[top] + UV[low]) / 2; LIP = A([0, .17, .36, .57, .82, .90, .95, 1.])
for ring, s in ((top, 1), (low, -1)): V.append(np.concatenate([pack(P[ring], n[ring], np.ones(N + 1), t, -1, np.linspace(-1, 1, N + 1) * 1.) for t in LIP])); U.append(np.concatenate([UV[ring] + (mid - UV[ring]) * t for t in LIP])); tris.append(grid(at, len(LIP), N + 1, False)); at += len(U[-1])
for e in (0, 1):
    ring = 56 + e * 32 + np.arange(32); c = UV[ring].mean(0); V.append(np.concatenate([pack(P[ring], n[ring], np.ones(32), -1, t, np.sin(np.arange(32) / 32 * 2 * np.pi)) for t in (0, .16, .32, .48, .64, .80, .95)])); U.append(np.concatenate([UV[ring] + (c - UV[ring]) * t for t in (0, .16, .32, .48, .64, .80, .95)])); tris.append(grid(at, 7, 32, True)); at += len(U[-1])
V, U = np.concatenate(V), np.concatenate(U)
# ---- every dot of the picture: which triangle, where in it ----
ch = np.zeros((S, S, V.shape[1]), np.float32); full = np.zeros((S, S), bool); order = np.concatenate([T[(T >= nh).all(1) & (T < skin).all(1)], T[(T < nh).any(1) | (T >= skin).all(1)]] + tris[1:]); X = U * S - .5
for t in order:
    a, b, c = X[t]; lo = np.floor(np.minimum(np.minimum(a, b), c)).astype(int); hi = np.ceil(np.maximum(np.maximum(a, b), c)).astype(int) + 1; lo = np.maximum(lo, 0); hi = np.minimum(hi, S); d = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    if abs(d) < 1e-9 or (hi <= lo).any(): continue
    y, x = np.mgrid[lo[1]:hi[1], lo[0]:hi[0]]; v = ((x - a[0]) * (c[1] - a[1]) - (y - a[1]) * (c[0] - a[0])) / d; w = ((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0])) / d; ok = (v >= -1e-4) & (w >= -1e-4) & (v + w <= 1 + 1e-4)
    if ok.any(): yy, xx = y[ok], x[ok]; ch[yy, xx] = V[t[0]] + v[ok][:, None] * (V[t[1]] - V[t[0]]) + w[ok][:, None] * (V[t[2]] - V[t[0]]); full[yy, xx] = True
near = nd.distance_transform_edt(~full, return_distances=False, return_indices=True); ch = ch[near[0], near[1]]; del near  # beyond the edge the nearest color goes on
p = ch[..., :3]; nr = ch[..., 3:6]; shade = ch[..., 6]; lip = ch[..., 7]; lid = ch[..., 8]; along = ch[..., 9]; ear = ch[..., 10]; x, y, z = p[..., 0], p[..., 1], p[..., 2]; ax = np.abs(x); inlip = np.clip(lip, 0, 1) * (lip >= 0); isl = lip >= 0; isd = lid >= 0
g = [nd.gaussian_filter1d(np.gradient(p, axis=i), 2, axis=1 - i) for i in (1, 0)]; texel = np.clip((np.linalg.norm(g[0], axis=-1) + np.linalg.norm(g[1], axis=-1)) / 2, .0004 / Z, .02 / Z); texel = nd.gaussian_filter(texel, 6 * Z); texel[isl | isd] = np.median(texel[isl | isd])  # how large one dot is on the head
def noise(size, seed, q=None): r = np.random.default_rng(seed).normal(size=(32,) * 3); q = (p if q is None else q) / size + 1000; return nd.map_coordinates(nd.spline_filter(r, mode="grid-wrap"), np.moveaxis(q, -1, 0), order=2, mode="grid-wrap", prefilter=False).astype(np.float32)
def grain(s, seed, sy=None): r = nd.gaussian_filter(np.random.default_rng(seed).normal(size=(S, S)).astype(np.float32), (sy or s, s), mode="wrap"); return r / r.std()
def strokes(lines, w, soft=.6):  # thin hairs in the picture: points of uv, 0..1 how dark
    k = 2; im = Image.new("L", (S * k, S * k)); d = ImageDraw.Draw(im); [d.line([tuple(q * S * k) for q in l], fill=int(255 * v), width=max(1, int(round(w * k * Z)))) for l, v in lines]; return nd.gaussian_filter(np.asarray(im.resize((S, S), Image.BOX), np.float32) / 255, soft)
from scipy.spatial import cKDTree
front = np.flatnonzero((P[:skin, 2] > -.35) & (n[:skin, 2] > .05) & (np.arange(skin) < nh)); tree = cKDTree(P[front][:, :2])
def place(q):  # x, y on the face from the front -> its place in the picture
    d, i = tree.query(q, 5); w = 1 / np.maximum(d, 1e-5) ** 2; w /= w.sum(-1, keepdims=True); i = front[i]; a = np.stack([P[i][..., 0], P[i][..., 1], np.ones(i.shape)], -1); W = w[..., None] * a; M = np.einsum("...ki,...kj->...ij", W, a) + 1e-9 * np.eye(3); B = np.einsum("...ki,...kj->...ij", W, UV[i]); s = np.linalg.solve(M, B); return s[..., 0, :] * q[..., :1] + s[..., 1, :] * q[..., 1:2] + s[..., 2, :]
def save(name, col, gloss, h):
    a = [np.gradient(h, axis=i) / texel for i in (1, 0)]; q = np.stack([-a[0], -a[1], np.ones((S, S))], -1); q /= np.linalg.norm(q, axis=-1, keepdims=True); out = os.path.join(here, "..", "skins"); os.makedirs(out, exist_ok=True)
    Image.fromarray(np.uint8(np.clip(np.dstack([col, gloss * 255]), 0, 255) + .5)).save(os.path.join(out, name + "_color.png")); Image.fromarray(np.uint8(np.clip(np.dstack([q[..., 0], q[..., 1], 0 * h + 1]) * .5 + .5, 0, 1) * 255 + .5)).save(os.path.join(out, name + "_bump.png")); print(name, "painted")
def over(c, k, w): return c + (A(k, float) - c) * np.clip(w, 0, 1)[..., None]
# the lines of light as a picture: how far away the next one is, in units of the head
im = Image.new("L", (S, S)); d = ImageDraw.Draw(im); k = 0; lv = (UV[m["linev"]] * np.c_[m["lineb"], 0 * m["lineb"][:, :1]][:, :3, None]).sum(1) if m["lineb"].shape[1] == 2 else (UV[m["linev"]] * m["lineb"][..., None]).sum(1); ends = []
for many, kind in zip(m["lines"], m["kinds"]):
    l = lv[k:k + many]; k += many
    if many > 1 and np.abs(np.diff(l, axis=0)).max() < .06: d.line([tuple(q * S) for q in l], fill=255, width=2); ends.append(l)
seam = nd.distance_transform_edt(np.asarray(im) < 128).astype(np.float32) * texel

def panels():  # the fields between the lines, each with its own number
    lab, k = nd.label(seam > .010); big = np.bincount(lab.ravel()); return lab, k, big

def metal():
    lab, k, big = panels(); r = np.random.default_rng(31); tone = r.uniform(.84, 1.12, k + 1); turn = r.uniform(0, np.pi, k + 1); tone[0] = 1; warm = r.uniform(-1, 1, k + 1); T_ = nd.grey_dilation(tone[lab] * (lab > 0), 5); brush = np.zeros((S, S), np.float32)
    for i in range(4): a = grain(.9 * Z, 40 + i, 26 * Z); a = a if i % 2 else a.T; a = nd.rotate(np.tile(a, (2, 2)), 45 * (i // 2), reshape=False, order=1)[S // 2:S // 2 + S, S // 2:S // 2 + S] if i > 1 else a; sel = (np.int32(turn / np.pi * 4)[lab]) == i; brush[sel] = a[sel]
    c = np.zeros((S, S, 3), np.float32) + A((150, 156, 160.)); c *= np.where(lab > 0, tone[lab], .9)[..., None] * (1 + .055 * brush + .05 * noise(.10, 50))[..., None]; c[..., 0] += 5 * warm[lab]; c[..., 2] -= 5 * warm[lab]
    groove = smooth(.0105, .0055, seam); edge = np.exp(-((seam - .0145) / .0035) ** 2); c = over(c, (214, 220, 222), .55 * edge * smooth(-.5, .9, noise(.05, 51))); c = over(c, (12, 16, 15), .95 * groove)
    second = noise(.30, 52); cut = np.abs(np.mod(np.abs(np.arctan2(x, z + .42)) * 26 / np.pi * .5 + .25, 1) - .5) * 2; h = -.010 * groove - .004 * smooth(.020, .010, seam)
    neck = smooth(-1.0, -1.10, y) * smooth(.2, -.05, z); rib = .5 + .5 * np.cos((y + .05 * z) * 2 * np.pi / .062); c = over(c, A((40, 44, 46)), neck * .8); c *= (1 - neck * .6 * smooth(.6, .1, rib))[..., None]; h = h * (1 - neck) + neck * .012 * rib ** .6
    grime = smooth(.95, .45, shade) * .5 + .35 * smooth(.055, .012, seam) * smooth(-.3, 1, noise(.07, 53)); c = over(c, (44, 40, 34), grime * .55); scratch = strokes([((lambda a, t, l: np.stack([a, a + l * A([np.cos(t), np.sin(t)])]))(r.uniform(.05, .95, 2), r.uniform(0, 6.28), r.uniform(.008, .05)), r.uniform(.2, .8)) for _ in range(420)], .8, .4); c = over(c, (225, 230, 232), .4 * scratch); h -= .0006 * scratch
    dots = [];  # screws beside the seams
    for l in ends:
        a = np.r_[0, np.cumsum(np.linalg.norm(np.diff(l, axis=0), axis=1))]
        for t in np.arange(.035, a[-1] - .01, .062): q = A([np.interp(t, a, l[:, i]) for i in (0, 1)]); e = A([np.interp(t + .004, a, l[:, i]) for i in (0, 1)]) - q; e = A([-e[1], e[0]]) / max(np.hypot(*e), 1e-9); s = 1 if len(dots) % 2 else -1; dots.append(q + s * e * .0165)
    yy, xx = np.mgrid[0:S, 0:S]
    for q in dots:
        cx, cy = q * S; R = int(16 * Z); i, j = int(cy), int(cx)
        if i < R or j < R or i >= S - R or j >= S - R or seam[i, j] < .017 or isl[i, j] or isd[i, j] or neck[i, j] > .1: continue
        w = np.s_[i - R:i + R, j - R:j + R]; u = np.hypot(yy[w] - cy, xx[w] - cx) * texel[i, j]; ro = .0085; head = np.sqrt(np.clip(1 - (u / ro) ** 2, 0, 1)); h[w] += .0045 * head - .003 * np.exp(-((u - ro * 1.2) / .0016) ** 2); c[w] = over(c[w], (190, 196, 198), .7 * (u < ro)); c[w] = over(c[w], (20, 20, 20), .8 * np.exp(-((u - ro * 1.2) / .0015) ** 2)); slot = np.abs((yy[w] - cy) * .8 + (xx[w] - cx) * .6) * texel[i, j]; c[w] = over(c[w], (24, 24, 24), .8 * ((slot < .0014) & (u < ro * .75)))
    seg = np.abs(np.mod(along * 7 + .5, 1) - .5) * 2; c = over(c, (74, 80, 84), .85 * isl); c = over(c, (12, 14, 14), .8 * isl * smooth(.16, .05, seg)); h += isl * (.004 * smooth(.02, .2, seg) + .004 * smooth(0, .12, lip)); ringd = np.abs(np.mod(lid * 5, 1) - .5) * 2; c = over(c, (96, 102, 106), .7 * isd); c = over(c, (14, 16, 16), .75 * isd * smooth(.22, .05, ringd)); h += isd * .006 * smooth(.05, .5, ringd); h += .00035 * brush * (1 - neck) * ~isl * ~isd
    gl = .66 + .07 * brush * (1 - neck) - .35 * groove - .30 * grime + .12 * edge - .25 * neck; gl[isl | isd] = .55; save("metal", c, np.clip(gl, .08, .95), h)

def glass():
    c = np.zeros((S, S, 3), np.float32) + A((6, 46, 22.)); c *= (1 + .22 * noise(.22, 61) + .10 * noise(.07, 62))[..., None]; deep = noise(.13, 63) + .5 * noise(.055, 64); c = over(c, (14, 92, 46), .45 * smooth(.2, 1.6, deep)); c = over(c, (2, 20, 10), .5 * smooth(-.2, -1.6, deep))
    r = np.random.default_rng(65); L = []; step = 1 / 96  # fine tracks deep in the glass
    for _ in range(520):
        q = np.round(r.uniform(.04, .96, 2) / step) * step; way = [q]; a = r.integers(8)
        for _ in range(r.integers(2, 6)): q = q + step * r.integers(1, 5) * A([(1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1), (0, -1), (1, -1)][a % 8]); way.append(q); a += r.choice((-1, 1))
        L.append((A(way), r.uniform(.3, 1)))
    t = strokes(L, 1.6); ends_ = strokes([(A([l[-1] - .0012, l[-1] + .0012]), v) for l, v in L], 6, 1.0); t = np.maximum(t, ends_); t *= ~isl * ~isd * (1 - ear); c = over(c, (40, 190, 96), .42 * t); c = over(c, (10, 96, 44), .5 * isl); c = over(c, (4, 34, 16), .5 * isd)
    h = .0022 * noise(.16, 66) + .0008 * noise(.06, 67) - .0035 * smooth(.008, .002, seam) + .0022 * isl * smooth(0, .2, lip); save("glass", c, np.clip(.86 + .05 * noise(.1, 68) - .25 * t, .2, .97), h)
for k in names: globals()[k]()
