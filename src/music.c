/* Plays the original's tune on the first AY. The lists, parts and pitches are those of its RAM
 * bank 4: docs/map.md has the format. music_tick runs 50 times a second. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>
#include "game.h"

#define PITCHES 0xC175
#define OCTAVE  24              /* bytes of the pitches: the second voice is one higher */
#define LIST_LOW  0xC201
#define LIST_HIGH 0xC21F
#define SILENT  1               /* a note */
#define END     0xFF

typedef struct {
    uint16_t list, order, at;
    uint8_t left;               /* fiftieths to the next note */
} voice_t;

static voice_t voices[3];
static uint8_t playing;

static uint8_t r4(uint16_t a)
{
    ZXN_WRITE_MMU1(PAGE_BANK4 + (uint8_t)((a >> 13) & 1));
    return *(uint8_t *)(0x2000 + (a & 0x1FFF));
}

static uint16_t w4(uint16_t a)
{
    return r4(a) | (uint16_t)r4(a + 1) << 8;
}

static void ay(uint8_t reg, uint8_t v)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, v);
}

static void next_note(voice_t *v, uint8_t n)
{
    uint8_t note;
    uint16_t a;

    note = r4(v->at);
    if (note == END) {
        v->order += 2;
        if (r4(v->order + 1) == END)
            v->order = v->list;
        v->at = w4(v->order);
        note = r4(v->at);
    }
    v->left = r4(v->at + 1);
    v->at += 2;
    if (note == SILENT) {
        ay(8 + n, 0);
        return;
    }
    a = PITCHES + note + (n == 1 ? OCTAVE : 0);
    ay(n << 1, r4(a));
    ay((n << 1) + 1, r4(a + 1));
    ay(8 + n, n == 2 ? 11 : 14);
}

void music_start(void)
{
    uint8_t i, page = ZXN_READ_MMU1();
    voice_t *v = voices;

    music_stop();
    for (i = 0; i != 3; ++i, ++v) {
        v->list = v->order = i ? LIST_HIGH : LIST_LOW;
        v->at = w4(v->order);
        next_note(v, i);
    }
    ay(7, 0xB8);
    ZXN_WRITE_MMU1(page);
    playing = 1;
}

void music_stop(void)
{
    uint8_t i;

    playing = 0;
    for (i = 0; i != 14; ++i)
        ay(i, 0);
    ay(7, 0xB8);
}

void music_tick(void)
{
    uint8_t i, page;
    voice_t *v = voices;

    if (!playing)
        return;
    page = ZXN_READ_MMU1();
    for (i = 0; i != 3; ++i, ++v) {
        if (!--v->left)
            next_note(v, i);
        if (v->left == 1)
            ay(8 + i, 0);
    }
    ZXN_WRITE_MMU1(page);
}
