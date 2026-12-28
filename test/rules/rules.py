#!/usr/bin/env python3
"""Compares src/rules with the original on MAME's 128K Spectrum.

usage: rules.py [-n COUNT] [KIND ...]      command, tick, walk
Each case starts from a new game with some bytes changed by chance. Both programs then get the
same choices or keys. The windows, texts, numbers and answers must come in the same order, and
all of the state must be the same at the end. original.sh says what it needs.
"""
import os
import random
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import scene  # noqa: E402

M = scene.MEM
# What the original writes when it draws a room: the top of the screen, the lift, a name.
ROOM_TEXTS = {'c319', 'c3f1', 'c36b', '71e6'}


def lines(path, kind):
    """The cases of a log, without what a drawn room writes."""
    out, held = [], None
    with open(path) as f:
        for line in f:
            w = line.split()
            if w[0] == 'way':       # how the compass looks is not in the original's log
                continue
            if w[0] == 'case':
                out.append([])
                continue
            if kind == 'walk' and w[0] not in ('at', 'state', 'stop'):
                continue
            if w[0] == 'text' and (w[2] in ROOM_TEXTS or 'deb6' <= w[2] < 'e0b7' and w[1] == '6'):
                held = None
                continue
            if held:
                out[-1].append(held)
                held = None
            if w[0] == 'window' and w[1] == '1':
                held = 'window 1'
            elif out:
                out[-1].append(' '.join(w))
    return out


def put(r, a, *v):
    r.extend(f'{a + i:x} {b & 255:x}' for i, b in enumerate(v))


def people(r, rnd, room):
    low = rnd.random() < .3
    for i in range(8):
        p = 0x62CA + 8 * i
        if i < 7 or rnd.random() < .5:
            if rnd.random() < .6:
                put(r, 0x6344 + 3 * i, room, rnd.choice([4, 10, 16, 20]), 19)
        put(r, p, *([rnd.randint(1, 60) for _ in range(3)] if low else [rnd.randint(45, 100) for _ in range(3)]), rnd.randint(0, 100) | rnd.choice([0, 128]))
        put(r, p + 6, rnd.choice([0, 20, 100]) | rnd.choice([0, 0, 0, 128]))


COMMANDS = ('pick up', 'drop', 'take', 'give', 'examine', 'command', 'locate', 'teleport', 'read', 'throw', 'cast', 'blow', 'wear',
            'lift', 'call')
SPELLS = ('crystals', 'candle', 'liquid', 'fumes', 'project', 'release', 'quit')


def line_of(command, room, carried, worn, magic):
    """The line that a command has on the menu, or None."""
    kind, more = 0, 0
    for t in carried:
        kind |= M[scene.OBJECTS + 8 * t]
        more |= M[scene.OBJECTS + 8 * t + 1]
    there = [True] * 5 + [7 in carried, bool(room) and 6 in carried, 48 in carried, kind & 32, more & 0xE0, magic, kind & 64,
                          more & 8 or worn, not room, room % 8 == 1]
    n = COMMANDS.index(command)
    return sum(map(bool, there[:n])) if there[n] else None


def done_case(r, spells, deeds, wants):
    put(r, 0x6465, spells)
    put(r, 0x648B, *deeds)
    return f'command {wants}', r


