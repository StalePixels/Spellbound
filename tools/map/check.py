#!/usr/bin/env python3
"""Decodes every item of map.json into build/map/items/, and lists what is in no item.

It stops when an item is outside the file, when two items share a byte, or when an item does not
decode to its own end.
"""
import json
import os
import sys

import scene
import text
from orig import MAIN, OUT, PLACES, ROOT, TAPE, png

DIR = os.path.join(OUT, 'items')


def bits(data, width):
    return [[(255,) * 3 if data[y * width + (x >> 3)] >> (7 - (x & 7)) & 1 else (0,) * 3 for x in range(width * 8)]
            for y in range(len(data) // width)]


def screen(data):
    return bits(b''.join(data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(192)), 32)


def runs(data):
    """The length of pairs of count and value with a 0 at their end."""
    at = 0
    while data[at]:
        at += 2
    return at + 1


def decode(item, data):
    """Writes the item, or gives the reason why it cannot be right."""
    kind, path = item['kind'], os.path.join(DIR, item['id'].replace('/', '-'))
    if kind == 'screen':
        png(path + '.png', screen(data))
    elif kind == 'bitmap':
        if len(data) != item['width_bytes'] * item['height']:
            return 'the size is not width by height'
        png(path + '.png', bits(data, item['width_bytes']))
    elif kind == 'font':
        cells = [data[i:i + 8] for i in range(0, len(data), 8)]
        png(path + '.png', bits(b''.join(cells), 1))
    elif kind == 'packed':
        out, i, size = bytearray(), 0, item['width'] * item['height'] * 8
        while len(out) < size:
            if data[i] in (0, 255):
                out += data[i:i + 1] * data[i + 1]
                i += 1
            else:
                out.append(data[i])
            i += 1
        if len(out) != size or i != len(data):
            return 'the packed data does not end with the picture'
        w = item['width']
        png(path + '.png', bits(bytes(out[(y >> 3) * w * 8 + x * 8 + (y & 7)] for y in range(item['height'] * 8) for x in range(w)), w))
    elif kind == 'runs':
        if runs(data) != len(data):
            return 'the runs do not end with the item'
    elif kind == 'tilemap':
        if max(data) >= 32:
            return 'a tile that does not exist: %d' % max(data)
    elif kind == 'tune':
        if len(data) % 2 == 0 or data[-1] != 255 or 255 in data[:-1:2] or 0 in data[1::2]:
            return 'not pairs of note and length'
    elif kind == 'text':
        bank, a = item['bank'], int(item['address'], 16)
        words, end = text.read(bank, a)
        if end - a != len(data):
            return 'the text does not end with the item'
        with open(os.path.join(DIR, 'texts%d.txt' % bank), 'a') as f:
            f.write('%04x %s\n' % (a, words))
    return None


def main():
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json')) as f:
        items = json.load(f)
    os.makedirs(DIR, exist_ok=True)
    for name in os.listdir(DIR):
        os.remove(os.path.join(DIR, name))
    owner, errors = [None] * len(TAPE), []
    if len({i['id'] for i in items}) != len(items):
        errors.append('two items have one id')
    for item in items:
        data = b''
        for p in item['pieces']:
            o, n = p['offset'], p['length']
            if n < 1 or o < 0 or o + n > len(TAPE):
                errors.append(item['id'] + ': outside the file')
                continue
            data += TAPE[o:o + n]
            for i in range(o, o + n):
                if owner[i]:
                    errors.append('%s: shares offset %d with %s' % (item['id'], i, owner[i]))
                    break
                owner[i] = item['id']
        why = decode(item, data)
        if why:
            errors.append(item['id'] + ': ' + why)
    for n in range(scene.ROOM_COUNT):
        scene.draw(n)
    start, free = None, 0
    for i, o in enumerate(owner + ['end']):
        if o is None and start is None:
            start = i
        elif o is not None and start is not None:
            where = next(('%d:%04x' % (b, start - p + 0xC000) for b, (p, s) in PLACES.items() if p <= start < p + s),
                         '0:%04x' % (start - MAIN[0] + MAIN[2]))
            data = TAPE[start:i]
            print('in no item: %d:%d at %s%s' % (start, i - start, where, ', all %02x' % data[0] if len(set(data)) == 1 else ''))
            free += i - start
            start = None
    print(len(items), 'items,', free, 'of', len(TAPE), 'bytes in no item')
    for e in errors:
        print('error:', e)
    return bool(errors)


if __name__ == '__main__':
    sys.exit(main())
