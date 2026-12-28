/* Commands to people, the help that they give, spells, the horn and the lift. */
#include "rules.h"

static person_t *whom;

static uint8_t stat(uint8_t v)
{
    return v & PERCENT;
}

static void answer(uint16_t a)
{
    MESSAGE(W_ANSWER, a);
}

static void willing(uint8_t n)
{
    if (stat(whom->happiness) < n)
        answer(0xCA03);
}

void asleep_ends(void)
{
    if (!(whom->food & ASLEEP))
        return;
    window(W_ASLEEP);
    text(IN_6, 0xC36F);
    end_shown();
}

static void go_to_sleep(void)
{
    if (whom->food & ASLEEP)
        answer(0xCA21);
    if (stat(whom->stamina) >= 70)
        answer(0xCA2E);
    willing(30);
    whom->food |= ASLEEP;
    answer(0xCA45);
}

static void wake_up(void)
{
    if (!(whom->food & ASLEEP))
        answer(0xCA58);
    if (stat(whom->stamina) < 30)
        answer(0xCA64);
    willing(30);
    whom->food &= ~ASLEEP;
    answer(0xCA70);
}

static void go_away(void)
{
    if (who == GIMBAL && !(more.deeds & DEED_FREE))
        MESSAGE(W_RESULT, 0xD9CB);
    whom->happiness = add(whom->happiness, -3);
    asleep_ends();
    if (stat(whom->stamina) < 20)
        answer(0xCA80);
    willing(20);
    game.person_at[who].room = NOWHERE;
    answer(0xCA8C);
}

/* Food becomes strength. */
static void eat(void)
{
    uint8_t n;

    asleep_ends();
    if (!stat(whom->food))
        answer(0xCAA4);
    if (whom->stamina < 20)
        answer(0xCAB8);
    if (whom->happiness < 30)
        answer(0xCA03);
    n = 100 - stat(whom->strength);
    if (n > stat(whom->food))
        n = stat(whom->food);
    whom->strength += n;
    whom->food -= n;
    answer(0xCAC9);
}

static void be_happy(void)
{
    asleep_ends();
    if (whom->stamina < 30)
        answer(0xCAE2);
    if (whom->happiness < 5)
        answer(0xCA03);
    whom->happiness = (whom->happiness & 0x80) | rd(IN_MAIN, 0x7F5C + who);
    answer(0xCAEB);
}

/* --- help ---------------------------------------------------------------------- */

#define CANNOT 0x6AD9       /* in main memory: {WHO} CANNOT HELP YOU, and a word after it */
#define CANNOT_WORD 0x6AE5
#define HERE_WORD 0xA9
#define YET_WORD  0xAA

static void cannot(uint8_t word) FASTCALL
{
    wr(IN_MAIN, CANNOT_WORD, word);
    end_with(W_ANSWER, IN_MAIN, CANNOT);
}

static void helps(uint8_t bit, uint16_t a)
{
    more.helps |= bit;
    MESSAGE(W_OVER, a);
}

static void once(uint8_t bit) FASTCALL
{
    if (more.helps & bit)
        MESSAGE(W_OVER, 0xE201);
}

static void wall_opens(uint16_t a) FASTCALL
{
    wr(IN_3, a, 0);
    wr(IN_3, a + 16, 0);
}

static void help(void)
{
    uint8_t n;
    uint16_t a;
    uint8_t *list = game.held[who];

    asleep_ends();
    if (who != BANSHEE) {
        if (!(whom->magic & 0x80))
            cannot(' ');
        if (stat(whom->stamina) < 10)
            answer(0xCA9D);
        willing(10);
    }
    switch (who) {
    case THOR:
        if (!more.room) {
            once(HELP_LIFT);
            helps(HELP_LIFT, 0xE223);
        }
        if (more.room != 9)
            cannot(HERE_WORD);
        once(HELP_TOWER);
        helps(HELP_TOWER, 0xE26A);
        break;
    case FLORIN:
        if (!has(list, GLUE) || !has(list, BROKEN_TALISMAN))
            cannot(' ');
        drop_from(list, BROKEN_TALISMAN);
        add_to(list, TALISMAN);
        helps(0, 0xE2F5);
        break;
    case SAMSUN:
        if (more.room != 46)
            cannot(HERE_WORD);
        once(HELP_BRIDGE);
        drop_from(list, PLATFORM);
        game.thing_at[PLATFORM].room = 46;
        game.thing_at[PLATFORM].x = 15;
        game.thing_at[PLATFORM].y = 16;
        helps(HELP_BRIDGE, 0xE354);
        break;
    case ELRAND:
        if (more.room != 29)
            cannot(HERE_WORD);
        once(HELP_WALL);
        if (!(more.helps & HELP_TOWER))
            cannot(YET_WORD);
        wall_opens(0xD297);
        /* Rubble: two lumps of brickwork that lay nowhere. */
        game.thing_at[25].room = 29;
        game.thing_at[44].room = 29;
        helps(HELP_WALL, 0xE390);
        break;
    case ROSMAR:
        if (more.room != 42)
            cannot(HERE_WORD);
        once(HELP_HOLE);
        wall_opens(0xDABF);
        drop_from(list, FUSE);
        helps(HELP_HOLE, 0xE3C0);
        break;
    case BANSHEE:
        n = (uint8_t)(more.clock >> 8) >> 3 & 15;
        a = 0xE429;
        while (n)
            if (!rd(IN_6, a++))
                --n;
        MESSAGE(W_OVER, a);
        break;
    default:
        cannot(' ');
    }
}

