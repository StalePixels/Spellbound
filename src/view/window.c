/* The windows, their texts and their menus. */
#include <stdint.h>
#include "view.h"

#define TABLE 0x98AD
#define WORDS 0x5B              /* from this code on, a character is a word */
#define WORDS_2 100             /* so many are in the first list */

box_t boxes[WINDOWS];

/* The open window: its inside. */
static uint8_t x1, x2, y1, y2, head, attribute;
static uint8_t at_x, at_y;
static uint8_t line_x, line_y;                  /* of the command, in window 1 */
static uint8_t letters[24][32], inks[24][32];   /* what the windows have in each cell */

void boxes_load(void)
{
    uint8_t *p = &boxes[0].x1;
    uint16_t i;

    for (i = 0; i != sizeof boxes; ++i)
        p[i] = rd(IN_MAIN, TABLE + i);
}

void cursor(uint8_t x, uint8_t y)
{
    at_x = x;
    at_y = y;
}

static void put(uint8_t c)
{
    letters[at_y][at_x] = c;
    inks[at_y][at_x] = attribute;
    glyph(c, at_x, at_y, attribute, 0);
    if (++at_x == 32) {
        at_x = 0;
        ++at_y;
    }
}

/* --- opening ------------------------------------------------------------------- */

static void frame_draw(const box_t *b)
{
    uint8_t c = b->frame, k = b->frame_ink, i;

    for (i = b->x1 + 1; i < b->x2; ++i) {
        glyph(c, i, b->y1, k, 0);
        glyph(c + 1, i, b->y2, k, 0);
    }
    for (i = b->y1 + 1; i < b->y2; ++i) {
        glyph(c + 2, b->x1, i, k, 1);
        glyph(c + 3, b->x2, i, k, 1);
    }
    glyph(c + 4, b->x2, b->y1, k, 0);
    glyph(c + 5, b->x2, b->y2, k, 0);
    glyph(c + 6, b->x1, b->y2, k, 0);
    glyph(c + 7, b->x1, b->y1, k, 0);
}

/* The window grows from its middle in a few frames. */
static void grow(const box_t *b)
{
    uint8_t w = b->x2 - b->x1 + 1, h = b->y2 - b->y1 + 1, i, ww, hh;
    uint8_t paper = paper_of(b->inside), edge = C_INK + (b->frame_ink & 7) * 3;

    for (i = 1; i != 4; ++i) {
        ww = (w * i + 3) >> 2;
        hh = (h * i + 3) >> 2;
        fill_box(b->x1 + ((w - ww) >> 1), b->y1 + ((h - hh) >> 1), ww, hh, edge);
        if (ww > 2 && hh > 2)
            fill_box(b->x1 + ((w - ww) >> 1) + 1, b->y1 + ((h - hh) >> 1) + 1, ww - 2, hh - 2, paper);
        step_wait();
    }
}

static void pointer(uint8_t y)
{
    /* The tool that points at a line is two cells wide, on the paper of the window. */
    fill_box(x1, y1 + head, 2, y2 - y1 - head + 1, paper_of(attribute));
    pointer_at(x1 << 3, y);
}

void box_quick(uint8_t n)
{
    const box_t *b = boxes + n;
    uint8_t x, y;

    light = !(b->inside & 7);
    frame_draw(b);
    x1 = b->x1 + 1;
    x2 = b->x2 - 1;
    y1 = b->y1 + 1;
    y2 = b->y2 - 1;
    head = b->head;
    attribute = b->inside;
    fill_box(x1, y1, x2 - x1 + 1, y2 - y1 + 1, paper_of(attribute));
    for (y = y1; y <= y2; ++y)
        for (x = x1; x <= x2; ++x) {
            letters[y][x] = ' ';
            inks[y][x] = attribute;
        }
    cursor(x1, y1);
}

void open_box(uint8_t n)
{
    light = !(boxes[n].inside & 7);
    grow(boxes + n);
    box_quick(n);
}

void *view_window(void *n)
{
    open_box((uint8_t)(uint16_t)n);
    return 0;
}

void *view_menu(void *n)
{
    open_box((uint8_t)(uint16_t)n);
    return 0;
}

/* --- texts ----------------------------------------------------------------------- */

static uint8_t word[34], word_n;
static uint8_t in_bank, text_bank, depth;

static void new_line(void)
{
    at_x = x1;
    ++at_y;
}

/* The word that is complete, then the character that ended it. */
static void word_put(uint8_t end)
{
    uint8_t i;

    if (at_x + word_n > x2 + 1)
        new_line();
    for (i = 0; i != word_n; ++i) {
        if (word[i] == 9)
            ++at_x;
        else
            put(word[i]);
    }
    word_n = 0;
    if (end == '\r') {
        at_x = 0;
        ++at_y;
    } else if (end == 14)
        new_line();
    else if (end == ' ' && at_x != x2 + 1)
        put(' ');
}

static uint16_t nth(uint16_t a, uint8_t n)
{
    while (n)
        if (!rd(in_bank, a++))
            --n;
    return a;
}

