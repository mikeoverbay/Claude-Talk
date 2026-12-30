# Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
"""Makes ../head_mesh.h from head_shape.py: the skin with a ring of points around the mouth and each eye, the ears, and the lines of light that lie on the skin.
Everything that moves (lips, lids, eyeballs, teeth, tongue) is made by solid.h itself; it needs the rings exactly as they are here.   python make_head.py"""
import os, sys, numpy as np
from scipy.spatial import Delaunay, cKDTree
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from head_shape import *
C = A(0, -.04, -.12); MOUTH_N, EYE_N = 56, 32; NECK = -1.10; g = np.random.default_rng(3)
def unit(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
def chart(p): d = unit(p - C); a = np.arccos(np.clip(d[..., 2], -1, 1)); r = np.maximum(np.hypot(d[..., 0], d[..., 1]), 1e-9); return np.stack([d[..., 0] / r * a, d[..., 1] / r * a], -1)  # the head laid flat, seen from the front
def out(q):  # from the flat map to the skin
    a = np.linalg.norm(q, axis=-1); r = np.maximum(a, 1e-9); d = np.stack([q[..., 0] / r * np.sin(a), q[..., 1] / r * np.sin(a), np.cos(a)], -1).astype(np.float32); t = np.full(a.shape, 1.7, np.float32); hit = np.zeros(a.shape, bool)
    for _ in range(160):  # from outside inwards, so that nothing behind a nostril is lost
        on = ~hit & (t > .1)
        if not on.any(): break
        s = shape(C + d[on] * t[on][:, None]); t[on] -= np.maximum(s * .6, .0005); hit[on] = s < .0007
    return C + d * t[..., None], hit
def front(x, y): p = np.stack([x, y, np.full(np.shape(x), 1.2)], -1).astype(np.float32); t, hit = march(p, np.broadcast_to(A(0, 0, -1), p.shape), 2.4); p[..., 2] -= t; return p, hit
# ---- the rings, the same numbers as in solid.h ----
def mouth_ring():  # the outer line of the resting lips: from the left corner over the top to the right one, and back below
    n = MOUTH_N // 2; u = -1 + 2 * np.arange(n + 1) / n; a = np.abs(u); W, T, L = .235, .060 * (1 - .072), .078 * (1 - .072); y = -.50 + .012 * a * a; bow = np.maximum(1 - a ** 1.7, 0) ** .9 * (1 - .30 * np.exp(-u * u / .018)); top = y + T * bow; low = y - L * np.maximum(1 - a * a, 0) ** .7
    return np.r_[u * W, (u * W)[-2:0:-1]], np.r_[top, low[-2:0:-1]]
def eye_ring(s): f = np.arange(EYE_N) / EYE_N * 2 * np.pi; return s * (.303 + .196 * np.cos(f)), .205 + .012 * np.cos(f) + np.where(np.sin(f) > 0, .142, .112) * np.sin(f)
holes = [mouth_ring(), eye_ring(1), eye_ring(-1)]; rings = [front(*h)[0] for h in holes]; ring_q = [chart(r) for r in rings]
def inside(poly, q): x, y = q[..., 0], q[..., 1]; a, b = poly, np.roll(poly, -1, 0); c = np.zeros(x.shape, bool); [np.logical_xor(c, ((p[1] > y) != (r[1] > y)) & (x < (r[0] - p[0]) * (y - p[1]) / (r[1] - p[1] + 1e-12) + p[0]), out=c) for p, r in zip(a, b)]; return c
# ---- points, close together where the face has detail ----
def gap(p): x, y, z = np.abs(p[..., 0]), p[..., 1], p[..., 2]; d = np.minimum(np.linalg.norm(p - A(0, -.5, .45), axis=-1), np.linalg.norm(np.stack([x, y, z], -1) - A(.3, .2, .25), axis=-1)); nose = np.linalg.norm(p - A(0, -.12, .5), axis=-1); h = .026 + .030 * smooth(.2, .7, d) + .05 * smooth(.0, -.8, z); return np.minimum(h, .0165 + .055 * smooth(.08, .5, nose))
n = 760; ax = (np.arange(n) + .5) / n * 2.96 * 2 - 2.96; X, Y = np.meshgrid(ax[ax > 0], ax); q = np.stack([X, Y], -1).reshape(-1, 2); q = q[np.linalg.norm(q, axis=1) < 2.96]; p, ok = out(q); ok &= p[:, 1] > NECK - .04; p = p[ok]
seam = np.stack([np.zeros(6000), np.linspace(-2.2, 2.96, 6000)], -1); sp, ok = out(seam); sp = sp[ok & (sp[:, 1] > NECK - .04)]; ringq = np.concatenate(ring_q); ringp = np.concatenate(rings)
def free(p): q = chart(p); o = np.ones(len(p), bool); [np.logical_and(o, ~inside(r, q), out=o) for r in ring_q]; return o & (cKDTree(ringp).query(p)[0] > .62 * gap(p))
sp = sp[free(sp)]; p = p[free(p)]; keep = [sp[0]]
for v in sp[1:]:
    if np.linalg.norm(v - keep[-1]) > gap(v): keep.append(v)
mid = np.array(keep); p = p[g.permutation(len(p))]; h = gap(p); ok = (p[:, 0] > .45 * h) & (cKDTree(mid).query(p)[0] > .85 * h); p, h = p[ok], h[ok]; tree = cKDTree(p); dead = np.zeros(len(p), bool); pick = []
for i in np.argsort(h + .000 * g.random(len(h)), kind="stable"):
    if not dead[i]: pick.append(i); dead[tree.query_ball_point(p[i], h[i])] = True
side = p[pick]
for _ in range(12):  # even them out
    allp = np.concatenate([ringp, mid, side, side * A(-1, 1, 1)]); d, j = cKDTree(allp).query(side, 7); h = gap(side)[:, None]; w = np.clip(1.25 * h - d[:, 1:], 0, None); push = (side[:, None] - allp[j[:, 1:]]) / np.maximum(d[:, 1:, None], 1e-6) * w[..., None]; side = side + .35 * push.sum(1); side, _ = out(chart(side))
points = np.concatenate([ringp, mid, side, side * A(-1, 1, 1)]); q = chart(points); tri = Delaunay(q); t = tri.simplices; c = q[t].mean(1); good = np.ones(len(t), bool)
for r in ring_q: good &= ~inside(r, c)
e = np.stack([np.linalg.norm(points[t[:, i]] - points[t[:, (i + 1) % 3]], axis=1) for i in range(3)]).max(0); good &= (e < 4.5 * gap(points)[t].max(1)) | (points[t].mean(1)[:, 1] > -.80); t = t[good]; u_, v_ = q[t[:, 1]] - q[t[:, 0]], q[t[:, 2]] - q[t[:, 0]]; f = u_[:, 0] * v_[:, 1] - u_[:, 1] * v_[:, 0]; t[f < 0] = t[f < 0][:, ::-1]
nh = len(points); rows, cols = 15, 44; na = np.arange(cols) / cols * 2 * np.pi; ny = np.linspace(-.80, -1.60, rows); no = np.stack(np.broadcast_arrays(0., ny[:, None], np.full((rows, 1), -.55)), -1); nd = np.stack([np.sin(na), 0 * na, np.cos(na)], -1).astype(np.float32); start = (no + nd * 1.6).reshape(-1, 3).astype(np.float32)  # the neck: a tube of its own, under the head
way = np.broadcast_to(-nd, (rows, cols, 3)).reshape(-1, 3); nt = np.zeros(len(start), np.float32)
for _ in range(120): v = start + way * nt[:, None]; nt += np.maximum(throat(np.stack([np.abs(v[:, 0]), v[:, 1], v[:, 2]], -1)) + .004, 0) * .7
tube = start - np.broadcast_to(nd, (rows, cols, 3)).reshape(-1, 3) * nt[:, None]; points = np.concatenate([points, tube]); r0 = np.arange((rows - 1) * cols) + nh; nx = r0 // 1 + 1 - np.where((r0 - nh) % cols == cols - 1, cols, 0); t = np.concatenate([t, np.stack([r0, r0 + cols, nx + cols], 1), np.stack([r0, nx + cols, nx], 1)])
# ---- shade: how much light reaches a corner; dark nostrils ----
nor = slope(points); shade = np.ones(len(points))
for d, k in ((.02, .22), (.05, .26), (.11, .26), (.2, .2)): shade -= np.clip(d - shape(points + nor * d), 0, d) / d * k
shade = np.clip(shade, .12, 1); ed_ = np.unique(np.sort(np.concatenate([t[:, [0, 1]], t[:, [1, 2]], t[:, [2, 0]]]), 1), axis=0); cnt = np.bincount(ed_.ravel(), minlength=len(points))
for _ in range(6): s_ = np.bincount(ed_[:, 0], shade[ed_[:, 1]], len(points)) + np.bincount(ed_[:, 1], shade[ed_[:, 0]], len(points)); shade = .4 * shade + .6 * s_ / np.maximum(cnt, 1)
mir = np.abs(points[:, 0]); nos = np.linalg.norm((np.stack([mir, points[:, 1], points[:, 2]], -1) - A(.054, -.222, .455)) / A(.036, .030, .055), axis=1); shade *= 1 - .75 * smooth(1.45, .5, nos); shade = np.maximum(shade, .72 * bump(points[:, 0], .034) * smooth(-.40, -.33, points[:, 1]) * smooth(-.19, -.24, points[:, 1]) * (points[:, 2] > .3))
# ---- the net of thin lines: around the head and up and down, drawn together around eyes and mouth ----
d = points - A(0, .10, -.42); G = np.stack([np.arctan2(d[:, 0], d[:, 2]), np.arctan2(d[:, 1], np.hypot(d[:, 0], d[:, 2]))], -1)
def spot(x, y, z): v = A(x, y, z) - A(0, .10, -.42); return np.array([np.arctan2(v[0], v[2]), np.arctan2(v[1], np.hypot(v[0], v[2]))])
for c, r in ((spot(0, -.50, .45), (.285, .085)), (spot(.303, .215, .25), (.27, .165)), (spot(-.303, .215, .25), (.27, .165))): v = (G - c) / r; k = np.linalg.norm(v, axis=1); G = c + (G - c) * (1 - .72 * np.exp(-np.maximum(k - 1, 0) * 1.15))[:, None]
G = G / np.array([np.pi / 26, np.pi / 26]) + (.5, 0)
# ---- lines of light on the skin, those of the flat face ----
LINES = [  # brightness, width, kind (1: brighter with the voice), both sides, points
    (.60, .75, 0, 1, [(0,.80,.20),(.20,.82,.17),(.43,.71,.05),(.57,.50,-.04),(.60,.30,-.05),(.655,.14,-.2)]), (.45, .6, 0, 1, [(.26,1.09,-.2),(.20,.82,.17)]), (.45, .6, 0, 1, [(.50,.92,-.25),(.43,.71,.05)]), (.45, .6, 0, 1, [(.665,.66,-.35),(.57,.50,-.04)]),
    (.5, .6, 0, 0, [(0,.80,.20),(0,.70,.26)]), (.8, .9, 1, 1, [(0,.70,.26),(.055,.64,.28),(.055,.57,.30),(0,.51,.32)]), (.5, .55, 1, 1, [(.055,.605,.29),(.17,.605,.27),(.23,.66,.22),(.36,.66,.12)]),
    (.75, .9, 0, 1, [(.080,.33,.33),(.060,.12,.42),(.078,-.06,.50),(.140,-.145,.42),(.085,-.205,.45),(0,-.225,.50)]), (.5, .55, 0, 1, [(.078,-.06,.50),(0,-.10,.6)]), (.45, .55, 0, 0, [(0,-.10,.6),(0,-.215,.50)]),
    (.55, .65, 0, 1, [(.060,.12,.42),(.17,.0,.30),(.34,-.05,.25),(.52,.02,.10),(.60,.30,-.05)]), (.5, .65, 0, 1, [(.60,-.09,-.24),(.55,-.13,-.06),(.47,-.19,.10),(.34,-.05,.25)]), (.45, .6, 0, 1, [(.47,-.19,.10),(.40,-.47,.15),(.44,-.74,-.0)]), (.42, .6, 0, 1, [(.140,-.145,.42),(.27,-.29,.32),(.40,-.47,.15)]),
    (.55, .7, 0, 1, [(.20,-.97,.12),(.14,-.83,.33),(0,-.80,.40)]), (.35, .55, 0, 1, [(.14,-.83,.33),(.40,-.47,.15)]), (.75, .8, 0, 1, [(.62,-.24,-.40),(.575,-.46,-.34),(.44,-.74,-.02),(.20,-.97,.12),(0,-1.01,.2)]),
    (.5, .55, 1, 1, [(.36,.66,.12),(.50,.66,-.0),(.635,.56,-.25),(.69,.56,-.55),(.66,.62,-.85)]), (.35, .55, 0, 1, [(.665,.66,-.35),(.64,.72,-.75),(.45,.95,-.85),(.26,1.09,-.2)]), (.3, .55, 0, 1, [(.60,.30,-.05),(.69,.36,-.45),(.70,.30,-.80)])]
DOTS = [(1.0, 1.3, 1, (.36,.66,.12)), (.8, 1.2, 1, (.66,.62,-.85)), (.7, 1.0, 0, (.70,.30,-.80))]
def onto(p):  # to the skin: straight back where the face looks forward, else the shortest way
    f, hit = front(p[:, 0], p[:, 1]); ok = hit & (slope(f)[:, 2] > .45) & (np.abs(p[:, 2] - f[:, 2]) < .3); r = p.astype(np.float32).copy()
    for _ in range(25): r = r - slope(r) * shape(r)[:, None] * .7
    w = (smooth(.45, .62, slope(f)[:, 2]) * ok)[:, None]; r = r * (1 - w) + np.where(hit[:, None], f, r) * w
    for _ in range(8): r = r - slope(r) * shape(r)[:, None] * .7
    return r
strips = []; keyed = np.full(len(tri.simplices), -1); keyed[good] = np.arange(good.sum()); T = tri.transform
def bind(p):
    q = chart(p); s = tri.find_simplex(q); b = np.einsum("nij,nj->ni", T[s, :2], q - T[s, 2]); b = np.c_[b, 1 - b.sum(1)]; v = tri.simplices[s]; bad = keyed[s] < 0
    if bad.any(): near = cKDTree(points).query(p[bad])[1]; v[bad] = near[:, None]; b[bad] = (1, 0, 0)
    return v, np.clip(b, 0, 1) / np.clip(b, 0, 1).sum(1, keepdims=True)
for b, w, kind, both, pts in LINES:
    P = np.array(pts, float); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]; k = np.unique(np.r_[np.arange(0, s[-1], .032), s]); k = k[np.r_[True, np.diff(k) > .008]]; line = onto(np.stack([np.interp(k, s, P[:, i]) for i in range(3)], -1))
    for m in ((1, -1) if both else (1,)): strips.append((b, w, kind, *bind(line * A(m, 1, 1))))