void command_people(void)
{
    uint8_t n;

    choose_person(0xC4AB, 0xC984);
    command_text(IN_6, 0xC830);
    menu(W_COMMAND);
    text(IN_6, 0xC987);
    n = pick();
    command_nth(IN_6, 0xC9D6, n);
    confirm();
    whom = game.people + who;
    whom->happiness = add(whom->happiness, 2);
    switch (n) {
    case 0:
        go_to_sleep();
        break;
    case 1:
        wake_up();
        break;
    case 2:
        go_away();
        break;
    case 3:
        help();
        break;
    case 4:
        eat();
        break;
    default:
        be_happy();
    }
}

/* --- where somebody is ----------------------------------------------------------- */

#define ALL_PEOPLE   0x864F     /* lists for choose_from: with Gimbal and the banshee */
#define NOT_BANSHEE  0x8659
#define NOT_GIMBAL   0x8662
#define ONLY_MORTALS 0x866B

void command_locate(void)
{
    int8_t dx = 0, dy = 0;
    uint8_t to, here = more.room - 1;

    line_new(0xDBF4);
    choose_from(ALL_PEOPLE, 0xC4B0);
    confirm();
    window(W_WAY);
    to = game.person_at[who].room;
    if (to) {       /* the rooms are 8 to a floor */
        --to;
        if ((to & 7) != (here & 7))
            dx = (to & 7) < (here & 7) ? -1 : 1;
        if (to >> 3 != here >> 3)
            dy = to >> 3 < here >> 3 ? -1 : 1;
        way(1, dx, dy);
    } else
        way(0, 0, 0);
    text(IN_6, 0xDBF7);
    if (!game.person_at[who].room)
        text(IN_6, 0xDBFC);
    end_shown();
}

/* --- spells -------------------------------------------------------------------- */

static void result(uint16_t a)
{
    MESSAGE(W_RESULT, a);
}

static void no_spell(void)
{
    result(0xD3DA);
}

static void needs(uint8_t yes) FASTCALL
{
    if (!yes)
        no_spell();
}

static void pay(uint8_t n) FASTCALL
{
    needs(stat(game.me.magic) >= n);
    game.me.magic -= n;
}

static void crystallium(void)
{
    if (more.deeds & DEED_FREE)
        result(0xD650);
    needs(game.person_at[GIMBAL].room == more.room && game.person_at[ORIK].room == more.room);
    needs(has(game.held[ORIK], BALL) && is_worn(RING));
    pay(55);
    magic();
    more.spells |= SPELL_CRYSTALS;
    result(0xD461);
}

static void candelium(void)
{
    if (more.deeds & DEED_CANDLE)
        result(0xD65B);
    needs(game.thing_at[CLOVER].room == more.room && is_carried(CANDLE));
    pay(20);
    magic();
    if (!is_worn(SHIELD)) {
        say(W_RESULT, IN_6, 0xD415);
        game_over(IN_4, 0xC9A3);
    }
    more.deeds |= DEED_CANDLE;
    more.spells |= SPELL_CANDLE;
    result(0xD49C);
}

static void armouris(void)
{
    place_t *p = game.thing_at + LIQUID;

    if (more.deeds & DEED_ARMOUR)
        result(0xD66A);
    needs(p->room == more.room && p->y == knight_row() && (uint8_t)(knight_column() - p->x + 1) < 3);
    pay(10);
    magic();
    more.deeds |= DEED_ARMOUR;
    more.spells |= SPELL_ARMOUR;
    p->room = NOWHERE;
    game.ink = 0x47;
    result(0xD4E1);
}

static void fumaticus(void)
{
    if (more.deeds & DEED_GAS)
        result(0xD680);
    needs(more.left != TIME_START && is_carried(PLANT) && is_carried(HERRING));
    pay(35);
    magic();
    more.deeds |= DEED_GAS;
    more.spells |= SPELL_FUMES;
    result(0xD58C);
}

