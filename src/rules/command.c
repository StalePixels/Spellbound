/* The menu of commands, and the commands about objects. */
#include "rules.h"

/* --- windows with a question ------------------------------------------------- */

void open_sized(uint8_t win, uint8_t bank, uint16_t a)
{
    window_lines(win, rd(bank, a));
    window(win);
    text(bank, a + 1);
}

void say(uint8_t win, uint8_t bank, uint16_t a)
{
    open_sized(win, bank, a);
    press_fire();
}

void end_with(uint8_t win, uint8_t bank, uint16_t a)
{
    say(win, bank, a);
    stop(STOP_COMMAND);
}

void end_shown(void)
{
    press_fire();
    stop(STOP_COMMAND);
}

void confirm(void)
{
    sound(SOUND_ASK);
    menu(W_ASK);
    text(IN_6, 0xC34F);
    if (pick())
        stop(STOP_COMMAND);
}

/* A new command in the line at the top. */
void line_new(uint16_t a)
{
    command_new();
    command_text(IN_6, a);
}

static uint8_t count(const uint8_t *list)
{
    uint8_t n = 0;

    while (n != HANDS && list[n])
        ++n;
    return n;
}

static void list_things(const uint8_t *list, uint8_t n)
{
    uint8_t i;

    for (i = 0; i != n; ++i) {
        text(IN_6, NEW_LINE);
        text_nth(IN_6, NAMES_THINGS, list[i]);
    }
}

/* The player chooses from a list that is not empty. `what` is the answer. */
static void choose_thing(const uint8_t *list, uint16_t title)
{
    uint8_t n = count(list);

    window_lines(W_LIST, n + 3);
    menu(W_LIST);
    text(IN_6, title);
    list_things(list, n);
    what = list[pick()];
}

/* The same, and the answer goes to the line of the command. */
void name_thing(const uint8_t *list, uint16_t title, uint16_t line)
{
    sound(SOUND_OPEN);
    if (line)
        line_new(line);
    choose_thing(list, title);
    command_text(IN_MAIN, WHAT_TEXT);
}

/* What he carries now. */
static void hands(void)
{
    uint8_t n = count(game.carried);

    window_lines(W_LIST, n ? n + 3 : 4);
    window(W_LIST);
    text(IN_6, 0xC5FC);
    if (n)
        list_things(game.carried, n);
    else
        text(IN_6, NAMES_THINGS);
    end_shown();
}

/* `who` is the answer, from the numbers in `here`. */
static void choose(const uint8_t *here, uint8_t n, uint8_t lines, uint16_t title)
{
    uint8_t i;

    window_lines(W_PEOPLE, lines);
    menu(W_PEOPLE);
    text(IN_6, 0xC44F);
    text(IN_6, title);
    for (i = 0; i != n; ++i) {
        who = here[i];
        text(IN_6, NEW_LINE);
        text(IN_MAIN, WHO_TEXT);
    }
    who = here[pick()];
    command_text(IN_MAIN, WHO_TEXT);
}

/* One of the people in the room. */
void choose_person(uint16_t title, uint16_t line)
{
    uint8_t here[PEOPLE], n = 0, i;

    sound(SOUND_NOTE);
    if (line)
        line_new(line);
    for (i = 0; i != PEOPLE; ++i)
        if (game.person_at[i].room == more.room)
            here[n++] = i;
    if (!n)
        MESSAGE(W_NOTE, 0xC460);
    choose(here, n, n + 4, title);
}

/* One of the people in a list of the original: a number of lines, then who. */
void choose_from(uint16_t table, uint16_t title)
{
    uint8_t here[PEOPLE], n = 0, p, lines = rd(IN_MAIN, table);

    sound(SOUND_NOTE);
    while ((p = rd(IN_MAIN, ++table)) != 0xFF)
        here[n++] = p;
    choose(here, n, lines, title);
}

static void must_have(const uint8_t *list, uint16_t message)
{
    if (!list[0])
        MESSAGE(W_NOTE, message);
}

static void must_carry(void)
{
    must_have(game.carried, 0xC418);
}

/* --- the commands -------------------------------------------------------------- */

uint8_t knight_column(void)
{
    return game.x >> 3;
}

uint8_t knight_row(void)
{
    return (game.y >> 3) + 3;
}

static uint8_t weight(uint8_t n)
{
    return thing(n, 0) & 15;
}

static uint8_t weights(const uint8_t *list)
{
    uint8_t n = 0, i;

    for (i = 0; i != HANDS && list[i]; ++i)
        n += weight(list[i]);
    return n;
}

static void hands_free(void)
{
    if (game.carried[HANDS - 1])
        MESSAGE(W_NOTE, 0xC63A);
}

