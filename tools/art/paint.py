#!/usr/bin/env python3
"""Paints the pictures over the original's shapes. usage: paint.py [NAME ...]

It reads the original's pixels from original/ and writes art/. Git has this program and the masks,
never the pictures. LOOKS says which material each part of a picture is made of.
"""
import os
import sys
import subprocess

from PIL import Image

import colours as C

sys.path[:0] = [os.path.join(C.ROOT, 'tools', 'map'), os.path.join(C.ROOT, 'tools')]
import scene  # noqa: E402
import scenery  # noqa: E402
import tables  # noqa: E402
from looks import INKS, LOOKS  # noqa: E402

M = scene.MEM
PNG_COLOURS = C.whole({0: C.common(), C.FLAME: [(7, 7, 3), (7, 5, 0), (7, 6, 1), (7, 3, 0)]})


def bits(rows):
    return [[b >> (7 - i) & 1 for b in row for i in range(8)] for row in rows]


def outside(on):
    """The clear pixels that touch the edge of the picture through other clear pixels."""
    h, w = len(on), len(on[0])
    out = [[False] * w for _ in range(h)]
    todo = [(x, y) for y in range(h) for x in range(w) if (x in (0, w - 1) or y in (0, h - 1)) and not on[y][x]]
    while todo:
        x, y = todo.pop()
        if 0 <= x < w and 0 <= y < h and not on[y][x] and not out[y][x]:
            out[y][x] = True
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out


def paint(on, clear, look, even=False):
    """on: the original's pixels. clear: where what is behind shows. look: see looks.py."""
    h, w = len(on), len(on[0])

    def lit(x, y):
        return 0 <= x < w and 0 <= y < h and on[y][x]

    def shut(x, y):
        return not (0 <= x < w and 0 <= y < h) or clear[y][x]
    out = [[C.CLEAR] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if clear[y][x]:
                continue
            part = look(x, y) if callable(look) else next(p for p in look if p[0] <= x < p[2] and p[1] <= y < p[3])
            ink, paper, light = part[4], part[5], part[6] if len(part) > 6 else 4.5
            top, bottom = max(0, part[1]), min(h, part[3])
            fall = 1.2 - 2.4 * (y - top) / max(1, bottom - top - 1)
            if on[y][x] and ink == 'flame':
                out[y][x] = C.shade(ink, y)
                continue
            if on[y][x]:
                level = light + fall
                if not lit(x, y - 1) or not lit(x - 1, y):
                    level += 1.2
                if not lit(x, y + 1) or not lit(x + 1, y):
                    level -= 1.0
                name = ink
            else:
                name, level = paper, 1.6 - y / h if even else 1.3 + fall * .5
                if shut(x - 1, y) or shut(x, y - 1):
                    level = 1
                if shut(x + 1, y) or shut(x, y + 1):
                    level = 0
            out[y][x] = C.shade(name, max(1, level) if on[y][x] else max(0, level))
    return out


def original_look(n):
    """The materials by the colours of the original, for each cell of the picture of a room."""
    item = next((i for r in range(scene.ROOM_COUNT) for i in scene.room_list(r)[0] if isinstance(i, scene.Item) and i.code == n), None)
    if not item:
        return look_of('')
    w, _, values, _ = scene.runs(scene.INKS, item.ink)
    high = scene.unpack(n)[1]

    def part(x, y):
        at = (y >> 3) * w + (x >> 3)
        v = values[at] if x >> 3 < w and at < len(values) else 0x47
        return 0, 0, 999, high * 8, INKS[v & 7 or v >> 3 & 7], 'wood', 4.8
    return part


def with_apples(on):
    """The leaves of a tree with its fruit: the fruit is where the original has no hole."""
    h, w = len(on), len(on[0])
    core = {(x, y) for y in range(1, h - 1) for x in range(1, w - 1) if all(on[j][i] for j in (y - 1, y, y + 1) for i in (x - 1, x, x + 1))}
    fruit = {(x + i, y + j) for x, y in core for i in (-1, 0, 1) for j in (-1, 0, 1)}
    return lambda x, y: (0, y - y % 6, 999, y - y % 6 + 6, 'red' if (x, y) in fruit else 'leaf', 'green', 4.8)


def save(name, pixels):
    path = os.path.join(C.ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(pixels[0]), len(pixels)))
    im.putpalette(PNG_COLOURS)
    im.putdata([p for row in pixels for p in row])
    im.save(path)


def look_of(name):
    look = LOOKS.get(name) or LOOKS.get(name.split('/')[0] + '/*') or [('grey', 'grey')]
    return [p if len(p) > 3 else (-1, -1, 999, 999) + tuple(p) for p in look]


def main():
    wanted = sys.argv[1:]

    def want(name):
        return not wanted or any(name.startswith(n) for n in wanted)

    def two(on, off, name, look):
        save(name, paint(on, [[bool(x and not y) for x, y in zip(p, q)] for p, q in zip(off, on)], look))
    C.write_set('common', C.common())
    for n, (group, _, w, h) in tables.masked().items():
        name = '%s/%02x' % (group, n)
        if want(name):
            a, o = scene.sprite(n, w, h // 8)
            a, o = bits(a), bits(o)
            if n == 2:                  # the pointer has no mask of its own
                a = [[1 - x for x in row] for row in o]
            two(o, a, name, look_of(name))
    for f in range(8):
        name = 'knight/%d' % f
        if want(name):
            at = scene.PLAYER + 96 * f, scene.PLAYER_AND + 96 * f
            o, a = (bits([M[p + 3 * y:p + 3 * y + 3] for y in range(32)]) for p in at)
            two(o, a, name, look_of('knight/*'))
    for name, on, _ in scenery.pictures():
        if want(name):
            if name.startswith('tile'):
                save(name, paint(on, outside(on), look_of(name)))
            else:
                if name == 'scenery/2e':
                    save(name, paint(on, outside(on), with_apples(on)))
                    continue
                save(name, paint(on, outside(on), look_of(name) if name in LOOKS else original_look(int(name[8:], 16))))
    subprocess.run([sys.executable, '-B', os.path.join(C.ROOT, 'tools', 'scenery.py'), 'make'], check=True)


if __name__ == '__main__':
    main()
