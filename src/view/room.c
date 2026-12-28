/* Draws a room, with what is in it, and the panel above it. */
#include <stdint.h>
#include "view.h"
#include "spooge.h"
#include "dma/dma.h"
#include "load/scenery.h"

#define ROOM_LISTS 0x9C1F
#define PICTURES   0xC544
#define SOLIDS     0xA353
#define OBJECTS    0x9A1D
#define TILE_MAPS  0xC000       /* in IN_3 */
#define TILES      0xE3A0
#define ROOM_NAMES 0xDEB6
#define TOP        5            /* rows of cells above the room */
#define AURA_TILE  16
#define DOOR       0x68         /* a character */

static const uint8_t places[SCENERY_COUNT][2] = SCENERY_PLACES;
static const uint8_t numbers[] = THING_NUMBERS;

static uint16_t word(uint16_t a)
{
    return rd(IN_MAIN, a) | (uint16_t)rd(IN_MAIN, a + 1) << 8;
}

void thing_draw(uint8_t n, uint8_t x, uint8_t y)
{
    uint8_t i = 0;

    while (numbers[i] != n)
        if (++i == sizeof numbers)
            return;
    picture(THING_FIRST_PIC + i, x, y);
}

/* The three crystals are one picture. */
static void object_draw(uint8_t n, uint8_t x, uint8_t y)
{
    static const uint8_t shades[3] = { 24, 16, 48 };    /* green, blue, red */

    if (n >= 21 && n <= 23)
        tint = shades[n - 21];
    thing_draw(rd(IN_MAIN, OBJECTS + ((uint16_t)n << 3) + 7), x, y);
    tint = 0;
}

static void scenery_draw(uint8_t n, uint8_t x, uint8_t y, uint8_t flip)
{
    uint16_t a = PICTURES + ((uint16_t)n << 2);

    n -= SCENERY_FIRST;
    if (n >= SCENERY_COUNT || !places[n][0])
        return;
    /* The original draws a picture that is upside down one row lower. */
    blit(places[n][0], (uint16_t)places[n][1] << 6, rd(IN_MAIN, a), rd(IN_MAIN, a + 1), x, flip & FLIP_Y ? y + 1 : y, flip);
}

/* A compass, and a light on it that says where a person is. */
void *view_way(void)
{
    uint8_t i, x, y;
    uint16_t xy = (uint16_t)view_inner();

    x = (uint8_t)xy + 2;
    y = (uint8_t)(xy >> 8) + 2;
    for (i = 0; i != 4; ++i)
        scenery_draw(1, x + (i & 1 ? 3 : 0), y + (i & 2 ? 2 : 0), i);
    if (ask.n)
        fill_box(x + 2 + (ask.x << 1), y + 2 + (ask.y << 1), 2, 2, C_LIGHTS);
    return 0;
}

void *view_thing(void)
{
    object_draw(ask.n, ask.x, ask.y);
    return 0;
}

void *view_person(void)
{
    if (ask.n)
        thing_draw(ask.n, ask.x, ask.y);
    else
        picture(PIC_KNIGHT_0, ask.x, ask.y);
    return 0;
}

/* --- the solid cells ------------------------------------------------------------- */

static void solid_block(uint8_t n, uint8_t x, uint8_t y, uint8_t flip)
{
    uint16_t a = SOLIDS + ((uint16_t)n << 2);
    uint8_t w = rd(IN_MAIN, a), h = rd(IN_MAIN, a + 1), cx = 0, cy = 0, run, v;

    a = word(a + 2);
    while ((run = rd(IN_MAIN, a)) != 0) {
        v = rd(IN_MAIN, a + 1);
        a += 2;
        for (; run; --run) {
            if (cy > h)
                return;
            solid[((uint16_t)(y + (flip & FLIP_Y ? h - cy : cy)) << 5) + x + (flip & FLIP_X ? w - 1 - cx : cx)] = v;
            if (++cx == w) {
                cx = 0;
                ++cy;
            }
        }
    }
}

/* --- the tiles ------------------------------------------------------------------------ */

/* 10 rows of 16 tiles. Two faults of the original stay: only the upper cells of a tile are solid,
 * and all the tiles of the last row write to the first two cells of that row. */
static void tiles_draw(void)
{
    uint16_t a = TILE_MAPS + 160 * (uint16_t)more.room, t;
    uint8_t row, col, n, cells, v;
    uint8_t *s = solid + 32 * TOP;

    for (row = 0; row != 10; ++row, s += 32)
        for (col = 0; col != 16; ++col, ++a) {
            n = rd(IN_3, a);
            t = TILES + ((uint16_t)n << 3);
            v = rd(IN_3, t + 1);
            cells = rd(IN_3, t + 2);
            if (cells & 1)
                s[0] = v;
            if (cells & 2)
                s[1] = v;
            if (row != 9)
                s += 2;
            if (!n)
                continue;
            if (n == AURA_TILE) {           /* the white-out has the colours that the crystals left */
                if (more.aura >> 3 & 7)
                    fill_box(col << 1, TOP + (row << 1), 2, row == 9 ? 1 : 2, C_INK + 1 + 3 * (more.aura >> 3 & 7));
                continue;
            }
            blit(PAGE_SCENERY, (uint16_t)n << 8, 2, row == 9 ? 1 : 2, col << 1, TOP + (row << 1), 0);
        }
}

static void solid_new(void)
{
    uint16_t i;

    for (i = 0; i != 768; ++i)
        solid[i] = i < 160 || i >= 736 ? 0xFE : 0;
}

