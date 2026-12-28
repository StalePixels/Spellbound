/* The start, the clock, the player's sprites, and the ways from one bank to another. */
#include <stdint.h>
#include <setjmp.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "spooge.h"
#include "game.h"

#define VIEW  SP_BANK16(BANK_VIEW)
#define RULES SP_BANK16(BANK_RULES)
#define LOAD  SP_BANK16(BANK_LOAD)

ask_t ask;
uint8_t hero_shown, colours_wait;
volatile uint8_t palette_shown = RPC_SELECT_LAYER_2_PALETTE_0, palette_busy;

static jmp_buf again;
static uint8_t vectors[32 + 31];
static volatile uint8_t frames, due;    /* pictures, and fiftieths of a second */
static uint8_t seen, part, rate = 0;    /* rate: what a picture adds to `part`. 0 is 256 */
static uint8_t area = 0xFF;

/* --- the interrupt ------------------------------------------------------------- */

/* He goes 2 pixels in 3 steps on the ground, and 2 in each step in the air. The original moves him
 * once in a pass; here each step has its part of the way. */
static int16_t hero_x3;                 /* 3 for each pixel */
uint8_t hero_x;                         /* a test reads it */
static uint8_t hero_y, hero_turned, hero_on;
static uint8_t balls_on;                /* how many fly in the room */

static void sprites_move(void)
{
    int16_t left = (int16_t)game.x * 3 - hero_x3;

    if (left > 12 || left < -12 || game.dy)
        hero_x3 += left;
    else if (left)
        hero_x3 += left > 0 ? (left > 2 ? 2 : left) : (left < -2 ? -2 : left);
    intrinsic_di();
    hero_x = hero_x3 / 3;
    hero_y = game.y;
    hero_turned = more.facing;
    hero_on = hero_shown;
    balls_on = more.room == 12 || more.room == 37 || more.room == 51 ? BALLS : more.room == 19 || more.room == 50 ? 1 : 0;
    intrinsic_ei();
}

/* The four pictures of a step have him 0, 2, 4 and 6 pixels to the right of a cell. Four more
 * have him go left. */
static void sprite(uint16_t x, uint8_t y, uint8_t flags, uint8_t pattern)
{
    z80_outp(0x57, (uint8_t)x);
    z80_outp(0x57, y);
    z80_outp(0x57, flags | (uint8_t)(x >> 8));
    z80_outp(0x57, pattern | (hero_on ? 0xC0 : 0x40));
    z80_outp(0x57, 0);
}

/* The balls of a room fly over him. Each has a colour of its own. */
static void ball(uint8_t n)
{
    const ball_t *b = more.balls + n;
    uint16_t x = 32 + b->x;

    z80_outp(0x57, (uint8_t)x);
    z80_outp(0x57, b->y + 32);
    z80_outp(0x57, (uint8_t)(x >> 8));
    z80_outp(0x57, (BALL_PATTERN + (b->picture & 3)) | (hero_on && n < balls_on ? 0xC0 : 0x40));
    z80_outp(0x57, 0);
}

void sprites_send(void)
{
    uint8_t k = (hero_x >> 1) & 3, y = hero_y + 32;
    uint16_t x = 32 + hero_x - (k << 1);

    z80_outp(0x303B, 0);
    if (hero_turned)
        k += 4;
    k <<= 2;
    sprite(x, y, 0, k);
    sprite(x + 16, y, 0, k + 1);
    sprite(x, y + 16, 0, k + 2);
    sprite(x + 16, y + 16, 0, k + 3);
    for (k = 0; k != BALLS; ++k)
        ball(k);
}

/* The colours that change all the time: 8 that run after each other, and 4 for the flames. */
void lights_send(void)
{
    static const uint8_t run[8] = { 0x02, 0x07, 0x0F, 0x1F, 0x5F, 0x1F, 0x0F, 0x07 };
    static const uint8_t flame[8] = { 0xFD, 0xF8, 0xF4, 0xFC, 0xEC, 0xF8, 0xFE, 0xF0 };
    static uint8_t turn;
    uint8_t i, c;

    if (++turn & 3)
        return;
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, palette_shown);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, 244);
    for (i = 0; i != 8; ++i) {              /* letters have them, so they are before the sprites */
        c = run[(i - (turn >> 2)) & 7];
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, c);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, 0x80 | (c & 1));
    }
    for (i = 0; i != 4; ++i)
        ZXN_WRITE_REG(REG_PALETTE_VALUE_8, flame[((turn >> 2) * 3 + (i << 1)) & 7]);
}

