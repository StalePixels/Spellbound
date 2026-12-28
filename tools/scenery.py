#!/usr/bin/env python3
"""The masks of the pictures that gfx/pictures.json cannot describe: the packed pictures of the
rooms and the tiles of the walls.

usage: scenery.py make    data/scenery.z from art/scenery/*.png and art/tile/*.png
       scenery.py check   the same, and compares it with the file

A pixel in the file is its colour XOR 0xFF where the original has a set bit. The file has nothing
to see in it without the original.
"""
import os
import sys
import zlib

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import scene  # noqa: E402
import tables  # noqa: E402

OUT = os.path.join(ROOT, 'data', 'scenery.z')
CLEAR = 227


def bits_of(rows):
    return [[b >> (7 - i) & 1 for b in row for i in range(8)] for row in rows]


def tile_bits(n):
    chars = scene.tile(n)[3]
    font = [scene.MEM[scene.TILE_FONT + 8 * (c & 127):][:8] for c in chars]
    return bits_of([[font[0][r], font[1][r]] for r in range(8)] + [[font[2][r], font[3][r]] for r in range(8)])


def pictures():
    """(name, bits, place in the file) of each."""
    for n in range(tables.TILES):
        yield 'tile/%02x' % n, tile_bits(n), n * 256
    for n, _, _, page, offset in tables.scenery():
        yield 'scenery/%02x' % n, bits_of(scene.rows(n)), (page - tables.PAGE_SCENERY) * 8192 + offset


def build():
    out = bytearray(tables.SCENERY_PAGES * 8192)
    for name, bits, at in pictures():
        w, h = len(bits[0]), len(bits)
        path = os.path.join(ROOT, 'art', name + '.png')
        with Image.open(path) as im:
            if im.mode != 'P' or im.size != (w, h):
                sys.exit('%s: not a palette PNG of %d x %d' % (path, w, h))
            px = im.tobytes()
        for y in range(h):
            for x in range(w):
                out[at + y * w + x] = px[y * w + x] ^ (255 if bits[y][x] else 0)
    return bytes(out)


if __name__ == '__main__':
    if sys.argv[1:] not in (['make'], ['check']):
        sys.exit(__doc__)
    data = build()
    if sys.argv[1] == 'make':
        with open(OUT, 'wb') as f:
            f.write(zlib.compress(data, 9))
    else:
        with open(OUT, 'rb') as f:
            if zlib.decompress(f.read()) != data:
                sys.exit('data/scenery.z is not that of the PNGs')
