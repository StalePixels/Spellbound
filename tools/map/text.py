#!/usr/bin/env python3
"""The original's texts: bytes with words from two dictionaries.

read(bank, address) gives (text, end). usage: text.py    prints every text.
"""
from orig import view

VIEW = {6: view(6), 4: view(4)}
# In each bank: entries for the codes 0x5B to 0xBE, and for 0xBF and more.
WORDS = {6: (0xE8F9, 0xEC4D), 4: (0xCB49, 0xCE9D)}
TEXTS = {6: (0xC000, 0xE8F9), 4: (0xC800, 0xCB49)}
LAST = {6: 0xC8, 4: 0xC8}
NAMES = {0x1C: 'ROOM', 0x1D: 'OBJECT', 0x1E: 'POSS', 0x1F: 'WHO', 0x12: 'BRIGHT', 0x13: 'FLASH'}


def nth(bank, table, n):
    while n:
        n -= VIEW[bank][table] == 0
        table += 1
    return table


def word(bank, c):
    n = c - 0x5B
    return nth(bank, WORDS[bank][1], n - 100) if n >= 100 else nth(bank, WORDS[bank][0], n)


def read(bank, a, depth=0):
    V, out = VIEW[bank], ''
    while V[a]:
        c = V[a]
        a += 1
        if c in (0x10, 0x11):
            out += '{%s%d}' % ('ink' if c == 0x10 else 'paper', V[a])
            a += 1
        elif c in NAMES:
            out += '{%s}' % NAMES[c]
        elif c in (13, 14):
            out += '\\n' if c == 13 else '\\N'
        elif c < 32:
            out += '{%02x}' % c
        elif c < 0x5B:
            out += chr(c)
        elif c <= LAST[bank]:
            out += read(bank, word(bank, c), depth + 1)[0]
        else:
            out += '?'
    return out, a + 1


if __name__ == '__main__':
    for bank in (6, 4):
        a, stop = TEXTS[bank]
        while a < stop:
            text, end = read(bank, a)
            print('%d:%04x %s' % (bank, a, text))
            a = end
        for c in range(0x5B, LAST[bank] + 1):
            print('%d:%02x@%04x %s' % (bank, c, word(bank, c), read(bank, word(bank, c))[0]))
