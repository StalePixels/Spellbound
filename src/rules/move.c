/* The player walks, jumps and falls, and goes from room to room. */
#include "rules.h"

/* The rows that he moves in each step of a jump. The fall reads them backwards. */
#define JUMP      0x989E
#define FALL_LAST 0x98AB
#define FALL_FAST 7

/* Which side of him has a wall in the way of dx and dy. */
static void collide(void)
{
    uint8_t y = game.y + game.dy, n = y & 7 ? 5 : 4, hit;
    uint8_t *p = solid + ((uint16_t)(y >> 3) << 5);
    uint8_t left = (uint8_t)(game.x + game.dx) >> 3, right = (uint8_t)(game.x + game.dx + 15) >> 3;

    hit = more.edge;
    if (game.x >= 5 && game.x < 0xE6)
        hit = 0;
    for (; n; --n, p += 32) {
        if (p[left] & SOLID_WALL)
            hit |= HIT_LEFT;
        if (p[right] & SOLID_WALL)
            hit |= HIT_RIGHT;
    }
    more.blocked = hit;
}

/* He cannot go on in the direction of dx. */
static uint8_t stopped(void)
{
    uint8_t v = (uint8_t)game.dx ^ more.blocked;

    return v == 0xFF || v == 0xFD || v == 1 || v == 0;
}

static uint8_t roof(void)
{
    uint8_t *p = solid + ((uint16_t)((uint8_t)(game.y + game.dy) >> 3) << 5) + ((uint8_t)(game.x + 4) >> 3);

    if (!((p[0] | p[1] | p[-32] | p[-31]) & SOLID_ROOF))
        return 0;
    game.dy = 0;
    return 1;
}

static void step(void)
{
    game.x += game.dx;
    game.y += game.dy;
    show_step();
}

/* A ball turns at the edges of the room and hurts him when it is on him. */
static void fly(uint8_t n)
{
    uint8_t i;
    ball_t *b = more.balls;

    for (i = 0; i != n; ++i, ++b) {
        b->x += b->dx;
        b->y += b->dy;
        if (b->x == 0 || b->x == 0xF4)
            b->dx = -b->dx;
        if (b->y == 0xAC || b->y == 0x28)
            b->dy = -b->dy;
        b->picture = 0x74 + ((b->picture - 0x74 + 1) & 3);
        if ((uint8_t)(b->x + 6 - game.x) >= 21 || (uint8_t)(b->y - game.y) >= 39)
            continue;
        if (is_worn(SHIELD)) {
            ball_noise(0);
            continue;
        }
        --game.me.strength;
        show_panel();
        if (!game.me.strength)
            game_over(IN_4, 0xC982);
        ball_noise(1);
    }
}

static uint8_t has_light(void)
{
    if (more.deeds & DEED_ARMOUR || is_carried(BOTTLE))
        return 1;
    if (!is_carried(CANDLE) && game.thing_at[CANDLE].room != 18)
        return 0;
    return more.deeds & DEED_CANDLE;
}

static void fate(uint16_t a, uint16_t end)
{
    show_dark(more.room != 34);
    window(W_FATE);
    text(IN_6, a);
    press_fire();
    game_over(IN_4, end);
}

/* What a room does to him all the time that he is in it. */
static void dangers(void)
{
    switch (more.room) {
    case 12:
    case 37:
    case 51:
        fly(BALLS);
        break;
    case 19:
    case 50:
        fly(1);
        break;
    case 15:
    case 18:
        if (!has_light())
            fate(0xE0B7, 0xC846);
        break;
    case 34:
        if (!(more.deeds & DEED_GAS))
            fate(0xE135, 0xC8FA);
        break;
    case 46:
        if (game.y == 152)
            game_over(IN_4, 0xE1C1);
        break;
    case 47:
        if (game.y == 152 && game.x < 209) {
            game.y = 48;
            more.room = 55;
            rules_enter();
        }
        break;
    case 54:
        if (game.y == 152) {
            game.dx = 2;
            step();
        }
        break;
    }
}

static void leave(uint8_t right, uint8_t x)
{
    uint8_t to = more.exits[more.room][right];

    more.edge = 0;
    if (to == 0xFF) {
        more.edge = right ? HIT_RIGHT : HIT_LEFT;
        return;
    }
    more.room = to;
    game.x = x;
    rules_enter();
}

static void between(void)
{
    game.dx = game.dy = 0;
    if (game.x < 3)
        leave(0, 0xE4);
    else if (game.x >= 0xE7)
        leave(1, 4);
    dangers();
}

static void fall(int8_t dx)
{
    uint16_t at = FALL_LAST;
    uint8_t *p;

    for (;;) {
        if (more.blocked)
            dx = 0;
        game.dy = (int8_t)rd(IN_MAIN, at);
        if (game.dy != FALL_FAST)
            --at;
        game.dx = dx;
        p = solid + ((uint16_t)((uint8_t)(game.y + (game.y & 7 ? 8 : 0) + 32) >> 3) << 5) + ((uint8_t)(game.x + 4) >> 3);
        if ((p[0] | p[1]) & SOLID_FLOOR) {
            game.dy = -game.y & 7;
            step();
            game.dx = game.dy = 0;
            return;
        }
        collide();
        if (stopped())
            game.dx = dx = 0;
        step();
        between();
    }
}

static void jump(int8_t dx)
{
    uint16_t at = JUMP;
    uint8_t v, hit;

    while (game.y >= 8 && (v = rd(IN_MAIN, at)) != 0) {
        game.dy = -(int8_t)v;
        game.dx = dx;
        collide();
        if (stopped())
            game.dx = dx = 0;
        hit = roof();
        step();
        if (hit)
            break;
        between();
        ++at;
    }
    fall(dx);
}

void *rules_pass(void)
{
    uint8_t k;

    between();
    fall(0);
    k = keys_now();
    if (k & KEY_BREAK)
        game_over(IN_4, 0xC835);
    collide();
    if (k & (KEY_LEFT | KEY_RIGHT)) {
        if (more.blocked & (k & KEY_LEFT ? HIT_LEFT : HIT_RIGHT))
            return 0;
        more.facing = k & KEY_LEFT;
        game.dx = k & KEY_LEFT ? -2 : 2;
        if (k & KEY_UP) {
            jump(game.dx);
            return 0;
        }
        game.dy = 0;
        step();
        fall(0);
        return 0;
    }
    if (k & KEY_UP) {
        jump(0);
        return 0;
    }
    if (k & KEY_FIRE)
        return (void *)1;
    step();
    return 0;
}

/* The room is new, or is drawn again. It costs him strength. */
void *rules_enter(void)
{
    if (!game.me.strength) {
        if (!is_worn(ANKH))
            game_over(IN_4, 0xC982);
        game.me.strength = 61;
    }
    --game.me.strength;
    show_room();
    more.been[more.room] = 1;
    more.smoke = 0;
    return 0;
}
