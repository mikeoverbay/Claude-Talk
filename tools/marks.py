# Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
"""Reads practice speech: the sound, and which mouth position begins when (block EVNT of the wav file)."""
import struct, numpy as np
def read(path):
    d = open(path, "rb").read(); i = 12; x = None; v = []
    while i + 8 <= len(d):
        n, = struct.unpack("<I", d[i + 4:i + 8]); b = d[i + 8:i + 8 + n]
        if d[i:i + 4] == b"data": x = np.frombuffer(b[:n // 2 * 2], np.int16) / 32768.
        if d[i:i + 4] == b"EVNT":
            k = 0
            while k + 24 <= len(b):
                e, kind, _, at, w, l = struct.unpack("<HHIQIi", b[k:k + 24]); k += 24
                if kind == 1: k += (w + 3) // 4 * 4  # a text follows
                if e == 8: v.append((at / 96000, l & 0xffff))
        i += 8 + n + (n & 1)
    return x, v
if __name__ == "__main__":
    import sys; x, v = read(sys.argv[1]); print(len(x) / 48000, "s", len(v), "marks", v[:20], v[-2:])