static void write(uint16_t a)
{
    uint8_t c, bank = in_bank;

    ++depth;
    if (a < 0xC000)
        in_bank = IN_MAIN;
    while ((c = rd(in_bank, a++)) != 0) {
        if (c >= WORDS || (c >= 0x1C && c <= 0x1F)) {
            if (c == 0x1C)
                continue;           /* a sound */
            if (c == 0x1D) {
                in_bank = IN_6;
                write(nth(0xDCD8, what));
            } else {
                if (c == 0x1E)
                    c = who + 0x75;
                else if (c == 0x1F)
                    c = who + 0x82;
                c -= WORDS;
                in_bank = in_bank == IN_MAIN ? text_bank : in_bank;
                if (in_bank == IN_6)
                    write(c < WORDS_2 ? nth(0xE8F9, c) : nth(0xEC4D, c - WORDS_2));
                else
                    write(c < WORDS_2 ? nth(0xCB49, c) : nth(0xCE9D, c - WORDS_2));
            }
            in_bank = a < 0xC000 ? IN_MAIN : bank;
        } else if (c == 0x10) {
            attribute = (attribute & 0xF8) | rd(in_bank, a++);
        } else if (c == 0x11) {
            attribute = (attribute & 0xC7) | rd(in_bank, a++);
        } else if (c == 0x12)
            attribute ^= 0x80;
        else if (c == 0x13)
            attribute ^= 0x40;
        else if (c == ' ' || c == 13 || c == 14)
            word_put(c);
        else
            word[word_n++] = c;
    }
    in_bank = bank;
    if (!--depth)
        word_put(0);
}

/* A text of the original in the open window. The request is in `ask`. */
void *view_text(void)
{
    in_bank = ask.bank;
    text_bank = ask.bank == IN_MAIN ? IN_6 : ask.bank;
    write(nth(ask.a, ask.n));
    text_bank = IN_6;
    return 0;
}

void box_text(uint8_t bank, uint16_t a)
{
    in_bank = text_bank = bank;
    write(a);
    text_bank = IN_6;
}

/* A text on a line of its own, outside of the windows. */
static uint8_t bar_ink;

void bar_more(uint8_t bank, uint16_t a)
{
    uint8_t old1 = x1, old2 = x2, ink = attribute, lit = light;

    light = 0;
    x1 = 0;
    x2 = 31;
    attribute = bar_ink;
    box_text(bank, a);
    x1 = old1;
    x2 = old2;
    attribute = ink;
    light = lit;
}

void bar_text(uint8_t bank, uint16_t a, uint8_t x, uint8_t y, uint8_t k)
{
    bar_ink = k;
    cursor(x, y);
    bar_more(bank, a);
}

static uint8_t was[7];

/* The command that the player makes, in the window at the top. The open window stays open. */
static void to_line(void)
{
    was[0] = x1;
    was[1] = x2;
    was[2] = y1;
    was[3] = at_x;
    was[4] = at_y;
    was[5] = attribute;
    was[6] = light;
    light = 0;
    x1 = boxes[1].x1 + 1;
    x2 = boxes[1].x2 - 1;
}

static void from_line(void)
{
    x1 = was[0];
    x2 = was[1];
    y1 = was[2];
    at_x = was[3];
    at_y = was[4];
    attribute = was[5];
    light = was[6];
}

void *view_command_new(void)
{
    uint8_t bottom = y2, top = head;

    to_line();
    open_box(1);
    text_bank = in_bank = IN_6;
    write(0xC368);
    line_x = at_x;
    line_y = at_y;
    from_line();
    y2 = bottom;
    head = top;
    bar_text(IN_6, 0xC36B, 11, 4, 0x46);
    return 0;
}

void *view_command_text(void)
{
    to_line();
    attribute = 0x46;
    cursor(line_x, line_y);
    view_text();
    line_x = at_x;
    line_y = at_y;
    from_line();
    return 0;
}

/* --- choosing ---------------------------------------------------------------------- */

/* A line of the menu in changed colours, or as it was. The first line is empty. */
static void line_turn(uint8_t n)
{
    uint8_t x, y = y1 + head + 1 + n, k;

    for (x = x1 + 2; x <= x2; ++x) {
        k = inks[y][x];
        k = (k & 0xC0) | (k & 7) << 3 | (k >> 3 & 7);
        inks[y][x] = k;
        if (k & 0x20)               /* a light paper: black letters are the ones to read */
            k &= 0xF8;
        glyph(letters[y][x], x, y, k, 0);
    }
}

/* The pointer goes 2 pixels in each step that a key is down, and the line nearest to it is the
 * chosen one. So a short press is one line, and a long one runs down the menu. */
void *view_pick(void)
{
    uint8_t n = 0, last = (uint8_t)(y2 - y1 - head - 1) << 3, k, to, at = 0;

    keys_wait_up();
    line_turn(0);
    pointer((y1 + head) << 3);
    for (;;) {
        step_wait();
        k = keys_now();
        if (k & KEY_FIRE)
            break;
        if (k & KEY_UP && at)
            at -= 2;
        else if (k & KEY_DOWN && at != last)
            at += 2;
        else
            continue;
        to = (at + 5) >> 3;
        if (to != n) {
            line_turn(n);
            line_turn(to);
            n = to;
        }
        pointer(((y1 + head) << 3) + at);
    }
    keys_wait_up();
    line_turn(n);
    return (void *)n;
}

/* Where a picture goes in the open window. */
void *view_inner(void)
{
    return (void *)((uint16_t)y1 << 8 | x1);
}
