/* The rules on this computer. Reads cases from stdin and writes what each one did.
 * A case: "case SEED KIND", then lines "ADDRESS VALUE" for bytes of the original's state,
 * then "go". KIND is "command", "tick N" or "walk KEYS". Built and run by rules.py. */
#include <setjmp.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

static uint8_t mem[8][65536];
static uint8_t win[37][8];
static uint8_t open_n;
static uint32_t seed;
static jmp_buf back;
static int frames, limit;
static const char *script;
static const char *wants;      /* "5,_,3": the next answers of the case, _ is one by chance */

uint8_t rd(uint8_t bank, uint16_t a) { return mem[bank][a]; }
void wr(uint8_t bank, uint16_t a, uint8_t v) { mem[bank][a] = v; }
void stop(uint8_t why) { longjmp(back, why); }

/* The places of the original for the state that is not in `game`. */
static const struct { int a; uint8_t *p; } one[] = {
    { 0x5C95, &more.room }, { 0x6465, &more.spells }, { 0x6484, &more.helps }, { 0x6490, &more.sent_home },
    { 0x648A, &more.floor }, { 0x649B, &more.left }, { 0x649C, &more.fifths }, { 0x649D, &more.seconds },
    { 0x5C76, &more.chance[0] }, { 0x5C77, &more.chance[1] }, { 0x9A50, &more.vision }, { 0x649E, &more.ticks }, { 0x6499, &more.walker }, { 0x64A1, &more.edge }
};
#define ONE (sizeof one / sizeof *one)
/* The bits of `deeds` are in two bytes of the original. */
static uint8_t deeds1, deeds2;

static uint8_t *place(int a)
{
    unsigned i;

    if (a >= 0x62C2 && a < 0x63F2)
        return (uint8_t *)&game + (a - 0x62C2);
    if (a >= 0x64C1 && a < 0x64C1 + ROOMS)
        return more.been + (a - 0x64C1);
    if (a >= 0x982A && a < 0x989C)
        return &more.exits[0][0] + (a - 0x982A);
    if (a == 0x5C78 || a == 0x5C79)
        return (uint8_t *)&more.clock + (a - 0x5C78);
    if (a == 0xE420)        /* in bank 3 */
        return &more.aura;
    if (a == 0x648B)
        return &deeds1;
    if (a == 0x648C)
        return &deeds2;
    for (i = 0; i != ONE; ++i)
        if (one[i].a == a)
            return one[i].p;
    fprintf(stderr, "no place for %04x\n", a);
    exit(1);
}

static void dump(void)
{
    unsigned i;
    int a;

    deeds1 = more.deeds & 7;
    deeds2 = more.deeds >> 3;
    printf("state ");
    for (a = 0x62C2; a < 0x63F2; ++a)
        printf("%02x", a >= 0x630C && a < 0x630E ? 0 : *place(a));
    for (a = 0x64C1; a < 0x64C1 + ROOMS; ++a)
        printf("%02x", *place(a));
    for (a = 0x982A; a < 0x989C; ++a)
        printf("%02x", *place(a));
    for (i = 0; i != ONE; ++i)
        printf("%02x", *one[i].p);
    printf("%02x%02x%02x%02x%02x", deeds1, deeds2, more.aura, mem[3][0xD297], mem[3][0xDABF]);
    for (i = 0; i != BALLS; ++i)
        printf("%02x%02x%02x%02x", more.balls[i].x, more.balls[i].y, (uint8_t)more.balls[i].dx, (uint8_t)more.balls[i].dy);
    printf("\n");
}

uint8_t keys_now(void)
{
    static const char names[] = "LRUDF";
    uint8_t k = 0;
    const char *p = strchr(names, script[frames / 8 % strlen(script)]);

    if (p && *p)
        k = 1 << (p - names);
    return script[frames / 8 % strlen(script)] == 'l' ? 5 : script[frames / 8 % strlen(script)] == 'r' ? 6 : k;
}

void show_step(void)
{
    printf("at %d %d %d\n", more.room, game.x, game.y);
    if (++frames == limit)
        longjmp(back, 9);
}

/* The rooms are drawn with the walls closed. */
static void room_solid(void)
{
    static uint8_t rooms[ROOMS][768];
    static int have;
    FILE *f;

    if (!have) {
        f = fopen(getenv("SPELL_SOLIDS"), "rb");
        if (!f || fread(rooms, sizeof rooms, 1, f) != 1)
            exit(2);
        fclose(f);
        have = 1;
    }
    memcpy(solid, rooms[more.room], 768);
}

