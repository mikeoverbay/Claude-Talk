# Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
"""Teaches the mouth: from practice speech (make_speech.exe) to lips_net.h. Everything on this computer, a few minutes, no graphics card.
   python learn.py check 0 1   teaches with David and Zira, tests with Mark, 0 and 10 ms ahead (start several at the same time)
   python learn.py 0           teaches with all three, 0 ms ahead, and writes ../lips_net.h"""
import sys, os, re, subprocess
os.environ.setdefault("OPENBLAS_NUM_THREADS", "3")
import numpy as np
from scipy.signal import resample_poly, butter, sosfilt
sys.path.insert(0, os.path.dirname(__file__)); import marks
HERE = os.path.dirname(os.path.abspath(__file__)); B = os.path.join(HERE, "..", "build"); g = np.random.default_rng(4)
src = open(os.path.join(HERE, "..", "lips.h")).read(); NAMES = re.search(r"enum Shape \{ (.*?), SHAPES", src)[1].split(", "); S = len(NAMES)
VIS = [[NAMES.index(q) for q in p.split(",")] for p in re.findall(r"\{(\w+,\w+)\}", re.search(r"visemeShape.*?;", src)[0])]; assert len(VIS) == 22
TABLE = np.array([[float(q) for q in p.replace("f", "").split(",")] for p in re.findall(r"\*/ \{ (.*?) \}", src)]); assert TABLE.shape == (S, 7)
def labels(v, n):  # shape at every 10 ms
    y = np.zeros(n, int)
    for (a, k), (b, _) in zip(v, v[1:] + [(n / 100, 0)]):
        i, j = int(round(a * 100)), int(round(b * 100)); m = i + int((j - i) * .55); y[i:m], y[m:j] = VIS[k]
    return y
def variants(x, many):  # the same words from a bigger or smaller head, faster, duller, through a poor line, with some noise
    yield x, 1.
    for i in range(many):
        up, dn = [(9, 10), (11, 10), (13, 15), (8, 7), (20, 19), (19, 20)][i % 6]; z = resample_poly(x, up, dn); lo, hi = g.uniform(40, 220), g.uniform(5000, 16000); z = sosfilt(butter(1, [lo, hi], "band", fs=48000, output="sos"), z)
        tilt = g.uniform(-.5, .5); z = z + tilt * np.r_[0, z[:-1]]; z = z / np.abs(z).max() * 10 ** g.uniform(-1.6, -.1); z = z + g.normal(size=len(z)) * 10 ** g.uniform(-4.5, -2.7) * (i % 2); yield z, up / dn
def load(voices, many):
    out = []
    for k in voices:
        x, v = marks.read(os.path.join(B, f"voice{k}.wav")); parts = list(variants(x, many)); arg = []
        for i, (z, _) in enumerate(parts): z.astype(np.float32).tofile(os.path.join(B, f"t{os.getpid()}_{i}.f32")); arg += [os.path.join(B, f"t{os.getpid()}_{i}.f32"), os.path.join(B, f"t{os.getpid()}_{i}.out")]
        subprocess.run([os.path.join(B, "features.exe"), *arg], check=True)
        for i, (_, s) in enumerate(parts): F = np.fromfile(arg[2 * i + 1], np.float32).reshape(-1, FEAT + 1); out.append((F[:, :FEAT], F[:, FEAT], labels([(a * s, q) for a, q in v], len(F)))); os.remove(arg[2 * i]); os.remove(arg[2 * i + 1])
    return out
FEAT = 21 * 4
def ahead(data, a):  # the answer for time t + a, so the picture need not come late
    X, Y = [], []
    for F, db, y in data: n = len(F); q = np.clip(np.arange(n) + a, 0, n - 1); keep = (db > -99) | (y[q] != 0) | (g.random(n) < .15); X.append(F[keep]); Y.append(y[q][keep])
    return np.concatenate(X), np.concatenate(Y)
