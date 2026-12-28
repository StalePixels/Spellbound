#!/usr/bin/env python3
"""The original's pictures and rooms, decoded as its plotters read them.

usage: scene.py    writes a sheet of the pictures and one PNG for each room to build/map/.
"""
import os
from collections import namedtuple

from orig import BANK, MEM, OUT, png

LINKS = 0x982A      # the rooms to the left and right of each room
GFX, INKS, SOLIDS, ROOMS = 0xC544, 0xA1F9, 0xA353, 0x9C1F
TILES, TILE_MAP = 0xE3A0, 0xC000      # in RAM bank 3
FONT, TILE_FONT = 0xB700, 0xBB00
PLAYER, PLAYER_AND = 0xF9F4, 0xFCF4
ROOM_COUNT, OBJECT_COUNT, PEOPLE_COUNT = 57, 50, 8
OBJECTS, PEOPLE = 0x9A1D, 0x99DD
OBJECT_AT, PEOPLE_AT = 0x9794, 0x977C
# The start of a game gives two tiles another colour, and the walls of two rooms another tile.
START_INK = {0: 0x45, 16: 0x7F}
START_WALL = {0xD297: 0x13, 0xD2A7: 0x13, 0xDABF: 0x13, 0xDACF: 0x13}
DOOR = 0x68
Item = namedtuple('Item', 'code ink solid x y flip')


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def unpack(n):
    """A packed picture: (width, height in cells, bytes in cell order, end)."""
    w, h = MEM[GFX + 4 * n], MEM[GFX + 4 * n + 1]
    a, out = word(GFX + 4 * n + 2), bytearray()
    while len(out) < w * h * 8:
        b = MEM[a]
        a += 1
        if b in (0, 255):
            out += bytes([b]) * MEM[a]
            a += 1
        else:
            out.append(b)
    assert len(out) == w * h * 8, (hex(n), len(out), w, h)
    return w, h, bytes(out), a


def rows(n):
    """A packed picture as rows of bytes."""
    w, h, data, _ = unpack(n)
    return [bytes(data[(y >> 3) * w * 8 + x * 8 + (y & 7)] for x in range(w)) for y in range(h * 8)]


def sprite(n, w=2, h=2):
    """A picture with an AND mask: (AND rows, OR rows)."""
    b, a = word(GFX + 4 * n), word(GFX + 4 * n + 2)
    return [MEM[a + w * y:a + w * y + w] for y in range(h * 8)], [MEM[b + w * y:b + w * y + w] for y in range(h * 8)]


def runs(table, n):
    """An attribute block: (width, height, values, end). It can hold fewer values than cells."""
    a, out = word(table + 4 * n + 2), []
    while MEM[a]:
        out += [MEM[a + 1]] * MEM[a]
        a += 2
    return MEM[table + 4 * n], MEM[table + 4 * n + 1], out, a + 1


def room_list(n):
    """The commands of a room, the cells with colours that change, and the end."""
    a, out = word(ROOMS + 2 * n), []
    while MEM[a]:
        c = MEM[a]
        size = 6 + (c >= 0xFC and c & 1)
        out.append(Item(*MEM[a:a + 6]) if c < 0xFC else tuple(MEM[a:a + size]))
        a += size
    a += 1
    lights = []
    while MEM[a] != 255:
        lights.append((MEM[a], MEM[a + 1]))
        a += 2
    return out, lights, a + 1


def tile(n):
    """(attribute, solid value, cells that are solid, four characters)."""
    t = BANK[3][TILES - 0xC000 + 8 * n:][:8]
    return START_INK.get(n, t[0]), t[1], t[2], t[4:8]