/* The way to the lift is shut when it is on another floor. */
static void door_draw(void)
{
    uint8_t y;

    if ((more.room & 7) != 1 || more.exits[more.room][0] != 0xFF)
        return;
    for (y = 19; y != 23; ++y) {
        glyph(DOOR, 1, y, 0x45, 1);
        solid[((uint16_t)y << 5) + 1] = SOLID_WALL;
    }
}

/* --- the room ---------------------------------------------------------------------- */

/* The wall behind all, from the first row of the room on. */
static void wall_draw(void)
{
    uint8_t y, row = 8 * TOP;

    wall_need(more.room ? (uint8_t)(more.room - 1) >> 3 : AREA_LIFT);
    for (y = 0; y != 152; ++y, ++row) {
        if (!(y & 31))
            ZXN_WRITE_MMU0(y == 128 ? PAGE_WALL_END : PAGE_WALL + (y >> 5));
        ZXN_WRITE_MMU2(target + (row >> 5));
        sp_dma_copy((const void *)((uint16_t)(y & 31) << 8), (uint8_t *)0x4000 + ((uint16_t)(row & 31) << 8), 256);
    }
}

/* The name is on a plate in the first row. Its first byte is its length. */
static void name_draw(void)
{
    uint16_t a = ROOM_NAMES;
    uint8_t n = more.room, x, len;

    while (n)
        if (!rd(IN_6, a++))
            --n;
    len = rd(IN_6, a);
    if (!len)
        return;
    x = (uint8_t)(32 - (len + 2)) >> 1;
    bar_text(IN_MAIN, 0x71E6, x, TOP, 0x47);
    bar_more(IN_6, a + 1);
    bar_more(IN_MAIN, 0x71E6);
}

static void things_draw(void)
{
    uint8_t i, bit, mask, v;
    uint16_t a;
    place_t *p = game.thing_at;
    uint8_t *s;

    for (i = 0; i != THINGS; ++i, ++p) {
        if (p->room != more.room)
            continue;
        a = OBJECTS + ((uint16_t)i << 3);
        object_draw(i, p->x, p->y - 1);
        mask = rd(IN_MAIN, a + 4) & 15;
        v = rd(IN_MAIN, a + 5);
        s = solid + ((uint16_t)(uint8_t)(p->y - 1) << 5) + p->x;
        for (bit = 0; bit != 4; ++bit, mask >>= 1)
            if (mask & 1)
                s[(bit & 1) + (bit & 2 ? 32 : 0)] = v;
    }
}

static void person_draw(uint8_t i)
{
    place_t *p = game.person_at + i;

    if (p->room == more.room && game.people[i].picture)
        thing_draw(game.people[i].picture, p->x, p->y);
}

void *view_room(void)
{
    uint16_t a = word(ROOM_LISTS + ((uint16_t)more.room << 1));
    uint8_t c[6], i;

    target = PAGE_ROOM;
    solid_new();
    wall_draw();
    tiles_draw();
    while ((c[0] = rd(IN_MAIN, a)) != 0) {
        for (i = 1; i != 6; ++i)
            c[i] = rd(IN_MAIN, a + i);
        a += 6;
        if (c[0] != 0xFB)
            scenery_draw(c[0], c[3], c[4], c[5]);
        if (c[2])
            solid_block(c[2], c[3], c[4], c[5]);
    }
    if (!more.room)                         /* the lamp of the floor where the lift is */
        fill_box(15, 10 + more.floor, 1, 1, (uint8_t)(C_LIGHTS + 2));
    door_draw();
    things_draw();
    for (i = 0; i != PEOPLE; ++i)
        if (i + 1 != more.smoke)
            person_draw(i);
    name_draw();
    status_draw();
    target = PAGE_SHOWN;
    room_to_screen();
    colours_put();
    palette_show(0);
    return 0;
}

/* Somebody appears in a puff of smoke: 5 pictures of 12 frames, and then the person. */
void *view_smoke(void)
{
    uint8_t i, f, x = game.x >> 3, y = game.y >> 3;
    place_t *p;

    if (more.smoke != SMOKE_ME) {
        p = game.person_at + (uint8_t)(more.smoke - 1);
        if (p->room != more.room)
            return 0;
        x = p->x;
        y = p->y;
    }
    for (i = 0; i != 5; ++i) {
        thing_draw(0x5E + i, x, y);
        for (f = 0; f != 12; ++f)
            step_wait();
        room_part(x, y, 2, 3);
    }
    if (more.smoke != SMOKE_ME) {
        target = PAGE_ROOM;
        person_draw(more.smoke - 1);
        target = PAGE_SHOWN;
        person_draw(more.smoke - 1);
    }
    return 0;
}

/* The light goes out. */
void *view_dark(void)
{
    fill_box(0, TOP + 1, 32, 18, C_PAPER);
    return 0;
}

/* --- the panel ----------------------------------------------------------------------- */

void *view_panel(void)
{
    status_draw();
    return 0;
}

/* His strength, and what he carries, when he has the mirror. */
void status_draw(void)
{
    uint8_t i, x, y, k;

    boxes[1].frame_ink = 0x44 + (more.room & 3);
    boxes[15].frame_ink = 0x44 + ((more.room + 1) & 3);
    box_quick(1);
    if (!is_carried(MIRROR)) {
        box_text(IN_6, 0xC319);
    } else {
        box_text(IN_6, 0xC3F1);
        for (y = 0; y != 7; ++y) {
            k = C_INK + 6 + (y < 2 ? 0 : y < 5 ? 1 : 2);
            for (x = 0; x != game.me.strength; ++x)
                pixel(16 + x, 16 + y, k);
        }
        for (i = 0, x = 16; i != HANDS && game.carried[i]; ++i, x += 3)
            object_draw(game.carried[i], x, 2);
    }
    bar_text(IN_6, 0xC36B, 11, 4, 0x46);
}
