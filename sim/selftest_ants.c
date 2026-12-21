#define _DEFAULT_SOURCE   /* setenv under -std=c11 (glibc) */
/* selftest_ants.c - --selftest-ants (pocket-ant-farm, 2026-12-19): THE ANT FARM (common/antfarm.c).
 *
 * A farm of four ants, of the three families, lives on the rule brain with the farm on:
 *   - every ant stays inside the farm's frame, every frame, and never in solid soil: on the top, in a dug tunnel or room;
 *   - THE TUNNELS: a fresh farm's colony digs - more of the plan is dug after a few minutes, and an ant was seen digging;
 *   - a hungry ant eats: the honey's sips are taken as meals by tank.c (eaten counts go up), and the honey goes down;
 *   - THE CHORES: refuse is put out on the top; a tap fills the honey cap (a feeding) and the water tube, a stroke along
 *     the top tidies it, and the chores' state (the tunnels too) comes back from its bytes (and a damaged one does not);
 *   - THE ENTRANCE: placed by the setup's page, kept within its reach, saved;
 *   - THE AUTO-KEEPER: a low cap and tube filled, a messy top tidied, never a feeding;
 *   - HAND-TAMING: under a still finger the trusting ant climbs on (not the shy ones), and off when it lifts;
 *   - BREEDING: a staged arrival - the pair in the nursery, eggs, the young ant hatched there with two parents, out after;
 *   - THE SPECIES: a family and a kind name the species, the tank's names with the farm off; the nine drawn;
 *   - THE SHOP: the farm's names, no shrimp or crab for sale; with every piece, the pebble rolls;
 *   - THE GRASS: the scissors cut a tuft where they cross it (a trim), a bare finger does not;
 *   - THE COVER BY HAND: a tap on the folded card covers the farm, a tap on the cover lifts it;
 *   - THE WORDS: the tank's said of an ant farm (FISH one ANT or many ANTS), and left alone with the farm off;
 *   - a frame is drawn, at day and at night.
 * CAGE_SHOT=<prefix>: <prefix>_<tag>.ppm at a few moments. A build without the farm passes at once. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tank.h"
#include "render.h"
#include "advisor.h"
#include "progression.h"
#include "cage.h"
#include "antfarm.h"
#include "setup.h"
#include "passport.h"
#include "sounds.h"
#include "backgrounds.h"

#if defined(PT_BUNNY)   /* pocket-bunny-cage: no farm in it (selftest_bunny.c has the cage's test and the words audit) */
int selftest_ants(void) { printf("selftest-ants: a bunny cage build, no farm (--selftest-bunny)\n"); return 0; }
#elif !defined(PT_ANTS) || !defined(PT_CAGE)
int selftest_ants(void) { printf("selftest-ants: not an ant farm build\n"); return 0; }
int ants_words(const char *path) { (void)path; printf("ants-words: not an ant farm build\n"); return 1; }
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
    printf("selftest-ants: %s\n", path);
}
static void tick(tank_t *T, float dt, advisor_fn brain) { tank_tick(T, dt, brain); cage_tick(T, dt); }

