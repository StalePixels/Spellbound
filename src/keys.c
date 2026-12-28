/* Keys and joysticks. The interrupt reads them, so a short press is never lost. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>
#include "game.h"

settings_t settings = { CONTROL_KEYS, 0, 1, { 38, 37, 5, 1, 35 } };

static volatile uint8_t down, pressed;

/* Key n is bit n % 5 of half row n / 5: CAPS to V, A to G, Q to T, 1 to 5, 0 to 6, P to Y,
 * ENTER to H, SPACE to B. */
static uint8_t key(uint8_t n)
{
    uint8_t row = n / 5, high = ~(1 << row);

    return !(z80_inp((uint16_t)high << 8 | 0xFE) >> (n - 5 * row) & 1);
}

uint8_t key_scan(void)
{
    uint8_t n;

    for (n = 0; n != 40; ++n)
        if (key(n))
            return n;
    return NO_KEY;
}

void keys_read(void)
{
    /* Left, right, up, down, fire on the cursor keys, and on Sinclair joystick 1. */
    static const uint8_t cursor_keys[5] = { 19, 22, 23, 24, 20 };
    static const uint8_t sinclair[5] = { 24, 23, 21, 22, 20 };
    const uint8_t *p = settings.keys;
    uint8_t k = 0, i, v;

    if (settings.control == CONTROL_KEMPSTON) {
        v = z80_inp(0x1F);
        k = (v & 1 ? KEY_RIGHT : 0) | (v & 2 ? KEY_LEFT : 0) | (v & 4 ? KEY_DOWN : 0) | (v & 8 ? KEY_UP : 0)
            | (v & 0x70 ? KEY_FIRE : 0);
    } else {
        if (settings.control == CONTROL_CURSOR)
            p = cursor_keys;
        else if (settings.control == CONTROL_SINCLAIR)
            p = sinclair;
        for (i = 0; i != 5; ++i)
            if (key(p[i]))
                k |= 1 << i;
    }
    if (key(0) && key(35))
        k |= KEY_BREAK;
    pressed |= k;
    down = k;
}

/* What is down, or was down since the last call. */
uint8_t keys_now(void)
{
    uint8_t k = pressed;

    pressed = 0;
    return k | down;
}

void keys_wait_up(void)
{
    do
        step_wait();
    while (down & KEY_FIRE);
    pressed = 0;
}