for b, w, kind, at in DOTS:
    for m in (1, -1): strips.append((b, w, kind + 2, *bind(onto(np.array([at])) * A(m, 1, 1))))
# ---- ears ----
RINGS = [(0, -.040), (.13, -.043), (.26, -.040), (.38, -.026), (.47, -.004), (.56, .016), (.66, .008), (.75, .004), (.83, .022), (.90, .036), (.96, .030), (1.0, .006), (.96, -.022), (.74, -.034), (.40, -.030)]; N = 30; ear = []; earshade = []
base, U, V = A(.622, .03, -.345), unit(A(.60, 0, -.80)), unit(A(.05, .985, -.16)); W = unit(np.cross(U, V)); W = W if W[0] > 0 else -W
for r, up in RINGS:
    f = np.arange(N) / N * 2 * np.pi; c, s = np.cos(f), np.sin(f); u = .118 + r * (.150 + .028 * s) * c - .01 * r * s; v = r * (.262 * s) + .012 * r * c; low = smooth(-.55, -.9, s); fr = smooth(-.3, -.8, c)
    k = up * (1 - .8 * low * (r > .5)) * (1 - .55 * fr * (r > .5) * (up > 0)) + .030 * np.exp(-((r - .55) / .16) ** 2) * bump(c + 1, .35) * (up > -.02) + .012 * r * c; ear.append(base + u[:, None] * U + v[:, None] * V + k[:, None] * W); earshade.append(np.clip(.35 + 9 * (k + .02) + .25 * r, .25, 1) if up > -.02 or r < .3 else np.full(N, .45 if r < .3 else .6))
