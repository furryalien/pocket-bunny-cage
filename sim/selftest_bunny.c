/* selftest_bunny.c - THE BUNNY CAGE's self-test (pocket-bunny-cage, 2026-12-20; docs/BUNNY_PLAN.md).
 *
 *   ./bunnysim --selftest-bunny                          (make BUNNY=1; in make check)
 *   CAGE_SHOT=/tmp/b ./bunnysim --selftest-bunny        ... and pictures: /tmp/b_<tag>.ppm
 *
 * A new cage has one bunny and the welcome meets only it; a second is bought from the shop. Four bunnies live in the cage
 * for four minutes: they stay in it, hop, eat the hay, drink, leave droppings. The chores (the hay rack, the bottle, a
 * sweep), the state's round trip, the house's place, the auto-keeper, the hand, breeding (a kit in the nest, pink, fuzzy,
 * out), the breeds, the shop and its toys, the grass, the cover, the words. Also --ants-words here: the words audit, as
 * the farm's was. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "tank.h"
#include "render.h"
#include "advisor.h"
#include "progression.h"
#include "cage.h"
#include "antfarm.h"
#include "bunnycage.h"
#include "setup.h"
#include "passport.h"
#include "sounds.h"
#include "backgrounds.h"

#if !defined(PT_BUNNY) || !defined(PT_CAGE)
int selftest_bunny(void) { printf("selftest-bunny: not a bunny cage build\n"); return 0; }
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
    printf("selftest-bunny: %s\n", path);
}
static void tick(tank_t *T, float dt, advisor_fn brain) { tank_tick(T, dt, brain); cage_tick(T, dt); }

int selftest_bunny(void) {
    int fails = 0;
#define BCHECK(c, ...) do { if (!(c)) { printf("FAIL: selftest-bunny: " __VA_ARGS__); printf("\n"); fails++; } } while (0)
    setenv("POCKET_TANK_SAVE", "/tmp/pocket-bunny-cage-selftest.sav", 1);
    persist_port_erase();
    static tank_t T;
    const char *prefix = getenv("CAGE_SHOT");
    const float dt = 1.0f / 30;
    cage_set_on(true);                            /* before the bunny is made, as sim/main.c does */
    {   /* THE WORDS */
        static const char *const W[][2] = {
            { "ALL FISH MUST HAVE TRUST", "ALL BUNNIES MUST HAVE TRUST" }, { "A NEW FRY!", "A NEW KIT!" }, { "BACK TO TANK", "BACK TO CAGE" },
            { "%d OF %d FISH SO FAR", "%d OF %d BUNNIES SO FAR" }, { "HOLD THE OTHER TANK'S ARROW", "HOLD THE OTHER CAGE'S ARROW" },
            { "Pocket Tank, the fish", "Pocket Bunny Cage, the bunny" }, { "SELFISH FRYING TANKARD", "SELFISH FRYING TANKARD" },
            { "FISH ARE QUIET AT NIGHT", "BUNNIES ARE QUIET AT NIGHT" }, { "A FIN", "AN EAR" },
            { "TWO FRY HAVE MOVED IN", "TWO KITS HAVE MOVED IN" }, { "a new fry", "a new kit" }, { "", "" },
            { "NOT ENOUGH SAND DOLLARS", "NOT ENOUGH CARROTS" }, { "THE CAGE IS COVERED", "THE CAGE IS COVERED" },
            { "HANG THE SWING", "PLACE THE HOUSE" }, { "BEHIND THE REEF CLUSTER", "BEHIND THE WATER BOWL" }, { "POCKETANK.COM/HELP", "THE BUNNY CAGE'S GITHUB" },
            { "THE BIRDS SING", "THE BUNNIES SING" }, { "AN ANT FARM", "A BUNNY CAGE" },
        };
        for (unsigned i = 0; i < sizeof W / sizeof *W; i++)
            BCHECK(strcmp(cage_words(W[i][0]), W[i][1]) == 0, "the words: \"%s\" said \"%s\", not \"%s\"", W[i][0], cage_words(W[i][0]), W[i][1]);
        cage_set_on(false);
        BCHECK(strcmp(cage_words("A NEW FRY!"), "A NEW FRY!") == 0, "the words changed with the cage off");
        cage_set_on(true); }
    {   /* ONE BUNNY: a new cage has one kit; the welcome meets only it (no second bunny's pages); the shop sells a second */
        progression_reset(&T, 4242);
        BCHECK(T.n_fish == 1, "a new cage has %d bunnies, not one", T.n_fish);
        BCHECK(T.fish[0].stage == STAGE_FRY, "the first bunny is not a kit (stage %d)", T.fish[0].stage);
        setup_begin(&T);
        BCHECK(setup_active() && setup_page() == SETUP_PG_WELCOME, "the welcome did not open for one bunny (page %d)", setup_page());
        if (prefix) { render_tank(&T, g_fb, TANK_W); render_setup(&T, g_fb, TANK_W, 1.0f); shot(prefix, "welcome"); }
        int pages = 1, second = 0, bubbles = 0;
        for (int n = 0; n < 20 && setup_active(); n++) {
            setup_activate(&T, SETUP_HIT_NEXT);
            if (!setup_active()) break;
            const int pg = setup_page(); pages++;
            if (pg >= SETUP_PG_BODY_B && pg <= SETUP_PG_NAME_B) second++;
            if (pg == SETUP_PG_BUBBLES) {
                bubbles = 1;
                setup_activate(&T, SETUP_HIT_BACK);
                BCHECK(setup_page() == SETUP_PG_NAME_A, "BACK from the house's page went to page %d, not the bunny's name", setup_page());
                setup_activate(&T, SETUP_HIT_NEXT);
                if (prefix) { render_tank(&T, g_fb, TANK_W); render_setup(&T, g_fb, TANK_W, 1.0f); shot(prefix, "house_page"); }
            }
        }
        BCHECK(!setup_active(), "the welcome never ended");
        BCHECK(second == 0, "the welcome showed %d pages of a second bunny", second);
        BCHECK(bubbles, "the welcome never reached PLACE THE HOUSE");
        BCHECK(T.n_fish == 1, "the welcome left %d bunnies", T.n_fish);
        BCHECK(progression_fry_for_sale(&T), "the shop has no kit for a lone bunny");
        progression_save(&T);
        {   static tank_t U; tank_init(&U, 1); progression_boot(&U);
            BCHECK(U.n_fish == 1, "a saved cage of one bunny loaded as %d", U.n_fish); }
        T.sd_balance = 100000; progression_fry_open(&T);
        BCHECK(progression_buy_fry(&T, 0), "the shop would not sell a kit");
        while (progression_newborn() >= 0) progression_newborn_done(&T);
        BCHECK(T.n_fish == 2, "a bought kit left %d bunnies", T.n_fish);
        printf("selftest-bunny: one bunny: a new cage has one kit, the welcome's %d pages meet only it, the shop sold a second\n", pages); }
    progression_setup_done(&T);
    while (T.n_fish < 4 && tank_add_fish(&T, 0, 1) >= 0) {}
    tank_ensure_ids(&T);
    static const uint32_t BODY[4] = { 0xffd166, 0x23262c, 0xe8f1f2, 0xff725c };
    for (int i = 0; i < T.n_fish; i++) {
        fish_t *f = &T.fish[i];
        f->shape = (uint8_t)(i == 0 ? SHAPE_CLASSIC : i == 3 ? SHAPE_BULBOUS : SHAPE_SLENDER);
        f->fins = (uint8_t)(i % 3);
        f->color = BODY[i]; f->accent = 0xe8f1f2; f->fin = BODY[i];
        f->stage = STAGE_ADULT; f->size = f->base_size = 1.0f;
        f->hunger = i == 0 ? 8.5f : 3.0f;
    }
    BCHECK(T.n_fish == 4, "4 bunnies wanted, %d", T.n_fish);
    float x0, x1, top, floor_y; cage_inside(&x0, &x1, &top, &floor_y);
    int eaten0 = 0; for (int i = 0; i < T.n_fish; i++) eaten0 += T.fish[i].eaten;
    long outside = 0; int hopped = 0, roofed = 0, housed = 0, drank = 0, dug = 0; float high = 0;
    for (int n = 0; n < 30 * 240; n++) {
        tick(&T, dt, advisor_rules);
        for (int i = 0; i < T.n_fish; i++) {
            if (!tank_swims(&T, i)) continue;
            float fx, fy; cage_bird_feet(i, &fx, &fy);
            if (bunny_lift(i) > 1) hopped = 1;
            if (bunny_lift(i) > high) high = bunny_lift(i);
            roofed |= bunny_loc(i) == BUNNY_ROOF && bunny_act(i) >= 0;
            housed |= bunny_loc(i) == BUNNY_HOUSE && bunny_act(i) >= 0;
            drank |= cage_bird_bathing(i);
            dug |= bunny_act(i) == BUNNY_DIG;
            if (fx < x0 - 1 || fx > x1 + 1 || fy < top - 1 || fy > floor_y + 4) { if (outside < 3) printf("selftest-bunny: bunny %d at %.0f,%.0f, outside\n", i, fx, fy); outside++; }
        }
        if (prefix && (n == 30 * 5 || n == 30 * 60 || n == 30 * 200)) {
            render_tank(&T, g_fb, TANK_W);
            char tag[16]; snprintf(tag, sizeof tag, "%03d", n / 30); shot(prefix, tag);
        }
    }
    int eaten1 = 0; for (int i = 0; i < T.n_fish; i++) eaten1 += T.fish[i].eaten;
    BCHECK(outside == 0, "%ld bunny-frames outside the cage", outside);
    BCHECK(hopped, "no bunny hopped in four minutes");
    BCHECK(eaten1 > eaten0, "no hay eaten in four minutes (eaten %d -> %d, the hungry bunny's hunger %.1f)", eaten0, eaten1, T.fish[0].hunger);
    BCHECK(roofed || housed, "no bunny went up on the house's roof or into the house in four minutes");
    printf("selftest-bunny: four minutes: meals %d -> %d, hay %.2f, water %.2f, %d droppings; hopped (as high as %.0f px), roof %d, house %d, drank %d, dug %d\n",
           eaten0, eaten1, cage_seed_level(), cage_water_level(), cage_droppings(), high, roofed, housed, drank, dug);
    /* THE CHORES */
    const float hay_used = cage_seed_level();
    BCHECK(hay_used < 1, "the hay rack is still full after the meals (%.2f)", hay_used);
    const int drops = cage_droppings();
    BCHECK(drops > 0, "no droppings in four minutes of four bunnies");
    {   unsigned char st[1024]; BCHECK(cage_state_size() <= (int)sizeof st, "the state is %d bytes", cage_state_size());
        cage_state_get(st);
        float sx, sy; cage_seed_spot(&sx, &sy); tank_touch_tap(&T, sx, sy);
        BCHECK(cage_seed_level() == 1, "a tap on the hay rack left it at %.2f", cage_seed_level());
        BCHECK(T.feed_open, "a refill is not a feeding (feed_open)");
        float wx, wy; cage_water_spot(&wx, &wy); tank_touch_tap(&T, wx, wy);
        BCHECK(cage_water_level() == 1, "a tap on the bottle left it at %.2f", cage_water_level());
        T.drag_active = T.drag_has_prev = false;
        for (float x = x0; x <= x1; x += 4) tank_touch_drag(&T, x, ants_surface_y(x) - 3);
        T.drag_active = T.drag_has_prev = false;
        BCHECK(cage_droppings() == 0, "a sweep along the floor left %d of %d droppings", cage_droppings(), drops);
        BCHECK(cage_state_set(st, cage_state_size()), "the state did not load back");
        BCHECK(cage_droppings() == drops && cage_seed_level() == hay_used, "the state came back as %d droppings, hay %.2f (was %d, %.2f)", cage_droppings(), cage_seed_level(), drops, hay_used);
        st[0] ^= 0xff; BCHECK(!cage_state_set(st, cage_state_size()), "a damaged state was taken"); st[0] ^= 0xff;
        BCHECK(!cage_state_set(st, cage_state_size() - 4), "a short state was taken");
        /* THE HOUSE's place: within its reach, saved */
        float hx0, hx1, roof;
        cage_set_swing_x(0); bunny_house(&hx0, &hx1, &roof);
        const float lo = (hx0 + hx1) / 2;
        cage_set_swing_x(TANK_W); bunny_house(&hx0, &hx1, &roof);
        const float hi = (hx0 + hx1) / 2;
        BCHECK(lo > x0 + 40 && hi < TANK_W * 0.3f && hi > lo + 40, "the house's reach is %.0f .. %.0f", lo, hi);
        cage_state_get(st); cage_set_swing_x(0);
        BCHECK(cage_state_set(st, cage_state_size()), "the state with the house did not load");
        bunny_house(&hx0, &hx1, &roof);
        BCHECK(fabsf((hx0 + hx1) / 2 - hi) < 1, "the house came back at %.0f, not %.0f", (hx0 + hx1) / 2, hi);
        BCHECK(roof < floor_y - 40 && roof > top + 60, "the house's roof is at %.0f (the floor %.0f)", roof, floor_y);
        cage_set_swing_x((lo + hi) / 2); }
    {   /* a new cage: the chores fresh, wide always, nothing to pick */
        unsigned char st[1024]; cage_state_get(st);
        ants_new_farm();
        BCHECK(cage_seed_level() == 1 && cage_water_level() == 1 && cage_droppings() == 0, "a new cage kept the old one's chores");
        BCHECK(ants_shape_wide() && !ants_shape_offered() && ants_shape_take() == -1, "the cage is not wide only");
        BCHECK(TANK_W > TANK_H, "the world is %d x %d, not wide", TANK_W, TANK_H);
        BCHECK(cage_state_set(st, cage_state_size()), "the cage's state did not come back"); }
    {   /* THE AUTO-KEEPER: a low rack and bottle filled, a messy cage swept - never a feeding */
        unsigned char st[1024]; cage_state_get(st);
        for (int n = 0; n < 30 * 2400 && cage_droppings() < AK_CAGE_DIRTY; n++) cage_tick(&T, dt);
        T.feed_open = false;
        const int dirty = cage_droppings();
        BCHECK(dirty >= AK_CAGE_DIRTY, "only %d droppings in forty minutes", dirty);
        const int did = cage_autokeep(&T);
        BCHECK(did & 4, "the auto-keeper left %d droppings", dirty);
        BCHECK(cage_droppings() == 0, "%d droppings after the auto-keeper", cage_droppings());
        BCHECK(!T.feed_open, "the auto-keeper's fill was a feeding");
        BCHECK(cage_state_set(st, cage_state_size()), "the state did not load back (2)"); }
    {   /* HAND-TAMING: a hand held still in the cage; the trusting bunny hops over and sits by it, the shy ones do not; lifted, off it hops */
        for (int i = 0; i < N_FISH_SLOTS; i++) if (tank_swims(&T, i)) { T.fish[i].trust = 2; T.fish[i].hunger = fminf(T.fish[i].hunger, 4); }
        T.fish[1].trust = 9;
        const float hx = TANK_W * 0.60f, hy = floor_y - 60;
        int by = -1;
        for (int n = 0; n < 30 * 45 && by < 0; n++) {
            tank_touch_hold(&T, hx, hy); tick(&T, dt, advisor_rules);
            for (int i = 0; i < N_FISH_SLOTS; i++) if (cage_bird_on_finger(i)) by = i;
        }
        BCHECK(by == 1, "by the hand: bunny %d (the trusting one is 1)", by);
        if (by >= 0) BCHECK(fabsf(T.fish[by].x - hx) < 90, "the bunny by the hand is %.0f px from it", fabsf(T.fish[by].x - hx));
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "hand");
        for (int n = 0; n < 30 * 6; n++) tick(&T, dt, advisor_rules);
        BCHECK(by < 0 || !cage_bird_on_finger(by), "the hand lifted and the bunny stayed by it");
        printf("selftest-bunny: hand-taming: bunny %d hopped over, off when the hand lifted\n", by); }
    {   /* BREEDING: a staged arrival; the pair by the nest, the kit born in it with both parents' uids: pink, fuzzy, out */
        for (int i = 0; i < T.n_fish; i++) { progression_set_age(&T, i, STAGE_ADULT_AGE + 900.0f + i * 50); T.fish[i].trust = 9.5f; T.fish[i].hunger = 2; }
        T.player_feedings = 200; T.hold_approaches = 5; T.night = false;
        progression_stage_arrival(&T);
        const int n0 = T.n_fish;
        int nested = 0, kit = -1; bool spawned = false;
        for (int n = 0; n < 30 * 240 && kit < 0; n++) {
            for (int i = 0; i < T.n_fish; i++) { T.fish[i].trust = fmaxf(T.fish[i].trust, 9.5f); T.fish[i].hunger = fminf(T.fish[i].hunger, 2); }
            T.night = false;
            tank_tick(&T, dt, advisor_rules); progression_tick(&T, dt); cage_tick(&T, dt);
            while (progression_newborn() >= 0) progression_newborn_done(&T);
            spawned |= T.spawning;
            if (T.spawning && T.court_a >= 0 && T.court_b >= 0 && cage_bird_in_nest(T.court_a) && cage_bird_in_nest(T.court_b)) nested = 1;
            if (T.n_fish > n0) kit = n0;
        }
        BCHECK(spawned, "no spawning in four minutes (courting %d, pair %d + %d)", T.courting, T.court_a, T.court_b);
        BCHECK(nested, "the pair never sat by the nest together");
        BCHECK(kit >= 0, "no kit in four minutes");
        int seen[3] = { 0, 0, 0 }, order_ok = 1, last = 1, tended = 0; float out_s = -1;
        if (kit >= 0) {
            for (int n = 0; n < 15; n++) { tank_tick(&T, dt, advisor_rules); progression_tick(&T, dt); cage_tick(&T, dt); }
            BCHECK(cage_bird_in_nest(kit), "the kit was not born in the nest");
            BCHECK(ants_brood_stage(kit) == 1, "the kit was born at stage %d, not pink (1)", ants_brood_stage(kit));
            BCHECK(T.fish[kit].parent_uid[0] && T.fish[kit].parent_uid[1], "the kit has %08x + %08x for parents", (unsigned)T.fish[kit].parent_uid[0], (unsigned)T.fish[kit].parent_uid[1]);
            for (int n = 0; n < 30 * 240 && out_s < 0; n++) {
                tick(&T, dt, advisor_rules);
                const int st = ants_brood_stage(kit);
                if (st >= 1) {
                    if (st < last) order_ok = 0;
                    if (!seen[st] && prefix) { render_tank(&T, g_fb, TANK_W); shot(prefix, st == 1 ? "kit_pink" : "kit_fuzzy"); }
                    seen[st] = 1; last = st;
                    BCHECK(cage_bird_in_nest(kit), "the kit (stage %d) is out of the nest", st);
                    if (T.fish[kit].hunger > 3.01f) { BCHECK(0, "the kit is hungry (%.1f)", T.fish[kit].hunger); break; }
                    for (int j = 0; j < T.n_fish; j++) if (j != kit && tank_swims(&T, j) && ants_ant_nursing(j)) tended = 1;
                }
                if (st == 0) out_s = n * dt;
            }
            BCHECK(seen[1] && seen[2] && order_ok, "the kit's stages: pink %d, fuzzy %d, in order %d", seen[1], seen[2], order_ok);
            BCHECK(out_s > 140, "the kit left the nest after %.0f s (the stages take ~150)", out_s);
            BCHECK(tended, "no mother came to the kit");
        }
        printf("selftest-bunny: breeding: a kit (%d) born pink in the nest, then fuzzy, out after %.0f s, tended %d\n", kit, out_s, tended); }
    {   /* THE BREEDS */
        char form[64];
        snprintf(form, sizeof form, "%s %s", SHAPE_NAMES[SHAPE_SLENDER], FINS_NAMES[FINS_VEIL]);
        BCHECK(strcmp(cage_words(form), "FRENCH LOP") == 0, "the breed: \"%s\" said \"%s\", not FRENCH LOP", form, cage_words(form));
        snprintf(form, sizeof form, "%s  %s  %s", SHAPE_NAMES[SHAPE_BULBOUS], FINS_NAMES[FINS_CLASSIC], PATTERN_NAMES[0]);
        BCHECK(strcmp(cage_words(form), "LIONHEAD  BARS") == 0, "the breed: \"%s\" said \"%s\", not LIONHEAD  BARS", form, cage_words(form));
        BCHECK(strcmp(SHAPE_NAMES[SHAPE_SLENDER], "LOP") == 0 && strcmp(FINS_NAMES[FINS_CLASSIC], "PLAIN") == 0, "the names: %s, %s", SHAPE_NAMES[SHAPE_SLENDER], FINS_NAMES[FINS_CLASSIC]);
        BCHECK(strcmp(cage_species_name(SHAPE_CLASSIC, FINS_SAIL), "DUTCH") == 0, "classic + sail is %s", cage_species_name(SHAPE_CLASSIC, FINS_SAIL));
        {   const char *const *el = progression_sd_earn_lines(); int n = 0;
            for (; el[n]; n++) BCHECK(!strstr(el[n], "ALGAE") && !strstr(el[n], "SEAHORSE") && !strstr(el[n], "CRAB") && !strstr(el[n], "FISH") && !strstr(el[n], "BIRD") && !strstr(el[n], "ANT"),
                                      "the cage's HOW TO EARN says \"%s\"", el[n]); }
        {   char home[40]; passport_home_waters(0x1234567u, home, sizeof home);
            BCHECK(!strstr(home, "REEF") && !strstr(home, "BAY") && !strstr(home, "AVIARY") && !strstr(home, "ROOST") && !strstr(home, "MOUND"), "a bunny's home is %s", home); }
        cage_set_on(false);
        BCHECK(strcmp(SHAPE_NAMES[SHAPE_SLENDER], "SLENDER") == 0, "the cage off, a slender body is called %s", SHAPE_NAMES[SHAPE_SLENDER]);
        cage_set_on(true);
        if (prefix) {
            for (int i = 0; i < TANK_W * TANK_H; i++) g_fb[i] = FB_SWAP16(0xf79e);
            static const uint32_t SB[9] = { 0x23262c, 0xffd166, 0xe8f1f2, 0xff725c, 0x78d67d, 0xa799ff, 0xf48fb1, 0x38dcc7, 0x4da3ff };
            for (int k = 0; k < 9; k++) {
                fish_t g; memset(&g, 0, sizeof g);
                g.shape = (uint8_t)(k / 3); g.fins = (uint8_t)(k % 3); g.stage = STAGE_ADULT; g.size = g.base_size = 1;
                g.color = SB[k]; g.accent = SB[(k + 2) % 9 == k ? 7 : (k + 2) % 9]; g.fin = SB[k]; g.pattern = PATTERN_SOLID;
                if (k == 2) g.accent = 0x23262c;
                const float cw = TANK_W / 3.0f, ch = TANK_H / 3.0f;
                cage_draw_still(g_fb, TANK_W, 0, 0, TANK_W, TANK_H, cw * (k % 3 + 0.5f), ch * (k / 3 + 0.5f) - 8, 2.0f, &g, 0, 0);
                const char *nm = cage_species_name(g.shape, g.fins);
                render_text(g_fb, TANK_W, (int)(cw * (k % 3 + 0.5f)) - (int)strlen(nm) * 3 - PAGE_X, (int)(ch * (k / 3 + 0.5f) + 40) - PAGE_Y, 1, 0x203040, nm);
            }
            shot(prefix, "breeds");
            /* the launcher icon's picture (tools/make_bunny_icon.sh crops it): a lop on hay before a pale wall */
            for (int y = 0; y < TANK_H; y++) for (int x = 0; x < TANK_W; x++) g_fb[y * TANK_W + x] = FB_SWAP16(y < TANK_H / 2 + 50 ? 0xd7bf : 0xe64e);
            {   fish_t g; memset(&g, 0, sizeof g);
                g.shape = SHAPE_SLENDER; g.fins = 0; g.stage = STAGE_ADULT; g.size = g.base_size = 1; g.color = 0xffd166; g.accent = 0xe8f1f2; g.pattern = PATTERN_SOLID;
                cage_draw_sprite(g_fb, TANK_W, TANK_W, TANK_H, TANK_W / 2.0f + 4, TANK_H / 2.0f + 52, 6.4f, &g, 1, 0); }
            shot(prefix, "icon");
            /* THE SPRITES (tools/gen_bunny_art.py cuts the pictures' bunnies from them): on magenta, an 80 px cell each - rows:
               the rex (fawn), the holland lop (white), the lionhead (black), the dutch (orange); columns: sitting, hopping,
               landing, asleep, eating, sat up, flopped, all facing right, then sitting facing left; one shot a scale
               (sprites_<scale x 100>), the feet at (40, 64) in the cell */
            static const int SPK[4] = { 0, 3, 6, 2 };
            static const uint32_t SPC[4] = { 0xffd166, 0xe8f1f2, 0x23262c, 0xff725c };
            static const float SPS[4] = { 0.5f, 0.8f, 1.0f, 1.3f };
            for (int z = 0; z < 4; z++) {
                for (int i = 0; i < TANK_W * TANK_H; i++) g_fb[i] = 0xf81f;
                for (int r = 0; r < 4; r++)
                    for (int col = 0; col < 8; col++) {
                        if (80 * col + 80 > TANK_W) continue;
                        fish_t g; memset(&g, 0, sizeof g);
                        const int k = SPK[r];
                        g.shape = (uint8_t)(k / 3); g.fins = (uint8_t)(k % 3); g.stage = STAGE_ADULT; g.size = g.base_size = 1;
                        g.color = SPC[r]; g.accent = r == 3 ? 0xe8f1f2 : 0xe8f1f2; g.fin = SPC[r]; g.pattern = PATTERN_SOLID;
                        if (r == 1) g.accent = 0x23262c;
                        const int pose = col < 7 ? col : 0, face = col < 7 ? 1 : -1;
                        cage_draw_sprite(g_fb, TANK_W, TANK_W, TANK_H, 80 * col + 40.0f, 80 * r + 64.0f, SPS[z], &g, face, pose);
                    }
                char tag[16]; snprintf(tag, sizeof tag, "sprites_%d", (int)lroundf(SPS[z] * 100));
                shot(prefix, tag);
            }
        }
        if (prefix) {   /* THE KEEPER PAGE, every badge lit: the cage's own pictures (assets/bunny_icons) */
            const uint32_t m0 = T.fish[0].ms_bits, t0 = T.tank_ms_bits, s0 = T.tank_ms_seen;
            T.fish[0].ms_bits = 0xffffffffu; T.tank_ms_bits = 0xffffffffu; T.tank_ms_seen = 0xffffffffu;
            render_tank(&T, g_fb, TANK_W); render_milestones_leave(); render_milestones(&T, g_fb, TANK_W);
            shot(prefix, "badges");
            render_milestones_leave();
            T.fish[0].ms_bits = m0; T.tank_ms_bits = t0; T.tank_ms_seen = s0;
        }
        printf("selftest-bunny: the breeds: nine, named (FRENCH LOP, LIONHEAD, DUTCH ...)\n"); }
    /* THE START OVER? PROMPT in the cage's words (Android's Menu > New cage opens it): every line inside its panel */
    BCHECK(render_reset_text_fits(), "a line of the START OVER? prompt, said of the cage, is wider than its panel or button");
    {   /* THE SHOP: the cage's catalogue; the ball nudged, the tunnel and the rug used */
        int area, page, row;
        BCHECK(strcmp(cage_item(2)->name, "TUNNEL") == 0 && cage_item(5) == NULL, "the castle is %s, the shrimp %s", cage_item(2)->name, cage_item(5) ? "sold" : "not sold");
        BCHECK(!render_shop_find(&T, 5, &area, &page, &row) && !render_shop_find(&T, 10, &area, &page, &row), "the shop lists a shrimp or a crab");
        BCHECK(render_shop_find(&T, 9, &area, &page, &row) && render_shop_find(&T, 4, &area, &page, &row), "the shop has no ball or no water bowl");
        const uint32_t keep = T.sd_unlocks;
        for (int i = 0; i < SD_ITEM_COUNT; i++) if (cage_item(i)) T.sd_unlocks |= SD_ITEMS[i].bit;
        tank_veg_set(&T, 3, 0.5f);
        int rolled = 0, tunnel = 0;
        for (int n = 0; n < 30 * 900 && !(rolled && tunnel); n++) {
            tick(&T, dt, advisor_rules); rolled |= cage_ball_rolling();
            for (int i = 0; i < T.n_fish; i++) tunnel |= bunny_loc(i) == BUNNY_TUNNEL && bunny_hidden(i);
        }
        BCHECK(rolled, "the ball never rolled in fifteen minutes");
        BCHECK(tunnel, "no bunny went into the tunnel in fifteen minutes");
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "toys");
        {   int fx, fy; render_shop_foot_box(SHF_BG, &fx, &fy);                /* THE BEDDINGS: the backgrounds' page, then one in use */
            render_shop(&T, g_fb, TANK_W); render_shop_tap(&T, PAGE_X + fx + 10, PAGE_Y + fy + 10); render_shop(&T, g_fb, TANK_W);
            if (prefix) shot(prefix, "beddings");
            render_shop_leave();
            BCHECK(strcmp(bg_name(4), "BLUE FLEECE") == 0, "background 4 is %s in the cage", bg_name(4));
            T.bg_now = 4; render_tank(&T, g_fb, TANK_W);
            if (prefix) shot(prefix, "fleece");
            T.bg_now = 0; }
        {   /* THE VEG BOWL: eaten from, a tap fills it */
            float vx, vy; ants_seeds_spot(&vx, &vy); tank_touch_tap(&T, vx, vy);
            BCHECK(ants_seeds() == 12, "a tap on the veg bowl left %d pieces", ants_seeds()); }
        T.sd_unlocks = keep; }
    {   /* THE GRASS: the scissors' sideways stroke across a tuft cuts it at that height, a trim; a bare finger does not */
        tank_veg_set(&T, 0, 0.6f);
        float mx, mtop, mlen; cage_millet_spot(&T, 0, &mx, &mtop, &mlen);
        const float cut_y = mtop + mlen * 0.5f; const int trims0 = T.trims;
        T.drag_active = T.drag_has_prev = false; for (float x = mx - 30; x <= mx + 12; x += 3) tank_touch_drag(&T, x, cut_y);
        T.drag_active = T.drag_has_prev = false;
        BCHECK(T.veg_growth[0] > 0.59f, "a bare finger cut the grass to %.2f", T.veg_growth[0]);
        tank_set_tool(&T, TOOL_SCISSORS);
        for (float x = mx - 30; x <= mx + 12; x += 3) tank_touch_drag(&T, x, cut_y);
        T.drag_active = T.drag_has_prev = false; tank_set_tool(&T, TOOL_HAND);
        float mx2, mtop2, mlen2; cage_millet_spot(&T, 0, &mx2, &mtop2, &mlen2);
        BCHECK(T.veg_growth[0] < 0.45f && fabsf(mtop2 - cut_y) < 4, "the scissors left the tuft at %.2f (its tip %.0f, the cut at %.0f)", T.veg_growth[0], mtop2, cut_y);
        BCHECK(T.trims == trims0 + 1, "the cut counted %d trims", T.trims - trims0);
        printf("selftest-bunny: the grass: cut from 0.60 to %.2f\n", T.veg_growth[0]); }
    {   /* THE COVER BY HAND */
        float rx, ry; cage_cover_spot(&rx, &ry);
        BCHECK(!tank_light_off_kept(&T), "the light is out before the cover's test");
        tank_touch_tap(&T, rx, ry);
        BCHECK(tank_light_off_kept(&T), "a tap on the folded blanket left the light on");
        for (int n = 0; n < 30 * 3; n++) tick(&T, dt, advisor_rules);
        BCHECK(cage_cover() == 1 && T.night, "the cover is at %.2f (night %d) after its tap", cage_cover(), T.night);
        render_tank(&T, g_fb, TANK_W);
        if (prefix) shot(prefix, "night");
        float sx, sy; cage_seed_spot(&sx, &sy); tank_touch_tap(&T, sx, sy);
        BCHECK(!tank_light_off_kept(&T), "a tap on the cover left it down");
        for (int n = 0; n < 30 * 3; n++) tick(&T, dt, advisor_rules);
        BCHECK(cage_cover() == 0 && !T.night, "the cover is at %.2f (night %d) after it was lifted", cage_cover(), T.night); }
    cage_set_on(false);
    printf("selftest-bunny: %s\n", fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}

/* --ants-words <file>: each line of the file as the cage says it (cage_words, the cage on) - the words audit (every
 * string in the code put through it, the fish, the birds and the ants looked for) */
int ants_words(const char *path) {
    FILE *f = fopen(path, "r"); if (!f) { printf("ants-words: no %s\n", path); return 1; }
    cage_set_on(true);
    char line[512];
    while (fgets(line, sizeof line, f)) { line[strcspn(line, "\n")] = 0; printf("%s\n", cage_words(line)); }
    fclose(f);
    return 0;
}
#endif
