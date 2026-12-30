# Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
"""The shape of the 3D head, from formulas alone: a made-up face with the measures of the flat green one (face.h).
x to the right, y up, z towards you; chin at y = -1.03, crown at 1.16. shape(p) is about the distance to the skin, below 0 inside.
   python head_shape.py out.png        looks at it from the front, half side and side, without a graphics card"""
import sys, numpy as np
A = lambda *v: np.array(v, np.float32)
def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def bump(v, w): return np.exp(-(v / w) ** 2)
def melt(a, b, k): h = np.maximum(k - np.abs(a - b), 0) / k; return np.minimum(a, b) - h * h * k * .25  # both together, soft in the corner
def carve(a, b, k): return -melt(-a, b, k)  # takes b out of a
def rod(p, a, b, ra, rb): e = b - a; t = np.clip(((p - a) @ e) / (e @ e), 0, 1); return np.linalg.norm(p - a - t[..., None] * e, axis=-1) - (ra + (rb - ra) * t)
def egg(p, c, r): q = (p - c) / r; l = np.linalg.norm(q, axis=-1); return l * (l - 1) / np.maximum(np.linalg.norm(q / r, axis=-1), 1e-6)
BALL, BALL_R = A(.296, .205, .083), .185  # the eyeball
def throat(q):  # the neck alone, q with x positive
    neck = rod(q, A(0, -.50, -.50), A(0, -1.75, -.60), .37, .39); neck = melt(neck, rod(q, A(.42, -.40, -.60), A(.09, -1.42, -.19), .075, .08), .18); neck = melt(neck, egg(q, A(0, -1.20, -.185), A(.07, .10, .065)), .1); return neck
def shape(p):
    p = np.asarray(p, np.float32); q = p.copy(); q[..., 0] = np.abs(q[..., 0]); x, y, z = q[..., 0], q[..., 1], q[..., 2]
    k = egg(q, A(0, .40, -.53), A(.70, .76, .85)); k = melt(k, egg(q, A(0, .50, -.20), A(.60, .58, .53)), .25)  # skull, forehead
    k = melt(k, egg(q, A(0, -.12, -.20), A(.59, .74, .555)), .25); k = melt(k, egg(q, A(0, -.24, -.42), A(.59, .58, .52)), .25)  # face, side of the jaw
    k = melt(k, rod(q, A(.425, -.44, -.40), A(.125, -.855, .15), .135, .120), .22); k = melt(k, egg(q, A(0, -.875, .205), A(.175, .145, .195)), .17); k = melt(k, rod(q, A(.47, -.05, -.45), A(.425, -.44, -.40), .13, .135), .2)  # jaw, chin
    k = melt(k, egg(q, A(0, -.49, .165), A(.36, .31, .285)), .2)  # what lies over the teeth
    k = melt(k, egg(q, A(.40, -.10, .055), A(.22, .15, .20)), .2); k = melt(k, rod(q, A(.48, -.03, -.02), A(.59, .03, -.36), .06, .05), .22)  # cheek bones
    k = melt(k, egg(q, A(.315, -.33, .045), A(.225, .32, .245)), .25); k = k + .030 * np.exp(-((y + .36 - .5 * (x - .5)) / .16) ** 2) * bump(z + .02, .24) * smooth(.36, .50, x)  # cheeks, the hollow below the bones
    k = k + .030 * bump(y - .42, .24) * bump(z + .10, .22) * smooth(.40, .58, x)  # temples
    k = melt(k, rod(q, A(.10, .385, .245), A(.44, .405, .07), .080, .075), .14); k = carve(k, egg(q, A(.290, .185, .375), A(.180, .110, .140)), .13)  # brows, eye sockets
    k = melt(k, np.linalg.norm(q - BALL, axis=-1) - BALL_R - .014, .07)  # closed lids
    k = melt(k, rod(q, A(0, .36, .225), A(0, .03, .395), .085, .092), .14); k = melt(k, rod(q, A(0, .05, .385), A(0, -.085, .500), .088, .098), .08)  # nose
    k = melt(k, egg(q, A(0, -.105, .520), A(.095, .082, .098)), .07); k = melt(k, egg(q, A(.092, -.145, .420), A(.066, .070, .105)), .07); k = melt(k, rod(q, A(0, -.160, .530), A(0, -.225, .420), .036, .045), .05); k = carve(k, egg(q, A(.054, -.222, .470), A(.030, .032, .052)), .025)
    k = carve(k, egg(q, A(.175, .02, .42), A(.06, .16, .10)), .14)  # beside the nose
    k = k + .010 * bump(x, .032) * smooth(-.41, -.37, y) * smooth(-.24, -.28, y) * smooth(.3, .4, z)  # groove above the lip
    k = k + .020 * bump(y + .685 - .25 * x * x, .055) * smooth(.26, .08, x) * smooth(.2, .3, z)  # hollow below the lips
    fold = rod(q, A(.150, -.165, .40), A(.330, -.46, .29), 0, 0); k = k + .007 * np.exp(-(fold / .045) ** 2) * smooth(-.48, -.36, y)  # from the nose to the corner of the mouth
    return melt(k, throat(q), .24)
def slope(p, e=.004): d = np.eye(3, dtype=np.float32) * e; n = np.stack([shape(p + v) - shape(p - v) for v in d], -1); return n / np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-9)
def march(o, d, far=5., steps=90):  # along rays to the skin
    t = np.zeros(o.shape[:-1], np.float32); hit = np.zeros(t.shape, bool)
    for _ in range(steps):
        on = ~hit & (t < far)
        if not on.any(): break
        s = shape(o[on] + d[on] * t[on][:, None]); t[on] += s * .8; hit[on] = np.abs(s) < .0008
    return t, hit
def look(yaw, W=330, H=400):
    c, s = np.cos(yaw), np.sin(yaw); X, Y = np.meshgrid((np.arange(W) - W / 2 + .5) / H * 2.75, .02 - (np.arange(H) - H / 2 + .5) / H * 2.75); turn = lambda x, y, z: np.stack([x * c - z * s, y, x * s + z * c], -1).astype(np.float32)
    o = turn(X, Y, np.full(X.shape, 2.)) + A(0, 0, -.45) - turn(0., 0., -.45 * c) * 0; d = np.broadcast_to(turn(0 * X, 0 * X, 0 * X - 1), o.shape); shift = turn(0., 0., 0.); t, hit = march(o, d); p = (o + d * t[..., None])[hit]; n = slope(p); to = lambda v: turn(*(np.array(v) / np.linalg.norm(v)))
    l = np.clip(n @ to((-.5, .75, .75)), 0, 1); r = np.clip(1 - n @ to((0, 0, 1)), 0, 1); f = np.clip(n @ to((.7, .1, .5)), 0, 1); ao = np.ones(len(p)); 
    for h in (.03, .08, .16): ao -= np.clip(h - shape(p + n * h), 0, h) / h * .30
    v = np.zeros(X.shape); v[hit] = (.10 + .62 * l + .14 * f) * np.clip(ao, .2, 1) + .25 * r ** 3; return v
if __name__ == "__main__":
    from PIL import Image
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(4) as pool: v = np.concatenate(list(pool.map(look, (0, .6, 1.1, 1.5708))), 1)
    v = np.clip(v, 0, 1) ** (1 / 1.6); Image.fromarray((v[..., None] * np.array((190, 255, 210))).astype(np.uint8)).save(sys.argv[1])
