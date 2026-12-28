/* Written by tools/map/tables.py from the tables of the original. */
#ifndef SCENERY_H
#define SCENERY_H

#define PAGE_SCENERY 80
#define SCENERY_PAGES 8
#define SCENERY_FIRST 0x01
#define SCENERY_COUNT 109
/* The tiles of the walls are the first 32 pictures of 256 bytes in PAGE_SCENERY. */
#define TILE_COUNT 32

/* For each picture from SCENERY_FIRST on: its page, and its offset / 64. 0: no such picture. */
#define SCENERY_PLACES { \
    { 85, 105 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 86, 73 }, \
    { 81, 87 }, \
    { 82, 84 }, \
    { 83, 76 }, \
    { 84, 60 }, \
    { 85, 114 }, \
    { 81, 0 }, \
    { 83, 106 }, \
    { 84, 109 }, \
    { 83, 40 }, \
    { 81, 45 }, \
    { 83, 0 }, \
    { 82, 0 }, \
    { 0, 0 }, \
    { 85, 85 }, \
    { 86, 79 }, \
    { 86, 85 }, \
    { 86, 91 }, \
    { 82, 124 }, \
    { 86, 125 }, \
    { 85, 123 }, \
    { 85, 38 }, \
    { 85, 54 }, \
    { 86, 9 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 86, 109 }, \
    { 86, 113 }, \
    { 86, 117 }, \
    { 86, 121 }, \
    { 86, 0 }, \
    { 85, 20 }, \
    { 84, 0 }, \
    { 85, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 84, 30 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 86, 97 }, \
    { 85, 70 }, \
    { 85, 95 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 0, 0 }, \
    { 84, 85 }, \
    { 82, 42 }, \
    { 86, 17 }, \
    { 86, 25 }, \
    { 86, 103 }, \
    { 86, 33 }, \
    { 86, 41 }, \
    { 86, 49 }, \
    { 86, 57 }, \
    { 86, 65 } }

/* The numbers of the pictures of things, people and smoke, in the order of pics.h. */
#define THING_FIRST_PIC PIC_THING_02
#define THING_NUMBERS { 0x02, 0x04, 0x05, 0x06, 0x07, 0x08, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x2A, 0x2B, 0x2C, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x5E, 0x5F, 0x60, 0x61, 0x62 }

#endif