def command_case(rnd):
    """A room with people and things in it. Half of the cases have what a deed of the story needs, or most of it."""
    r = []
    story = rnd.choice(['', 'spell', 'spell', 'people', 'help', 'help', 'throw', 'crystal', 'horn', 'home', 'home', 'give', 'read', 'lift'])
    room = rnd.choice([0, 1, 9, 17, 25, 29, 42, 46, 33, 49, 21] + list(range(57)))
    carried, worn = rnd.sample(range(1, 50), rnd.randint(0, 5)), []
    for t in rnd.sample([12, 32, 47, 24, 27, 13], rnd.randint(0, 4)):
        if t not in carried:
            worn.append(t)
    magic, wants, near, spells, deeds = rnd.choice([100, 100, rnd.randint(0, 100)]), '', [27, 34], rnd.choice([0, 1, 2, 7]), (rnd.randint(0, 7), rnd.randint(0, 3))
    command = rnd.choice(COMMANDS)
    if story == 'spell':
        n = rnd.randrange(7)
        carried = {1: [33], 3: [46, 19], 4: [6]}.get(n, [5]) + rnd.choice([[], [7]])
        worn, magic, command = [12, 32] + rnd.choice([[], [47]]), rnd.choice([100, 100, 40]), 'cast'
        wants = f',{n}'
        spells = 15 if n == 5 else 0
        deeds = (rnd.choice([0, 0, 7]), rnd.choice([0, 0, 3]) if n != 5 else 1)
    elif story in ('people', 'help'):
        carried, command = [7], 'command'
        wants = f',_,{3 if story == "help" else rnd.choice([0, 1, 2, 4, 5])}'
        if story == 'help':
            room = rnd.choice([0, 9, 29, 42, 46, 21])
    elif story == 'throw':
        carried, command = rnd.sample([5, 10, 20, 4, 16, 3, 8, 13, 46], 5), 'throw'
    elif story == 'crystal':
        carried, command, spells = rnd.sample([21, 22, 23], rnd.randint(1, 3)), 'throw', rnd.choice([1, 1, 1, 0])
        near = []
    elif story in ('horn', 'home'):
        carried, command = [38], 'blow'
        deeds = (rnd.randint(0, 1), rnd.randint(0, 1))
        if story == 'home':
            spells, deeds, worn, magic = 31, (1, 1), [12, 32], 100
    elif story == 'give':
        command = rnd.choice(['give', 'take', 'take', 'locate', 'blow', 'wear', 'pick up'])
        carried = rnd.sample([24, 3, 11, 8, 40, 36, 5, 26, 10], 5 if command == 'give' else 1) + ([6] if command == 'locate' else [39, 1] if command == 'blow' else [])
        if command == 'wear':
            carried, wants = carried + rnd.choice([[], [13, 47]]), f',{rnd.randint(0, 1)}'
            worn = rnd.choice([[], [12, 32, 24, 27, 33]])
    elif story == 'read':
        carried, command = rnd.choice([[1, 33], [33, 14], [13, 15], [41], [43], [37], [6], [13], [5]]), 'read'
    elif story == 'lift':
        room, command = rnd.choice([(0, 'lift'), (1, 'call'), (17, 'call'), (12, 'teleport')])
        carried = [48]
    worn = [t for t in worn if t not in carried]
    n = line_of(command, room, carried, worn, magic)
    wants = f'{n}{wants}' if n is not None else '_'
    put(r, 0x5C95, room)
    put(r, 0x62C2, rnd.choice([100, 100, rnd.randint(2, 100)]), rnd.randint(0, 100), rnd.randint(0, 100), magic)
    put(r, 0x6312, *(carried + [0] * (5 - len(carried))))
    put(r, 0x6317, *(worn + [0] * (5 - len(worn))))
    x = rnd.randint(20, 220)
    people(r, rnd, room)
    here = range(8) if story == 'help' else (0, 3) if story in ('spell', 'crystal') else ()
    for i in here:
        put(r, 0x6344 + 3 * i, room, 8, 19)
    if story in ('help', 'home') or rnd.random() < .3:
        for i in range(8):
            if rnd.random() < .8:
                put(r, 0x62CA + 8 * i, rnd.randint(50, 100), rnd.randint(40, 100), rnd.randint(40, 100), rnd.randint(0, 100) | 128)
                put(r, 0x62D0 + 8 * i, 20)
    if story in ('horn', 'home', 'spell'):
        for i in range(8) if story != 'spell' else (1, 2, 4, 5):
            if rnd.random() < .85:
                put(r, 0x6344 + 3 * i, rnd.choice([(room + 9) % 57, 99, 99, 100, (room + 9) % 57]), 8, 19)
    for i in range(8):
        n = rnd.choice([0, 0, 1, 2, 5])
        if n:
            put(r, 0x631C + 5 * i, *(rnd.sample(range(1, 50), n) + [0] * (5 - n)))
    if rnd.random() < .5:
        put(r, 0x6326, 10, 11, 0)
    if rnd.random() < .7:
        put(r, 0x632B, 6, 0)
    if rnd.random() < .5:
        i, t = rnd.choice([(1, 3), (2, 5), (2, 26), (3, 2), (4, 8), (4, 29), (5, 40), (6, 36), (6, 18)])
        put(r, 0x631C + 5 * i, t, 0)
    if story == 'crystal':
        put(r, 0xE420, rnd.choice([0x7F, 0x67, 0x4F, 0x57]))
        wants += f',{rnd.randint(0, 2)},0'
    if command == 'take' and rnd.random() < .5:
        put(r, 0x631C, 24, 0)
        put(r, 0x6344 + 3, room, 8, 19)
        put(r, 0x6321, 3, 0)
    if rnd.random() < .06 and story == '':
        for i in range(8):
            put(r, 0x6344 + 3 * i, 99)
        near = []
    y = 152
    rare = rnd.random()
    if story == '' and rare < .5:           # answers that chance hardly finds
        n = rnd.randrange(6)
        if n < 3:
            wants, near = '0', []
            for i in range(50):
                put(r, 0x635C + 3 * i, 99)
            if n:
                put(r, 0x635C + 3 * 34, room, (x >> 3) + 9 * (n == 1), (y >> 3) + 3)
            put(r, 0x630A, x, y)
            return done_case(r, spells, deeds, wants)
        if n == 3:
            put(r, 0x6312, 5, 10, 0, 0, 0)
            wants = '1'
        elif n == 4:
            put(r, 0x6312, 3, 9, 0, 0, 0)
            put(r, 0x6344 + 3, room, 8, 19)
            put(r, 0x62D2, 3, 90)
            put(r, 0x6321, 0, 0, 0, 0, 0)
            wants = '3'
        elif room:
            put(r, 0x6312, 6, 0, 0, 0, 0)
            put(r, 0x6344 + 3, 0, 8, 19)
            wants = f'{line_of("locate", room, [6], worn, magic)},1'
    if story == 'help' and room in (9, 29):
        put(r, 0x6484, rnd.choice([0, 2]) if room == 29 else 0)
        for i in (1, 5):
            put(r, 0x62CA + 8 * i, 90, 90, 90, 200)
            put(r, 0x62D0 + 8 * i, 20)
        wants = f'{line_of("command", room, carried, worn, magic)},{rnd.choice([1, 5])},3'
    put(r, 0x630A, x, y)
    for i in rnd.sample(range(1, 50), 6) + near:
        if rnd.random() < .8 and i not in carried and i not in worn:
            put(r, 0x635C + 3 * i, room, max(0, (x >> 3) + rnd.randint(-2, 2)), (y >> 3) + 3)
    put(r, 0x63EF, rnd.choice([99, 30, 5]), 8, 22)
    put(r, 0x6465, spells)
    put(r, 0x6484, rnd.choice([0, 0, 0, 1, 2, 2, 3, 31]))
    put(r, 0x648B, *deeds)
    put(r, 0x649B, rnd.choice([48, rnd.randint(1, 47)]))
    put(r, 0x5C79, rnd.choice([3, rnd.randint(0, 127)]))
    put(r, 0x9A50, rnd.choice([0x8B, 0x8F, 11, 15]))
    if spells == 31:
        done = rnd.randint(0, 7)
        put(r, 0x6490, done)
        i = M[0x8529 + done]
        if story == 'home':     # the next one in the order, most times
            put(r, 0x6344 + 3 * i, (room + 9) % 57, 8, 19)
            wants += f',_,{i}' if rnd.random() < .8 else ''
    return f'command {wants}', r


