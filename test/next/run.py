#!/usr/bin/env python3
"""Starts the NEX from NextZXOS in the pinesy harness, on a new copy of the SD card image.

usage: run.py SCENARIO [NEX]    the release NEX, when no other is given

This program makes the card, because a put line of a scenario cannot have a name with spaces. The
NEX and the original are in the folder /sb, and the autostart lines of the scenario start it. The
image of the card is deleted after the run.

PINESY_HARNESS         the folder of the harness
PINESY_HARNESS_IMAGES  the folder for the image of the card
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ORIGINAL = 'Spellbound - 128k.tzx'


def folder(name):
    path = os.environ.get(name)
    if not path or not os.path.isdir(path):
        sys.exit('set %s to its folder' % name)
    return path


def main():
    harness, images = folder('PINESY_HARNESS'), folder('PINESY_HARNESS_IMAGES')
    nex = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'build', 'release', 'Spellbound.nex')
    sys.path.insert(0, harness)
    import mkimage
    with open(sys.argv[1]) as f:
        lines = [line.split(None, 1)[1].strip() for line in f if line.startswith('autostart ')]
    image = os.path.join(images, 'card%d.img' % os.getpid())
    env = dict(os.environ, PINESY_HARNESS_RUNS=os.path.join(ROOT, 'build', 'test', 'runs'))
    try:
        mkimage.make_image(image, lines,
                           [(os.path.abspath(nex), '/sb/Spellbound.nex'),
                            (os.path.join(ROOT, 'original', ORIGINAL), '/sb/' + ORIGINAL)])
        return subprocess.call([sys.executable, '-B', os.path.join(harness, 'run.py'), sys.argv[1], '--image', image], env=env)
    finally:
        if os.path.exists(image):
            os.remove(image)


if __name__ == '__main__':
    sys.exit(main())
