#!/usr/bin/env python3
"""Joins the game's own data for the NEX. usage: own.py OUT FILE.z ...    (zlib files)"""
import sys
import zlib

with open(sys.argv[1], 'wb') as out:
    for name in sys.argv[2:]:
        with open(name, 'rb') as f:
            out.write(zlib.decompress(f.read()))