void show_room(void) { room_solid(); }
void show_wait(uint8_t n) { (void)n; }
void show_ending(void) {}
void show_dark(uint8_t off) { (void)off; }
void show_keys(void) {}
void ball_noise(uint8_t hurts) { (void)hurts; }
void way(uint8_t known, int8_t dx, int8_t dy) { printf("way %d %d %d\n", known, dx, dy); }
void show_panel(void) {}
static void opened(uint8_t n) { open_n = n; printf("window %d %d %d\n", n, win[n][2], win[n][3]); }
void window(uint8_t n) { opened(n); }
void menu(uint8_t n) { opened(n); }
void window_lines(uint8_t n, uint8_t lines) { win[n][3] = win[n][2] + lines; }
void window_set(uint8_t n, uint8_t field, uint8_t v) { win[n][field] = v; }
void text(uint8_t bank, uint16_t a) { printf("text %d %04x\n", a < 0xC000 ? 0 : bank, a); }

void text_nth(uint8_t bank, uint16_t a, uint8_t n)
{
    while (n)
        if (!rd(bank, a++))
            --n;
    text(bank, a);
}

uint8_t pick(void)
{
    uint8_t lines = win[open_n][3] - win[open_n][2] - 2 - win[open_n][6], n;

    seed = (seed * 1103515245u + 12345u) & 0x7FFFFFFF;
    n = (seed >> 16) % lines;
    if (lines == 2)
        n = (seed >> 16) % 12 == 0;     /* most questions get a yes */
    if (*wants) {
        if (*wants != '_')
            n = atoi(wants) % lines;
        wants += strcspn(wants, ",");
        wants += *wants == ',';
    }
    printf("pick %d of %d\n", n, lines);
    return n;
}

void press_fire(void) { printf("wait\n"); }
void command_new(void) { opened(1); text(6, 0xC368); }
void command_text(uint8_t bank, uint16_t a) { text(bank, a); }
void command_nth(uint8_t bank, uint16_t a, uint8_t n) { text_nth(bank, a, n); }
void number(uint8_t bank, uint16_t a, uint8_t n) { printf("number %d %04x %d\n", bank, a, n); }
uint8_t inner_x(void) { return 0; }
uint8_t inner_y(void) { return 0; }
void picture_person(uint8_t n, uint8_t x, uint8_t y) { (void)n; (void)x; (void)y; }
void picture_thing(uint8_t n, uint8_t x, uint8_t y) { (void)n; (void)x; (void)y; }
void picture_scenery(uint8_t n, uint8_t x, uint8_t y, uint8_t f) { (void)n; (void)x; (void)y; (void)f; }
void screen_whole(uint8_t n) { (void)n; }
void magic(void) {}
uint8_t options(void) { return 0; }
void sound(uint8_t n) { (void)n; }

static void load(int bank, int offset, int length, int address)
{
    FILE *f = fopen(getenv("SPELL_TAPE"), "rb");

    if (!f || fseek(f, offset, SEEK_SET) || fread(mem[bank] + address, length, 1, f) != 1)
        exit(2);
    fclose(f);
}

int main(void)
{
    char line[256], kind[16], arg[200];
    unsigned a, v;
    int n, why;

    setvbuf(stdout, 0, _IOFBF, 1 << 20);
    while (fgets(line, sizeof line, stdin)) {
        arg[0] = 0;
        if (sscanf(line, "case %u %15s %199s", &seed, kind, arg) < 2)
            exit(3);
        load(0, 73188, 39295, 0x6680);
        load(3, 23943, 16384, 0xC000);
        load(4, 40358, 16384, 0xC000);
        load(6, 56773, 16384, 0xC000);
        memcpy(win, mem[0] + 0x98AD, sizeof win);
        rules_boot();
        rules_new();
        rules_enter();
        more.clock = 0;
        deeds1 = more.deeds & 7;
        deeds2 = more.deeds >> 3;
        while (fgets(line, sizeof line, stdin) && sscanf(line, "%x %x", &a, &v) == 2)
            *place(a) = v;
        more.deeds = (deeds1 & 7) | deeds2 << 3;
        fflush(stdout);
        printf("case\n");
        room_solid();
        frames = 0;
        why = setjmp(back);
        if (!why) {
            wants = arg;
            if (!strcmp(kind, "command"))
                rules_command();
            else if (!strcmp(kind, "tick"))
                for (n = atoi(arg); n; --n)
                    rules_tick();
            else {
                script = arg;
                limit = 400;
                rules_enter();
                for (;;)
                    rules_pass();
            }
        }
        printf("stop %d\n", why ? why : 1);
        /* The original draws the room again after a command, and after the end of a game in these tests. */
        if (!strcmp(kind, "command") && !setjmp(back))
            rules_enter();
        dump();
    }
    return 0;
}