/* Can he carry it too? His strength is the limit. */
static void lift(void)
{
    uint8_t left;

    hands_free();
    left = (game.me.strength & PERCENT) - weights(game.carried);
    if (!((uint8_t)(weight(what) - left) & 0x80))
        MESSAGE(W_NOTE, 0xC64F);
}

static void pick_up(void)
{
    uint8_t i, x = knight_column(), y = knight_row();
    place_t *p = game.thing_at;

    line_new(0xC610);
    for (i = 0; i != THINGS; ++i, ++p)
        if (p->room == more.room && p->y == y && (uint8_t)(p->x - (uint8_t)(x - 2)) < 5)
            break;
    /* Fault: the original has a message for a room with nothing in it, 0xC61B, and never shows it. */
    if (i == THINGS)
        MESSAGE(W_NOTE, 0xC629);
    what = i;
    command_text(IN_MAIN, WHAT_TEXT);
    confirm();
    if (what == LIQUID)
        MESSAGE(W_NOTE, 0xC664);
    lift();
    add_to(game.carried, what);
    p->room = NOWHERE;
    hands();
}

/* What is left of an object that falls: the bottle breaks, and the banshee comes out. */
static uint8_t falls(void)
{
    place_t *p = game.person_at + BANSHEE;

    if (what != BOTTLE)
        return what;
    window(W_BOTTLE);
    text(IN_6, 0xC6C4);
    more.deeds |= DEED_BANSHEE;
    press_fire();
    p->room = more.room;
    place_for(more.room, &p->x);
    return BROKEN_GLASS;
}

static void drop(void)
{
    place_t *p;

    must_carry();
    name_thing(game.carried, 0xC695, 0xC6AB);
    confirm();
    if (thing(what, 0) & 0x10)
        MESSAGE(W_NOTE, 0xC6B3);
    drop_from(game.carried, what);
    p = game.thing_at + falls();
    p->room = more.room;
    p->x = knight_column() + (game.x & 7 ? 1 : 0);
    p->y = knight_row();
    hands();
}

/* What a person does not give away. Miolnir is in the hands of a god. */
static uint8_t keeps(void)
{
    switch (who) {
    case THOR:
        if (what == MIOLNIR) {
            say(W_NOTE, IN_6, 0xC790);
            game_over(IN_4, 0xC997);
        }
        break;
    case FLORIN:
        if (what == POTION)
            game.me.strength = 96;
        return what == BUN || what == BROKEN_TALISMAN || what == GLUE || what == 30;
    case ORIK:
        return what == 2;
    case SAMSUN:
        return what == JAVELIN || what == PLATFORM;
    case ELRAND:
        return what == TRUMPET;
    case ROSMAR:
        return what == LASER || what == FUSE;
    }
    return 0;
}

static void take(void)
{
    person_t *p;
    uint8_t *list;

    choose_person(0xC475, 0xC74D);
    list = game.held[who];
    must_have(list, 0xC769);
    sound(SOUND_OPEN);
    choose_thing(list, 0xC72F);
    line_new(0xC745);
    command_text(IN_MAIN, WHAT_TEXT);
    command_text(IN_6, 0xC762);
    command_text(IN_MAIN, WHO_TEXT);
    confirm();
    p = game.people + who;
    p->happiness = add(p->happiness, -3);
    lift();
    if ((p->happiness & PERCENT) < 30 || keeps())
        MESSAGE(W_NOTE, 0xC77E);
    drop_from(list, what);
    add_to(game.carried, what);
    hands();
}

/* The gift that makes each person a helper. */
static uint8_t is_favour(void)
{
    switch (who) {
    case GIMBAL:
        return what == ANKH;
    case THOR:
        if (what != MIOLNIR)
            return 0;
        game.people[THOR].caption = 10;
        return 1;
    case FLORIN:
        return what == BROKEN_TALISMAN;
    case SAMSUN:
        return what == JAVELIN;
    case ELRAND:
        return 1;       /* Fault: he takes anything for the trumpet. */
    case ROSMAR:
        return what == LASER;
    }
    return 0;
}

static void give(void)
{
    person_t *p;
    uint8_t *list;

    must_carry();
    name_thing(game.carried, 0xC812, 0xC828);
    command_text(IN_6, 0xC830);
    choose_person(0xC48A, 0);
    confirm();
    p = game.people + who;
    p->happiness = add(p->happiness, 4);
    list = game.held[who];
    if (list[HANDS - 1])
        MESSAGE(W_NOTE, 0xC833);
    if ((p->strength & PERCENT) < (uint8_t)(weights(list) + weight(what)))
        MESSAGE(W_NOTE, 0xC847);
    if ((p->happiness & PERCENT) < 20)
        MESSAGE(W_NOTE, 0xC85D);
    if (is_favour())
        p->magic |= 0x80;
    add_to(list, what);
    drop_from(game.carried, what);
    hands();
}