ear = np.concatenate(ear); earshade = np.concatenate(earshade); grid = np.arange(len(ear)).reshape(-1, N); a, b = grid[:-1], grid[1:]; qd = np.stack([a, b, np.roll(b, -1, 1), np.roll(a, -1, 1)], -1).reshape(-1, 4); et = np.concatenate([qd[:, [0, 1, 2]], qd[:, [0, 2, 3]]])
fn = np.cross(ear[et[:, 1]] - ear[et[:, 0]], ear[et[:, 2]] - ear[et[:, 0]]); et = et if (fn[: N * 2] @ W).sum() > 0 else et[:, ::-1]
base_n = len(points); allp = np.concatenate([points, ear, ear * A(-1, 1, 1)]); allt = np.concatenate([t, et + base_n, et[:, ::-1] + base_n + len(ear)]); alls = np.concatenate([shade, earshade, earshade]); allg = np.concatenate([G, np.full((2 * len(ear), 2), .5)])
for m in (0, 1):
    for r, b, w, fs in ((9, .85, 1.0, range(-9, 20)), (5, .5, .6, range(-6, 10))): v = np.array([base_n + m * len(ear) + r * N + f % N for f in fs]); strips.append((b, w, 0, np.stack([v] * 3, -1), np.tile((1., 0, 0), (len(v), 1))))