static void frame_interrupt(void)
{
    uint8_t old = part;

    ++frames;
    sprites_send();
    if (!palette_busy)
        lights_send();
    keys_read();
    part += rate;
    if (!rate || part < old) {
        ++due;
        music_tick();
    }
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (n == frames)
        intrinsic_halt();
}

void step_wait(void)
{
    if ((uint8_t)(due - seen) > 3)
        seen = due - 1;
    while (seen == due)
        intrinsic_halt();
    ++seen;
    sp_far16(rules_tick, RULES);
}

/* --- the original's data --------------------------------------------------------- */

static uint8_t *at(uint8_t bank, uint16_t a)
{
    uint8_t page;

    if (a < 0xC000 || !bank) {
        a -= 0x6680;
        page = PAGE_MAIN;
    } else {
        a -= 0xC000;
        page = bank == IN_3 ? PAGE_BANK3 : bank == IN_4 ? PAGE_BANK4 : PAGE_BANK6;
    }
    ZXN_WRITE_MMU1(page + (uint8_t)(a >> 13));
    return (uint8_t *)0x2000 + (a & 0x1FFF);
}

uint8_t rd(uint8_t bank, uint16_t a)
{
    return *at(bank, a);
}

void wr(uint8_t bank, uint16_t a, uint8_t v)
{
    *at(bank, a) = v;
}

/* The ROM and the system variables, for file calls. */
static void rom_in(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
    ZXN_WRITE_MMU2(10);
}

/* --- what the rules ask for --------------------------------------------------------- */

void stop(uint8_t why) FASTCALL
{
    longjmp(again, why);
}

void show_step(void)
{
    sprites_move();
    step_wait();
}

void show_room(void)
{
    sp_far16(view_room, VIEW);
    hero_shown = more.smoke != SMOKE_ME;
    sprites_move();
    if (more.smoke) {
        sp_far16(view_smoke, VIEW);
        hero_shown = 1;
        sprites_move();
    }
}

void show_keys(void)
{
    sp_far16(view_keys_now, VIEW);
}

void show_panel(void)
{
    sp_far16(view_panel, VIEW);
}

void show_wait(uint8_t n) FASTCALL
{
    if (!n) {
        keys_wait_up();
        while (!(keys_now() & KEY_FIRE))
            step_wait();
        return;
    }
    while (n--)
        step_wait();
}

void show_dark(uint8_t off) FASTCALL
{
    if (!off)
        return;
    hero_shown = 0;
    sprites_move();
    sp_far16(view_dark, VIEW);
}

void show_ending(void)
{
    sprites_move();
    sp_far16(view_ending, VIEW);
    hero_shown = 0;
    sprites_move();
}

void window(uint8_t n) FASTCALL
{
    sp_far16_ptr(view_window, (void *)n, VIEW);
}

void menu(uint8_t n) FASTCALL
{
    sp_far16_ptr(view_menu, (void *)n, VIEW);
}

void window_lines(uint8_t n, uint8_t lines)
{
    ask.n = n;
    ask.x = 0xFF;
    ask.y = lines;
    sp_far16(view_set, VIEW);
}

void window_set(uint8_t n, uint8_t field, uint8_t v)
{
    ask.n = n;
    ask.x = field;
    ask.y = v;
    sp_far16(view_set, VIEW);
}

static void ask_text(uint8_t bank, uint16_t a, uint8_t n)
{
    ask.bank = bank;
    ask.a = a;
    ask.n = n;
}

void text(uint8_t bank, uint16_t a)
{
    text_nth(bank, a, 0);
}

