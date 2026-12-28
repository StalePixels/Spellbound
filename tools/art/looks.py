"""What each part of a picture is made of.

A picture has a list of parts: (x1, y1, x2, y2, set pixels, clear pixels[, light]), the first that
holds a pixel wins. (set pixels, clear pixels[, light]) is all of the picture. Light is 0 to 7.
A picture of a room that is not here has the materials of the colours that the original gives it.
"""
INKS = {0: 'grey', 1: 'blue', 2: 'red', 3: 'violet', 4: 'leaf', 5: 'cyan', 6: 'gold', 7: 'steel'}

LOOKS = {
    'thing/02': [(0, 0, 9, 10, 'steel', 'blue', 5.5), ('wood', 'wood', 5)],     # the axe, and the pointer
    'thing/04': [('cream', 'wood', 5.5)],                               # advert
    'thing/05': [(3, 3, 13, 13, 'cyan', 'cyan', 5), ('gold', 'cyan', 5)],       # mirror
    'thing/06': [('brick', 'grey', 4.6)],                               # bricks
    'thing/07': [('gold', 'wood', 5.5)],                                # goblet
    'thing/08': [(0, 0, 16, 3, 'wood', 'wood', 5), (0, 13, 16, 16, 'wood', 'wood', 5), ('cream', 'wood', 5.5)],
    'thing/0a': [('cyan', 'blue', 5)],                                  # prism
    'thing/0b': [('steel', 'blue', 5)],                                 # platform
    'thing/0c': [('leaf', 'green', 5.5)],                               # liquid
    'thing/0d': [(2, 5, 14, 10, 'gold', 'red', 6), ('steel', 'red', 5)],        # shield
    'thing/0e': [(5, 5, 11, 11, 'red', 'red', 5.5), ('gold', 'wood', 5)],       # talismans
    'thing/0f': [('cyan', 'blue', 5)],                                  # fuse
    'thing/10': [('red', 'red', 5)],                                    # herring
    'thing/11': [('cyan', 'blue', 5.5)],                                # crystals
    'thing/12': [(3, 4, 13, 12, 'red', 'red', 4.6), ('gold', 'red', 5)],        # books
    'thing/13': [('cyan', 'violet', 5.4)],                              # crystal ball
    'thing/14': [(3, 0, 13, 6, 'red', 'red', 5), ('cream', 'red', 5.5)],        # glue
    'thing/15': [('red', 'wood', 4.8)],                                 # fuse
    'thing/16': [('gold', 'wood', 5.4)],                                # ankh
    'thing/17': [('steel', 'blue', 5)],                                 # tankard
    'thing/18': [(0, 0, 16, 11, 'steel', 'blue', 5.4), ('gold', 'wood', 5)],
    'thing/19': [(0, 0, 9, 10, 'steel', 'blue', 5.5), ('wood', 'wood', 5)],     # axe
    'thing/1a': [('gold', 'wood', 5.4)],                                # trumpet
    'thing/1b': [('wood', 'wood', 5.4)],                                # bun, bread
    'thing/1d': [('stone', 'grey', 5)],                                 # runestone
    'thing/1e': [('wood', 'wood', 5.2)],                                # bread
    'thing/1f': [('gold', 'wood', 5.4)],                                # keys
    'thing/20': [('cyan', 'cyan', 5.8)],                                # broken glass
    'thing/21': [('gold', 'gold', 5)],                                  # bar, pad
    'thing/22': [(6, 0, 16, 3, 'gold', 'gold', 7), ('cream', 'red', 5.4)],        # candle
    'thing/23': [('cream', 'wood', 5)],                                 # horn
    'thing/24': [('green', 'green', 5.4)],                              # clover
    'thing/25': [('green', 'leaf', 5.4)],                               # bottles
    'thing/26': [('red', 'red', 5)],
    'thing/27': [(0, 0, 9, 9, 'gold', 'gold', 6), ('violet', 'violet', 5)],     # wand
    'thing/28': [('steel', 'wood', 5)],                                 # javelin
    'thing/2a': [(0, 0, 16, 10, 'pink', 'gold', 5.4), ('leaf', 'red', 5)],      # plant
    'thing/2b': [('steel', 'red', 5)],                                  # mouth organ
    'thing/2c': [(4, 0, 12, 4, 'cyan', 'blue', 6), ('steel', 'steel', 5.6)],    # ring

    'person/45': [(0, 0, 16, 11, 'violet', 'gold', 5), (0, 11, 16, 15, 'skin', 'red', 5.4), (0, 15, 8, 22, 'cream', 'violet', 5.6),
                  ('violet', 'blue', 4.8)],                             # Gimbal
    'person/46': [(0, 0, 16, 7, 'red', 'wood', 5), (0, 7, 16, 16, 'skin', 'red', 5.2), (0, 16, 16, 24, 'leaf', 'wood', 4.8),
                  ('wood', 'wood', 4.6)],                               # Florin
    'person/47': [(0, 0, 16, 4, 'steel', 'blue', 5.4), (0, 4, 16, 8, 'skin', 'red', 5.4), (0, 8, 16, 15, 'gold', 'red', 5.2),
                  (0, 15, 16, 26, 'red', 'wood', 4.8), ('wood', 'wood', 4.6)],  # Thor
    'person/48': [(4, 5, 12, 11, 'cream', 'violet', 6), ('cyan', 'violet', 5.4)],   # the banshee
    'person/49': [(0, 0, 16, 5, 'wood', 'wood', 4.6), (0, 5, 16, 10, 'skin', 'red', 5.4), (0, 10, 16, 15, 'cream', 'wood', 5),
                  (0, 15, 16, 26, 'blue', 'gold', 4.8), ('wood', 'wood', 4.6)],     # Orik
    'person/4a': [(0, 0, 16, 14, 'gold', 'red', 5.4), (0, 14, 16, 26, 'pink', 'red', 4.8), ('skin', 'red', 5)],    # Rosmar
    'person/4b': [(0, 0, 16, 5, 'cream', 'wood', 5), (0, 5, 16, 13, 'skin', 'red', 5.4), (0, 13, 16, 25, 'green', 'wood', 4.8),
                  ('wood', 'wood', 4.8)],                               # Elrand
    'person/4c': [(0, 0, 16, 4, 'wood', 'wood', 4.4), (0, 4, 16, 18, 'skin', 'wood', 5.2), (0, 18, 16, 27, 'gold', 'red', 4.8),
                  ('wood', 'wood', 4.6)],                               # Samsun

    'smoke/*': [('cream', 'grey', 5.5)],

    'knight/*': [(-1, -1, 99, 5, 'steel', 'blue', 5.6), (-1, 5, 99, 11, 'steel', 'grey', 5.4), (-1, 11, 99, 14, 'steel', 'blue', 4.6),
                 (-1, 14, 99, 25, 'steel', 'blue', 4.8), ('gold', 'wood', 4.8)],

    'tile/02': [('leaf', 'green', 4.6)], 'tile/03': [('leaf', 'green', 4.6)], 'tile/04': [('leaf', 'green', 4.8)],
    'tile/05': [('leaf', 'green', 4.6)], 'tile/07': [('leaf', 'green', 4.6)],
    'tile/0b': [('cream', 'stone', 5)], 'tile/0c': [('cream', 'stone', 5)], 'tile/0d': [('cream', 'stone', 4.8)],
    'tile/0f': [('steel', 'grey', 5.4)],
    'tile/13': [('brick', 'grey', 4.2)], 'tile/15': [('brick', 'grey', 4.4)], 'tile/16': [('gold', 'red', 4.8)],
    'tile/17': [('gold', 'red', 5)], 'tile/18': [('cyan', 'blue', 4.6)], 'tile/19': [('green', 'wood', 4.8)],
    'tile/1a': [('violet', 'wood', 4.8)], 'tile/1b': [('grey', 'grey', 5)],

    'scenery/01': [('gold', 'wood', 5)],
    'scenery/2d': [('gold', 'wood', 4.8)],
    'scenery/2e': [('leaf', 'green', 4.8)],
    'scenery/2f': [('wood', 'wood', 4.6)],
    'scenery/30': [('wood', 'wood', 4.4)],
    'scenery/31': [(8, 8, 32, 14, 'cream', 'blue', 6), (6, 14, 34, 32, 'leaf', 'blue', 4.4), ('gold', 'wood', 4.8)],
    'scenery/32': [(0, 0, 24, 8, 'cream', 'blue', 6), ('cyan', 'blue', 4.4)],
    'scenery/33': [(8, 6, 36, 18, 'cream', 'blue', 6), (36, 6, 62, 22, 'violet', 'blue', 4.8), (8, 18, 62, 30, 'leaf', 'green', 4.4),
                   ('gold', 'wood', 4.8)],
    'scenery/34': [(0, 0, 56, 6, 'cream', 'blue', 6), ('cyan', 'blue', 4.4)],
    'scenery/35': [(13, 0, 21, 8, 'flame', 'flame'), (13, 8, 21, 21, 'cream', 'cream', 5), ('gold', 'wood', 4.8)],
    'scenery/36': [(0, 0, 24, 8, 'gold', 'blue', 5.4), (4, 8, 12, 72, 'leaf', 'blue', 4), ('gold', 'blue', 5.4)],
    'scenery/37': [(0, 0, 48, 20, 'cream', 'wood', 4.8), ('wood', 'wood', 5)],
    'scenery/38': [(0, 0, 17, 28, 'steel', 'blue', 5.2), (43, 0, 64, 28, 'steel', 'blue', 5.2), ('wood', 'wood', 4.8)],
    'scenery/39': [(5, 5, 40, 48, 'cyan', 'blue', 5.6), ('gold', 'wood', 4.8)],
    'scenery/3b': [('leaf', 'green', 4.8)], 'scenery/3c': [('leaf', 'green', 4.8)],
    'scenery/3d': [('leaf', 'green', 4.8)], 'scenery/3e': [('leaf', 'green', 4.8)],
    'scenery/3f': [('cyan', 'blue', 4.8)], 'scenery/40': [('red', 'wood', 4.8)], 'scenery/41': [('wood', 'wood', 5)],
    'scenery/42': [('gold', 'red', 4.8)], 'scenery/43': [('gold', 'red', 4.8)], 'scenery/44': [('gold', 'red', 5)],
    'scenery/4d': [('red', 'cream', 5)], 'scenery/4e': [('red', 'cream', 5)], 'scenery/4f': [('violet', 'cream', 5)],
    'scenery/50': [('violet', 'cream', 5)],
    'scenery/51': [(0, 0, 24, 14, 'red', 'cream', 5), ('cream', 'wood', 5)],
    'scenery/52': [(2, 16, 7, 23, 'flame', 'flame'), (18, 26, 23, 32, 'flame', 'flame'), (0, 16, 9, 39, 'cream', 'cream', 5),
                   (16, 26, 24, 39, 'cream', 'cream', 5), ('gold', 'wood', 4.8)],
    'scenery/53': [('wood', 'wood', 4.2)], 'scenery/54': [('wood', 'wood', 4.2)],
    'scenery/57': [(6, 14, 18, 26, 'cream', 'red', 5.4), ('wood', 'wood', 5.2)],
    'scenery/5b': [('violet', 'violet', 4.8)],
    'scenery/5c': [(0, 0, 8, 24, 'red', 'red', 5), (8, 0, 14, 24, 'leaf', 'green', 5), (14, 0, 20, 24, 'gold', 'red', 5),
                   (20, 0, 28, 24, 'violet', 'violet', 5), ('blue', 'blue', 5)],
    'scenery/5d': [(0, 0, 6, 24, 'gold', 'red', 5), (6, 0, 11, 24, 'blue', 'blue', 5), (11, 0, 22, 24, 'red', 'red', 5), ('leaf', 'green', 5)],
    'scenery/64': [('gold', 'wood', 4.8)],
    'scenery/65': [(0, 0, 56, 18, 'steel', 'grey', 4.4), ('wood', 'wood', 4.6)],
}
# The people in the pictures of the gallery have the colours of the people, in brown.
for _n in (0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D):
    LOOKS['scenery/%02x' % _n] = [('stone', 'wood', 5)]
