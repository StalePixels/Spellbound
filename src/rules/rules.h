/* Inside the rules. */
#ifndef RULES_H
#define RULES_H

#include "game.h"

/* Windows by their number in the original's table at 0x98AD. */
#define W_COMMANDS 0
#define W_READ     2
#define W_PEOPLE   3
#define W_LIST     4
#define W_ASK      11
#define W_NO_TEXT  12
#define W_NOTE     13
#define W_EXAMINE  16
#define W_DANGER   17
#define W_SELF     18
#define W_FIGURE   19
#define W_THING    20
#define W_ICON     21
#define W_WAY      22
#define W_COMMAND  23
#define W_OVER     24
#define W_LIFT     25
#define W_BOTTLE   26
#define W_BLOW     27
#define W_CALLED   28
#define W_ANSWER   29
#define W_SPELLS   30
#define W_FATE     31
#define W_ASLEEP   34
#define W_RESULT   35
#define F_X1    0           /* fields of a window */
#define F_Y1    2
#define F_Y2    3
#define F_FRAME 5
#define F_HEAD  6
#define F_INK   7

#define NAMES_THINGS 0xDCD8
#define NEW_LINE     0xC365
#define WHO_TEXT     0x8B4C     /* in main memory: the code for a name, and its end */
#define WHAT_TEXT    0x8B39

#define TIME_START 48

uint8_t add(uint8_t v, int8_t n);           /* a percentage, with its flag kept */
uint8_t thing(uint8_t n, uint8_t field);    /* a byte of an object's record */
uint8_t has(const uint8_t *list, uint8_t n);
void drop_from(uint8_t *list, uint8_t n);
void add_to(uint8_t *list, uint8_t n);
uint8_t chance(void);
void place_for(uint8_t room, uint8_t *at);  /* where a person appears: column, row */
uint8_t lift_go(uint8_t to);

void say(uint8_t win, uint8_t bank, uint16_t a);    /* a message that waits */
void end_with(uint8_t win, uint8_t bank, uint16_t a) ;  /* and ends the command */
void end_shown(void);       /* waits, and ends the command */
void open_sized(uint8_t win, uint8_t bank, uint16_t a);
void confirm(void);
void name_thing(const uint8_t *list, uint16_t title, uint16_t line);
void choose_person(uint16_t title, uint16_t line);
void choose_from(uint16_t table, uint16_t title);
uint8_t knight_column(void);
uint8_t knight_row(void);
void line_new(uint16_t a);
void asleep_ends(void);

void command_people(void);
void command_locate(void);
void command_spell(void);
void command_blow(void);
void command_lift(void);
void command_call(void);

#define MESSAGE(win, a) end_with(win, IN_6, a)

#endif