void text_nth(uint8_t bank, uint16_t a, uint8_t n)
{
    ask_text(bank, a, n);
    sp_far16(view_text, VIEW);
}

uint8_t pick(void)
{
    return (uint8_t)(uint16_t)sp_far16(view_pick, VIEW);
}

void press_fire(void)
{
    window(14);
    text(IN_6, 0xC33A);
    sound(SOUND_ASK);
    show_wait(0);
    sound(SOUND_FIRE);
    keys_wait_up();
}

void command_new(void)
{
    sp_far16(view_command_new, VIEW);
}

void command_text(uint8_t bank, uint16_t a)
{
    command_nth(bank, a, 0);
}

void command_nth(uint8_t bank, uint16_t a, uint8_t n)
{
    ask_text(bank, a, n);
    sp_far16(view_command_text, VIEW);
}

/* Three characters, with spaces before the digits. */
void number(uint8_t bank, uint16_t a, uint8_t n)
{
    uint8_t h = n / 100, t = n / 10 % 10;

    wr(bank, a, h ? '0' + h : ' ');
    wr(bank, a + 1, h || t ? '0' + t : ' ');
    wr(bank, a + 2, '0' + n % 10);
}

uint8_t inner_x(void)
{
    return (uint8_t)(uint16_t)sp_far16(view_inner, VIEW);
}

uint8_t inner_y(void)
{
    return (uint8_t)((uint16_t)sp_far16(view_inner, VIEW) >> 8);
}

static void ask_place(uint8_t n, uint8_t x, uint8_t y, uint8_t flip)
{
    ask.n = n;
    ask.x = x;
    ask.y = y;
    ask.flip = flip;
}

void picture_person(uint8_t n, uint8_t x, uint8_t y)
{
    ask_place(n, x, y, 0);
    sp_far16(view_person, VIEW);
}

void picture_thing(uint8_t n, uint8_t x, uint8_t y)
{
    ask_place(n, x, y, 0);
    sp_far16(view_thing, VIEW);
}

void way(uint8_t known, int8_t dx, int8_t dy)
{
    ask_place(known, dx, dy, 0);
    sp_far16(view_way, VIEW);
}

void screen_whole(uint8_t n) FASTCALL
{
    hero_shown = 0;
    sprites_move();
    rom_in();
    sp_far16_ptr(load_screen, (void *)n, LOAD);
    sp_far16(view_screen, VIEW);
}

void magic(void)
{
    sp_far16(view_magic, VIEW);
}

/* pic_get maps MMU7, so a bank cannot give it a place of its own. */
void *picture_find(uint16_t n) FASTCALL
{
    static pic_t pic;

    pic_get(n, &pic);
    return &pic;
}

void wall_need(uint8_t n) FASTCALL
{
    if (n == area)
        return;
    area = n;
    rom_in();
    sp_far16_ptr(load_wall, (void *)n, LOAD);
}

/* --- the sounds of the beeper ---------------------------------------------------------- *
 *
 * The game stops for them, as the original does. A unit is a DJNZ of the original: 13 T-states
 * at 3.5 MHz. */
static uint8_t speaker;

static void unit_wait(uint16_t n) FASTCALL
{
    do
        __asm__("nop\nld b,4\nspk_unit:\ndjnz spk_unit");
    while (--n);
}

static void toggle(void)
{
    speaker ^= 0x10;
    z80_outp(0xFE, speaker);
}

void sound(uint8_t n) FASTCALL
{
    uint8_t c, d;
    uint16_t v;

    speaker = 0x10;                     /* the first change of the original is to 0 */
    switch (n) {
    case SOUND_FIRE:                    /* up */
        c = 0;
        do {
            toggle();
            unit_wait(c ? c : 256);
        } while (--c);
        break;
    case SOUND_OPEN:                    /* down */
        c = 1;
        do {
            toggle();
            unit_wait(c);
        } while (++c);
        break;
    case SOUND_ASK:                     /* noise */
        for (c = 0, d = 128; d; --d) {
            toggle();
            v = 254 * ((uint16_t)c + 1);
            c = (uint8_t)v - (uint8_t)(v >> 8) - ((uint8_t)v >= (uint8_t)(v >> 8) ? 1 : 0);
            v = c ? c : 256;
            unit_wait(v + (v >> 2));        /* its loop is slower: 16 T-states */
        }
        break;
    case SOUND_NOTE:                    /* down, in a third of the steps */
        c = 1;
        do {
            toggle();
            unit_wait(c);
            c += 3;
        } while (c);
        break;
    case SOUND_LIFT:
        show_wait(45);
        /* fall through */
    case SOUND_CALL:
        c = 0xFF;
        d = 0;
        do {
            toggle();
            unit_wait(c);
            c += 0x20;
        } while (--d);
        break;
    }
    seen = due;
}