def teach(X, Y, hidden=(56, 40), rounds=14, decay=2e-5):
    dims = [X.shape[1], *hidden, S]; W = [g.normal(size=(a, b)) * np.sqrt(2 / a) for a, b in zip(dims, dims[1:])]; W[-1] *= .1; b = [np.zeros(d) for d in dims[1:]]; P = W + b; P = [p.astype(np.float32) for p in P]; M = [np.zeros_like(p) for p in P]; V = [np.zeros_like(p) for p in P]; t = 0; L = len(W); n = len(X)
    w = (np.bincount(Y, minlength=S) / n) ** -.35; w = (w / (w[Y].mean())).astype(np.float32); total = rounds * (n // 512)
    for r in range(rounds):
        o = g.permutation(n)
        for i in range(0, n - 511, 512):
            q = o[i:i + 512]; h = [X[q] + g.normal(size=(512, X.shape[1])).astype(np.float32) * .12]; y = Y[q]
            for l in range(L): z = h[-1] @ P[l] + P[L + l]; h.append(np.maximum(z, 0) if l < L - 1 else z)
            z = h[-1] - h[-1].max(1, keepdims=True); p = np.exp(z); p /= p.sum(1, keepdims=True); d = p; d[np.arange(512), y] -= 1; d *= w[y][:, None] / 512; G = [None] * (2 * L)
            for l in range(L - 1, -1, -1):
                G[l] = h[l].T @ d + decay * P[l]; G[L + l] = d.sum(0)
                if l: d = (d @ P[l].T) * (h[l] > 0)
            t += 1; lr = 2.5e-3 * .5 * (1 + np.cos(np.pi * t / total)) + 1e-5
            for k in range(2 * L): M[k] += .1 * (G[k] - M[k]); V[k] += .001 * (G[k] ** 2 - V[k]); P[k] -= (lr / (1 - .9 ** t)) * M[k] / (np.sqrt(V[k] / (1 - .999 ** t)) + 1e-8)
    return P
def run(P, X):
    L = len(P) // 2
    for l in range(L): X = X @ P[l] + P[L + l]; X = np.maximum(X, 0) if l < L - 1 else X
    p = np.exp(X - X.max(1, keepdims=True)); return p / p.sum(1, keepdims=True)
def report(P, X, Y, what):
    p = run(P, X); hit = p.argmax(1) == Y; A, T = p @ TABLE, TABLE[Y]; c = [np.corrcoef(A[:, k], T[:, k])[0, 1] for k in (0, 1, 2, 3, 6)]
    print(f"{what}: right shape {hit.mean():.0%}, follows open {c[0]:.2f} wide {c[1]:.2f} round {c[2]:.2f} closed {c[3]:.2f} f/v {c[4]:.2f}", flush=True); return p
if __name__ == "__main__":
    if sys.argv[1:2] == ["check"]:
        tr, te = load([0, 1], 4), load([2], 0)
        for a in [int(q) for q in sys.argv[2:]] or [0]: X, Y = ahead(tr, a); P = teach(X, Y, rounds=5); report(P, X, Y, f"{a * 10} ms ahead, own voices"); p = report(P, *ahead(te, a), f"{a * 10} ms ahead, new voice ")
        C = np.zeros((S, S)); X, Y = ahead(te, a); np.add.at(C, (Y, run(P, X).argmax(1)), 1); print(" " * 5, *[f"{n:>4}" for n in NAMES]); [print(f"{NAMES[i]:>5}", *[f"{v:4.0%}" for v in C[i] / C[i].sum()]) for i in range(S)]
    else:
        a = int(sys.argv[1]) if len(sys.argv) > 1 else 0; X, Y = ahead(load([0, 1, 2], 6), a); print(X.shape); P = teach(X, Y); report(P, X, Y, "all voices"); L = len(P) // 2
        with open(os.path.join(HERE, "..", "lips_net.h"), "w") as f:
            f.write(f"#pragma once\n// Made by tools/learn.py, do not edit. From what the ear hears to how much each mouth shape fits, {a * 10} ms ahead.\nconstexpr int NET_AHEAD = {a * 10}, NET1 = {P[0].shape[1]}, NET2 = {P[1].shape[1]};\n")
            for l in range(L):
                for nm, m in (("W", P[l]), ("B", P[L + l])): f.write(f"static const float net{nm}{l}[] = {{\n" + "\n".join(",".join(f"{v:.4g}f" if "." in f"{v:.4g}" or "e" in f"{v:.4g}" else f"{v:.4g}.f" for v in m.ravel()[i:i + 24]) + "," for i in range(0, m.size, 24)) + "};\n")
