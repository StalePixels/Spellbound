/* Loads and makes everything that stays in RAM, the walls and full screens when they are needed,
 * and the file of a saved game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <errno.h>
#include <z80.h>

#include "mem/mem.h"
#include "file/file.h"
#include "sprite/sprite.h"
#include "spooge.h"
#include "game.h"
#include "load/scenery.h"

/* The game's own data in the NEX is before that of SPO/OGE: the walls, then the masks of the
 * pictures of rooms. tools/own.py makes it. */
#define WALL_BYTES    38912UL           /* 256 x 152 */
#define SCENERY_BYTES (SCENERY_PAGES * 8192UL)
#define OWN_BYTES     (AREAS * WALL_BYTES + SCENERY_BYTES)

#define WINDOW ((uint8_t *)0x6000)      /* MMU3: free after the start-up */

/* Reads n bytes from offset `pos` of the own data to pages. */
static void own_read(uint32_t pos, uint8_t page, uint16_t n)
{
    ZXN_WRITE_MMU3(page);
    if (sp_nex_data_seek(pos - OWN_BYTES) || sp_nex_data_read(WINDOW, n) != n)
        for (n = 0; n != 0x2000; ++n)
            WINDOW[n] = 0;
}

/* --- the pictures of the rooms ------------------------------------------------------- */

/* The masks are in the pages. The original's bits turn them into pictures: a set bit is 0xFF.
 * It has the cells one after the other, 8 bytes each. A 0 or a 0xFF has its number after it. */
static void unpack(uint8_t n, uint8_t page, uint16_t off)
{
    uint16_t a = 0xC544 + ((uint16_t)n << 2);
    uint8_t w = rd(IN_MAIN, a), h = rd(IN_MAIN, a + 1), x = 0, y = 0, row = 0, v, run, i, b;
    uint8_t *p;

    a = rd(IN_MAIN, a + 2) | (uint16_t)rd(IN_MAIN, a + 3) << 8;
    ZXN_WRITE_MMU3(page);
    while (y != h) {
        v = rd(IN_MAIN, a++);
        run = v == 0 || v == 0xFF ? rd(IN_MAIN, a++) : 1;
        do {
            p = WINDOW + off + ((((((uint16_t)y << 3) + row) * w) + x) << 3);
            for (i = 0, b = v; i != 8; ++i, ++p, b <<= 1)
                if (b & 0x80)
                    *p = ~*p;
            if (++row == 8) {
                row = 0;
                if (++x == w) {
                    x = 0;
                    ++y;
                }
            }
        } while (--run);
    }
}

/* A tile has 4 characters of the tiles' font. */
static void tile_make(uint8_t n)
{
    uint16_t t = 0xE3A4 + ((uint16_t)n << 3), a;
    uint8_t c, r, i, b;
    uint8_t *p;

    for (c = 0; c != 4; ++c) {
        a = 0xBB00 + ((uint16_t)(rd(IN_3, t + c) & 127) << 3);
        for (r = 0; r != 8; ++r) {
            b = rd(IN_MAIN, a + r);
            ZXN_WRITE_MMU3(PAGE_SCENERY);
            p = WINDOW + ((uint16_t)n << 8) + ((uint16_t)(r + (c & 2 ? 8 : 0)) << 4) + (c & 1 ? 8 : 0);
            for (i = 0; i != 8; ++i, ++p, b <<= 1)
                if (b & 0x80)
                    *p = ~*p;
        }
    }
}

static void scenery_make(void)
{
    static const uint8_t places[SCENERY_COUNT][2] = SCENERY_PLACES;
    uint8_t i;

    for (i = 0; i != SCENERY_PAGES; ++i)
        own_read(AREAS * WALL_BYTES + ((uint32_t)i << 13), PAGE_SCENERY + i, 0x2000);
    for (i = 0; i != TILE_COUNT; ++i)
        tile_make(i);
    for (i = 0; i != SCENERY_COUNT; ++i)
        if (places[i][0])
            unpack(SCENERY_FIRST + i, places[i][0], (uint16_t)places[i][1] << 6);
}

/* --- the player's sprites -------------------------------------------------------------- */

/* A ball of 8 x 8 pixels in 4 pictures, from the original's characters. The colours of the ball
 * are from C_BALL on: a light edge at the top left, and a dark one. */
#define BALL_FONT 0xBDA0
#define C_BALL    120

static void balls_make(void)
{
    uint8_t f, x, y, b, c;

    for (f = 0; f != BALL_FRAMES; ++f)
        for (y = 0; y != 16; ++y) {
            b = y < 8 ? rd(IN_MAIN, BALL_FONT + (f << 3) + y) : 0;
            for (x = 0; x != 16; ++x, b <<= 1) {
                c = PIC_TRANSPARENT;
                if (x < 8 && b & 0x80)
                    c = C_BALL + ((x + y) >> 1);
                z80_outp(0x5B, c);
            }
        }
}