static void project(void)
{
    place_t *p;

    line_new(0xD6BC);
    choose_from(ALL_PEOPLE, 0xC4CD);
    confirm();
    p = game.person_at + who;
    needs(is_carried(BALL) && is_worn(TALISMAN));
    needs(p->room != more.room && p->room < NOWHERE);
    pay(70);
    magic();
    more.room = p->room;
    game.x = p->x << 3;
    game.y = p->y << 3;
    result(0xD60A);
}

static void release(void)
{
    needs(more.spells == (SPELL_CRYSTALS | SPELL_CANDLE | SPELL_ARMOUR | SPELL_FUMES) && more.deeds & DEED_FREE);
    needs(is_worn(TALISMAN) && is_worn(RING));
    pay(95);
    magic();
    more.spells |= SPELL_RELEASE;
    MESSAGE(W_SPELLS, 0xD6C9);
}

void command_spell(void)
{
    uint8_t n;

    line_new(0xD3A0);
    window_lines(W_SPELLS, rd(IN_6, 0xD3A7));
    menu(W_SPELLS);
    text(IN_6, 0xD3A8);
    n = pick();
    if (n != 4) {
        command_new();
        command_nth(IN_6, 0xD6AC, n);
        confirm();
    }
    switch (n) {
    case 0:
        crystallium();
        break;
    case 1:
        candelium();
        break;
    case 2:
        armouris();
        break;
    case 3:
        fumaticus();
        break;
    case 4:
        project();
        break;
    case 5:
        release();
        break;
    default:
        magic();
        game_over(IN_4, 0xC8A5);
    }
}

/* --- the horn --------------------------------------------------------------------- */

#define ORDER_HOME 0x8529

static void called(uint16_t a)
{
    MESSAGE(W_CALLED, a);
}

static void summon(void)
{
    uint8_t at[2], free = more.deeds & DEED_FREE, out = more.deeds & DEED_BANSHEE;
    place_t *p;

    line_new(0xDA54);
    choose_from(free && out ? ALL_PEOPLE : free ? NOT_BANSHEE : out ? NOT_GIMBAL : ONLY_MORTALS, 0xC4A6);
    confirm();
    p = game.person_at + who;
    whom = game.people + who;
    if (p->room == more.room)
        called(0xDAD7);
    if (p->room == NOWHERE + 1)
        called(0xDB39);
    if (who != BANSHEE) {
        if (whom->food & ASLEEP)
            called(0xDA93);
        if (stat(whom->happiness) < 35)
            called(0xDA9E);
        if (stat(whom->stamina) < 25)
            called(0xDABC);
    }
    place_for(more.room, at);
    if ((uint8_t)(knight_column() - at[0] + 2) < 4 && (uint8_t)((game.y >> 3) - at[1] + 3) < 7)
        result(0xD9F3);
    p->room = more.room;
    p->x = at[0];
    p->y = at[1];
    more.smoke = who + 1;
    if (who != BANSHEE) {
        whom->strength -= 4;
        whom->happiness -= 3;
        whom->stamina -= 7;
        game.me.magic -= 3;
    }
    if (!(more.spells & SPELL_RELEASE) || rd(IN_MAIN, ORDER_HOME + more.sent_home) != who)
        called(0xDB16);
    p->room = NOWHERE + 1;
    more.smoke = 0;
    if (++more.sent_home != PEOPLE) {
        magic();
        called(0xDB4E);
    }
    magic();
    window(36);
    text(IN_6, 0xC379);
    game.x = 120;
    game.y = 75;
    game.dx = game.dy = 0;
    show_ending();
    game_over(IN_4, 0xC906);
}

void command_blow(void)
{
    name_thing(game.carried, 0xDA36, 0xDA4C);
    if (what == HORN)
        summon();
    confirm();
    MESSAGE(W_BLOW, thing(what, 0) & 0x40 ? 0xDA56 : 0xDAE3);
}

/* --- the lift ---------------------------------------------------------------------- */

void command_lift(void)
{
    uint8_t to;

    line_new(0xDC37);
    menu(W_LIFT);
    text(IN_6, 0xDC41);
    to = pick();
    command_nth(IN_6, 0xDC71, to);
    confirm();
    if (to >= 5 && !(more.helps & HELP_LIFT))
        MESSAGE(W_OVER, 0xDC7F);
    lift_go(to);
    sound(SOUND_LIFT);
    answer(0xDC61);
}

void command_call(void)
{
    line_new(0xDC26);
    confirm();
    lift_go((more.room - 1) >> 3);
    more.edge &= HIT_RIGHT;
    sound(SOUND_CALL);
    answer(0xDC2D);
}
