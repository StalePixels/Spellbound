/* The state, a new game, the clock, and what all rules use. */
#include <string.h>
#include "rules.h"

game_t game;
more_t more;
uint8_t what, who;
uint8_t solid[24 * 32];

#define MINUTES 0xAAB2      /* what each minute does to each person, awake then asleep */
#define EXITS   0x982A
#define PLACES  0x9BAD
#define FLYING  0x8EE6
#define ROOM_MAPS 0xC000    /* in IN_3 */

/* Where the original has the start of each part of `game`: address, bytes. */
static const uint16_t starts[][2] = {
    { 0x99D5, 72 }, { 0x9742, 8 }, { 0x974A, 50 }, { 0x977C, 24 }, { 0x9794, 150 }
};

void *rules_boot(void)
{
    uint8_t i;

    for (i = 0; i != BALLS; ++i)
        rules_ball(i);
    return 0;
}

void rules_ball(uint8_t i) FASTCALL
{
    uint16_t a = FLYING + 8 * i;
    ball_t *b = more.balls + i;

    b->x = rd(IN_MAIN, a);
    b->y = rd(IN_MAIN, a + 1);
    b->dx = (int8_t)rd(IN_MAIN, a + 2);
    b->dy = (int8_t)rd(IN_MAIN, a + 3);
    b->picture = rd(IN_MAIN, a + 4);
}

static void start_state(void)
{
    uint8_t i, k;
    uint16_t a;
    uint8_t *p = (uint8_t *)&game;

    for (i = 0; i != sizeof starts / sizeof *starts; ++i) {
        a = starts[i][0];
        for (k = (uint8_t)starts[i][1]; k; --k)
            *p++ = rd(IN_MAIN, a++);
    }
    p = &more.exits[0][0];
    for (k = 0; k != sizeof more.exits; ++k)
        *p++ = rd(IN_MAIN, EXITS + k);
}

void *rules_new(void)
{
    static ball_t balls[BALLS];
    uint8_t i;

    /* Fault: a second game goes on with the balls where the first had them. */
    memcpy(balls, more.balls, sizeof balls);
    memset(&more, 0, sizeof more);
    memcpy(more.balls, balls, sizeof balls);
    start_state();
    lift_go(0);
    more.left = TIME_START;
    more.vision = 0x8B;
    more.aura = 0x7F;
    more.room = 21;
    more.smoke = SMOKE_ME;
    more.in_play = 1;
    for (i = 0; i != 2; ++i) {
        wr(IN_3, 0xD297 + 16 * i, 0x13);        /* the walls that a helper opens */
        wr(IN_3, 0xDABF + 16 * i, 0x13);
    }
    return 0;
}

uint8_t add(uint8_t v, int8_t n)
{
    uint8_t p = (v & PERCENT) + n;

    if (p & 0x80)
        p = 0;
    if (p > 100)
        p = 100;
    if (v & 0x80)
        p |= 0x80;
    return p;
}

uint8_t thing(uint8_t n, uint8_t field)
{
    /* Two objects shine with the armour. */
    if (field == 6 && more.deeds & DEED_ARMOUR && (n == BROKEN_GLASS || n == PAD))
        return 0x47;
    if (field == 3 && n == BALL)
        return more.vision;
    return rd(IN_MAIN, 0x9A1D + 8 * (uint16_t)n + field);
}

uint8_t has(const uint8_t *list, uint8_t n)
{
    uint8_t i;

    for (i = 0; i != HANDS; ++i)
        if (list[i] == n)
            return 1;
    return 0;
}

uint8_t is_worn(uint8_t n) FASTCALL
{
    return has(game.worn, n);
}

uint8_t is_carried(uint8_t n) FASTCALL
{
    return has(game.carried, n);
}

void drop_from(uint8_t *list, uint8_t n)
{
    uint8_t i = 0;

    while (i != HANDS && list[i] != n)
        ++i;
    if (i == HANDS)
        return;
    for (; i != HANDS - 1; ++i)
        list[i] = list[i + 1];
    list[i] = 0;
}

void add_to(uint8_t *list, uint8_t n)
{
    while (*list)
        ++list;
    *list = n;
}

/* The original's own: the word at the first two bytes gets the word one byte on added. */
uint8_t chance(void)
{
    uint16_t n = more.chance[0] | (uint16_t)more.chance[1] << 8;

    n += more.chance[1] | (uint16_t)(uint8_t)more.clock << 8;
    more.chance[1] = n >> 8;
    more.chance[0] = more.chance[1] + (uint8_t)n;
    return more.chance[0];
}

void place_for(uint8_t room, uint8_t *at)
{
    at[0] = rd(IN_MAIN, PLACES + 2 * room);
    at[1] = rd(IN_MAIN, PLACES + 2 * room + 1);
}

/* The lift stands at floor `to`: only the first room there has a way into it. */
uint8_t lift_go(uint8_t to)
{
    uint8_t i;

    for (i = 1; i < ROOMS; i += 8)
        more.exits[i][0] = 0xFF;
    more.floor = to;
    to = 8 * to + 1;
    more.exits[to][0] = 0;
    more.exits[0][1] = to;
    return to;
}