# ---- the head laid flat for the painted skins: the face gets most of the room, the ears a corner, the neck the hole below the chin ----
def flat_uv(q): a = np.linalg.norm(q, axis=-1, keepdims=True); return .5 + .495 * q / np.maximum(a, 1e-9) * (1.5 * a / (a + 1.48))
uv = np.zeros((len(allp), 2)); uv[:base_n] = flat_uv(chart(points)); tq = uv[nh:base_n].reshape(rows, cols, 2); at = np.argmin(np.abs(ny + 1.10)); low = tq[at].copy(); mid_ = low.mean(0)
for i in range(at, rows): tq[i] = low + (mid_ - low) * .85 * (ny[at] - ny[i]) / (ny[at] - ny[-1])
uv[nh:base_n] = tq.reshape(-1, 2); er = np.concatenate([[r] * N for r in np.arange(len(RINGS)) / (len(RINGS) - 1)]); ef = np.tile(np.arange(N) / N * 2 * np.pi, len(RINGS)); euv = np.stack([.080 + .072 * er * np.cos(ef), .080 + .072 * er * np.sin(ef)], -1); uv[base_n:] = np.concatenate([euv, euv])
os.makedirs(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "build", "head"), exist_ok=True)
np.savez(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "build", "head", "mesh.npz"), p=allp, t=allt[: len(t) + len(et)], uv=uv, shade=alls, skin=base_n, head=nh, ear=len(ear), er=er, lines=np.array([len(s[3]) for s in strips]), kinds=np.array([s[2] for s in strips]), linev=np.concatenate([s[3] for s in strips]), lineb=np.concatenate([s[4] for s in strips]))
print(len(points), "points of skin,", len(allt), "triangles,", sum(len(s[3]) for s in strips), "points of lines")
def nums(v, per=30): v = [str(int(x)) for x in np.ravel(v)]; return ",\n".join(",".join(v[i:i + per]) for i in range(0, len(v), per))
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "head_mesh.h"), "w", newline="\r\n") as o:
    o.write(f"#pragma once\n// Made by tools/make_head.py, do not edit. The head: first the ring of the mouth, then the rings of the right and the left eye, the skin, the ears.\nconstexpr int HEAD_POINTS = {len(allp)}, HEAD_SKIN = {base_n}, HEAD_CORNERS = {allt.size}, RING_MOUTH = {MOUTH_N}, RING_EYE = {EYE_N}, HEAD_STRIPS = {len(strips)};\n")
    o.write("static const short headPoint[] = { // x, y, z in 1/10000, net across and up in 1/500, light in 1/1000, place in the painted skin in 1/30000\n" + nums(np.c_[np.round(allp * 10000), np.round(allg * 500), np.round(alls * 1000), np.round(uv * 30000)], 32) + "};\n"); o.write("static const unsigned short headCorner[] = {\n" + nums(allt) + "};\n")
    o.write("static const struct { float bright, width; int kind, from, many; } headStrip[] = { // kind 1: brighter with the voice, 2 and 3: a dot\n"); at = 0
    for b, w, k, v, _ in strips: o.write(f"{{{b}f,{w}f,{k},{at},{len(v)}}},"); at += len(v)
    o.write("};\nstatic const unsigned short headOn[] = { // the corner points a point of a line lies between, and its share of the first two in 1/10000\n" + nums(np.concatenate([np.c_[v, np.round(b[:, :2] * 10000)] for *_, v, b in strips])) + "};\n")
