#!/usr/bin/env python3
"""Lists the original's code by following it from its entry points.

usage: dis.py [BANK:ADDRESS ...]    more entry points, in hexadecimal
Writes build/map/code.lst: code with the callers of each label, and the ranges
that no code reaches. An address from 0xC000 up is in the bank of the entry.
"""
import os
import sys

from orig import MEM as MAIN, OUT, START, view

# Places that only a pointer or a patched call reaches: (bank, address).
ENTRIES = [(0, 0x6800), (0, START), (4, 0xC000), (4, 0xC003), (4, 0xC006), (0, 0xA768), (0, 0xA48A), (0, 0x6A97), (0, 0x6AA3), (0, 0x94AD), (0, 0x6A8D), (0, 0x8801), (0, 0xB0F4), (0, 0xB056), (0, 0x8AC9), (0, 0x8980), (0, 0x8A4D), (0, 0xC015), (0, 0x6ACD), (0, 0x6AD3)]
# Tables of code: address, entries.
for _at, _n in ((0x9722, 16), (0xA6F6, 57), (0xA6E4, 4), (0x7E06, 6), (0x7EB3, 8), (0x8172, 7)):
    ENTRIES += [(0, MAIN[_at + 2 * i] | MAIN[_at + 2 * i + 1] << 8) for i in range(_n)]
# A call to MESSAGE has the number of a window after it and does not come back.
MESSAGE = 0xB17E
MEM = view(0)

R = ['b', 'c', 'd', 'e', 'h', 'l', '(hl)', 'a']
RP = ['bc', 'de', 'hl', 'sp']
RP2 = ['bc', 'de', 'hl', 'af']
CC = ['nz', 'z', 'nc', 'c', 'po', 'pe', 'p', 'm']
ALU = ['add a,', 'adc a,', 'sub ', 'sbc a,', 'and ', 'xor ', 'or ', 'cp ']
ROT = ['rlc', 'rrc', 'rl', 'rr', 'sla', 'sra', 'sll', 'srl']