uint8_t rules_score(void)
{
    uint8_t n = 0, i;

    for (i = 0; i != ROOMS; ++i)
        n += more.been[i];
    --n;
    if (more.spells & SPELL_CRYSTALS)
        n += 4;
    if (more.spells & SPELL_CANDLE)
        n += 2;
    if (more.spells & SPELL_ARMOUR)
        n += 2;
    if (more.spells & SPELL_FUMES)
        n += 2;
    n += more.spells & SPELL_RELEASE;
    if (more.deeds & DEED_FREE)
        n += 10;
    return n + more.sent_home;
}

void game_over(uint8_t bank, uint16_t a)
{
    more.in_play = 0;
    window_lines(W_OVER, rd(bank, a));
    window(W_OVER);
    number(IN_4, 0xC81B, rules_score());
    number(IN_4, 0xC82A, more.left);
    text(IN_4, 0xC800);
    text(bank, a + 1);
    press_fire();
    stop(STOP_OVER);
}

/* --- the clock --------------------------------------------------------------- */

static void minute(void)
{
    uint8_t i, k;
    uint16_t a = MINUTES;
    person_t *p = game.people;

    for (i = 0; i != BANSHEE; ++i, ++p, a += 8) {
        k = p->food & ASLEEP ? 4 : 0;
        p->strength = add(p->strength, (int8_t)rd(IN_MAIN, a + k));
        p->happiness = add(p->happiness, (int8_t)rd(IN_MAIN, a + k + 1));
        p->stamina = add(p->stamina, (int8_t)rd(IN_MAIN, a + k + 2));
        p->magic = add(p->magic, (int8_t)rd(IN_MAIN, a + k + 3));
    }
    p = game.people;
    for (i = 0; i != BANSHEE; ++i, ++p) {
        if (!(p->stamina & PERCENT))
            p->food |= ASLEEP;
        else if ((p->stamina & PERCENT) == 100)
            p->food &= ~ASLEEP;
        if (!(p->strength & PERCENT)) {
            who = i;
            game_over(IN_4, 0xC9B3);
        }
    }
}

/* Nobody stands where a tile of the map is a wall. x is the column of the person. */
static uint8_t in_wall(place_t *at, uint8_t x)
{
    uint16_t a = ROOM_MAPS + 160 * (uint16_t)at->room + (x >> 1 & 15) + (uint8_t)((at->y - 5) << 3);
    uint8_t i, t;

    for (i = 0; i != 2; ++i, a += 16) {
        t = rd(IN_3, a);
        if (t && (t < 11 || (t >= 14 && t < 23) || t == 28))
            return 1;
    }
    return 0;
}

static void walk(void)
{
    uint8_t x, left, to, at_end;
    place_t *at;

    more.walker = (more.walker + 1) & (PEOPLE - 1);
    if (more.walker == GIMBAL && !(more.deeds & DEED_FREE))
        return;
    if (more.walker == BANSHEE && !(more.deeds & DEED_BANSHEE))
        return;
    /* Fault: the banshee rests when Thor is asleep, not when she is. */
    if (game.people[more.walker == BANSHEE ? THOR : more.walker].food & ASLEEP)
        return;
    at = game.person_at + more.walker;
    if (at->room == NOWHERE + 1)
        return;
    if (at->room == NOWHERE) {
        at->room = more.room < 28 ? more.room + 28 : more.room - 28;
        place_for(at->room, &at->x);
        return;
    }
    left = (more.left + more.walker) & 1;
    to = more.exits[at->room][left ^ 1];
    at_end = left ? 2 : 28;
    x = at->x;
    if (x != at_end) {
        x = left ? x - 2 : x + 2;
        if (in_wall(at, x))
            return;
        at->x = x;
        if (x != at_end)
            return;
    }
    if (to == 0xFF)
        return;
    at->x = left ? 28 : 2;
    at->room = to;
}

/* Nobody calls the lift: it goes where it likes, but not from under the knight. */
static void lift_drifts(void)
{
    uint8_t to;

    if (!more.room || !((more.room - 1) & 7))
        return;
    while ((to = chance()) >= 8)
        ;
    if (to == 7 || (to >= 5 && !(more.helps & HELP_LIFT)))
        return;
    lift_go(to);
}

void *rules_tick(void)
{
    if (!more.in_play)
        return 0;
    ++more.clock;
    if (!more.ticks)
        walk();
    if (++more.ticks != 50)
        return 0;
    more.ticks = 0;
    if (++more.seconds != 60)
        return 0;
    more.seconds = 0;
    minute();
    game.me.magic = add(game.me.magic, 10);
    if (is_worn(TALISMAN))
        game.me.magic = add(game.me.magic, 20);
    lift_drifts();
    /* Fault: it starts with bit 7, so it goes on to the texts of other objects for hours. */
    if (++more.vision == 16)
        more.vision = 11;
    if (++more.fifths != 5)
        return 0;
    more.fifths = 0;
    if (!--more.left)
        game_over(IN_4, 0xCA21);
    sound(SOUND_FIRE);
    return 0;
}
