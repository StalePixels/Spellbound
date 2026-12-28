#!/usr/bin/env python3
"""Writes tools/map/map.json: every known item of the original, with its place in the file.

The items come from the original's own tables and from the code that dis.py follows.
"""
import json
import os

import dis
import scene
import text
from orig import BANK, MAIN, MEM, PLACES, ROOT, SCREEN, TAPE, at

ITEMS = []


def word(a, memory=MEM):
    return memory[a] | memory[a + 1] << 8


def add(name, kind, address, length, bank=0, **more):
    offset = at(address, bank)
    assert offset >= 0 and length > 0, (name, hex(address), length)
    item = {'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}],
            'address': '0x%04X' % address}
    if bank:
        item['bank'] = bank
    item.update(more)
    ITEMS.append(item)
    return item


def tape():
    """The bytes of the container: the TZX header, then the header, flag and checksum of each block."""
    offset, n = 10, 0
    ITEMS.append({'id': 'tape/start', 'kind': 'tape', 'pieces': [{'file': 1, 'offset': 0, 'length': 10}]})
    while offset < len(TAPE):
        assert TAPE[offset] == 0x10, hex(offset)
        length = TAPE[offset + 3] | TAPE[offset + 4] << 8
        start = offset + 5
        header = length == 19
        ITEMS.append({'id': 'tape/%s%d' % ('header' if header else 'data', n), 'kind': 'tape', 'pieces': [
            {'file': 1, 'offset': offset, 'length': 5 + length} if header else {'file': 1, 'offset': offset, 'length': 6}]
            + ([] if header else [{'file': 1, 'offset': start + length - 1, 'length': 1}])})
        offset, n = start + length, n + 1
    assert offset == len(TAPE)
    ITEMS.append({'id': 'tape/basic', 'kind': 'basic', 'pieces': [{'file': 1, 'offset': 40, 'length': 514}]})
    ITEMS.append({'id': 'loading/screen', 'kind': 'screen', 'pieces': [{'file': 1, 'offset': SCREEN[0], 'length': SCREEN[1]}]})


def rooms():
    add('rooms/tiles', 'tiles', scene.TILES, 8 * 32, 3)
    for n in range(scene.ROOM_COUNT):
        add('rooms/map%02d' % n, 'tilemap', scene.TILE_MAP + 160 * n, 160, 3, width=16, height=10)
    lists = {}
    for n in range(scene.ROOM_COUNT):
        lists.setdefault(word(scene.ROOMS + 2 * n), []).append(n)
    for a, used in sorted(lists.items()):
        add('rooms/list%02d' % used[0], 'scenery', a, scene.room_list(used[0])[2] - a, rooms=used)


def pictures():
    packed, inks, solids = set(), set(), set()
    for n in range(scene.ROOM_COUNT):
        for i in scene.room_list(n)[0]:
            if isinstance(i, scene.Item):
                if i.code != 0xFB:
                    packed.add(i.code)
                inks.add(i.ink)
                solids.add(i.solid)
    # The code that locates a person draws picture 1.
    packed.add(1)
    for n in sorted(packed):
        a = word(scene.GFX + 4 * n + 2)
        w, h, _, end = scene.unpack(n)
        add('scenery/%02x' % n, 'packed', a, end - a, width=w, height=h, number=n)
    blocks = {}
    for table, name, used in ((scene.INKS, 'ink', inks), (scene.SOLIDS, 'solid', solids)):
        for n in sorted(used):
            a = word(table + 4 * n + 2)
            blocks.setdefault((a, scene.runs(table, n)[3] - a), []).append('%s%02x' % (name, n))
    for (a, length), used in sorted(blocks.items()):
        add('blocks/' + used[0], 'runs', a, length, used_as=used)
    masked = {}
    for i in range(1, scene.OBJECT_COUNT):
        masked[MEM[scene.OBJECTS + 8 * i + 7]] = (2, 2, 'thing')
    for i in range(scene.PEOPLE_COUNT):
        masked[MEM[scene.PEOPLE + 8 * i + 5]] = (2, 4, 'person')
    masked.update({n: (2, 3, 'smoke') for n in range(0x5E, 0x64)})
    masked[2] = (2, 2, 'menu')
    seen = {}
    for n, (w, h, group) in sorted(masked.items()):
        for part, a in (('pixels', word(scene.GFX + 4 * n)), ('mask', word(scene.GFX + 4 * n + 2))):
            if a in seen:       # some objects have one mask, and picture 2 is its own mask
                seen[a].setdefault('used_as', []).append('%02x-%s' % (n, part))
                continue
            seen[a] = add('%s/%02x-%s' % (group, n, part), 'bitmap', a, w * h * 8, width_bytes=w, height=h * 8, rows='top-down')
    for f in range(8):
        for part, a in (('pixels', scene.PLAYER), ('mask', scene.PLAYER_AND)):
            add('knight/%d-%s' % (f, part), 'bitmap', a + 96 * f, 96, width_bytes=3, height=32, rows='top-down')
    add('font/text', 'font', 0xB700, 0x400)
    add('font/tiles', 'font', 0xBB00, 0x300)
    for n, name in enumerate(('finders', 'tyme')):
        add('advert/' + name, 'screen', 0xC000 + 0x2000 * n, 6912, 1)


