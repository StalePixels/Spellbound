/* What the parts of the game share: the page plan, the state, the interfaces. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#ifdef HOST
#define FASTCALL
#else
#define FASTCALL __z88dk_fastcall
#endif

/* --- pages ------------------------------------------------------------------
 *
 * 18 to 23  Layer 2
 * 24 to 27, 31  the wall of the floor that he is on
 * 32, 33    bank 16, view: windows, texts, rooms
 * 34, 35    bank 17, rules: the player, people, commands
 * 36, 37    bank 18, load: makes the pictures
 * 48 to 52  the original's memory from 0x6680 on
 * 53 to 58  its RAM banks 3, 4 and 6
 * 59        a full screen of its bank 1, while it is made
 * 64 to 69  the room without windows, as Layer 2 has it
 * 70 to 73  the pictures of things and people
 * 80 to 87  the pictures of the rooms and the tiles: load/scenery.h
 * 88 to 93  a full screen */
#define BANK_VIEW   16
#define BANK_RULES  17
#define BANK_LOAD   18
#define PAGE_SHOWN  18
#define PAGE_WALL   24          /* 24 to 27, then PAGE_WALL_END */
#define PAGE_WALL_END 31
#define PAGE_MAIN   48
#define PAGE_BANK3  53
#define PAGE_BANK4  55
#define PAGE_BANK6  57
#define PAGE_ROOM   64
#define PAGE_SCREEN 88

/* --- the original's data ----------------------------------------------------
 *
 * A place in it is an address of the original with a bank. rd and wr reach one byte. */
#define IN_MAIN 0
#define IN_3    3       /* the maps of the rooms */
#define IN_4    4       /* messages of an ending, music */
#define IN_6    6       /* all other texts */

uint8_t rd(uint8_t bank, uint16_t a);
void wr(uint8_t bank, uint16_t a, uint8_t v);

/* --- the state --------------------------------------------------------------
 *
 * `game` has the original's bytes from 0x62C2 to 0x63F1, in its order: they
 * start as copies of its tables. The file of a saved game is `game` and `more`. */
#define THINGS  50
#define PEOPLE  8
#define ROOMS   57
#define HANDS   5

typedef struct { uint8_t room, x, y; } place_t;

/* A percentage in a person's record has a flag in bit 7. */
#define PERCENT 0x7F
typedef struct {
    uint8_t strength;
    uint8_t happiness;
    uint8_t stamina;
    uint8_t magic;          /* bit 7: got the favour, and can help */
    uint8_t ink;
    uint8_t picture;        /* 0: none */
    uint8_t food;           /* bit 7: asleep */
    uint8_t caption;
} person_t;
#define ASLEEP 0x80

typedef struct {
    person_t me;
    person_t people[PEOPLE];
    uint8_t x, y;           /* pixels */
    uint8_t unused1[2];
    int8_t dx, dy;
    uint8_t ink, unused2;
    uint8_t carried[HANDS], worn[HANDS];
    uint8_t held[PEOPLE][HANDS];
    place_t person_at[PEOPLE];
    place_t thing_at[THINGS];
} game_t;

typedef struct { uint8_t x, y; int8_t dx, dy; uint8_t picture; } ball_t;
#define BALLS 4

typedef struct {
    uint8_t room;
    uint8_t in_play;        /* a game is on: it can be saved */
    uint8_t facing;         /* 1: left */
    uint8_t blocked;        /* HIT_* of the last test */
    uint8_t edge;           /* the room has no way out on this side: HIT_* */
    uint8_t spells;         /* SPELL_* */
    uint8_t helps;          /* HELP_* */
    uint8_t deeds;          /* DEED_* */
    uint8_t sent_home;      /* how many people went home */
    uint8_t aura;           /* the attribute of the white-out around Gimbal */
    uint8_t floor;          /* where the lift is, 0 is the roof */
    uint8_t left;           /* of the time, in parts of 5 minutes */
    uint8_t fifths, seconds, ticks;
    uint8_t walker;         /* the last person who had a turn */
    uint8_t vision;         /* the text of the crystal ball */
    uint8_t smoke;          /* person + 1 who appears in smoke at the next drawing; SMOKE_ME */
    uint8_t chance[2];      /* the random numbers */
    uint16_t clock;         /* interrupts since the game began */
    uint8_t been[ROOMS];
    uint8_t exits[ROOMS][2];
    ball_t balls[BALLS];
} more_t;
#define SMOKE_ME 0xFF

extern game_t game;
extern more_t more;

