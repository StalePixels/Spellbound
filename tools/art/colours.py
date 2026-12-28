"""The colours of the game. Every painting program takes them from here.

COMMON has the indexes 0 to 127. Each material is a ramp of 8 shades from dark to light.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLEAR = 227


def ramp(dark, middle, light):
    """8 shades through three colours of 0 to 7 for red, green and blue."""
    out = []
    for i in range(8):
        a, b, t = (dark, middle, i / 4) if i < 4 else (middle, light, (i - 4) / 3)
        out.append(tuple(round(x + (y - x) * t) for x, y in zip(a, b)))
    return out


RAMPS = {
    'grey': ((0, 0, 0), (4, 4, 4), (7, 7, 7)),
    'steel': ((0, 0, 2), (3, 4, 5), (7, 7, 7)),
    'blue': ((0, 0, 2), (1, 2, 6), (4, 7, 7)),
    'green': ((0, 1, 0), (1, 4, 1), (5, 7, 2)),
    'gold': ((1, 0, 0), (6, 4, 0), (7, 7, 4)),
    'wood': ((1, 0, 0), (4, 2, 1), (7, 5, 3)),
    'red': ((1, 0, 0), (6, 1, 0), (7, 5, 3)),
    'violet': ((1, 0, 2), (4, 1, 5), (7, 5, 7)),
    'skin': ((2, 0, 0), (6, 4, 2), (7, 7, 5)),
    'cyan': ((0, 1, 1), (0, 5, 5), (6, 7, 7)),
    'leaf': ((0, 1, 0), (2, 5, 0), (6, 7, 1)),
    'stone': ((1, 0, 0), (4, 3, 2), (6, 6, 5)),
    'pink': ((2, 0, 1), (7, 2, 4), (7, 6, 6)),
    'cream': ((2, 1, 0), (6, 5, 3), (7, 7, 6)),
}
NAMES = list(RAMPS)
START = {n: 8 * i for i, n in enumerate(NAMES)}
START['brick'] = 112
FLAME = 252                     # 4 colours that the game changes all the time
BRICK = ramp((1, 0, 1), (4, 3, 3), (7, 6, 5))
BALL = ramp((7, 7, 7), (6, 2, 1), (1, 0, 0))    # light to dark: load/load.c takes them


def common():
    out = []
    for n in NAMES:
        out += ramp(*RAMPS[n])
    out[0] = (0, 0, 0)
    return out + BRICK + BALL


def shade(name, level):
    """The index of a shade: 0 is the darkest, 7 the lightest."""
    if name == 'flame':
        return FLAME + int(level) % 4
    return START[name] + max(0, min(7, int(round(level))))


def entry(c):
    """Two bytes: RRRGGGBB, and the low bit of blue. Magenta is transparent, so it gets a neighbour."""
    r, g, b = c
    v = r << 5 | g << 2 | b >> 1
    return bytes([v, b & 1]) if v != 0xE3 else bytes([0xE7, b & 1])


def write_set(name, colours):
    folder = os.path.join(ROOT, 'gfx', 'palettes')
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, name + '.nxp'), 'wb') as f:
        f.write(b''.join(entry(c) for c in colours))


def rgb(c):
    return tuple(v * 255 // 7 for v in c)


def whole(sets):
    """The 768 bytes of a PNG palette. sets: {first index: colours}."""
    out = [(255, 0, 255)] * 256
    for first, colours in sets.items():
        out[first:first + len(colours)] = [rgb(c) if entry(c)[0] != 0xE7 or c == (7, 1, 7) else rgb(c) for c in colours]
    return sum((list(c) for c in out), [])

