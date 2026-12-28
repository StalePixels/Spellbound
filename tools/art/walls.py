#!/usr/bin/env python3
"""Draws the walls behind the rooms, 256 x 152, from nothing: art/wall/, data/walls.z and the
palettes wall0 to wall7. One for each floor from the roof down, then the lift. They are dark, so
that everything in front of them stands out. usage: walls.py

Indexes 128 to 191: four ramps of 16 shades.
"""
import math
import os
import random
import zlib

from PIL import Image

import colours as C

W, H = 256, 152
A, B, D, E = 128, 144, 160, 176


def ramp(points):
    out = []
    for i in range(16):
        t = i * (len(points) - 1) / 15
        k = min(int(t), len(points) - 2)
        out.append(tuple(round(a + (b - a) * (t - k)) for a, b in zip(points[k], points[k + 1])))
    return out


class Wall:
    def __init__(self, c=A):
        self.p = [[c] * W for _ in range(H)]

    def dot(self, x, y, c):
        if 0 <= y < H:
            self.p[y][x % W] = c

    def box(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.dot(i, j, c)

    def shape(self, x0, y0, x1, y1, colour):
        for y in range(y0, y1):
            for x in range(x0, x1):
                c = colour(x, y)
                if c is not None:
                    self.dot(x, y, c)

    def blocks(self, base, w, h, seed, level=6, y0=0, y1=H):
        """Cut stones with a light upper edge, each a little different."""
        r = random.Random(seed)
        for row, y in enumerate(range(y0, y1, h)):
            x = -(w // 2 if row & 1 else 0)
            while x < W - (w // 2 if row & 1 else 0):
                k = level + r.choice((-1, 0, 0, 1))
                chips = {(r.randrange(2, w - 3), r.randrange(2, h - 2)) for _ in range(5)}
                for j in range(min(h, y1 - y)):
                    for i in range(w):
                        c = k - (1 if j > h * 2 // 3 else 0)
                        if j == h - 1 or i == w - 1:
                            c = 1
                        elif j == 0 or i == 0:
                            c = k + 2
                        elif j == h - 2 or i == w - 2:
                            c = k - 2
                        elif (i, j) in chips:
                            c = k - 2
                        elif (i, j - 1) in chips:
                            c = k + 1
                        self.dot(x + i, y + j, base + max(0, c))
                x += w


def arch(cx, top, w, y):
    """How far (x, y) is inside an arch: its half width at this row, or -1."""
    r = w / 2
    if y < top:
        return -1
    if y < top + r:
        return math.sqrt(max(0, r * r - (top + r - y) ** 2))
    return r


def night(s, x0, y0, x1, y1, seed, moon=None):
    r = random.Random(seed)
    s.shape(x0, y0, x1, y1, lambda x, y: A + min(11, 2 + (y - y0) * 9 // max(1, y1 - y0)))
    for _ in range((x1 - x0) * (y1 - y0) // 420):
        x, y = r.randrange(x0, x1), r.randrange(y0, y0 + (y1 - y0) * 2 // 3)
        s.dot(x, y, A + r.choice((12, 13, 15)))
    if moon:
        mx, my, mr = moon
        s.shape(mx - mr, my - mr, mx + mr + 1, my + mr + 1, lambda x, y: None if math.hypot(x - mx, y - my) > mr + .2 else
                E + (9 if math.hypot(x - mx + mr * .4, y - my - mr * .3) < mr * .25 or math.hypot(x - mx - mr * .4, y - my + mr * .3) < mr * .2 else
                     15 if x + y < mx + my + mr * .4 else 12))


def hills(s, base, level, y0, high, seed, step=1):
    r = random.Random(seed)
    a, b = r.random() * 6, r.random() * 6
    for x in range(W):
        t = 2 * math.pi * x / W
        top = y0 + round(high * (math.sin(t * 2 * step + a) * .6 + math.sin(t * 3 * step + b) * .4))
        for y in range(top, H):
            s.dot(x, y, base + max(1, level + (2 if y == top else 1 if y < top + 3 else 0) - (y - top) // 14))


def roof():
    s = Wall()
    night(s, 0, 0, W, H, 3, (202, 30, 13))
    hills(s, B, 5, 104, 9, 1)
    # A castle far away.
    for x, w, t in ((60, 10, 80), (68, 26, 90), (92, 12, 72), (102, 18, 88), (118, 9, 78)):
        s.box(x, t, w, 40, D + 4)
        for i in range(0, w, 4):
            s.box(x + i, t - 3, 2, 3, D + 4)
        s.box(x, t, 1, 40, D + 6)
    for x, y in ((64, 86), (97, 80), (97, 90), (110, 96), (121, 85)):
        s.box(x, y, 2, 3, E + 11)
    hills(s, B, 7, 122, 6, 5)
    r = random.Random(9)                # a hedge
    for _ in range(900):
        x, y = r.randrange(W), 136 + r.randrange(16)
        s.box(x, y, 2, 2, B + r.choice((3, 4, 6, 8)))
    return s, [(0, 0, 1), (0, 1, 3), (1, 1, 4), (7, 7, 7)], [(0, 0, 0), (0, 2, 1), (1, 4, 2)], [(0, 0, 1), (2, 2, 4), (4, 4, 6)], [(2, 1, 0), (6, 4, 1), (7, 7, 5)]


def tower():
    """The 4th floor: blue stone with tall windows on the night."""
    s = Wall()
    s.blocks(B, 32, 16, 4, 6)
    for cx in (64, 192):
        def frame(x, y, cx=cx):
            half = arch(cx, 26, 40, y)
            if half < 0 or abs(x + .5 - cx) > half:
                return None
            inner = arch(cx, 31, 30, y)
            if inner < 0 or abs(x + .5 - cx) > inner:
                return B + (11 if x < cx else 8)
            return A + min(10, 3 + (y - 31) // 10)
        s.shape(cx - 21, 26, cx + 21, 112, frame)
        r = random.Random(cx)
        for _ in range(12):
            s.dot(cx + r.randrange(-12, 12), 46 + r.randrange(40), A + 14)
        s.box(cx - 1, 32, 2, 80, B + 4)
        for y in (62, 86):
            s.box(cx - 15, y, 30, 2, B + 4)
        s.box(cx - 24, 112, 48, 4, B + 10)
        s.box(cx - 24, 116, 48, 2, B + 2)
    return s, [(0, 0, 1), (0, 1, 3), (1, 2, 5), (7, 7, 7)], [(0, 0, 1), (1, 1, 2), (2, 3, 4), (4, 5, 6)], [(0, 0, 0), (7, 7, 7)], [(0, 0, 0), (7, 7, 7)]


def panels():
    """The 3rd floor: dark wood under red paper."""
    s = Wall()
    for y in range(H):
        for x in range(W):
            u, v = (x % 32) - 16, (y % 32) - 16
            if (x // 32 + y // 32) & 1:
                u, v = v, u
            d = abs(u) + abs(v)
            leaf = d in (6, 7) or (abs(u) < 2 and abs(v) < 9) or (abs(v) < 2 and abs(u) < 5)
            s.dot(x, y, A + (8 if leaf else 5 if d < 14 else 4))
    s.box(0, 92, W, 60, B + 5)
    s.box(0, 90, W, 2, B + 11)
    s.box(0, 92, W, 3, B + 8)
    s.box(0, 95, W, 1, B + 1)
    r = random.Random(2)
    for x in range(0, W, 32):
        for j in range(100, 144):
            for i in range(3, 29):
                e = min(i - 3, 28 - i, j - 100, 143 - j)
                c = (2 if (i - 3 < 28 - i and e == i - 3) or e == j - 100 else 9) if e < 2 else 6 + (1 if (j * 3 + x * 7 + i // 5) % 11 == 0 else 0)
                s.dot(x + i, j, B + c)
        for _ in range(6):
            a, b = x + r.randrange(6, 24), r.randrange(104, 134)
            s.box(a, b, 1, r.randrange(4, 9), B + 5)
    return s, [(0, 0, 0), (2, 0, 1), (4, 1, 1), (6, 3, 2)], [(0, 0, 0), (2, 1, 0), (4, 2, 1), (6, 4, 2)], [(0, 0, 0), (7, 7, 7)], [(0, 0, 0), (7, 7, 7)]


def gallery():
    """The 2nd floor: stripes of violet silk, and a rail."""
    s = Wall()
    for y in range(H):
        for x in range(W):
            k = x % 16
            c = A + (6 if k < 8 else 4) + (1 if k in (0, 8) else 0)
            if k < 8 and (y + (x // 16 % 2) * 12) % 24 in (3, 4, 5, 6) and abs(k - 3.5) < 3.4 - abs((y + (x // 16 % 2) * 12) % 24 - 4.5):
                c = B + 7
            s.dot(x, y, c)
    s.box(0, 104, W, 2, B + 12)
    s.box(0, 106, W, 4, B + 8)
    s.box(0, 110, W, 1, B + 2)
    s.box(0, 111, W, 41, D + 5)
    for x in range(0, W, 64):
        for j in range(115, 148):
            for i in range(4, 60):
                e = min(i - 4, 59 - i, j - 115, 147 - j)
                s.dot(x + i, j, D + (9 if e == 0 and (i == 4 or j == 115) else 2 if e == 0 else 4 if e < 4 else 6))
    return s, [(0, 0, 1), (2, 0, 3), (3, 1, 5), (5, 3, 6)], [(1, 0, 0), (3, 2, 1), (6, 5, 2), (7, 7, 4)], [(0, 0, 1), (2, 1, 2), (4, 3, 4)], [(0, 0, 0), (7, 7, 7)]


def damp():
    """The 1st floor: green stone, wet and with moss, and drains."""
    s = Wall()
    s.blocks(A, 24, 12, 8, 6)
    r = random.Random(5)
    for _ in range(26):
        x, y, n = r.randrange(W), r.randrange(0, 120, 12), r.randrange(8, 30)
        for i in range(n):
            deep = round(4 * math.sin(math.pi * i / n) + r.random() * 3)
            for j in range(deep):
                s.dot(x + i, y + j, B + (8 if j == 0 else 6 if j < 2 else 4))
    for x in (40, 168):
        s.shape(x, 116, x + 32, 144, lambda a, b, x=x: None if arch(x + 16, 116, 32, b) < abs(a + .5 - x - 16) else
                A + (1 if arch(x + 16, 119, 26, b) >= abs(a + .5 - x - 16) and (a - x) % 6 > 1 else 9))
    return s, [(0, 0, 0), (1, 2, 1), (2, 3, 2), (4, 5, 4)], [(0, 1, 0), (1, 3, 0), (3, 5, 1)], [(0, 0, 0), (7, 7, 7)], [(0, 0, 0), (7, 7, 7)]


def cave(seed, size):
    """The ground floor: rough rock. The wall joins with itself."""
    r = random.Random(seed)
    pts = [(gx * size + r.randrange(size), gy * size * 3 // 4 + r.randrange(size * 3 // 4), r.randrange(3))
           for gx in range(W // size) for gy in range(-1, H * 4 // (3 * size) + 2)]
    s = Wall()
    for y in range(H):
        for x in range(W):
            near = sorted((math.hypot(min(abs(x - a), W - abs(x - a)), (y - b) * 1.35), a, b, k) for a, b, k in pts if abs(y - b) < size * 2)[:2]
            (d0, a, b, k), (d1, _, _, _) = near
            dx = (x - a + W // 2) % W - W // 2
            s.dot(x, y, A + (1 if d1 - d0 < 1.6 else max(2, min(10, round(5.5 + k * .7 - (dx * .5 + (y - b)) * 4.2 / size)))))
    return s, [(0, 0, 0), (2, 1, 0), (3, 2, 1), (5, 4, 3)], [(0, 0, 0), (7, 7, 7)], [(0, 0, 0), (7, 7, 7)], [(0, 0, 0), (7, 7, 7)]


def ground():
    return cave(6, 32)


def vault():
    """The basement: arches one behind the other."""
    s = Wall()
    s.blocks(A, 32, 12, 12, 5)
    for cx in (0, 64, 128, 192):
        for d, c in ((0, 9), (3, 6), (6, 3)):
            s.shape(cx + 4 + d, 34 + d, cx + 60 - d, H, lambda x, y, cx=cx, d=d, c=c: None if arch(cx + 32, 34 + d, 56 - 2 * d, y) < abs(x + .5 - cx - 32)
                    else B + c)
        s.shape(cx + 13, 43, cx + 51, H, lambda x, y, cx=cx: None if arch(cx + 32, 43, 38, y) < abs(x + .5 - cx - 32) else
                A + (0 if y < 70 else 1 if y < 110 else 2))
    return s, [(0, 0, 0), (1, 1, 2), (2, 2, 4), (4, 4, 6)], [(0, 0, 1), (2, 1, 3), (4, 3, 5), (6, 5, 7)], [(0, 0, 0), (7, 7, 7)], [(0, 0, 0), (7, 7, 7)]


def lift():
    """A cage of iron, and the shaft behind it."""
    s = Wall()
    s.blocks(A, 32, 16, 20, 4)
    for x in range(0, W, 32):
        for y in range(H):
            for i, c in enumerate((4, 9, 11, 7, 3)):
                s.dot(x + i, y, B + c)
    for y in (18, 74, 130):
        s.box(0, y, W, 1, B + 10)
        s.box(0, y + 1, W, 4, B + 7)
        s.box(0, y + 5, W, 1, B + 2)
        for x in range(0, W, 32):
            s.box(x + 1, y + 1, 3, 3, B + 12)
            s.dot(x + 3, y + 3, B + 4)
    for x in (112, 143):                # the chains
        for y in range(H):
            s.dot(x + (0 if y % 6 < 3 else 1), y, D + (11 if y % 6 < 2 else 7))
            s.dot(x + (2 if y % 6 < 3 else 1), y, D + 5)
    return s, [(0, 0, 0), (1, 1, 1), (2, 2, 2), (4, 4, 4)], [(0, 0, 1), (2, 2, 3), (4, 4, 5), (7, 7, 7)], [(1, 0, 0), (4, 3, 1), (7, 6, 3)], [(0, 0, 0), (7, 7, 7)]


def main():
    data = b''
    folder = os.path.join(C.ROOT, 'art', 'wall')
    os.makedirs(folder, exist_ok=True)
    for n, f in enumerate((roof, tower, panels, gallery, damp, ground, vault, lift)):
        s, *ramps = f()
        colours = sum((ramp(p) for p in ramps), [])
        C.write_set('wall%d' % n, colours)
        px = bytes(c for row in s.p for c in row)
        data += px
        im = Image.frombytes('P', (W, H), px)
        im.putpalette(C.whole({0: C.common(), 128: colours}))
        im.save(os.path.join(folder, '%d.png' % n))
    with open(os.path.join(C.ROOT, 'data', 'walls.z'), 'wb') as f:
        f.write(zlib.compress(data, 9))


if __name__ == '__main__':
    main()