class Screen:
    def __init__(self):
        self.pixels = [bytearray(32) for _ in range(192)]
        self.ink = bytearray(768)
        self.solid = bytearray(b'\xfe' * 192 + b'\0' * 544 + b'\xfe' * 32)

    def picture(self, n, x, y, flip):
        w, h, data, _ = unpack(n)
        for i in range(w * h):
            cx, cy = i % w, i // w
            cell = data[8 * i:8 * i + 8]
            if flip & 1:
                cx = w - 1 - cx
                cell = bytes(int('{:08b}'.format(b)[::-1], 2) for b in cell)
            if flip & 2:
                cy = h - cy
                cell = cell[::-1]
            for r in range(8):
                self.pixels[(y + cy) * 8 + r][x + cx] = cell[r]

    def block(self, table, n, x, y, flip, to):
        w, h, values, _ = runs(table, n)
        # The height in the table is one less than the rows, so a turned block starts at row h.
        for i, v in enumerate(values[:w * (h + 1)]):
            cx, cy = i % w, i // w
            cx, cy = (w - 1 - cx if flip & 1 else cx), (h - cy if flip & 2 else cy)
            to[(y + cy) * 32 + x + cx] = v

    def char(self, c, x, y, ink, font=FONT):
        for r in range(8):
            self.pixels[y * 8 + r][x] = MEM[font + (c * 2 & 255) * 4 + r]
        self.ink[y * 32 + x] = ink

    def thing(self, n, x, y, w, h):
        a, o = sprite(n, w, h)
        for r in range(h * 8):
            for i in range(w):
                self.pixels[y * 8 + r][x + i] = self.pixels[y * 8 + r][x + i] & a[r][i] | o[r][i]

    def rgb(self):
        out = []
        for y in range(192):
            row = []
            for x in range(256):
                a = self.ink[(y >> 3) * 32 + (x >> 3)]
                c = a & 7 if self.pixels[y][x >> 3] >> (7 - (x & 7)) & 1 else a >> 3 & 7
                v = 255 if a & 64 else 205
                row.append((v * (c >> 1 & 1), v * (c >> 2), v * (c & 1)))
            out.append(row)
        return out


def draw(n, people=True):
    s = Screen()
    for i in range(160):
        x, y = i % 16 * 2, 5 + i // 16 * 2
        a = TILE_MAP + 160 * n + i
        attribute, solid, cells, chars = tile(START_WALL.get(a, BANK[3][a - 0xC000]))
        for c in range(4):
            cx, cy = x + c % 2, y + c // 2
            if cy < 24:
                s.char(chars[c], cx, cy, attribute, TILE_FONT)
                # Faults of the original: the lower cells of a tile are never solid, and every
                # tile of the last row writes its value to the first two cells of that row.
                if cells >> c & 1 and c < 2:
                    s.solid[cy * 32 + (cx if i < 144 else c)] = solid
    items, lights, _ = room_list(n)
    for it in items:
        if isinstance(it, Item):
            if it.code != 0xFB:
                s.picture(it.code, it.x, it.y, it.flip)
        elif it[0] == 0xFF:
            for i in range(it[5]):
                s.char(it[6], it[3] + i, it[4], 0x47)
        elif it[0] == 0xFE:
            s.char(it[5], it[3], it[4], 0x47)
        elif it[0] == 0xFC:
            for r in range(it[4], it[5] + 1):
                s.pixels[it[3]][r] = 255
        elif it[0] == 0xFD:
            line(s, it[3], it[4], it[5], it[6])
    for it in items:
        if isinstance(it, Item):
            s.block(INKS, it.ink, it.x, it.y, it.flip, s.ink)
            s.block(SOLIDS, it.solid, it.x, it.y, it.flip, s.solid)
    if n % 8 == 1 and MEM[LINKS + 2 * n] == 255:
        for y in range(19, 23):
            s.char(DOOR, 1, y, 0x45)
            s.solid[y * 32 + 1] = 0x40
    if people:
        for i in range(OBJECT_COUNT):
            r, x, y = MEM[OBJECT_AT + 3 * i:OBJECT_AT + 3 * i + 3]
            if r == n:
                t = MEM[OBJECTS + 8 * i:OBJECTS + 8 * i + 8]
                s.thing(t[7], x, y - 1, 2, 2)
                for bit in range(4):
                    if t[4] >> bit & 1:
                        cell = (y - 1 + bit // 2) * 32 + x + bit % 2
                        s.ink[cell], s.solid[cell] = t[6], t[5]
        for i in range(PEOPLE_COUNT):
            r, x, y = MEM[PEOPLE_AT + 3 * i:PEOPLE_AT + 3 * i + 3]
            if r == n and MEM[PEOPLE + 8 * i + 5]:
                s.thing(MEM[PEOPLE + 8 * i + 5], x, y, 2, 4)
    return s


def line(s, x0, y0, x1, y1):
    """The ROM's line, near enough for a look."""
    n = max(abs(x1 - x0), abs(y1 - y0), 1)
    for i in range(n + 1):
        x, y = x0 + round((x1 - x0) * i / n), 175 - (y0 + round((y1 - y0) * i / n))
        if 0 <= y < 192:
            s.pixels[y][x >> 3] |= 128 >> (x & 7)


if __name__ == '__main__':
    for n in range(ROOM_COUNT):
        png(os.path.join(OUT, 'room%02d.png' % n), draw(n).rgb())
        items, tail, end = room_list(n)
        print(n, len(items), len(tail), 'ends %04x' % end, sorted({'%02x' % (i.code if isinstance(i, Item) else i[0]) for i in items}))