#define HIT_LEFT  1
#define HIT_RIGHT 2

#define SPELL_CRYSTALS 0x01
#define SPELL_CANDLE   0x02
#define SPELL_ARMOUR   0x04
#define SPELL_FUMES    0x08
#define SPELL_RELEASE  0x10

#define HELP_LIFT   0x01    /* Thor mended the lift */
#define HELP_TOWER  0x02    /* and shook the tower */
#define HELP_HOLE   0x04    /* Rosmar opened the wall of the secret study */
#define HELP_WALL   0x08    /* Elrand opened the other one */
#define HELP_BRIDGE 0x10    /* Samsun put the platform in the pit */

#define DEED_BANSHEE 0x01   /* the bottle broke */
#define DEED_CANDLE  0x02   /* the candle burns */
#define DEED_ARMOUR  0x04   /* the armour shines */
#define DEED_FREE    0x08   /* Gimbal is free */
#define DEED_GAS     0x10   /* gas does him no harm */

/* People and objects that the rules know. */
enum { GIMBAL, THOR, FLORIN, ORIK, SAMSUN, ELRAND, ROSMAR, BANSHEE };
enum {
    SCROLL = 1, MIOLNIR = 3, BUN = 5, BALL = 6, WAND = 7, JAVELIN = 8, GLUE = 10, BROKEN_TALISMAN = 11, TALISMAN = 12,
    RUNESTONE = 13, BROKEN_GLASS = 14, RUNES = 15, BOTTLE = 16, FUSE = 18, HERRING = 19, GREEN = 21, BLUE = 22, RED = 23,
    ANKH = 24, POTION = 26, CLOVER = 27, PLATFORM = 29, RING = 32, CANDLE = 33, LIQUID = 34, MIRROR = 35, LASER = 36,
    PRISM = 37, HORN = 38, TRUMPET = 40, MANUAL = 41, ADVERT = 43, PLANT = 46, SHIELD = 47, KEY = 48, PAD = 49
};
#define NOWHERE 0x63

/* --- main memory ------------------------------------------------------------- */

/* What a far call gets when it needs more than one number. */
typedef struct { uint8_t bank; uint16_t a; uint8_t n, x, y, flip; } ask_t;
extern ask_t ask;

void frame_wait(void);              /* the end of the visible lines */
void wall_need(uint8_t area) FASTCALL;  /* loads it, when it is not the one in RAM */
#define AREAS     8                 /* 7 floors from the roof down, then the lift */
#define AREA_LIFT 7
void step_wait(void);               /* a fiftieth of a second, with its rules */
void keys_wait_up(void);            /* until fire is up */
void *picture_find(uint16_t n) FASTCALL;    /* its pic_t, in main memory, until the next call */
extern volatile uint8_t palette_shown;  /* for NextReg 0x43: which palettes are on */
extern volatile uint8_t palette_busy;   /* 1: the interrupt leaves the palettes alone */
extern uint8_t colours_wait;        /* 1: the wall that is in RAM has new colours */
extern uint8_t hero_shown;          /* 0: no sprites of the player and the balls */

/* Bank view. */
void *view_boot(void);
void *view_window(void *n);
void *view_menu(void *n);
void *view_text(void);
void *view_command_new(void);
void *view_command_text(void);
void *view_pick(void);
void *view_inner(void);
void *view_room(void);
void *view_person(void);
void *view_thing(void);
void *view_way(void);
void *view_panel(void);
void *view_title(void);
void *view_set(void);              /* field ask.x of window ask.n; 0xFF: its number of lines */
void *view_control(void);          /* the name of the control, on the title */
void *view_keys(void);
void *view_keys_now(void);
void *view_screen(void);
void *view_smoke(void);
void *view_dark(void);
void *view_magic(void);
void *view_ending(void);

/* Bank load. */
void *load_all(void);               /* everything that stays in RAM */
void *load_wall(void *area);        /* the wall of an area, when it is another one */
void *load_screen(void *n);
void *save_write(void);
void *save_read(void);

/* What the player sets, and what outlives a game. */
typedef struct {
    uint8_t control;        /* CONTROL_* */
    uint8_t plain;          /* the player in one colour, as with the original's attributes */
    uint8_t music;
    uint8_t keys[5];        /* left, right, up, down, fire: row * 5 + column */
} settings_t;
extern settings_t settings;
#define CONTROL_KEYS     0
#define CONTROL_KEMPSTON 1
#define CONTROL_CURSOR   2
#define CONTROL_SINCLAIR 3