static void knight_make(void)
{
    const pic_t *pic;
    uint8_t f, t, x, y, k;
    const uint8_t *p;

    z80_outp(0x303B, 0);
    for (f = 0; f != 8; ++f) {
        pic = (const pic_t *)picture_find(PIC_KNIGHT_0 + f);
        ZXN_WRITE_MMU3(pic->page);
        for (t = 0; t != 4; ++t) {
            for (y = 0; y != 16; ++y)
                for (x = 0; x != 16; ++x) {
                    k = x + (t & 1 ? 16 : 0);
                    p = WINDOW + pic->off + (uint16_t)(y + (t & 2 ? 16 : 0)) * 24 + k;
                    z80_outp(0x5B, k < 24 ? *p : PIC_TRANSPARENT);
                }
        }
    }
    balls_make();
    /* The second palette of the sprites has him in white. */
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, RPC_SELECT_SPRITES_PALETTE_1);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, 0);
    for (f = 0; f != 128; ++f) {
        static const uint8_t white[8] = { 0x00, 0x49, 0x6D, 0x92, 0xB6, 0xDB, 0xDF, 0xFF };

        ZXN_WRITE_REG(REG_PALETTE_VALUE_8, white[f & 7]);
    }
}

void *load_all(void)
{
    static const uint8_t groups[] = { GROUP_THINGS, GROUP_MAPS, GROUP_TALK, GROUP_TEXTS };
    uint8_t i;

    for (i = 0; i != sizeof groups; ++i)
        while (load_group(groups[i]) != SPO_OK)
            ;
    scenery_make();
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
    load_palette(SET_COMMON, RPC_SELECT_SPRITES_PALETTE_0);
    knight_make();
    ZXN_WRITE_MMU3(11);
    /* Sprites over Layer 2, but for the colours with the priority bit. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_CONTROL, 2);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_SPRITES, 255);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_SPRITES, 191);
    return 0;
}

void *load_wall(void *area)
{
    uint8_t n = (uint8_t)(uint16_t)area, i;

    for (i = 0; i != 5; ++i)
        own_read(n * WALL_BYTES + ((uint32_t)i << 13), i == 4 ? PAGE_WALL_END : PAGE_WALL + i, i == 4 ? 0x1800 : 0x2000);
    ZXN_WRITE_MMU3(11);
    /* The colours wait in the palette of the tilemap, until the room is on the screen. */
    palette_busy = 1;
    load_palette(SET_COMMON, RPC_SELECT_TILEMAP_PALETTE_0);
    load_palette(SET_WALL0 + n, RPC_SELECT_TILEMAP_PALETTE_0);
    palette_busy = 0;
    colours_wait = 1;
    return 0;
}

/* The picture goes to PAGE_SCREEN, and its colours to the second palette. */
void *load_screen(void *n)
{
    static const uint8_t group[2] = { GROUP_KEEPERS, GROUP_TYME };
    static const uint8_t set[2] = { SET_KEEPERS, SET_TYME };
    uint8_t s = (uint8_t)(uint16_t)n;

    palette_busy = 1;
    if (s == SCREEN_TITLE)
        /* It goes straight to Layer 2 and to all of the first palette. */
        sp_far8(loading_load, SPO_PAGE_DISK);
    else {
        load_group(group[s]);
        load_palette(set[s], RPC_SELECT_LAYER_2_PALETTE_1);
    }
    palette_busy = 0;
    return 0;
}

/* --- a saved game ------------------------------------------------------------------------ */

#define FILE_NAME "Spellbound.sav"
#define MARK      0x5342
static uint16_t mark;

void *save_write(void)
{
    uint8_t f;

    errno = 0;
    f = esx_f_open(FILE_NAME, ESX_MODE_OPEN_CREAT_TRUNC | ESX_MODE_W);
    if (errno)
        return 0;
    mark = MARK;
    esx_f_write(f, &mark, sizeof mark);
    esx_f_write(f, &game, sizeof game);
    esx_f_write(f, &more, sizeof more);
    esx_f_close(f);
    return 0;
}

/* The walls that a helper opened are in the maps of the rooms. */
static void walls_back(void)
{
    uint8_t i;

    for (i = 0; i != 2; ++i) {
        wr(IN_3, 0xD297 + (i << 4), more.helps & HELP_WALL ? 0 : 0x13);
        wr(IN_3, 0xDABF + (i << 4), more.helps & HELP_HOLE ? 0 : 0x13);
    }
}

/* 1: the game is the one of the file. */
void *save_read(void)
{
    uint8_t f;

    errno = 0;
    f = esx_f_open(FILE_NAME, ESX_MODE_OPEN_EXIST | ESX_MODE_R);
    if (errno)
        return 0;
    mark = 0;
    esx_f_read(f, &mark, sizeof mark);
    if (mark == MARK) {
        esx_f_read(f, &game, sizeof game);
        esx_f_read(f, &more, sizeof more);
        walls_back();
    }
    esx_f_close(f);
    return (void *)(mark == MARK);
}
