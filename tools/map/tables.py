#!/usr/bin/env python3
"""Writes gfx/pictures.json from the original's own tables, and src/load/scenery.h.

The packed pictures of the rooms and the tiles of the walls cannot be in pictures.json. scenery()
lists them, in the order that data/scenery.msk and the pages from PAGE_SCENERY on have them.
"""
import json
import os

import scene
from orig import BANK, MAIN, MEM, PLACES, ROOT

PAGE_SCENERY, SCENERY_PAGES = 80, 8
TILES = 32


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def masked():
    """The pictures with an AND mask: {number in the table at 0xC544: (group, address, bytes, rows)}."""
    out = {2: ('thing', word(scene.GFX + 8), 2, 16)}
    for i in range(1, scene.OBJECT_COUNT):
        n = MEM[scene.OBJECTS + 8 * i + 7]
        out[n] = ('thing', word(scene.GFX + 4 * n), 2, 16)
    for i in range(scene.PEOPLE_COUNT):
        n = MEM[scene.PEOPLE + 8 * i + 5]
        out[n] = ('person', word(scene.GFX + 4 * n), 2, 32)
    for n in range(0x5E, 0x63):
        out[n] = ('smoke', word(scene.GFX + 4 * n), 2, 24)
    return dict(sorted(out.items()))


def scenery():
    """(number, cells wide, cells high, page, offset) of each packed picture. None crosses a page."""
    codes = {i.code for r in range(scene.ROOM_COUNT) for i in scene.room_list(r)[0]
             if isinstance(i, scene.Item) and i.code != 0xFB} | {1}
    sizes = {n: scene.unpack(n)[:2] for n in codes}
    free, out = [8192 - TILES * 256] + [8192] * (SCENERY_PAGES - 1), []
    for n in sorted(codes, key=lambda n: (-sizes[n][0] * sizes[n][1], n)):
        w, h = sizes[n]
        p = next(i for i, f in enumerate(free) if f >= w * h * 64)
        out.append((n, w, h, PAGE_SCENERY + p, 8192 - free[p]))
        free[p] -= w * h * 64
    return sorted(out)


def region(name, page, bank, first=0xC000, length=None):
    if bank == 'main':
        return {'name': name, 'page': page, 'first': '0x%04X' % MAIN[2], 'pieces': [{'file': 1, 'offset': MAIN[0], 'length': MAIN[1]}]}
    offset, size = PLACES[bank]
    return {'name': name, 'page': page, 'first': '0x%04X' % first,
            'pieces': [{'file': 1, 'offset': offset + first - 0xC000, 'length': length or size}]}


def picture(name, where, address, sets, width=None, height=None):
    out = {'id': name, 'region': where, 'address': '0x%04X' % address, 'kind': 'bitmap' if width else 'screen', 'sets': sets}
    if width:
        out.update(width_bytes=width, height=height)
    return out


def tables():
    pics = [picture('%s/%02x' % (g, n), 'main', a, ['common'], w, h) for n, (g, a, w, h) in masked().items()]
    pics += [picture('knight/%d' % f, 'main', scene.PLAYER + 96 * f, ['common'], 3, 32) for f in range(8)]
    pics += [picture('keepers/screen', 'keepers', 0xC000, ['keepers']), picture('tyme/screen', 'tyme', 0xE000, ['tyme'])]

    def group(name, where, page, pages, parts):
        return {'name': name, 'region': where, 'page': page, 'pages': pages, 'pictures': parts}
    return {
        'regions': [region('main', 48, 'main'), region('maps', 53, 3), region('talk', 55, 4), region('texts', 57, 6),
                    region('keepers', 59, 1, 0xC000, 6912), region('tyme', 59, 1, 0xE000, 6912)],
        'groups': [group('things', 'main', 70, 4, ['thing', 'person', 'smoke', 'knight']), group('maps', 'maps', 48, 0, []),
                   group('talk', 'talk', 48, 0, []), group('texts', 'texts', 48, 0, []),
                   group('keepers', 'keepers', 88, 6, ['keepers']), group('tyme', 'tyme', 88, 6, ['tyme'])],
        'sets': [{'name': 'common', 'first': 0, 'count': 128}] + [{'name': 'wall%d' % n, 'first': 128, 'count': 64} for n in range(8)]
                + [{'name': n, 'first': 0, 'count': 192} for n in ('keepers', 'tyme')],
        'pictures': pics, 'data': []}


HEADER = '''/* Written by tools/map/tables.py from the tables of the original. */
#ifndef SCENERY_H
#define SCENERY_H

#define PAGE_SCENERY %d
#define SCENERY_PAGES %d
#define SCENERY_FIRST 0x%02X
#define SCENERY_COUNT %d
/* The tiles of the walls are the first %d pictures of 256 bytes in PAGE_SCENERY. */
#define TILE_COUNT %d

/* For each picture from SCENERY_FIRST on: its page, and its offset / 64. 0: no such picture. */
#define SCENERY_PLACES { \\
%s }

/* The numbers of the pictures of things, people and smoke, in the order of pics.h. */
#define THING_FIRST_PIC PIC_THING_02
#define THING_NUMBERS { %s }

#endif
'''


def main():
    t = tables()
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write('{\n')
        for i, (k, v) in enumerate(t.items()):
            f.write(' "%s": [\n' % k + ',\n'.join('  ' + json.dumps(x) for x in v) + '\n ]' + (',' if i < len(t) - 1 else '') + '\n')
        f.write('}\n')
    places = {n: (p, o) for n, _, _, p, o in scenery()}
    first, last = min(places), max(places)
    rows = ['    { %d, %d }' % (places[n][0], places[n][1] // 64) if n in places else '    { 0, 0 }' for n in range(first, last + 1)]
    os.makedirs(os.path.join(ROOT, 'src', 'load'), exist_ok=True)
    with open(os.path.join(ROOT, 'src', 'load', 'scenery.h'), 'w') as f:
        f.write(HEADER % (PAGE_SCENERY, SCENERY_PAGES, first, last - first + 1, TILES, TILES, ', \\\n'.join(rows), ', '.join('0x%02X' % n for n in masked())))
    print(len(t['pictures']), 'pictures,', len(places), 'of rooms, pages', PAGE_SCENERY, 'to', max(p for p, _ in places.values()))


if __name__ == '__main__':
    main()