/* --- examine --- */

static void tick(uint16_t a, uint8_t yes)
{
    wr(IN_6, a, yes ? 0x93 : 0x94);     /* the codes of the words YES and NO */
}

static void examine_thing(void)
{
    uint8_t k;

    must_carry();
    window_set(W_THING, F_Y2, 15);
    name_thing(game.carried, 0xC871, 0);
    confirm();
    k = thing(what, 0);
    number(IN_6, 0xC942, k & 15);
    tick(0xC955, k & 0x40);
    tick(0xC965, k & 0x20);
    tick(0xC975, thing(what, 1) & 8);
    window(W_THING);
    text(IN_6, 0xC92A);
    text_nth(IN_6, NAMES_THINGS, what);
    text(IN_6, 0xC935);
    window_set(W_ICON, F_INK, thing(what, 6));
    window(W_ICON);
    picture_thing(what, inner_x(), inner_y());
    end_shown();
}

static void examine_person(person_t *p)
{
    uint8_t n = p->food & ASLEEP ? 12 : p->caption & PERCENT;

    window(W_SELF);
    if (p == &game.me) {
        number(IN_4, 0xCA3A, rules_score());
        number(IN_4, 0xCA49, more.left);
    }
    window_set(W_FIGURE, F_INK, p == &game.me ? game.ink : p->ink);
    number(IN_6, 0xC8D4, p->strength & PERCENT);
    number(IN_6, 0xC8E8, p->happiness & PERCENT);
    number(IN_6, 0xC8FA, p->stamina & PERCENT);
    number(IN_6, 0xC90E, p->magic & PERCENT);
    number(IN_6, 0xC922, p->food & PERCENT);
    text(IN_6, 0xC8BF);
    text_nth(IN_4, 0xCA30, n);
    if (p == &game.me || p->picture) {
        window(W_FIGURE);
        picture_person(p == &game.me ? 0 : p->picture, inner_x(), inner_y());
    }
    end_shown();
}

static void examine(void)
{
    line_new(0xC88A);
    menu(W_EXAMINE);
    text(IN_6, 0xC893);
    switch (pick()) {
    case 0:
        examine_thing();
        break;
    case 1:
        window_set(W_FIGURE, F_X1, 17);
        choose_person(0xC49B, 0);
        confirm();
        game.people[who].happiness = add(game.people[who].happiness, 5);
        examine_person(game.people + who);
        break;
    default:
        window_set(W_FIGURE, F_X1, 16);
        command_text(IN_6, 0xC97B);
        confirm();
        who = ME_NAME;
        examine_person(&game.me);
    }
}

/* --- read, throw, wear, teleport --- */

void *rules_help(void)
{
    static const uint8_t win[3] = { 7, 8, 9 };
    static const uint16_t page[3] = { 0xC041, 0xC117, 0xC15B };
    uint8_t i;

    for (i = 0; i != 3; ++i) {
        window(win[i]);
        text(IN_6, page[i]);
        if (i == 1)
            show_keys();
        press_fire();
    }
    return 0;
}

/* Some texts are other ones when he has the right thing with him. */
static uint8_t text_of(void)
{
    if (what == SCROLL && more.deeds & DEED_CANDLE && is_carried(CANDLE))
        return 8;
    if (what == CANDLE && is_carried(BROKEN_GLASS))
        return 9;
    if (what == RUNESTONE && is_carried(RUNES))
        return 10;
    if (!(thing(what, 0) & 0x20))
        MESSAGE(W_NO_TEXT, 0xCB1B);
    return thing(what, 3) & 31;
}

static void read(void)
{
    uint8_t n;
    uint16_t a = 0xCB36;

    name_thing(game.carried, 0xCAFD, 0xCB13);
    confirm();
    if (what == MANUAL) {
        rules_help();
        stop(STOP_COMMAND);
    }
    if (what == PRISM) {
        if (options())
            stop(STOP_LOADED);
        stop(STOP_COMMAND);
    }
    n = text_of();
    while (n)
        if (!rd(IN_6, a++))
            --n;
    if (what == ADVERT)
        for (n = 0; n != 2; ++n) {
            screen_whole(n);
            press_fire();
        }
    MESSAGE(W_READ, a);
}

/* A crystal takes its colour out of the white-out around Gimbal. */
static void crystal(void)
{
    if (!(more.spells & SPELL_CRYSTALS))
        MESSAGE(W_RESULT, 0xD76D);
    more.aura &= what == GREEN ? 0xDF : what == RED ? 0xEF : 0xF7;
    drop_from(game.carried, what);
    if (more.aura == 0x47) {
        more.deeds |= DEED_FREE;
        game.people[GIMBAL].caption = 11;
        game.person_at[GIMBAL].y = 19;
        magic();
        MESSAGE(W_RESULT, 0xD481);
    }
    magic();
    MESSAGE(W_RESULT, what == BLUE ? 0xD7C7 : what == RED ? 0xD83E : 0xD8DC);
}