/* A ball that is on him rattles for less than a frame. */
void ball_noise(uint8_t hurts) FASTCALL
{
    static uint8_t n;
    uint8_t i;

    (void)hurts;
    for (i = 0; i != 32; ++i) {
        n = n * 5 + 1;
        speaker ^= 0x10;
        z80_outp(0xFE, speaker);
        unit_wait((n >> 4) + 1);
    }
    z80_outp(0xFE, 0);
}

/* --- the game ----------------------------------------------------------------------------- */

static void music_set(uint8_t on)
{
    settings.music = on;
    intrinsic_di();
    if (on)
        music_start();
    else
        music_stop();
    intrinsic_ei();
}

static void plain_set(uint8_t on)
{
    settings.plain = on;
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, palette_shown = on ? palette_shown | 8 : palette_shown & ~8);
}

/* The menu that changes the game. 1: a saved game is loaded. */
uint8_t options(void)
{
    uint8_t n;

    menu(7);
    text(IN_6, 0xC1BB);
    n = pick();
    sound(SOUND_FIRE);
    switch (n) {
    case 0:
        window(8);
        text(IN_6, 0xC24B);
        sp_far16(view_keys, VIEW);
        break;
    case 1:
    case 2:
        plain_set(n - 1);
        break;
    case 3:
    case 4:
        music_set(n - 3);
        break;
    default:
        if (!more.in_play) {
            window(5);
            text(IN_6, 0xC2A7);
            sound(SOUND_FIRE);
            press_fire();
            break;
        }
        rom_in();
        if (n == 5)
            sp_far16(save_write, LOAD);
        else
            return (uint8_t)(uint16_t)sp_far16(save_read, LOAD);
    }
    return 0;
}

static void title(void)
{
    uint8_t n;

    for (;;) {
        hero_shown = 0;
        sprites_move();
        rom_in();
        sp_far16_ptr(load_screen, (void *)SCREEN_TITLE, LOAD);
        sp_far16(view_title, VIEW);
        do {
            n = pick();
            if (n < 4) {
                settings.control = n;
                sound(SOUND_FIRE);
                sp_far16(view_control, VIEW);
            }
        } while (n < 4);
        sound(SOUND_FIRE);
        if (n == 6) {
            area = 0xFF;                    /* the title has its own colours */
            return;
        }
        if (n == 5)
            sp_far16(rules_help, RULES);
        else
            options();
    }
}

int main(void)
{
    uint8_t why;
    uint8_t *table = vectors;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    sp_far16(load_all, LOAD);
    sp_far16(view_boot, VIEW);
    sp_far16(rules_boot, RULES);
    if (ZXN_READ_REG(REG_PERIPHERAL_1) & 4)
        rate = 213;                         /* 60 Hz: 50 in 60 pictures */
    while ((uint8_t)(uint16_t)table & 31)
        ++table;
    sp_irq_im2_on(table, frame_interrupt);
    music_set(1);

    why = setjmp(again);
    /* A command can end in any depth of far calls, so the banks have to come back. */
    if (why == STOP_OVER)
        more.in_play = 0;
    if (!more.in_play) {
        title();
        sp_far16(rules_new, RULES);
        why = STOP_COMMAND;
    }
    if (why == STOP_COMMAND || why == STOP_LOADED)
        sp_far16(rules_enter, RULES);
    for (;;)
        if (sp_far16(rules_pass, RULES))
            sp_far16(rules_command, RULES);
}