def texts():
    for bank, (start, stop) in text.TEXTS.items():
        a = start
        while a < stop:
            end = text.read(bank, a)[1]
            if end - a > 1 or BANK[bank][a - 0xC000]:
                add('text%d/%04x' % (bank, a), 'text', a, end - a, bank)
            else:
                add('text%d/%04x' % (bank, a), 'empty text', a, 1, bank)
            a = end
        end = text.nth(bank, stop, 110)     # both dictionaries have the same 110 words
        add('text%d/words' % bank, 'dictionary', stop, end - stop, bank)


def music():
    m = bytes(0xC000) + BANK[4]
    add('music/code', 'code', 0xC000, 0xC175 - 0xC000, 4)
    add('music/notes', 'words', 0xC175, 0xC201 - 0xC175, 4)
    parts = {}
    for name, a in (('low', 0xC201), ('high', 0xC21F)):
        end = a
        while word(end, m) != 0xFFFF:
            parts[word(end, m)] = True
            end += 2
        add('music/list-' + name, 'words', a, end + 2 - a, 4)
    ends = {}
    for a in sorted(parts):
        end = a
        while m[end] != 0xFF:
            end += 2
        if end in ends:         # the part is the last notes of a longer one
            ends[end].setdefault('starts_at', []).append('0x%04X' % a)
        else:
            ends[end] = add('music/part-%04x' % a, 'tune', a, end + 1 - a, 4)


def tables():
    for name, a, length in (
            ('lines', 0x6680, 384), ('commands', 0x9712, 48), ('player', 0x9742, 8), ('carried', 0x974A, 50),
            ('people-at', 0x977C, 24), ('objects-at', 0x9794, 150), ('links', 0x982A, 114), ('jump', 0x989C, 17),
            ('windows', 0x98AD, 0x99D5 - 0x98AD), ('numbers', 0x99D5, 8), ('people', 0x99DD, 64), ('objects', 0x9A1D, 400),
            ('places', 0x9BAD, 114), ('rooms', 0x9C1F, 114), ('inks', scene.INKS, 4 * 32), ('solids', scene.SOLIDS, 4),
            ('people-ask', 0xA6E4, 8), ('digits', 0xA6EC, 10), ('handlers', 0xA6F6, 114), ('minutes', 0xAAB2, 56),
            ('keys', 0xAF0D, 40), ('balls', 0x8EE6, 32), ('home', 0x8529, 9), ('summon', 0x864F, 36), ('happy', 0x7F5C, 7),
            ('title', 0x6BA1, 0x6D27 - 0x6BA1), ('pictures', scene.GFX, 4 * 0x6E)):
        add('table/' + name, 'table', a, length)


def code():
    """The runs of code that dis.py reaches, without the bytes that a table above has."""
    for name, a, length in (('banks', 0x6B39, 7), ('refuses', 0x6AD9, 14), ('orders', 0x7E06, 12), ('helps', 0x7EB3, 16),
                            ('spells', 0x8172, 14), ('object-name', 0x8B39, 2), ('person-name', 0x8B4C, 4), ('keys-shown', 0xAEFD, 16)):
        add('table/' + name, 'table', a, length)
    listing, _, _ = dis.trace(dis.ENTRIES)
    taken = set()
    for i in ITEMS:
        for p in i['pieces']:
            taken.update(range(p['offset'], p['offset'] + p['length']))
    used = sorted({at(pc + i, bank) for (bank, pc), (n, _, _) in listing.items() if bank == 0 for i in range(n)} - taken)
    start = None
    for i, o in enumerate(used):
        if start is None:
            start = o
        if i + 1 == len(used) or used[i + 1] != o + 1:
            a = start - MAIN[0] + MAIN[2]
            add('code/%04x' % a, 'code', a, o + 1 - start)
            start = None


# Data that no code of the game reads: older copies of texts and code, and zeros.
UNUSED = ((3, 0xE4A0, 7008), (4, 0xC2A3, 2), (4, 0xC63D, 451), (4, None, 0), (6, None, 0), (0, 0xB33C, 964), (0, 0xBE00, 513),
          (0, 0xC075, 1231), (0, 0xEDBB, 3129), (1, 0xDB00, 1280), (1, 0xFB00, 1280))


def unused():
    ends = {bank: text.nth(bank, stop, 110) for bank, (_, stop) in text.TEXTS.items()}
    for bank, a, length in UNUSED:
        if a is None:
            a = ends[bank]
            length = 0x10000 - a
        add('unused/%d-%04x' % (bank, a), 'unused', a, length, bank)


if __name__ == '__main__':
    for f in (tape, rooms, pictures, texts, music, tables, unused, code):
        f()
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')