int selftest_ants(void) {
    int fails = 0;
#define ACHECK(c, ...) do { if (!(c)) { printf("FAIL: selftest-ants: " __VA_ARGS__); printf("\n"); fails++; } } while (0)
    setenv("POCKET_TANK_SAVE", "/tmp/pocket-ant-farm-selftest-ants.sav", 1);
    persist_port_erase();
    static tank_t T;
    cage_set_on(true);                            /* before the ants are made, as sim/main.c does: they get the farm's names */
    progression_reset(&T, 4242); progression_setup_done(&T);
    while (T.n_fish < 4 && tank_add_fish(&T, 0, 1) >= 0) {}
    tank_ensure_ids(&T);
    static const uint32_t BODY[4] = { 0x3a2a20, 0xc05030, 0x2a2420, 0xd09040 };
    for (int i = 0; i < T.n_fish; i++) {
        fish_t *f = &T.fish[i];
        f->shape = (uint8_t)(i == 0 ? SHAPE_CLASSIC : i == 3 ? SHAPE_BULBOUS : SHAPE_SLENDER);
        f->fins = (uint8_t)(i % 3);
        f->color = BODY[i]; f->accent = 0xf0d080; f->fin = BODY[i];
        f->stage = STAGE_ADULT; f->size = f->base_size = 1.0f;
        f->hunger = i == 0 ? 8.5f : 3.0f;
    }
    ACHECK(T.n_fish == 4, "4 ants wanted, %d", T.n_fish);
    cage_set_on(true);
    {   /* THE WORDS */
        static const char *const W[][2] = {
            { "ALL FISH MUST HAVE TRUST", "ALL ANTS MUST HAVE TRUST" }, { "A NEW FRY!", "A NEW ANT!" }, { "BACK TO TANK", "BACK TO FARM" },
            { "%d OF %d FISH SO FAR", "%d OF %d ANTS SO FAR" }, { "HOLD THE OTHER TANK'S ARROW", "HOLD THE OTHER FARM'S ARROW" },
            { "Pocket Tank, the fish", "Pocket Ant Farm, the ant" }, { "SELFISH FRYING TANKARD", "SELFISH FRYING TANKARD" },
            { "FISH ARE QUIET AT NIGHT", "ANTS ARE QUIET AT NIGHT" }, { "A PELLET DROPS FOR A HUNGRY FISH", "A CRUMB DROPS FOR A HUNGRY ANT" },
            { "TWO FRY HAVE MOVED IN", "TWO YOUNG ANTS HAVE MOVED IN" }, { "a new fry", "a new ant" }, { "", "" },
            { "NOT ENOUGH SAND DOLLARS", "NOT ENOUGH SUGAR CUBES" }, { "THE CAGE IS COVERED", "THE FARM IS COVERED" },
            { "HANG THE SWING", "PICK THE ENTRANCE" }, { "BEHIND THE REEF CLUSTER", "BEHIND THE SPONGE" }, { "POCKETANK.COM/HELP", "THE ANT FARM'S GITHUB" },
        };
        for (unsigned i = 0; i < sizeof W / sizeof *W; i++)
            ACHECK(strcmp(cage_words(W[i][0]), W[i][1]) == 0, "the words: \"%s\" said \"%s\", not \"%s\"", W[i][0], cage_words(W[i][0]), W[i][1]);
        cage_set_on(false);
        ACHECK(strcmp(cage_words("A NEW FRY!"), "A NEW FRY!") == 0, "the words changed with the farm off");
        cage_set_on(true); }
    float x0, x1, top, floor_y; cage_inside(&x0, &x1, &top, &floor_y);
    const char *prefix = getenv("CAGE_SHOT");
    int eaten0 = 0; for (int i = 0; i < T.n_fish; i++) eaten0 += T.fish[i].eaten;
    const float dug0 = ants_dug();
    long outside = 0; int dug_seen = 0;
    const float dt = 1.0f / 30;
    for (int n = 0; n < 30 * 240; n++) {
        tick(&T, dt, advisor_rules);
        for (int i = 0; i < T.n_fish; i++) {
            if (!tank_swims(&T, i)) continue;
            const float fx = T.fish[i].x, fy = T.fish[i].y;
            dug_seen |= ants_ant_digging(i);
            if (fx < x0 - 1 || fx > x1 + 1 || fy < top - 1 || fy > floor_y + 1) { if (outside < 3) printf("selftest-ants: ant %d at %.0f,%.0f, outside\n", i, fx, fy); outside++; }
        }
        if (prefix && (n == 30 * 5 || n == 30 * 60 || n == 30 * 200)) {
            render_tank(&T, g_fb, TANK_W);
            char tag[16]; snprintf(tag, sizeof tag, "%03d", n / 30); shot(prefix, tag);
        }
    }
    int eaten1 = 0; for (int i = 0; i < T.n_fish; i++) eaten1 += T.fish[i].eaten;
    const float dug1 = ants_dug();
    ACHECK(outside == 0, "%ld ant-frames outside the farm", outside);
    ACHECK(dug1 > dug0 + 0.01f, "four minutes dug the plan from %.3f to %.3f only", dug0, dug1);
    ACHECK(dug_seen, "no ant dug in four minutes");
    ACHECK(eaten1 > eaten0, "no honey eaten in four minutes (eaten %d -> %d, the hungry ant's hunger %.1f)", eaten0, eaten1, T.fish[0].hunger);
    printf("selftest-ants: four minutes: dug %.3f -> %.3f, meals %d -> %d, honey %.2f, %d refuse, %d stored\n", dug0, dug1, eaten0, eaten1, cage_seed_level(), cage_droppings(), ants_stored());
    /* THE CHORES */
    const float honey_used = cage_seed_level();
    ACHECK(honey_used < 1, "the honey cap is still full after the meals (%.2f)", honey_used);
    const int drops = cage_droppings();
    ACHECK(drops > 0, "no refuse in four minutes of four ants");
    {   unsigned char st[1024]; ACHECK(cage_state_size() <= (int)sizeof st, "the state is %d bytes", cage_state_size());
        cage_state_get(st);
        float sx, sy; cage_seed_spot(&sx, &sy); tank_touch_tap(&T, sx, sy);
        ACHECK(cage_seed_level() == 1, "a tap on the honey left it at %.2f", cage_seed_level());
        ACHECK(T.feed_open, "a refill is not a feeding (feed_open)");
        float wx, wy; cage_water_spot(&wx, &wy); tank_touch_tap(&T, wx, wy);
        ACHECK(cage_water_level() == 1, "a tap on the tube left it at %.2f", cage_water_level());
        T.drag_active = T.drag_has_prev = false;
        for (float x = x0; x <= x1; x += 4) tank_touch_drag(&T, x, ants_surface_y(x) - 3);
        T.drag_active = T.drag_has_prev = false;
        ACHECK(cage_droppings() == 0, "a stroke along the top left %d of %d refuse", cage_droppings(), drops);
        ants_dig_to(0);
        ACHECK(cage_state_set(st, cage_state_size()), "the state did not load back");
        ACHECK(cage_droppings() == drops && cage_seed_level() == honey_used && fabsf(ants_dug() - dug1) < 1e-4f,
               "the state came back as %d refuse, honey %.2f, dug %.3f (was %d, %.2f, %.3f)", cage_droppings(), cage_seed_level(), ants_dug(), drops, honey_used, dug1);
        st[0] ^= 0xff; ACHECK(!cage_state_set(st, cage_state_size()), "a damaged state was taken"); st[0] ^= 0xff;
        ACHECK(!cage_state_set(st, cage_state_size() - 4), "a short state was taken");
        /* THE ENTRANCE's place: within its reach, saved */
        float bx0, by0, bx1, by1;
        cage_set_swing_x(0); cage_swing_box(&bx0, &by0, &bx1, &by1);
        const float lo = (bx0 + bx1) / 2;
        cage_set_swing_x(TANK_W); cage_swing_box(&bx0, &by0, &bx1, &by1);
        const float hi = (bx0 + bx1) / 2;
        ACHECK(lo > TANK_W * 0.25f && hi < TANK_W * 0.75f && hi > lo + 50, "the entrance's reach is %.0f .. %.0f", lo, hi);
        cage_state_get(st); cage_set_swing_x(TANK_W / 2.0f);
        ACHECK(cage_state_set(st, cage_state_size()), "the state with the entrance did not load");
        cage_swing_box(&bx0, &by0, &bx1, &by1);
        ACHECK(fabsf((bx0 + bx1) / 2 - hi) < 1, "the entrance came back at %.0f, not %.0f", (bx0 + bx1) / 2, hi);
        cage_set_swing_x(TANK_W / 2.0f); }
    {   /* THE FARM'S SHAPE (2026-12-19) on a new farm's WELCOME page: no buttons while no twin is beside the build; offered,
           a tap on the farm's own shape does nothing, on the other asks the platform once; gone past WELCOME. And a new
           farm's soil is undug */
        unsigned char st[1024]; cage_state_get(st);
        float ox, oy, mx, my;
        ants_shape_offer(false); setup_begin(&T);
        ACHECK(setup_page() == SETUP_PG_WELCOME && !setup_shape_spot(true, &ox, &oy), "the shape's buttons showed with no twin to start");
        setup_cancel(&T);
        ants_shape_offer(true); setup_begin(&T); (void)ants_shape_take();
        ACHECK(setup_shape_spot(!ants_shape_wide(), &ox, &oy) && setup_shape_spot(ants_shape_wide(), &mx, &my), "the shape's buttons did not show on WELCOME");
        setup_touch(&T, mx, my, true); setup_touch(&T, mx, my, false);
        ACHECK(ants_shape_take() == -1, "a tap on the farm's own shape (%s) asked for a change", ants_shape_wide() ? "WIDE" : "TALL");
        ACHECK(setup_page() == SETUP_PG_WELCOME, "a shape's button turned the page (%d)", setup_page());
        setup_touch(&T, ox, oy, true); setup_touch(&T, ox, oy, false);
        const int got = ants_shape_take();
        ACHECK(got == (ants_shape_wide() ? 0 : 1), "the tap on %s asked %d", ants_shape_wide() ? "TALL" : "WIDE", got);
        ACHECK(ants_shape_take() == -1, "the shape's pick was taken twice");
        render_tank(&T, g_fb, TANK_W); render_setup(&T, g_fb, TANK_W, 1.0f);
        if (prefix) shot(prefix, "welcome");
        setup_activate(&T, SETUP_HIT_NEXT);
        ACHECK(setup_page() != SETUP_PG_WELCOME && !setup_shape_spot(true, &ox, &oy) && !setup_shape_spot(false, &ox, &oy), "the shape could still be picked past WELCOME");
        setup_cancel(&T); ants_shape_offer(false);
        ants_dig_to(0); const float d0 = ants_dug(); ants_dig_to(0.6f); ants_new_farm();
        ACHECK(ants_dug() <= d0 + 1e-4f && cage_seed_level() == 1 && cage_water_level() == 1 && cage_droppings() == 0, "a new farm kept the old one's soil or chores (dug %.3f)", ants_dug());
        ACHECK(cage_state_set(st, cage_state_size()), "the farm's state did not come back");
        printf("selftest-ants: the farm's shape: %s, the other offered on WELCOME and asked once, gone past it; a new farm undug\n", ants_shape_wide() ? "wide" : "tall"); }
    {   /* the setup's page for it: PICK THE ENTRANCE (the tank's PLACE THE BUBBLES), a press and a drag below the buttons */
        setup_begin(&T);
        for (int n = 0; n < 20 && setup_page() != SETUP_PG_BUBBLES; n++) setup_activate(&T, SETUP_HIT_NEXT);
        ACHECK(setup_page() == SETUP_PG_BUBBLES, "NEXT did not reach the entrance's page (%d)", setup_page());
        const float bub = T.bubble_x, ty = TANK_H * 0.6f;
        setup_touch(&T, TANK_W * 0.36f, ty, true); setup_touch(&T, TANK_W * 0.40f, ty, true);
        float sx0, sy0, sx1, sy1; cage_swing_box(&sx0, &sy0, &sx1, &sy1);
        ACHECK(fabsf((sx0 + sx1) / 2 - TANK_W * 0.40f) < 3, "the drag put the entrance at %.0f, not %.0f", (sx0 + sx1) / 2, TANK_W * 0.40f);
        ACHECK(T.bubble_x == bub, "the entrance's page moved the bubble column");
        render_tank(&T, g_fb, TANK_W); render_setup(&T, g_fb, TANK_W, 1.0f);
        if (prefix) shot(prefix, "entrance");
        setup_touch(&T, TANK_W * 0.40f, ty, false);
        setup_cancel(&T); cage_set_swing_x(TANK_W / 2.0f); }
    {   /* THE AUTO-KEEPER: a low cap and tube filled, a messy top tidied - never a feeding */
        unsigned char st[1024]; cage_state_get(st);
        for (int n = 0; n < 30 * 1800 && cage_droppings() < AK_CAGE_DIRTY; n++) cage_tick(&T, dt);
        T.feed_open = false;
        const int dirty = cage_droppings();
        ACHECK(dirty >= AK_CAGE_DIRTY, "only %d refuse in half an hour", dirty);
        const int did = cage_autokeep(&T);
        ACHECK(did & 4, "the auto-keeper left %d refuse", dirty);
        ACHECK(cage_droppings() == 0, "%d refuse after the auto-keeper", cage_droppings());
        ACHECK(!T.feed_open, "the auto-keeper's fill was a feeding");
        ACHECK(cage_state_set(st, cage_state_size()), "the state did not load back (2)"); }
    {   /* a farm well dug: drawn */
        ants_dig_to(1);
        for (int n = 0; n < 30 * 30; n++) tick(&T, dt, advisor_rules);
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "dug");
        int diff = 0; for (int i = 1; i < TANK_W * TANK_H; i++) diff += g_fb[i] != g_fb[0];
        ACHECK(diff > TANK_W * TANK_H / 4, "the frame is nearly one colour (%d px differ)", diff); }
    {   /* THE PLAN GROWS ON (phase 2): the plan all dug, a branch starts and is dug by the colony; grown to the full, every
           branch is clear of the others and inside the soil, the ants stay in the farm, and the branches are saved */
        ants_dig_to(1);
        ACHECK(ants_nodes() == 14, "the plan all dug has %d nodes before it grows", ants_nodes());
        for (int n = 0; n < 2 && ants_nodes() == 14; n++) tick(&T, dt, advisor_rules);
        ACHECK(ants_nodes() == 15, "the plan all dug grew to %d nodes, not 15", ants_nodes());
        const float heap0 = ants_surface_y(TANK_W * 0.5f);
        int grew = ants_nodes(); long outside2 = 0;
        for (int n = 0; n < 30 * 900 && ants_nodes() < 16; n++) {   /* (a branch with a side chamber is ~7 minutes of one ant's digging) */
            tick(&T, dt, advisor_rules);
            for (int i = 0; i < T.n_fish; i++) if (tank_swims(&T, i) && (T.fish[i].x < x0 - 1 || T.fish[i].x > x1 + 1 || T.fish[i].y < top - 1 || T.fish[i].y > floor_y + 1)) outside2++;
        }
        ACHECK(ants_nodes() >= 16, "fifteen minutes past the plan dug only %d branches (%d nodes)", ants_nodes() - 14, ants_nodes());
        ACHECK(outside2 == 0, "%ld ant-frames outside the farm while the branches were dug", outside2);
        grew = ants_nodes();
        const int full = ants_grow_all();
        ACHECK(full > grew + 2 && full <= 30, "grown to the full: %d nodes (from %d)", full, grew);
        ACHECK(ants_plan_clear(), "a branch runs into another tunnel or room, or out of the soil");
        ACHECK(ants_surface_y(TANK_W * 0.5f) <= heap0, "the heap shrank as the branches were dug");
        unsigned char st[1024]; cage_state_get(st);
        ants_dig_to(0);
        ACHECK(cage_state_set(st, cage_state_size()) && ants_nodes() == full && ants_plan_clear(), "the branches did not come back (%d nodes, want %d)", ants_nodes(), full);
        for (int n = 0; n < 30 * 20; n++) tick(&T, dt, advisor_rules);
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "grown");
        printf("selftest-ants: the plan grows on: a branch when the plan was dug, %d dug by the colony, %d nodes when the soil was full\n", grew - 14, full); }
    {   /* HAND-TAMING: a finger held still over the soil; the trusting ant climbs on, the shy ones do not; lifted, off it goes */
        for (int i = 0; i < N_FISH_SLOTS; i++) if (tank_swims(&T, i)) { T.fish[i].trust = 2; T.fish[i].hunger = fminf(T.fish[i].hunger, 4); }
        T.fish[1].trust = 9;
        const float hx = TANK_W * 0.42f, hy = ants_surface_y(hx) - 30;
        int up = -1;
        for (int n = 0; n < 30 * 45 && up < 0; n++) {             /* (45 s: an ant ends the walk it is on first - from the deep chamber */
            tank_touch_hold(&T, hx, hy);                              /*  to the finger is ~30 s in any world) */ tick(&T, dt, advisor_rules);
            for (int i = 0; i < N_FISH_SLOTS; i++) if (cage_bird_on_finger(i)) up = i;
        }
        ACHECK(up == 1, "on the finger: ant %d (the trusting one is 1)", up);
        if (up >= 0) ACHECK(fabsf(T.fish[up].x - hx) < 20, "the ant on the finger is %.0f px from it", fabsf(T.fish[up].x - hx));
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "finger");
        for (int n = 0; n < 30 * 6; n++) tick(&T, dt, advisor_rules);
        ACHECK(up < 0 || !cage_bird_on_finger(up), "the finger lifted and the ant stayed on it");
        printf("selftest-ants: hand-taming: ant %d climbed on, off when the finger lifted\n", up); }
    {   /* BREEDING: a staged arrival; the pair in the nursery, eggs, the young ant hatched there with both parents' uids */
        for (int i = 0; i < T.n_fish; i++) { progression_set_age(&T, i, STAGE_ADULT_AGE + 900.0f + i * 50); T.fish[i].trust = 9.5f; T.fish[i].hunger = 2; }
        T.player_feedings = 200; T.hold_approaches = 5; T.night = false;
        progression_stage_arrival(&T);
        const int n0 = T.n_fish;
        int eggs = 0, nested = 0, young = -1; bool spawned = false;
        for (int n = 0; n < 30 * 240 && young < 0; n++) {
            for (int i = 0; i < T.n_fish; i++) { T.fish[i].trust = fmaxf(T.fish[i].trust, 9.5f); T.fish[i].hunger = fminf(T.fish[i].hunger, 2); }
            T.night = false;
            tank_tick(&T, dt, advisor_rules); progression_tick(&T, dt); cage_tick(&T, dt);
            while (progression_newborn() >= 0) progression_newborn_done(&T);
            spawned |= T.spawning;
            if (T.spawning && T.court_a >= 0 && T.court_b >= 0 && cage_bird_in_nest(T.court_a) && cage_bird_in_nest(T.court_b)) nested = 1;
            if (cage_nest_eggs() > eggs) eggs = cage_nest_eggs();
            if (eggs == 2 && prefix && T.spawning) { render_tank(&T, g_fb, TANK_W); shot(prefix, "nest"); prefix = NULL; }
            if (T.n_fish > n0) young = n0;
        }
        prefix = getenv("CAGE_SHOT");
        ACHECK(spawned, "no spawning in four minutes (courting %d, pair %d + %d)", T.courting, T.court_a, T.court_b);
        ACHECK(nested, "the pair never sat in the nursery together");
        ACHECK(eggs == 2, "%d eggs, want 2", eggs);
        ACHECK(young >= 0, "no young ant in four minutes");
        int seen[5] = { 0, 0, 0, 0, 0 }, order_ok = 1, last = 1, tended = 0; float out_s = -1;
        if (young >= 0) {
            for (int n = 0; n < 15; n++) { tank_tick(&T, dt, advisor_rules); progression_tick(&T, dt); cage_tick(&T, dt); }
            ACHECK(cage_bird_in_nest(young), "the young ant was not born in the nursery");
            ACHECK(ants_brood_stage(young) == 1, "the young ant was born at stage %d, not an egg (1)", ants_brood_stage(young));
            ACHECK(T.fish[young].parent_uid[0] && T.fish[young].parent_uid[1], "the young ant has %08x + %08x for parents", (unsigned)T.fish[young].parent_uid[0], (unsigned)T.fish[young].parent_uid[1]);
            /* THE BROOD IN STAGES (phase 2): egg, larva, cocoon, callow, in that order, in the nursery - fed, never hungry -
               then out to work; a nurse comes to it. A picture of each stage */
            for (int n = 0; n < 30 * 420 && out_s < 0; n++) {
                tick(&T, dt, advisor_rules);
                const int st = ants_brood_stage(young);
                if (st >= 1) {
                    if (st < last) order_ok = 0;
                    if (!seen[st] && prefix && st <= 3) { render_tank(&T, g_fb, TANK_W); static const char *const TAG[4] = { "", "egg", "larva", "cocoon" }; shot(prefix, TAG[st]); }
                    seen[st] = 1; last = st;
                    ACHECK(st == 4 || cage_bird_in_nest(young), "the brood (stage %d) is out of the nursery", st);
                    if (T.fish[young].hunger > 3.01f) { ACHECK(0, "the brood is hungry (%.1f)", T.fish[young].hunger); break; }
                    for (int j = 0; j < T.n_fish && st <= 3; j++) if (j != young && tank_swims(&T, j) && ants_ant_nursing(j)) tended = 1;
                }
                if (st == 0 && !cage_bird_in_nest(young) && T.fish[young].x > 0) out_s = n * dt;
            }
            ACHECK(seen[1] && seen[2] && seen[3] && seen[4] && order_ok, "the brood's stages: egg %d, larva %d, cocoon %d, callow %d, in order %d", seen[1], seen[2], seen[3], seen[4], order_ok);
            ACHECK(out_s > 200, "the young ant left the nursery after %.0f s (the stages take ~%d)", out_s, 280);
            ACHECK(tended, "no nurse came to the brood");
        }
        printf("selftest-ants: breeding: %d eggs, a young ant (%d) born an egg in the nursery: larva, cocoon, callow, out after %.0f s, tended %d\n", eggs, young, out_s, tended); }
    {   /* THE SPECIES */
        char form[64];
        snprintf(form, sizeof form, "%s %s", SHAPE_NAMES[SHAPE_CLASSIC], FINS_NAMES[FINS_VEIL]);
        ACHECK(strcmp(cage_words(form), "WOOD ANT") == 0, "the species: \"%s\" said \"%s\", not WOOD ANT", form, cage_words(form));
        snprintf(form, sizeof form, "%s  %s  %s", SHAPE_NAMES[SHAPE_BULBOUS], FINS_NAMES[FINS_SAIL], PATTERN_NAMES[0]);
        ACHECK(strcmp(cage_words(form), "WEAVER  BARS") == 0, "the species: \"%s\" said \"%s\", not WEAVER  BARS", form, cage_words(form));
        ACHECK(strcmp(SHAPE_NAMES[SHAPE_SLENDER], "HARVESTER") == 0 && strcmp(FINS_NAMES[FINS_CLASSIC], "PLAIN") == 0, "the names: %s, %s", SHAPE_NAMES[SHAPE_SLENDER], FINS_NAMES[FINS_CLASSIC]);
        ACHECK(strcmp(cage_species_name(SHAPE_SLENDER, FINS_SAIL), "FIRE ANT") == 0, "slender + sail is %s", cage_species_name(SHAPE_SLENDER, FINS_SAIL));
        {   const char *const *el = progression_sd_earn_lines(); int n = 0;
            for (; el[n]; n++) ACHECK(!strstr(el[n], "ALGAE") && !strstr(el[n], "SEAHORSE") && !strstr(el[n], "CRAB") && !strstr(el[n], "FISH") && !strstr(el[n], "BIRD"),
                                      "the farm's HOW TO EARN says \"%s\"", el[n]); }
        {   char home[40]; passport_home_waters(0x1234567u, home, sizeof home);
            ACHECK(!strstr(home, "REEF") && !strstr(home, "BAY") && !strstr(home, "AVIARY") && !strstr(home, "ROOST"), "an ant's home is %s", home); }
        cage_set_on(false);
        ACHECK(strcmp(SHAPE_NAMES[SHAPE_SLENDER], "SLENDER") == 0, "the farm off, a slender body is called %s", SHAPE_NAMES[SHAPE_SLENDER]);
        cage_set_on(true);
        if (prefix) {
            for (int i = 0; i < TANK_W * TANK_H; i++) g_fb[i] = FB_SWAP16(0xf79e);
            static const uint32_t SB[9] = { 0x3a2a20, 0xb04a28, 0xd8a040, 0x4a3426, 0x8a3a1e, 0xc0582a, 0x1c1a1a, 0x9a6a38, 0xe08a38 };
            for (int k = 0; k < 9; k++) {
                fish_t g; memset(&g, 0, sizeof g);
                g.shape = (uint8_t)(k / 3); g.fins = (uint8_t)(k % 3); g.stage = STAGE_ADULT; g.size = g.base_size = 1;
                g.color = SB[k]; g.accent = 0xf0d080; g.fin = SB[k]; g.pattern = PATTERN_SOLID;
                const float cw = TANK_W / 3.0f, ch = TANK_H / 3.0f;
                cage_draw_still(g_fb, TANK_W, 0, 0, TANK_W, TANK_H, cw * (k % 3 + 0.5f), ch * (k / 3 + 0.5f), 2.2f, &g, 0, 0);
                const char *nm = cage_species_name(g.shape, g.fins);
                render_text(g_fb, TANK_W, (int)(cw * (k % 3 + 0.5f)) - (int)strlen(nm) * 3 - PAGE_X, (int)(ch * (k / 3 + 0.5f) + 34) - PAGE_Y, 1, 0x203040, nm);
            }
            shot(prefix, "species");
            /* the launcher icon's picture (tools/make_ant_icon.sh crops it): an ant on sand, a tunnel behind */
            for (int y = 0; y < TANK_H; y++) for (int x = 0; x < TANK_W; x++) g_fb[y * TANK_W + x] = FB_SWAP16(0xe6b2);
            {   fish_t g; memset(&g, 0, sizeof g);
                g.shape = 0; g.fins = 1; g.stage = STAGE_ADULT; g.size = g.base_size = 1; g.color = 0xb04a28; g.pattern = PATTERN_SOLID;
                cage_draw_still(g_fb, TANK_W, 0, 0, TANK_W, TANK_H, TANK_W / 2.0f, TANK_H / 2.0f, 4.0f, &g, 0, 0); }
            shot(prefix, "icon");
            /* THE SPRITES (tools/gen_ant_art.py cuts the pictures' ants from them): on magenta, a 64 px cell each - rows:
               the black ant, the wood ant, the fire ant, the weaver; columns: standing, walking, walking (the other step),
               asleep, eating, all facing right, then standing facing left; one shot a scale (sprites_<scale x 100>),
               the feet at (36, 44) in the cell */
            static const int SPK[4] = { 0, 1, 5, 8 };
            static const float SPS[4] = { 0.7f, 1.2f, 1.5f, 1.8f };   /* (an ant ~11, 19, 24, 28 px long) */
            for (int z = 0; z < 4; z++) {
                for (int i = 0; i < TANK_W * TANK_H; i++) g_fb[i] = 0xf81f;
                for (int r = 0; r < 4; r++)
                    for (int col = 0; col < 6; col++) {
                        fish_t g; memset(&g, 0, sizeof g);
                        const int k = SPK[r];
                        g.shape = (uint8_t)(k / 3); g.fins = (uint8_t)(k % 3); g.stage = STAGE_ADULT; g.size = g.base_size = 1;
                        g.color = SB[k]; g.accent = 0xf0d080; g.fin = SB[k]; g.pattern = PATTERN_SOLID;
                        const int pose = col < 5 ? col : 0, face = col < 5 ? 1 : -1;
                        cage_draw_sprite(g_fb, TANK_W, TANK_W, TANK_H, 64 * col + 36.0f, 64 * r + 44.0f, SPS[z], &g, face, pose);
                    }
                char tag[16]; snprintf(tag, sizeof tag, "sprites_%d", (int)lroundf(SPS[z] * 100));
                shot(prefix, tag);
            }
        }
        if (prefix) {   /* THE KEEPER PAGE, every badge lit: the farm's own pictures (assets/ant_icons) */
            const uint32_t m0 = T.fish[0].ms_bits, t0 = T.tank_ms_bits, s0 = T.tank_ms_seen;
            T.fish[0].ms_bits = 0xffffffffu; T.tank_ms_bits = 0xffffffffu; T.tank_ms_seen = 0xffffffffu;
            render_tank(&T, g_fb, TANK_W); render_milestones_leave(); render_milestones(&T, g_fb, TANK_W);
            shot(prefix, "badges");
            render_milestones_leave();
            T.fish[0].ms_bits = m0; T.tank_ms_bits = t0; T.tank_ms_seen = s0;
        }
        printf("selftest-ants: the species: nine, named (WOOD ANT, WEAVER, FIRE ANT ...)\n"); }
    /* THE START OVER? PROMPT in the farm's words (Android's Menu > New farm opens it): every line inside its panel */
    ACHECK(render_reset_text_fits(), "a line of the START OVER? prompt, said of the farm, is wider than its panel or button");
    {   /* THE SHOP: the farm's catalogue; the pebble heaved */
        int area, page, row;
        ACHECK(strcmp(cage_item(2)->name, "TWIG") == 0 && cage_item(5) == NULL, "the castle is %s, the shrimp %s", cage_item(2)->name, cage_item(5) ? "sold" : "not sold");
        ACHECK(!render_shop_find(&T, 5, &area, &page, &row) && !render_shop_find(&T, 10, &area, &page, &row), "the shop lists a shrimp or a crab");
        ACHECK(render_shop_find(&T, 9, &area, &page, &row) && render_shop_find(&T, 4, &area, &page, &row), "the shop has no pebble or no sponge");
        const uint32_t keep = T.sd_unlocks;
        for (int i = 0; i < SD_ITEM_COUNT; i++) if (cage_item(i)) T.sd_unlocks |= SD_ITEMS[i].bit;
        tank_veg_set(&T, 3, 0.5f);
        int rolled = 0;
        for (int n = 0; n < 30 * 900 && !rolled; n++) { tick(&T, dt, advisor_rules); rolled |= cage_ball_rolling(); }
        ACHECK(rolled, "the pebble never rolled in fifteen minutes");
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "toys");
        {   int fx, fy; render_shop_foot_box(SHF_BG, &fx, &fy);                /* THE SOILS: the backgrounds' page, then a soil in use */
            render_shop(&T, g_fb, TANK_W); render_shop_tap(&T, PAGE_X + fx + 10, PAGE_Y + fy + 10); render_shop(&T, g_fb, TANK_W);
            if (prefix) shot(prefix, "soils");
            render_shop_leave();
            ACHECK(strcmp(bg_name(4), "BLUE GEL") == 0, "background 4 is %s in the farm", bg_name(4));
            T.bg_now = 4; render_tank(&T, g_fb, TANK_W);
            if (prefix) shot(prefix, "gel");
            T.bg_now = 0; }
        T.sd_unlocks = keep; }
    {   /* THE SEEDS (phase 2, the shop's row 12): the lid on the top; the harvesters carry its seeds down to the store, and a
           tap fills it; the auto-keeper fills an empty one; the seeds are saved */
        int area, page, row;
        ACHECK(cage_item(12) && strcmp(cage_item(12)->name, "SEEDS") == 0 && render_shop_find(&T, 12, &area, &page, &row), "the shop has no SEEDS");
        const uint32_t keep = T.sd_unlocks; T.sd_unlocks |= SD_ITEMS[12].bit;
        ants_dig_to(1);
        const int lid0 = ants_seeds(), st0 = ants_seeds_stored();
        int carried = 0;
        for (int n = 0; n < 30 * 600 && ants_seeds_stored() < st0 + 3; n++) {
            tick(&T, dt, advisor_rules);
            for (int i = 0; i < T.n_fish; i++) if (tank_swims(&T, i) && ants_ant_carrying(i) && T.fish[i].y > ants_surface_y(T.fish[i].x)) {
                carried = 1; }
        }
        ACHECK(ants_seeds_stored() >= st0 + 3,   /* (not the lid's count: seeds already in jaws when counting began may be among them) */ "ten minutes stored %d seeds (the lid %d -> %d)", ants_seeds_stored() - st0, lid0, ants_seeds());
        ACHECK(carried, "no ant was seen carrying below the top");
        float sx, sy; ants_seeds_spot(&sx, &sy); tank_touch_tap(&T, sx, sy);
        ACHECK(ants_seeds() == 12, "a tap on the seed lid left %d seeds", ants_seeds());
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "seeds");
        unsigned char st[1024]; cage_state_get(st);
        const int stored = ants_seeds_stored();
        ants_new_farm();
        ACHECK(ants_seeds_stored() == 0 && ants_nodes() == 14, "a new farm kept %d stored seeds, %d nodes", ants_seeds_stored(), ants_nodes());
        ACHECK(cage_state_set(st, cage_state_size()) && ants_seeds_stored() == stored && ants_seeds() == 12, "the seeds did not come back");
        {   /* a phase 1 farm's state (PAF1, its first 272 bytes) still loads: no branches, a full lid, no brood */
            unsigned char old[1024]; memcpy(old, st, 272); memcpy(old, "PAF1", 4);
            ACHECK(cage_state_set(old, 272) && ants_nodes() == 14 && ants_seeds() == 12 && ants_seeds_stored() == 0, "a phase 1 farm's state did not load");
            ACHECK(cage_state_set(st, cage_state_size()), "the state did not load back (3)"); }
        T.sd_unlocks = keep;
        printf("selftest-ants: the seeds: %d carried down to the store; the lid filled by a tap; saved, and a phase 1 farm still loads\n", stored - st0); }
    {   /* THE GRASS: the scissors' sideways stroke across a tuft cuts it at that height, a trim; a bare finger does not */
        tank_veg_set(&T, 0, 0.6f);
        float mx, mtop, mlen; cage_millet_spot(&T, 0, &mx, &mtop, &mlen);
        const float cut_y = mtop + mlen * 0.5f; const int trims0 = T.trims;
        T.drag_active = T.drag_has_prev = false; for (float x = mx - 30; x <= mx + 12; x += 3) tank_touch_drag(&T, x, cut_y);
        T.drag_active = T.drag_has_prev = false;
        ACHECK(T.veg_growth[0] > 0.59f, "a bare finger cut the grass to %.2f", T.veg_growth[0]);
        tank_set_tool(&T, TOOL_SCISSORS);
        for (float x = mx - 30; x <= mx + 12; x += 3) tank_touch_drag(&T, x, cut_y);
        T.drag_active = T.drag_has_prev = false; tank_set_tool(&T, TOOL_HAND);
        float mx2, mtop2, mlen2; cage_millet_spot(&T, 0, &mx2, &mtop2, &mlen2);
        ACHECK(T.veg_growth[0] < 0.45f && fabsf(mtop2 - cut_y) < 4, "the scissors left the tuft at %.2f (its tip %.0f, the cut at %.0f)", T.veg_growth[0], mtop2, cut_y);
        ACHECK(T.trims == trims0 + 1, "the cut counted %d trims", T.trims - trims0);
        printf("selftest-ants: the grass: cut from 0.60 to %.2f\n", T.veg_growth[0]); }
    {   /* THE COVER BY HAND */
        float rx, ry; cage_cover_spot(&rx, &ry);
        ACHECK(!tank_light_off_kept(&T), "the light is out before the cover's test");
        tank_touch_tap(&T, rx, ry);
        ACHECK(tank_light_off_kept(&T), "a tap on the folded card left the light on");
        for (int n = 0; n < 30 * 3; n++) tick(&T, dt, advisor_rules);
        ACHECK(cage_cover() == 1 && T.night, "the cover is at %.2f (night %d) after its tap", cage_cover(), T.night);
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "night");
        float sx, sy; cage_seed_spot(&sx, &sy); tank_touch_tap(&T, sx, sy);
        ACHECK(!tank_light_off_kept(&T), "a tap on the cover left it down");
        for (int n = 0; n < 30 * 3; n++) tick(&T, dt, advisor_rules);
        ACHECK(cage_cover() == 0 && !T.night, "the cover is at %.2f (night %d) after it was lifted", cage_cover(), T.night); }
    cage_set_on(false);
    printf("selftest-ants: %s\n", fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}

/* --ants-words <file>: each line of the file as the farm says it (cage_words, the farm on) - the words audit
 * (docs/ANT_PLAN.md: every string in the code put through it, the fish and the birds looked for) */
int ants_words(const char *path) {
    FILE *f = fopen(path, "r"); if (!f) { printf("ants-words: no %s\n", path); return 1; }
    cage_set_on(true);
    char line[512];
    while (fgets(line, sizeof line, f)) { line[strcspn(line, "\n")] = 0; printf("%s\n", cage_words(line)); }
    fclose(f);
    return 0;
}
#endif
