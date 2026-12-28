/* Inside bank `view`. Layer 2 is reached through MMU2, data through MMU0 and MMU1.
 * Between two frames nothing needs a ROM: main memory maps it for each file call. */
#ifndef VIEW_VIEW_H
#define VIEW_VIEW_H

#include <arch/zxn.h>
#include "game.h"
#include "mem/mem.h"

/* Colours of Layer 2 by index. */
#define C_COMMON  0             /* pictures; the sprites have the same colours */
#define C_WALL    128           /* 64: the wall of the area */
#define C_PAPER   192           /* 8: the inside of windows. They cover the sprites */
#define C_INK     200           /* 8 x 3 shades: letters and frames. Black has only the first */
#define C_LIGHT   224           /* light papers: cyan, green, yellow. White is 201 */
#define C_LIGHTS  244           /* 12: they change all the time */
#define C_CLEAR   227

/* An 8-byte window of the original's table: see W_ in rules.h. */
typedef struct { uint8_t x1, x2, y1, y2, frame, frame_ink, head, inside; } box_t;
#define WINDOWS 37
extern box_t boxes[WINDOWS];

/* cells.c. The paper of an attribute: a window with black letters has light papers. */
extern uint8_t light;
uint8_t paper_of(uint8_t attribute) FASTCALL;
/* Rows and columns are cells of 8 x 8 pixels. */
extern uint8_t target;          /* PAGE_SHOWN or PAGE_ROOM */
void glyph(uint8_t c, uint8_t x, uint8_t y, uint8_t attribute, uint8_t across);
void fill_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);  /* cells */
void blit(uint8_t page, uint16_t off, uint8_t w, uint8_t h, uint8_t x, uint8_t y, uint8_t flip);  /* cells */
void picture(uint16_t n, uint8_t x, uint8_t y);
void pixel(uint8_t x, uint8_t y, uint8_t colour);
void pointer_at(uint8_t x, uint8_t y);          /* pixels */
void room_to_screen(void);
extern uint8_t tint;            /* 0, or the first of 8 shades in the place of cyan */
void room_part(uint8_t x, uint8_t y, uint8_t w, uint8_t h);     /* cells */
#define FLIP_X 1
#define FLIP_Y 2

/* window.c */
void bar_text(uint8_t bank, uint16_t a, uint8_t x, uint8_t y, uint8_t attribute);
void bar_more(uint8_t bank, uint16_t a);        /* goes on after bar_text */
void cursor(uint8_t x, uint8_t y);
void open_box(uint8_t n);
void box_quick(uint8_t n);                      /* no show, and it is no new window */
void box_text(uint8_t bank, uint16_t a);
void boxes_load(void);

/* room.c */
void status_draw(void);
void thing_draw(uint8_t n, uint8_t x, uint8_t y);   /* a picture with an AND mask, by its number */

/* title.c */
void palette_show(uint8_t second);              /* 1: the colours of the full screens */
void colours_put(void);

#endif
