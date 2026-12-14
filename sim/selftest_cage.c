#define _DEFAULT_SOURCE   /* setenv under -std=c11 (glibc) */
/* selftest_cage.c - --selftest-cage (pocket-cage, 2026-12-13): THE BIRD CAGE (common/cage.c).
 *
 * A cage of four birds, of the three bodies (canary, budgie, lovebird), lives two minutes on the rule
 * brain with the cage on:
 *   - every bird's feet stay inside the cage, every frame;
 *   - the birds sit far more than they fly (most of the samples perched);
 *   - a hungry bird eats: the seed cup's seed is taken as a meal by tank.c (eaten counts go up, hunger down);
 *   - THE CHORES: seed is used, droppings gather; a tap fills the cup (a feeding) and the dish, a stroke along the floor
 *     cleans it, and the chores' state comes back from its bytes (and a damaged one does not);
 *   - a frame is drawn (the wall, the cage, the birds), at day and at night.
 * CAGE_SHOT=<prefix>: <prefix>_<s>.ppm at a few moments, and <prefix>_night.ppm. A tank build has no cage: it passes
 * at once. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tank.h"
#include "render.h"
#include "advisor.h"
#include "progression.h"
#include "cage.h"

#ifndef PT_CAGE
int selftest_cage(void) { printf("selftest-cage: a tank build, no cage\n"); return 0; }
#else

static uint16_t g_fb[TANK_W * TANK_H];

static void shot(const char *prefix, const char *tag) {
    char path[512]; snprintf(path, sizeof path, "%s_%s.ppm", prefix, tag);
    FILE *f = fopen(path, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", TANK_W, TANK_H);
    for (int i = 0; i < TANK_W * TANK_H; i++) {
        uint16_t p = FB_SWAP16(g_fb[i]);
        unsigned char rgb[3] = { (unsigned char)(((p >> 11) & 31) << 3), (unsigned char)(((p >> 5) & 63) << 2), (unsigned char)((p & 31) << 3) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("selftest-cage: %s\n", path);
}

int selftest_cage(void) {
    int fails = 0;
#define CCHECK(c, ...) do { if (!(c)) { printf("FAIL: selftest-cage: " __VA_ARGS__); printf("\n"); fails++; } } while (0)
    setenv("POCKET_TANK_SAVE", "/tmp/pocket-cage-selftest-cage.sav", 1);
    persist_port_erase();
    static tank_t T;
    progression_reset(&T, 4242); progression_setup_done(&T);
    while (T.n_fish < 4 && tank_add_fish(&T, 0, 1) >= 0) {}
    tank_ensure_ids(&T);
    static const uint32_t BODY[4] = { 0xf2c832, 0x5ab84a, 0x4a9ad8, 0x58c050 }, ACC[4] = { 0xe07838, 0xf0e050, 0xf4f4f4, 0xf07848 }, FIN[4] = { 0xc8a020, 0x2a5a1e, 0x24507a, 0x2a7a3a };
    for (int i = 0; i < T.n_fish; i++) {
        fish_t *f = &T.fish[i];
        f->shape = (uint8_t)(i == 0 ? SHAPE_CLASSIC : i == 3 ? SHAPE_BULBOUS : SHAPE_SLENDER);
        f->pattern = (uint8_t)(i & 1);
        f->color = BODY[i]; f->accent = ACC[i]; f->fin = FIN[i];
        f->stage = STAGE_ADULT; f->size = f->base_size = 1.0f;
        f->hunger = i == 0 ? 8.5f : 3.0f;
    }
    CCHECK(T.n_fish == 4, "4 birds wanted, %d", T.n_fish);
    cage_set_on(true);
    float x0, x1, top, floor_y; cage_inside(&x0, &x1, &top, &floor_y);
    const char *prefix = getenv("CAGE_SHOT");
    int eaten0 = 0; for (int i = 0; i < T.n_fish; i++) eaten0 += T.fish[i].eaten;
    const float hunger0 = T.fish[0].hunger;
    long samples = 0, perched = 0, outside = 0;
    const float dt = 1.0f / 30;
    for (int n = 0; n < 30 * 120; n++) {
        tank_tick(&T, dt, advisor_rules);
        cage_tick(&T, dt);
        for (int i = 0; i < T.n_fish; i++) {
            if (!tank_swims(&T, i)) continue;
            float fx, fy; cage_bird_feet(i, &fx, &fy);
            samples++; perched += cage_bird_perched(i);
            if (fx < x0 - 1 || fx > x1 + 1 || fy < top - 1 || fy > floor_y + 1) { if (outside < 3) printf("selftest-cage: bird %d's feet at %.0f,%.0f, outside\n", i, fx, fy); outside++; }
        }
        if (prefix && (n == 30 * 5 || n == 30 * 20 || n == 30 * 45 || n == 30 * 90)) {
            render_tank(&T, g_fb, TANK_W);
            char tag[16]; snprintf(tag, sizeof tag, "%03d", n / 30); shot(prefix, tag);
        }
    }
    int eaten1 = 0; for (int i = 0; i < T.n_fish; i++) eaten1 += T.fish[i].eaten;
    CCHECK(outside == 0, "%ld bird-frames with the feet outside the cage", outside);
    CCHECK(samples && perched * 10 >= samples * 6, "perched %ld of %ld bird-frames (6 in 10 wanted)", perched, samples);
    CCHECK(eaten1 > eaten0, "no seed eaten in two minutes (eaten %d -> %d, the hungry bird's hunger %.1f -> %.1f)", eaten0, eaten1, hunger0, T.fish[0].hunger);
    /* THE CHORES */
    const float seed_used = cage_seed_level();
    CCHECK(seed_used < 1, "the seed cup is still full after the meals (%.2f)", seed_used);
    const int drops = cage_droppings();
    CCHECK(drops > 0, "no droppings in two minutes of four birds");
    {   unsigned char st[1024]; CCHECK(cage_state_size() <= (int)sizeof st, "the state is %d bytes", cage_state_size());
        cage_state_get(st);
        float sx, sy; cage_seed_spot(&sx, &sy); tank_touch_tap(&T, sx, sy);
        CCHECK(cage_seed_level() == 1, "a tap on the cup left it at %.2f", cage_seed_level());
        CCHECK(T.feed_open, "a refill is not a feeding (feed_open)");
        float wx, wy; cage_water_spot(&wx, &wy); tank_touch_tap(&T, wx, wy);
        CCHECK(cage_water_level() == 1, "a tap on the dish left it at %.2f", cage_water_level());
        for (float x = x0; x <= x1; x += 4) tank_touch_drag(&T, x, floor_y - 3);
        CCHECK(cage_droppings() == 0, "a stroke along the floor left %d of %d droppings", cage_droppings(), drops);
        CCHECK(cage_state_set(st, cage_state_size()), "the state did not load back");
        CCHECK(cage_droppings() == drops && cage_seed_level() == seed_used, "the state came back as %d droppings, seed %.2f (was %d, %.2f)",
               cage_droppings(), cage_seed_level(), drops, seed_used);
        st[0] ^= 0xff; CCHECK(!cage_state_set(st, cage_state_size()), "a damaged state was taken"); }
    render_tank(&T, g_fb, TANK_W);
    if (prefix) shot(prefix, "chores");
    {   int diff = 0; for (int i = 1; i < TANK_W * TANK_H; i++) diff += g_fb[i] != g_fb[0];
        CCHECK(diff > TANK_W * TANK_H / 4, "the frame is nearly one colour (%d px differ)", diff); }
    T.night = true;
    for (int n = 0; n < 30 * 3; n++) cage_tick(&T, dt);
    render_tank(&T, g_fb, TANK_W);
    if (prefix) shot(prefix, "night");
    cage_set_on(false);
    printf("selftest-cage: %s (feet inside always, perched %ld%%, meals %d -> %d, hunger of the hungry one %.1f -> %.1f; seed left %.2f, %d droppings, "
           "the cup, the dish and the floor's stroke, the state's round trip)\n",
           fails ? "FAIL" : "PASS", samples ? perched * 100 / samples : 0, eaten0, eaten1, hunger0, T.fish[0].hunger, seed_used, drops);
    return fails ? 1 : 0;
}
#endif