def tick_case(rnd):
    r = []
    put(r, 0x649B, rnd.randint(2, 48), rnd.randint(0, 4), rnd.randint(0, 59), rnd.randint(0, 49))
    put(r, 0x5C95, rnd.randint(0, 56))
    put(r, 0x5C76, rnd.randint(0, 255), rnd.randint(0, 255))
    put(r, 0x62C5, rnd.randint(0, 100))
    put(r, 0x6484, rnd.randint(0, 1))
    put(r, 0x648B, rnd.randint(0, 1), rnd.randint(0, 1))
    put(r, 0x6499, rnd.randint(0, 7))
    put(r, 0x9A50, rnd.choice([0x8B, 13, 15, 0xFE]))
    if rnd.random() < .5:
        put(r, 0x6317, 12)
    people(r, rnd, rnd.randint(1, 56))
    for i in range(8):
        put(r, 0x62CA + 8 * i, rnd.randint(1, 100))
        if rnd.random() < .5:
            put(r, 0x6344 + 3 * i, rnd.choice([99, 100, rnd.randint(1, 56)]), 2 * rnd.randint(1, 14), 19)
    return f'tick {rnd.choice([8000, 9000, 3001])}', r


def walk_case(rnd):
    r = []
    put(r, 0x5C95, rnd.randint(0, 56))
    put(r, 0x630A, 8 * rnd.randint(4, 24), rnd.choice([152, 88, 64]))
    put(r, 0x62C2, 100)
    put(r, 0x6317, rnd.choice([0, 47]), 0)
    put(r, 0x6312, rnd.choice([0, 16, 33]), 0)
    put(r, 0x648B, rnd.choice([0, 2, 4]), rnd.choice([0, 2, 2]))
    for i in range(50):
        put(r, 0x635C + 3 * i, 99)
    for i in range(8):
        put(r, 0x6344 + 3 * i, 99)
    keys = ''.join(rnd.choice(['L', 'R', 'l', 'r', 'U', '.', 'LLL', 'RRR', 'lll', 'rrr', 'LLLLLLLL', 'RRRRRRRR']) for _ in range(30))
    return f'walk {keys}', r


