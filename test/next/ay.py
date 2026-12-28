#!/usr/bin/env python3
"""Compares two logs of ay.lua: the original's and the Next's. usage: ay.py ORIGINAL NEXT

The same registers must have the same values in the same frames, from the first note on. One frame
of difference is allowed: the two machines start the tune at another moment of a frame."""
import sys


def load(path):
    with open(path) as f:
        log = [(int(a), b) for a, b in (line.split() for line in f)]
    first = next(i for i, (_, b) in enumerate(log) if b[16:] != '000000')
    return [(f - log[first][0], b) for f, b in log[first:]]


a, b = load(sys.argv[1]), load(sys.argv[2])
n = min(len(a), len(b))
off = [i for i in range(n) if a[i][1] != b[i][1] or abs(a[i][0] - b[i][0]) > 1]
for i in off[:5]:
    print(a[i], 'on the Next', b[i])
print(n - len(off), 'of', n, 'changes equal')
sys.exit(bool(off) or n < 100)