void keys_read(void);               /* the interrupt calls it */
uint8_t key_scan(void);             /* one key that is down, or NO_KEY */
#define NO_KEY 0xFF
void music_tick(void);
void music_start(void);
void music_stop(void);
#define BALL_FRAMES   4
#define BALL_PATTERN 32          /* after 8 pictures of the knight, 4 patterns each */
void sprites_send(void);
void lights_send(void);

/* --- rules ------------------------------------------------------------------
 *
 * They never draw. A command ends with stop(STOP_*), which does not come back. */
#define STOP_COMMAND 1      /* the room again, and play on */
#define STOP_OVER    2
#define STOP_LOADED  3
void stop(uint8_t why) FASTCALL;

void *rules_new(void);      /* a new game */
void *rules_pass(void);     /* one pass of the player */
void *rules_command(void);  /* the menu of commands */
void *rules_tick(void);     /* a fiftieth of a second */
void *rules_enter(void);    /* the room is new, or is drawn again */
void *rules_boot(void);     /* once, before the first menu */
void rules_ball(uint8_t i) FASTCALL;
void *rules_help(void);      /* the pages with the keys and the people */
uint8_t options(void);       /* the menu that changes the game. 1: a saved game is loaded */
#define ME_NAME 0xFF        /* in `who`: the player */
void game_over(uint8_t bank, uint16_t text);
uint8_t is_worn(uint8_t thing) FASTCALL;
uint8_t is_carried(uint8_t thing) FASTCALL;
uint8_t rules_score(void);

/* --- what the rules ask for ------------------------------------------------- */
extern uint8_t solid[24 * 32];      /* the room: SOLID_* for each cell */
#define SOLID_FLOOR 0x80
#define SOLID_WALL  0x40
#define SOLID_ROOF  0x10

#define KEY_LEFT  1
#define KEY_RIGHT 2
#define KEY_UP    4
#define KEY_DOWN  8
#define KEY_FIRE  16
#define KEY_BREAK 32
uint8_t keys_now(void);

void show_step(void);               /* the player moved: one frame */
void show_panel(void);              /* the window above the room */
void show_room(void);               /* all of it, new */
void show_wait(uint8_t frames) FASTCALL;    /* 0: until fire */

void window(uint8_t n) FASTCALL;    /* opens window n */
void menu(uint8_t n) FASTCALL;      /* and one with a pointer */
void window_lines(uint8_t n, uint8_t lines);
void window_set(uint8_t n, uint8_t field, uint8_t v);
void text(uint8_t bank, uint16_t a);    /* in the open window */
void text_nth(uint8_t bank, uint16_t a, uint8_t n);
uint8_t pick(void);                 /* the line of the menu that the player chooses */
void press_fire(void);              /* a window that waits */
void command_new(void);             /* clears the line of the command */
void command_text(uint8_t bank, uint16_t a);
void command_nth(uint8_t bank, uint16_t a, uint8_t n);
void number(uint8_t bank, uint16_t a, uint8_t n);   /* writes 3 digits in a text */
void ink(uint8_t attribute) FASTCALL;
uint8_t inner_x(void);
uint8_t inner_y(void);
void picture_person(uint8_t n, uint8_t x, uint8_t y);
void picture_thing(uint8_t thing, uint8_t x, uint8_t y);
void picture_scenery(uint8_t n, uint8_t x, uint8_t y, uint8_t flip);
void ball_noise(uint8_t hurts) FASTCALL;    /* a ball is on him */
void way(uint8_t known, int8_t dx, int8_t dy);  /* the compass, and where a person is */
void show_keys(void);               /* the keys, in the open window */
void screen_whole(uint8_t n) FASTCALL;  /* SCREEN_*: a full screen, until the room is drawn */
void screen_back(void);              /* and the picture before it */
#define SCREEN_KEEPERS 0
#define SCREEN_TYME    1
#define SCREEN_TITLE   2
void show_ending(void);             /* the end of the last spell */
void show_dark(uint8_t off) FASTCALL; /* off: the light goes out over the room */
void magic(void);                   /* colours run over the room */
/* The names that a text can have in it. */
extern uint8_t what, who;           /* an object, a person */

#define SOUND_FIRE   0      /* up: a choice */
#define SOUND_OPEN   1      /* down: a list */
#define SOUND_ASK    2      /* noise: a question, or a window that waits */
#define SOUND_NOTE   3      /* down, short: a list of people */
#define SOUND_CALL   4      /* the lift comes */
#define SOUND_LIFT   5      /* it goes first */
void sound(uint8_t n) FASTCALL;

#endif