def run(job):
    kind, seed, count = job
    rnd = random.Random(f'{kind}{seed}')
    make = {'command': command_case, 'tick': tick_case, 'walk': walk_case}[kind]
    name = os.path.join(OUT, f'{kind}{seed}')
    with open(name + '.cases', 'w') as f:
        for _ in range(count):
            head, sets = make(rnd)
            f.write(f'case {rnd.randint(1, 1 << 30)} {head}\n' + ''.join(s + '\n' for s in sets) + 'go\n')
    env = dict(os.environ, SPELL_CASES=name + '.cases', SPELL_SOLIDS=os.path.join(OUT, 'solids'),
               SPELL_TAPE=os.path.join(ROOT, 'original', 'Spellbound - 128k.tzx'))
    said = subprocess.run([os.path.join(HERE, 'original.sh'), name + '.orig', '3000', '@' + os.path.join(HERE, 'cases.lua')],
                          env=env, capture_output=True, text=True).stdout
    with open(name + '.cases') as i, open(name + '.ours', 'w') as o:
        subprocess.run([os.path.join(OUT, 'host')], env=env, stdin=i, stdout=o, check=True)
    theirs, ours = lines(name + '.orig', kind), lines(name + '.ours', kind)
    bad = [n for n in range(count) if n >= len(theirs) or n >= len(ours) or theirs[n] != ours[n]]
    text = f'{kind} {seed}: {count - len(bad)} of {count} equal {said}'
    for n in bad[:3]:
        a, b = (theirs[n] if n < len(theirs) else []), (ours[n] if n < len(ours) else [])
        k = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
        text += f'\n  case {n} line {k}: after {a[max(0, k - 4):k]}'
        x, y = (a[k] if k < len(a) else '-'), (b[k] if k < len(b) else '-')
        if x.startswith('state') and y.startswith('state'):
            text += ' state at ' + ', '.join(f'+{i:x}: {x[6 + 2 * i:8 + 2 * i]} not {y[6 + 2 * i:8 + 2 * i]}'
                                              for i in range(len(x) // 2) if x[6 + 2 * i:8 + 2 * i] != y[6 + 2 * i:8 + 2 * i])[:300]
        else:
            text += f'\n    original {x}\n    ours     {y}'
    return text, not bad


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'solids'), 'wb') as f:
        for n in range(57):
            f.write(scene.draw(n, False).solid)
    src = os.path.join(ROOT, 'src')
    subprocess.run(['cc', '-DHOST', '-O1', '-Wall', '-Wextra', '-I' + src, '-I' + src + '/rules', '-o', os.path.join(OUT, 'host'),
                    os.path.join(HERE, 'host.c')] + [os.path.join(src, 'rules', n) for n in os.listdir(os.path.join(src, 'rules')) if n.endswith('.c')], check=True)
    args = sys.argv[1:]
    sizes = {'command': 60, 'tick': 4, 'walk': 12}
    if args[:1] == ['-n']:
        sizes = dict.fromkeys(sizes, int(args[1]))
        args = args[2:]
    kinds = args or ['command', 'tick', 'walk']
    first = int(os.environ.get('SPELL_FIRST', '0'))
    seeds = int(os.environ.get('SPELL_SEEDS', '4'))
    with ThreadPoolExecutor(4) as pool:     # none of them has sound
        results = list(pool.map(run, [(k, s, sizes[k]) for k in kinds for s in range(first, first + seeds)]))
    print('\n'.join(t for t, _ in results))
    sys.exit(not all(ok for _, ok in results))
