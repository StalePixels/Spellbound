#!/usr/bin/env python3
"""Paints the three full screens over the original's shapes: loading/screen, keepers/screen and
tyme/screen. usage: screens.py

Each has 192 colours of its own: 8 ramps of 16 shades, one for each colour of the Spectrum, then
two backgrounds of 32 shades. The windows of the game have 192 to 223.
"""
import math
import os
import sys

from PIL import Image

import colours as C

sys.path.insert(0, os.path.join(C.ROOT, 'tools', 'map'))
from orig import BANK, SCREEN, TAPE  # noqa: E402

W, H = 256, 192


def shades(points, n):
    out = []
    for i in range(n):
        t = i * (len(points) - 1) / (n - 1)
        k = min(int(t), len(points) - 2)
        out.append(tuple(round(a + (b - a) * (t - k)) for a, b in zip(points[k], points[k + 1])))
    return out


BASE = {0: [(0, 0, 0), (2, 2, 3), (4, 4, 5)], 1: [(0, 0, 2), (1, 2, 6), (4, 7, 7)], 2: [(2, 0, 0), (6, 1, 0), (7, 5, 3)],
        3: [(2, 0, 2), (5, 1, 6), (7, 5, 7)], 4: [(0, 1, 0), (1, 5, 1), (5, 7, 2)], 5: [(0, 1, 2), (1, 4, 6), (6, 7, 7)],
        6: [(2, 1, 0), (6, 4, 0), (7, 7, 4)], 7: [(1, 1, 2), (4, 5, 6), (7, 7, 7)]}


def split(screen, turn):
    on = [[screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(W)] for y in range(H)]
    inks = [[screen[6144 + (y >> 3) * 32 + (x >> 3)] for x in range(W)] for y in range(H)]
    for y in range(H):
        for x in range(W):
            a = inks[y][x]
            if turn and not a & 7 and a & 0x38:     # black on a colour: the clear pixels are the picture
                on[y][x] ^= 1
                inks[y][x] = a & 0xC0 | a >> 3 & 7
    return on, inks


def heights(on, r):
    """How much of the square around each pixel is set, 0 to 1."""
    total = [[0] * (W + 1) for _ in range(H + 1)]
    for y in range(H):
        row = 0
        for x in range(W):
            row += on[y][x]
            total[y + 1][x + 1] = total[y][x + 1] + row
    out = []
    for y in range(H):
        y0, y1 = max(0, y - r), min(H, y + r + 1)
        out.append([(total[y1][min(W, x + r + 1)] - total[y0][min(W, x + r + 1)] - total[y1][max(0, x - r)] + total[y0][max(0, x - r)])
                    / ((y1 - y0) * (min(W, x + r + 1) - max(0, x - r))) for x in range(W)])
    return out


def paint(name, set_name, screen, base, ground, high, turn=True):
    """ground(x, y, attribute): the index of a clear pixel. turn: see split."""
    on, inks = split(screen, turn)
    field = heights(on, high)
    out = bytearray()
    for y in range(H):
        for x in range(W):
            a = inks[y][x]
            if not on[y][x]:
                out.append(ground(x, y, a))
                continue
            left = field[max(0, y - 2)][max(0, x - 2)]
            right = field[min(H - 1, y + 2)][min(W - 1, x + 2)]
            level = 8.5 + 9 * (right - left) + (0 if a & 64 else -2.5)
            if not (y and on[y - 1][x]) or not (x and on[y][x - 1]):
                level += 2
            out.append((a & 7) * 16 + max(0, min(15, round(level))))
    colours = sum((shades(base.get(i, BASE[i]), 16) for i in range(8)), []) + shades(base['near'], 32) + shades(base['far'], 32)
    if set_name == 'loading':
        colours += [(0, 0, 0)] * 64
    C.write_set(set_name, colours)
    path = os.path.join(C.ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.frombytes('P', (W, H), bytes(out))
    im.putpalette(C.whole({0: colours[:227]}))
    im.save(path)


def sky(cx, cy, size):
    """Space with a cloud of light, in rings."""
    def at(x, y, a):
        d = math.hypot(x - cx, (y - cy) * 1.2) / size
        return 160 + max(0, min(31, round(31 * (1 - d))))
    return at


def main():
    night = [(0, 0, 0), (0, 0, 1), (0, 1, 2), (1, 1, 3)]
    o, n = SCREEN
    paint('loading/screen', 'loading', TAPE[o:o + n], {'near': night, 'far': [(0, 0, 0), (1, 0, 1), (1, 0, 3), (2, 1, 4)]}, sky(150, 90, 170), 3)
    paint('keepers/screen', 'keepers', BANK[1][:6912], {'near': night, 'far': [(0, 0, 0), (0, 0, 2), (0, 1, 3), (1, 2, 5)]}, sky(110, 120, 190), 3)
    paint('tyme/screen', 'tyme', BANK[1][0x2000:0x2000 + 6912], {'near': night, 'far': night}, sky(120, 100, 180), 3)


if __name__ == '__main__':
    main()