def decode(pc):
    """(length, text, target, kind, data address). kind: '', 'call', 'jump', 'cond', 'stop'."""
    start, prefix = pc, ''

    def byte():
        nonlocal pc
        pc += 1
        return MEM[(pc - 1) & 65535]

    def word():
        low = byte()
        return low | byte() << 8

    op = byte()
    while op in (0xDD, 0xFD):
        prefix = 'ix' if op == 0xDD else 'iy'
        op = byte()
    text, target, kind, ref = '', None, '', None
    disp = None

    def r(n, pair=None):
        nonlocal disp
        if prefix and n == 6:
            if disp is None:
                disp = byte()
            return '(%s%+d)' % (prefix, disp - 256 if disp > 127 else disp)
        if prefix and n in (4, 5) and pair != 6:
            return prefix + 'hl'[n - 4]
        return R[n]

    def rp(n, table=RP):
        return prefix if prefix and n == 2 else table[n]

    x, y, z = op >> 6, op >> 3 & 7, op & 7
    if op == 0xCB:
        if prefix:
            disp = byte()
        op = byte()
        x, y, z = op >> 6, op >> 3 & 7, op & 7
        arg = r(6) if prefix else R[z]
        text = '%s %s' % (ROT[y], arg) if x == 0 else '%s %d,%s' % (['', 'bit', 'res', 'set'][x], y, arg)
    elif op == 0xED:
        op = byte()
        x, y, z = op >> 6, op >> 3 & 7, op & 7
        text = 'db ed,%02x' % op
        if x == 1:
            if z == 0:
                text = 'in %s,(c)' % R[y]
            elif z == 1:
                text = 'out (c),%s' % R[y]
            elif z == 2:
                text = '%s hl,%s' % ('adc' if y & 1 else 'sbc', RP[y >> 1])
            elif z == 3:
                ref = word()
                text = 'ld %s,($%04x)' % (RP[y >> 1], ref) if y & 1 else 'ld ($%04x),%s' % (ref, RP[y >> 1])
            elif z == 4:
                text = 'neg'
            elif z == 5:
                text, kind = 'reti' if y == 1 else 'retn', 'stop'
            elif z == 6:
                text = 'im %d' % [0, 0, 1, 2][y & 3]
            else:
                text = ['ld i,a', 'ld r,a', 'ld a,i', 'ld a,r', 'rrd', 'rld', 'nop', 'nop'][y]
        elif x == 2 and z < 4 and y > 3:
            text = ['ld', 'cp', 'in', 'out' if y > 5 else 'ot'][z] + ['i', 'd', 'ir', 'dr'][y - 4]
    elif x == 0:
        if z == 0:
            if y < 2:
                text = ['nop', "ex af,af'"][y]
            else:
                d = byte()
                target = (pc + (d - 256 if d > 127 else d)) & 65535
                kind = 'jump' if y == 3 else 'cond'
                text = ['djnz ', 'jr ', 'jr nz,', 'jr z,', 'jr nc,', 'jr c,'][y - 2] + '$%04x' % target
        elif z == 1:
            if y & 1:
                text = 'add %s,%s' % (rp(2), rp(y >> 1))
            else:
                ref = word()
                text = 'ld %s,$%04x' % (rp(y >> 1), ref)
        elif z == 2:
            if y < 4:
                text = ['ld (bc),a', 'ld a,(bc)', 'ld (de),a', 'ld a,(de)'][y]
            else:
                ref = word()
                text = ['ld ($%04x),{0}', 'ld {0},($%04x)', 'ld ($%04x),a', 'ld a,($%04x)'][y - 4] % ref
                text = text.format(rp(2))
        elif z == 3:
            text = '%s %s' % ('dec' if y & 1 else 'inc', rp(y >> 1))
        elif z in (4, 5):
            text = '%s %s' % ('inc' if z == 4 else 'dec', r(y))
        elif z == 6:
            a = r(y)
            text = 'ld %s,$%02x' % (a, byte())
        else:
            text = ['rlca', 'rrca', 'rla', 'rra', 'daa', 'cpl', 'scf', 'ccf'][y]
    elif x == 1:
        text = 'halt' if op == 0x76 else 'ld %s,%s' % (r(y, z), r(z, y))
    elif x == 2:
        text = ALU[y] + r(z)
    elif z == 0:
        text = 'ret ' + CC[y]
    elif z == 1:
        if y & 1:
            text = ['ret', 'exx', 'jp (%s)' % rp(2), 'ld sp,%s' % rp(2)][y >> 1]
            kind = 'stop' if y in (1, 5) else ''
        else:
            text = 'pop ' + rp(y >> 1, RP2)
    elif z == 2:
        target, kind = word(), 'cond'
        text = 'jp %s,$%04x' % (CC[y], target)
    elif z == 3:
        if y == 0:
            target, kind = word(), 'jump'
            text = 'jp $%04x' % target
        elif y == 2:
            text = 'out ($%02x),a' % byte()
        elif y == 3:
            text = 'in a,($%02x)' % byte()
        else:
            text = {4: 'ex (sp),' + rp(2), 5: 'ex de,hl', 6: 'di', 7: 'ei'}[y]
    elif z == 4:
        target, kind = word(), 'call'
        text = 'call %s,$%04x' % (CC[y], target)
    elif z == 5:
        if y & 1:
            target, kind = word(), 'call'
            text = 'call $%04x' % target
        else:
            text = 'push ' + rp(y >> 1, RP2)
    elif z == 6:
        text = ALU[y] + '$%02x' % byte()
    else:
        text = 'rst $%02x' % (y * 8)
    return pc - start, text, target, kind, ref


def trace(entries):
    global MEM
    code, callers, refs, todo = {}, {}, {}, list(entries)
    while todo:
        bank, pc = todo.pop()
        MEM = view(bank)
        while (bank if pc >= 0xC000 else 0, pc) not in code and 0x6680 <= pc < 65536:
            key = (bank if pc >= 0xC000 else 0, pc)
            n, text, target, kind, ref = decode(pc)
            code[key] = (n, text, MEM[pc:pc + n].hex())
            if ref is not None:
                refs.setdefault(ref, []).append(key)
            if target is not None:
                callers.setdefault((bank if target >= 0xC000 else 0, target), []).append(key)
                todo.append((bank, target))
            if kind in ('jump', 'stop') or target == MESSAGE:
                break
            pc += n
    return code, callers, refs


if __name__ == '__main__':
    entries = ENTRIES + [tuple(int(x, 16) for x in a.split(':')) for a in sys.argv[1:]]
    code, callers, refs = trace(entries)
    end = None
    with open(os.path.join(OUT, 'code.lst'), 'w') as f:
        for key in sorted(code):
            bank, pc = key
            n, text, raw = code[key]
            if end is not None and (bank, pc) != end:
                f.write('\n; data %x:%04x-%04x (%d)\n\n' % (bank, end[1], pc - 1, pc - end[1]))
            if key in callers:
                f.write('L%04x:  ; from %s\n' % (pc, ' '.join('%x:%04x' % c if c[0] else '%04x' % c[1] for c in sorted(callers[key]))))
            f.write('  %04x  %-12s %s\n' % (pc, raw, text))
            end = (bank, pc + n)
        f.write('\n; references\n')
        for a in sorted(refs):
            f.write('; %04x: %s\n' % (a, ' '.join('%x:%04x' % p for p in sorted(refs[a]))))
    print(len(code), 'instructions,', sum(c[0] for c in code.values()), 'bytes')