static void throw(void)
{
    uint8_t kind;
    place_t *at;

    name_thing(game.carried, 0xD748, 0xD75F);
    command_text(IN_6, 0xD768);
    choose_person(0xC4B9, 0);
    confirm();
    kind = thing(what, 1);
    if (weight(what) >= 12)
        game_over(IN_4, 0xC86B);
    if (kind & 0x40)
        game_over(IN_4, 0xC890);
    if (kind & 0x80 && who == GIMBAL)
        crystal();
    if (what == BUN || what == GLUE)
        MESSAGE(W_RESULT, 0xD996);
    drop_from(game.carried, what);
    at = game.thing_at + falls();
    at->room = more.room;
    at->x = game.person_at[who].x;
    at->y = game.person_at[who].y + 3;
    MESSAGE(W_RESULT, what == BOTTLE ? 0xD95C : 0xD946);
}

static void wear(void)
{
    menu(W_ASK);
    text(IN_6, 0xDB9B);
    if (!pick()) {
        must_carry();
        name_thing(game.carried, 0xDBB5, 0xDBAC);
        confirm();
        if (game.worn[HANDS - 1])
            MESSAGE(W_NOTE, 0xDBCA);
        if (!(thing(what, 1) & 8))
            MESSAGE(W_NOTE, 0xDBE1);
        drop_from(game.carried, what);
        add_to(game.worn, what);
        hands();
    }
    must_have(game.worn, 0xC434);
    name_thing(game.worn, 0xDBB3, 0xDBAA);
    confirm();
    hands_free();
    drop_from(game.worn, what);
    add_to(game.carried, what);
    hands();
}

static void teleport(void)
{
    place_t *p = game.thing_at + PAD;

    line_new(0xDC03);
    confirm();
    if (p->room == NOWHERE)
        MESSAGE(W_DANGER, 0xDC05);
    more.room = p->room;
    game.x = p->x << 3;
    game.y = (uint8_t)(p->y - 3) << 3;
    more.smoke = SMOKE_ME;
}

/* --- which commands there are --------------------------------------------------- */

static uint8_t kinds(uint8_t field)
{
    uint8_t i, bits = 0;

    for (i = 0; i != HANDS && game.carried[i]; ++i)
        bits |= thing(game.carried[i], field);
    return bits;
}

/* One bit for each command after the first five. */
static uint16_t commands(void)
{
    uint16_t c = 0;
    uint8_t k = kinds(0);

    if (is_carried(WAND))
        c |= 1;
    if (more.room && is_carried(BALL))
        c |= 1 << 1;
    if (is_carried(KEY))
        c |= 1 << 2;
    if (k & 0x20)
        c |= 1 << 3;
    if (k & 0x40)
        c |= 1 << 6;
    k = kinds(1);
    if (k & 0xE0)
        c |= 1 << 4;
    if (k & 8 || game.worn[0])
        c |= 1 << 7;
    if (game.me.magic & PERCENT)
        c |= 1 << 5;
    if (!more.room)
        c |= 1 << 8;
    if ((more.room & 7) == 1)
        c |= 1 << 9;
    return c;
}

static void command_do(uint8_t n)
{
    switch (n) {
    case 0:
        pick_up();
        break;
    case 1:
        drop();
        break;
    case 2:
        take();
        break;
    case 3:
        give();
        break;
    case 4:
        examine();
        break;
    case 5:
        command_people();
        break;
    case 6:
        command_locate();
        break;
    case 7:
        teleport();
        break;
    case 8:
        read();
        break;
    case 9:
        throw();
        break;
    case 10:
        command_spell();
        break;
    case 11:
        command_blow();
        break;
    case 12:
        wear();
        break;
    case 13:
        command_lift();
        break;
    default:
        command_call();
    }
}

void *rules_command(void)
{
    uint16_t c = commands(), bits;
    uint8_t n = 0, i;

    sound(SOUND_OPEN);
    for (bits = c; bits; bits >>= 1)
        n += (uint8_t)bits & 1;
    window_lines(W_COMMANDS, n + 8);
    menu(W_COMMANDS);
    text(IN_6, 0xC4E3);
    for (i = 0, bits = c; bits; ++i, bits >>= 1)
        if ((uint8_t)bits & 1)
            text_nth(IN_6, 0xC53B, i);
    n = pick();
    sound(SOUND_FIRE);
    if (n > 4) {
        n -= 4;
        for (i = 4, bits = c; n; ++i, bits >>= 1)
            if ((uint8_t)bits & 1)
                --n;
        n = i;
    }
    command_do(n);
    stop(STOP_COMMAND);
    return 0;
}
