#!/usr/bin/env python3
"""Compares the solid cells of each room on the Next with the original's. usage: rooms.py FILE

FILE is what rooms.lua wrote. The doors of the lift are open in that test, so they do not count."""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'map'))
import scene  # noqa: E402

with open(sys.argv[1], 'rb') as f:
    data = f.read()
bad = len(data) != 768 * scene.ROOM_COUNT
for n in range(len(data) // 768):
    want = bytearray(scene.draw(n).solid)
    if n % 8 == 1:
        for y in range(19, 23):
            want[y * 32 + 1] = 0
    got = data[768 * n:768 * n + 768]
    cells = ['%d,%d: %02x not %02x' % (i % 32, i // 32, g, w) for i, (g, w) in enumerate(zip(got, want)) if g != w]
    if cells:
        bad = True
        print('room', n, len(cells), 'cells', cells[:5])
print('different' if bad else 'all rooms equal')
sys.exit(bad)
