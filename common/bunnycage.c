/* bunnycage.c - THE BUNNY CAGE (pocket-bunny-cage, 2026-12-20): cage.h's calls, answered by a bunny cage (docs/BUNNY_PLAN.md).
 *
 * pocket-bunny-cage is pocket-ant-farm's fork, and under PT_BUNNY this file stands where antfarm.c stands (and antfarm.c
 * where cage.c stood): the same calls, so every hook the cage and the farm put into the tank (render.c, tank.c, the
 * setup, the shop, the auto-keeper, the sim, Android) reaches the bunnies instead. The tank's own game goes on underneath
 * unchanged - the model's goals, hunger, growth, trust, breeding, the saves - and this layer decides where each bunny is
 * and draws it.
 *
 * The cage fills the screen, lying wide: the room's wall seen through the wire at the back, the wire roof along the top,
 * a plastic tray along the bottom with bedding in it. A wooden house with an arched door (the keeper places it), a hay
 * rack and a water bottle on the wire, a litter box in the corner, a planter of grass. A cage starts with ONE bunny; a
 * second comes from the shop. Each fish is a bunny, and the model's goal is read as a bunny's errand:
 *
 *   seek_food      the hay rack (a pellet on the floor first, the shop's veg bowl, the grass)
 *   visit_bubbles  the water bottle's spout (or the shop's water bowl)
 *   follow_friend  hop over to another bunny and nuzzle it; alone, sit up at the front and look out at you
 *   inspect_reef   tend the kits in the nest, through the tunnel, the chew sticks, up on the house's roof, a wash
 *   rest           inside the house (or flopped on the rug, or loafed in a corner)
 *   dart_play      binkies, a lap of zoomies, nudging the ball
 *   explore        dig in the bedding, hop up on the roof, sniff round the cage
 *
 * Everything is measured from the world's size (TANK_W x TANK_H): K is the drawing scale, 1 in the P4's 640 x 400 world,
 * 1.8 in the Android and tablet worlds (720 tall), so the same cage stands in any wide world. */
#include "cage.h"
#include "antfarm.h"
#include "bunnycage.h"
#include "setup.h"
#if defined(PT_CAGE) && defined(PT_BUNNY)

#include <math.h>
#include <string.h>
#include "tank.h"
#include "render.h"
#include "tank_events.h"
#include "progression.h"
#include "backgrounds.h"
#include "sounds.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float rnd(void);
static float rndr(float a, float b) { return a + (b - a) * rnd(); }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

/* ---- the layout ---------------------------------------------------------------------------------------------- */

static struct {
    bool  ok;
    float k;                          /* drawing scale */
    float x0, x1, cx;                 /* the cage's inside, side to side, and its middle */
    float top;                        /* the wire roof's underside */
    float floor_y;                    /* the bedding's surface */
    float tray;                       /* the tray's rim (its front below it) */
} L;

/* THE HOUSE: where the keeper puts it (the setup's PLACE THE HOUSE page, the cage's HANG THE SWING), from HS_LO to HS_HI
 * of the width; the left of the cage by default */
#define HS_LO 0.07f
#define HS_HI 0.22f
static float g_house_u = 0.35f;        /* 0 .. 1 across HS_LO .. HS_HI */

static void layout(void) {
    if (L.ok) return;
    const float W = TANK_W, H = TANK_H;
    L.k = H / 400.0f;
    /* THE CAGE FILLS THE WORLD: the wire to its sides, the roof along its top, the tray along its bottom - no room round it */
    L.x0 = 4 * L.k; L.x1 = W - 4 * L.k; L.cx = W * 0.5f;
    L.top = 7 * L.k;
    L.floor_y = H - 34 * L.k;
    L.tray = L.floor_y + 8 * L.k;
    L.ok = true;
}
static float ux(float u) { return L.x0 + (L.x1 - L.x0) * u; }
/* the bedding's surface: a little uneven */
static float floor_at(float x) { const float k = L.k; return L.floor_y + 0.9f * k * sinf(x * 0.045f / k) + 0.5f * k * sinf(x * 0.11f / k + 2.0f); }
float ants_surface_y(float x) { layout(); return floor_at(x); }

/* the house: its sides, its roof, its door */
#define HOUSE_W 96.0f
#define HOUSE_H 62.0f
static float house_cx(void) { return ux(HS_LO + (HS_HI - HS_LO) * g_house_u); }
static float house_x0(void) { return house_cx() - HOUSE_W * 0.5f * L.k; }
static float house_x1(void) { return house_cx() + HOUSE_W * 0.5f * L.k; }
static float roof_y(void)   { return L.floor_y - HOUSE_H * L.k; }      /* the roof's top, where a bunny stands */
static float door_hw(void)  { return 16 * L.k; }
static float door_h(void)   { return 34 * L.k; }
/* the nest (breeding): a heap of hay and fur on the floor beside the house */
static float nest_x(void)   { return house_x1() + 26 * L.k; }

/* places along the floor and on the wire, as shares of the inside's width */
#define U_TUNNEL0 0.27f
#define U_TUNNEL1 0.39f
#define U_HAY     0.43f
#define U_VEG     0.50f
#define U_STICKS  0.535f
#define U_BOTTLE  0.59f
#define U_BOWL    0.635f
#define U_GRASS0  0.68f
#define U_GRASS1  0.81f
#define U_LITTER0 0.845f
#define U_LITTER1 0.975f
#define U_RUG0    0.42f
#define U_RUG1    0.57f
#define U_BRUSH   0.93f
#define U_BLANKET 0.72f
static float hay_x(void)    { return ux(U_HAY); }
static float bottle_x(void) { return ux(U_BOTTLE); }
static float spout_y(void)  { return L.floor_y - 24 * L.k; }          /* the bottle's spout: a bunny reaches up to it */
static float litter_x0(void) { return ux(U_LITTER0); }
static float litter_x1(void) { return ux(U_LITTER1); }
static float tun_x0(void)   { return ux(U_TUNNEL0); }
static float tun_x1(void)   { return ux(U_TUNNEL1); }

/* ---- the bunnies --------------------------------------------------------------------------------------------- */

enum { LOC_FLOOR, LOC_ROOF, LOC_HOUSE, LOC_TUNNEL, LOC_HAND };          /* where a bunny is: on the floor, up on the house's
                                                                         roof, inside the house, inside the tunnel, by the
                                                                         keeper's hand */
enum { ACT_SIT, ACT_EAT, ACT_HAY, ACT_DRINK, ACT_SLEEP, ACT_GROOM, ACT_DIG, ACT_TEND, ACT_NUZZLE, ACT_PUSH, ACT_NIBBLE,
       ACT_PETTED, ACT_UP, ACT_BINKY, ACT_CHEW, ACT_FLOP, ACT_LAP };
enum { PF_JUMP = 1, PF_IN = 2, PF_OUT = 4, PF_ROOF = 8 };            /* a walk's point: reached by one jump, into the house or
                                                                         the tunnel (hidden from then), out of it (seen again),
                                                                         on the roof */
#define MAXP 16

typedef struct { float x, y; uint8_t fl; } pt_t;
typedef struct {
    bool     init;
    uint32_t uid;
    float    x, y;               /* the feet, on the ground (the floor, the roof) */
    float    lift;               /* in the air, mid-hop */
    int8_t   face;               /* +1 right, -1 left */
    float    ang;                /* the body's tilt (radians: a hop's lean, a binky's twist) */
    int      loc;
    bool     roof, hidden;       /* on the roof's level; inside the house or the tunnel (drawn behind it) */
    bool     walking;
    pt_t     p[MAXP]; int np, pi; int to_loc;
    bool     inhop; float hx0, hy0, hx1, hy1, hu, hdur, hh, pause, pace;
    int      act, goal, seat;
    int8_t   face_at;
    float    dwell, anim, nest_s, binky, snd, chew;
} bun_t;
static bun_t B[N_FISH_SLOTS];

/* ---- THE CHORES ---- */
#define DROP_MAX 64
#define HAY_PER_BITE  0.02f                  /* 50 bites to a full rack */
#define WATER_PER_S   0.0025f                /* 400 s of drinking to a full bottle */
#define FROM_YOU_BITES 4                     /* a refill is a feeding: its first bites are meals from you */
/* THE VEG BOWL (the shop's, the festive tree's row): a bowl of chopped greens and carrot, eaten from as meals; a tap fills it */
#define VEG_BOWL 12
static struct { float hay, water; int n; float dx[DROP_MAX]; uint8_t kind[DROP_MAX]; int from_you; int veg; } C = { 1, 1, 0, {0}, {0}, 0, VEG_BOWL };
#define DROP_LITTER 0x80                    /* (kind's top bit: in the litter box) */
static float g_drop_in[N_FISH_SLOTS];
static float g_cover;                         /* THE COVER: 0 off .. 1 down */
#define COVER_S 1.2f
static struct { int cue, pitch; } g_snd[8]; static int g_snd_n;
static void hear(int cue, int pitch) { if (g_snd_n < 8) { g_snd[g_snd_n].cue = cue; g_snd[g_snd_n].pitch = pitch; g_snd_n++; } }
int cage_take_sound(int *pitch_q8) {
    if (g_snd_n <= 0) return -1;
    const int c = g_snd[0].cue; *pitch_q8 = g_snd[0].pitch;
    memmove(g_snd, g_snd + 1, sizeof g_snd[0] * (size_t)--g_snd_n);
    return c;
}
static bool     g_on;
static uint32_t g_rng = 0x9e3779b9u;
static float rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return (g_rng >> 8) * (1.0f / 16777216.0f); }
static float g_clock;

/* droppings: most in the litter box, some on the floor; a stroke along the floor (or through the box) sweeps them up */
static void drop_at(float x, bool litter) {
    if (C.n >= DROP_MAX) return;
    if (litter) x = rndr(litter_x0() + 8 * L.k, litter_x1() - 8 * L.k);
    C.dx[C.n] = clampf(x, L.x0 + 5 * L.k, L.x1 - 5 * L.k);
    C.kind[C.n] = (uint8_t)((int)(rnd() * 3) | (litter ? DROP_LITTER : 0));
    C.n++;
}

void cage_set_on(bool on) { g_on = on; if (!on) memset(B, 0, sizeof B); }
bool cage_on(void) { return g_on; }

/* ---- THE BREEDS: family (the body gene: CLASSIC upright ears, SLENDER lop ears, BULBOUS fluffy) x kind (the fins gene:
 * CLASSIC plain, VEIL big, SAIL marked) ---- */
static const struct {
    const char *name;
    float size, ear;          /* the body's size, the ears' length */
    uint8_t lop, fluff, spots; /* ears down; 1 a mane, 2 fluffy all over; broken spots */
} BREED[SHAPE_N * FINS_N] = {
    /* the upright-eared */
    { "REX",            1.00f, 1.00f, 0, 0, 0 },
    { "FLEMISH GIANT",  1.22f, 1.18f, 0, 0, 0 },
    { "DUTCH",          0.96f, 0.95f, 0, 0, 2 },
    /* the lops */
    { "HOLLAND LOP",    0.90f, 0.92f, 1, 0, 0 },
    { "FRENCH LOP",     1.18f, 1.12f, 1, 0, 0 },
    { "MINI LOP",       0.98f, 1.00f, 1, 0, 1 },
    /* the fluffy */
    { "LIONHEAD",       0.90f, 0.78f, 0, 1, 0 },
    { "ANGORA",         1.04f, 0.90f, 0, 2, 0 },
    { "LIONHEAD LOP",   0.92f, 0.86f, 1, 1, 1 },
};
static int breed_of(const fish_t *f) { return (f->shape % SHAPE_N) * FINS_N + f->fins % FINS_N; }
static const char *const BUN_SHAPE_NAMES[SHAPE_N] = { "UPRIGHT", "LOP", "FLUFFY" };
static const char *const BUN_FINS_NAMES[FINS_N]   = { "PLAIN", "BIG", "MARKED" };
const char *const *cage_shape_names(void) { return g_on ? BUN_SHAPE_NAMES : NULL; }
const char *const *cage_fins_names(void)  { return g_on ? BUN_FINS_NAMES : NULL; }
const char *cage_species_name(int shape, int fins) { return BREED[(shape % SHAPE_N + SHAPE_N) % SHAPE_N * FINS_N + (fins % FINS_N + FINS_N) % FINS_N].name; }

static float bun_scale(const fish_t *f) { return L.k * 2.25f * BREED[breed_of(f)].size * (f->size > 0.45f ? f->size : 0.45f); }   /* (a grown bunny ~48 px long at K 1) */
bool cage_bird_perched(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init && !B[i].walking; }
void cage_bird_feet(int i, float *x, float *y) { *x = B[i].x; *y = B[i].y; }
void cage_inside(float *x0, float *x1, float *top, float *floor_y) { layout(); *x0 = L.x0; *x1 = L.x1; *top = L.top; *floor_y = L.floor_y; }

/* THE GRASS (the tank's grass beds): tufts of wheatgrass in a planter, the 4th the shop's dandelions. A bunny at a tuft
 * nibbles it (it feeds a little, the tuft gets shorter); the scissors trim them */
#define GRASS_N      4
#define GRASS_LEN0   0.02f     /* a tuft's height at growth 0, of TANK_H ... */
#define GRASS_LEN1   0.12f     /* ... and what a bed's whole growth adds */
#define GRASS_PECK_S 0.004f
#define GRASS_FEED_S 0.05f
#define PLANTER_H    9.0f      /* the planter's height (x K): the tufts grow from its top */
static float grass_x(int m) { static const float U[GRASS_N] = { 0.12f, 0.38f, 0.64f, 0.88f }; return ux(U_GRASS0 + (U_GRASS1 - U_GRASS0) * U[m]); }
static float grass_base(void) { return L.floor_y - PLANTER_H * L.k; }
static float grass_len(const tank_t *t, int m) { if (m >= tank_veg_beds(t)) return 0; return (GRASS_LEN0 + GRASS_LEN1 * t->veg_growth[m]) * TANK_H; }
void cage_millet_spot(const tank_t *t, int m, float *x, float *top, float *len) {
    layout(); *x = grass_x(m); *len = grass_len(t, m); *top = grass_base() - *len;   /* (top: the tuft's tip) */
}

/* ---- THE SHOP: the tank's catalogue said of a bunny cage. The same rows, prices, bits and saves ---- */
static const struct { const char *name, *w1, *w2; } BUN_ITEM[SD_ITEM_COUNT] = {
    /* 0 PLANT   */ { "DANDELIONS",  "A TUFT OF DANDELIONS,",      "THE TASTIEST GREENS" },
    /* 1 SNAIL   */ { "CHEW STICKS", "APPLE WOOD TO GNAW,",        "IT KEEPS A BUNNY CALM" },
    /* 2 CASTLE  */ { "TUNNEL",      "A WOVEN GRASS TUNNEL,",      "TO HIDE AND HOP THROUGH" },
    /* 3 CORAL   */ { "RUG",         "A SOFT RUG TO FLOP ON,",     "IN A COLOUR OF YOUR OWN" },
    /* 4 CLUSTER */ { "WATER BOWL",  "A HEAVY WATER BOWL,",        "A SECOND PLACE TO DRINK" },
    /* 5 SHRIMP  */ { NULL, NULL, NULL },
    /* 6 URCHIN  */ { NULL, NULL, NULL },
    /* 7 SEAHORSE*/ { "BRUSH",       "A SOFT GROOMING BRUSH,",     "TRUST GROWS TWICE AS FAST" },
    /* 8 PUMPKIN */ { NULL, NULL, NULL },
    /* 9 VOLCANO */ { "BALL",        "A WILLOW BALL,",             "THEY NUDGE AND TOSS IT" },
    /* 10 CRAB   */ { NULL, NULL, NULL },
    /* 11 OCTOPUS*/ { NULL, NULL, NULL },
    /* 12 TREE   */ { "VEG BOWL",    "A BOWL OF FRESH VEG,",       "CARROT AND GREENS" },
};
enum { IT_DANDELION = 0, IT_STICKS = 1, IT_TUNNEL = 2, IT_RUG = 3, IT_BOWL = 4, IT_BRUSH = 7, IT_BALL = 9, IT_VEG = 12 };
const sd_item_t *cage_item(int i) {
    static sd_item_t it[SD_ITEM_COUNT];
    if (i < 0 || i >= SD_ITEM_COUNT) return NULL;
    if (!g_on) return &SD_ITEMS[i];
    if (!BUN_ITEM[i].name) return NULL;
    it[i] = SD_ITEMS[i]; it[i].name = BUN_ITEM[i].name; it[i].words = BUN_ITEM[i].w1; it[i].words2 = BUN_ITEM[i].w2;
    return &it[i];
}
bool cage_item_hidden(int i) { return g_on && i >= 0 && i < SD_ITEM_COUNT && !BUN_ITEM[i].name; }
static bool has(const tank_t *t, int i) { return (t->sd_unlocks & SD_ITEMS[i].bit) && !(t->sd_shelved & SD_ITEMS[i].bit); }
int ants_seeds(void) { return C.veg; }

/* THE BEDDINGS: the backgrounds - the bedding in the tray and the room's wall behind the wire (the farm's soils, the
 * cage's walls, the tank's waters) */
static const struct { const char *name, *w1, *w2; uint32_t wall, bed, bed_d; } BED[BG_N] = {
    { "HAY",        "SOFT MEADOW HAY,",       "THE CAGE'S FIRST BEDDING",   0xf2e8d6, 0xe0c878, 0xb89a48 },
    { "SHAVINGS",   "PALE ASPEN SHAVINGS,",   "CURLY AND CLEAN",            0xe6eef2, 0xf0dcb0, 0xc8aa78 },
    { "PAPER",      "FLUFFY PAPER BEDDING,",  "SOFT AS A CLOUD",            0xeef0f4, 0xf4f4f0, 0xc8c8c4 },
    { "STRAW",      "GOLDEN STRAW,",          "AS IN A FARMYARD HUTCH",     0xe8dcc4, 0xe8c050, 0xb08828 },
    { "BLUE FLEECE", "A BLUE FLEECE LINER,",  "WASHED AND COSY",            0xf0ece4, 0x8ab4e0, 0x5a84b8 },
    { "PINK FLEECE", "A PINK FLEECE LINER,",  "WASHED AND COSY",            0xf4ece8, 0xf0a8c0, 0xc87894 },
    { "MEADOW",     "A GRASS MAT,",           "A MEADOW WALL BEHIND",       0xd8ecc8, 0x8cc060, 0x5c9038 },
    { "WOODCHIP",   "DARK WOOD CHIPS,",       "THE BUNNIES STAND OUT",      0xece0cc, 0x8a6440, 0x5c3e24 },
    { "SNOW",       "WHITE PAPER PELLETS,",   "A WINTER ROOM",              0xdce8f4, 0xf8f8f8, 0xd0d8e0 },
    { "CORK",       "A CORK FLOOR,",          "A WARM BROWN ROOM",          0xe4c8a8, 0xc89868, 0x9a6c40 },
    { "SUNNY",      "YELLOW PAPER BEDDING,",  "A SUNNY ROOM",               0xfff2c8, 0xf4d464, 0xd0aa30 },
};
const char *cage_bg_name(int bg) { return BED[(unsigned)bg < BG_N ? bg : 0].name; }
void cage_bg_words(int bg, const char **l1, const char **l2) { bg = (unsigned)bg < BG_N ? bg : 0; *l1 = BED[bg].w1; *l2 = BED[bg].w2; }

/* the ball (the shop's): it rolls when a bunny nudges it */
static float g_ball_x = -1, g_ball_v, g_ball_spin;
static void ball_tick(float dt) {
    if (g_ball_x < 0) g_ball_x = ux(0.36f);
    g_ball_x += g_ball_v * dt; g_ball_spin += g_ball_v * dt / (7 * L.k);
    g_ball_v *= expf(-1.6f * dt);
    const float lo = L.x0 + 10 * L.k, hi = ux(U_GRASS0) - 8 * L.k;
    if (g_ball_x < lo) { g_ball_x = lo; g_ball_v = fabsf(g_ball_v) * 0.5f; }
    if (g_ball_x > hi) { g_ball_x = hi; g_ball_v = -fabsf(g_ball_v) * 0.5f; }
}

/* THE NEST (breeding): the courting pair sits side by side by the nest (tank.c counts the dance there: cage_nest_site),
 * and a kit is born in it: PINK (bare, eyes shut) and then FUZZY (furred, still in the nest), then it hops out. The mother
 * tends it (a bunny tending: inspect_reef); it is fed there, never hungry */
#define PINK_S   60.0f
#define FUZZY_S  90.0f
#define NEST_S   (PINK_S + FUZZY_S)
enum { KIT_NONE, KIT_PINK, KIT_FUZZY };
static float g_since_spawn = 1e9f, g_eggs;
static struct { uint32_t uid; float nest_s; } g_kits_kept[N_FISH_SLOTS];   /* the kits as loaded, taken up as each bunny starts */
static int kit_of(const bun_t *b) { if (b->nest_s <= 0) return KIT_NONE; return NEST_S - b->nest_s < PINK_S ? KIT_PINK : KIT_FUZZY; }
static int kit_any(int self) {
    int pick[N_FISH_SLOTS], n = 0;
    for (int j = 0; j < N_FISH_SLOTS; j++) if (j != self && B[j].init && B[j].nest_s > 0) pick[n++] = j;
    return n ? pick[(int)(rnd() * n) % n] : -1;
}
bool ants_ant_nursing(int i) {                    /* (tests) by the nest, tending a kit */
    if (i < 0 || i >= N_FISH_SLOTS || !B[i].init || B[i].walking || B[i].act != ACT_TEND || B[i].nest_s > 0) return false;
    return fabsf(B[i].x - nest_x()) < 30 * L.k && kit_any(i) >= 0;
}
int ants_brood_stage(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init ? kit_of(&B[i]) : KIT_NONE; }

/* THE HAND (hand-taming): a finger held still in the cage over the floor for HAND_AFTER_S is the keeper's hand lowered in:
 * up to HAND_SEATS bunnies that trust the keeper HAND_TRUST or more and are not too hungry hop over and sit by it, one
 * each side, to be stroked; it lifts, they hop off */
#define HAND_AFTER_S  2.7f
#define HAND_TRUST    6.0f
#define HAND_HUNGER   7.5f
#define HAND_SEATS    2
static bool g_hand; static float g_hand_x, g_hand_y;
static bool hand_ok(float x, float y) { return x > L.x0 + 30 * L.k && x < L.x1 - 30 * L.k && y > L.top + 30 * L.k && y < L.floor_y - 6 * L.k; }
static float hand_tip(void) { return fminf(g_hand_y, L.floor_y - 34 * L.k); }

/* ---- the walks --------------------------------------------------------------------------------------------- */

static void addp(bun_t *b, float x, float y, uint8_t fl) {
    if (b->np >= MAXP) return;
    if (b->np > 0 && fabsf(b->p[b->np - 1].x - x) < 0.3f && fabsf(b->p[b->np - 1].y - y) < 0.3f) { b->p[b->np - 1].fl |= fl; return; }
    b->p[b->np].x = x; b->p[b->np].y = y; b->p[b->np].fl = fl; b->np++;
}
static void hand_seat(int seat, float s, float *x) { *x = g_hand_x + (seat == 0 ? -1.0f : 1.0f) * (12 * L.k + 9 * s); }
/* a walk from where the bunny is to (loc) at x, as hops: off the roof by a jump, out of the house or the tunnel by its
 * door, up onto the roof by a jump from beside the house, into the house or the tunnel through its door */
static void walk_to(bun_t *b, const fish_t *f, int loc, float x) {
    const float s = bun_scale(f), k = L.k;
    b->np = 0; b->pi = 0;
    const int cur = b->loc;
    const float hx0 = house_x0(), hx1 = house_x1(), hc = house_cx();
    /* out of where it is */
    if (cur == LOC_ROOF && loc != LOC_ROOF) {
        const bool left = x < hc;
        const float ex = left ? hx0 + 5 * k : hx1 - 5 * k, lx = left ? hx0 - 12 * s : hx1 + 12 * s;
        addp(b, ex, roof_y(), PF_ROOF);
        addp(b, lx, floor_at(lx), PF_JUMP);
    } else if (cur == LOC_HOUSE && loc != LOC_HOUSE) {
        addp(b, hc, floor_at(hc), PF_OUT);
        const float ox = hc + (x < hc ? -1 : 1) * (door_hw() + 6 * s);             /* (out past the door's frame) */
        addp(b, ox, floor_at(ox), 0);
    } else if (cur == LOC_TUNNEL && loc != LOC_TUNNEL) {
        const float mx = x < (tun_x0() + tun_x1()) * 0.5f ? tun_x0() - 4 * s : tun_x1() + 4 * s;
        addp(b, mx, floor_at(mx), PF_OUT);
    }
    /* into where it goes */
    if (loc == LOC_ROOF) {
        if (cur != LOC_ROOF) {
            const bool left = b->x < hc;
            const float sx = left ? hx0 - 11 * s : hx1 + 11 * s;
            addp(b, sx, floor_at(sx), 0);
            addp(b, left ? hx0 + 6 * k : hx1 - 6 * k, roof_y(), PF_JUMP | PF_ROOF);
        }
        addp(b, clampf(x, hx0 + 6 * k, hx1 - 6 * k), roof_y(), PF_ROOF);
    } else if (loc == LOC_HOUSE) {
        if (cur != LOC_HOUSE) addp(b, hc, floor_at(hc), 0);
        addp(b, clampf(x, hc - 8 * k, hc + 8 * k), floor_at(hc), PF_IN);
    } else if (loc == LOC_TUNNEL) {
        if (cur != LOC_TUNNEL) { const float mx = b->x < (tun_x0() + tun_x1()) * 0.5f ? tun_x0() - 4 * s : tun_x1() + 4 * s; addp(b, mx, floor_at(mx), 0); }
        const float mid = (tun_x0() + tun_x1()) * 0.5f;
        addp(b, mid, floor_at(mid), PF_IN);
    } else if (loc == LOC_HAND) {
        float hx; hand_seat(b->seat, s, &hx); addp(b, hx, floor_at(hx), 0);
    } else addp(b, x, floor_at(x), 0);
    b->to_loc = loc;
    b->walking = b->np > 0; b->inhop = false; b->pause = 0;
    if (!b->walking) b->loc = loc;
}

/* a free x on the floor near want (the others' spots kept apart) */
static float floor_spot(const tank_t *t, int self, float want, float gap) {
    for (int n = 0; n < 10; n++) {
        const float x = clampf(want + (n & 1 ? 1 : -1) * gap * (float)((n + 1) / 2), L.x0 + 14 * L.k, L.x1 - 14 * L.k);
        bool free_ = true;
        for (int j = 0; j < N_FISH_SLOTS; j++) {
            if (j == self || !tank_swims(t, j) || !B[j].init) continue;
            const int jl = B[j].walking ? B[j].to_loc : B[j].loc;
            const float jx = B[j].walking ? B[j].p[B[j].np - 1].x : B[j].x;
            if (jl == LOC_FLOOR && fabsf(jx - x) < gap) free_ = false;
        }
        if (free_) return x;
    }
    return want;
}

/* what the goal asks of a bunny: a place, and what it does there */
static void choose(const tank_t *t, int i) {
    bun_t *b = &B[i];
    const fish_t *f = &t->fish[i];
    const float k = L.k, s = bun_scale(f);
    int loc = LOC_FLOOR, act = ACT_SIT; float x = ux(rndr(0.05f, 0.95f)); int8_t face = 0; float pace = 1;
    switch ((int)f->goal.id) {
    case GOAL_SEEK_FOOD: {
        int best = -1; float bd = 1e9f;
        for (int q = 0; q < MAX_FOOD; q++)
            if (t->food[q].alive && t->food[q].age > 0.5f && t->food[q].y >= floor_at(t->food[q].x) - 4 * k) { const float d = fabsf(t->food[q].x - b->x); if (d < bd) { bd = d; best = q; } }
        if (best >= 0) { x = t->food[best].x - (t->food[best].x > b->x ? 1 : -1) * 9 * s; face = t->food[best].x > x ? 1 : -1; act = ACT_EAT; break; }   /* a pellet on the floor */
        if (has(t, IT_VEG) && C.veg > 0 && rnd() < 0.45f) { const float vx = ux(U_VEG); x = floor_spot(t, i, vx + (rnd() < 0.5f ? -1 : 1) * 10 * s, 9 * s); face = x < vx ? 1 : -1; act = ACT_EAT; break; }
        if (C.hay > 0.01f) { x = floor_spot(t, i, hay_x() + (rnd() < 0.5f ? -1 : 1) * 7 * s, 10 * s); face = x < hay_x() ? 1 : -1; act = ACT_HAY; break; }
        for (int m = 0; m < GRASS_N; m++) if (grass_len(t, m) > 0.04f * TANK_H) { x = grass_x(m) + (rnd() < 0.5f ? -1 : 1) * 9 * s; face = x < grass_x(m) ? 1 : -1; act = ACT_NIBBLE; break; }
        if (act == ACT_SIT) { x = floor_spot(t, i, hay_x() + 8 * s, 10 * s); face = -1; act = ACT_HAY; }   /* (at the empty rack: it waits) */
        break; }
    case GOAL_VISIT_BUBBLES:
        if (has(t, IT_BOWL) && rnd() < 0.5f) { const float bx = ux(U_BOWL); x = floor_spot(t, i, bx - 9 * s, 9 * s); face = 1; act = ACT_LAP; break; }
        x = floor_spot(t, i, bottle_x() - 7 * s, 9 * s); face = 1; act = ACT_DRINK; break;   /* the bottle's spout */
    case GOAL_FOLLOW_FRIEND: {
        int best = -1; float bd = 1e9f;
        for (int j = 0; j < N_FISH_SLOTS; j++) {
            if (j == i || !tank_swims(t, j) || !B[j].init || B[j].walking || B[j].loc != LOC_FLOOR || B[j].nest_s > 0) continue;
            const float d = fabsf(B[j].x - b->x);
            if (d < bd) { bd = d; best = j; }
        }
        if (best >= 0) {                                                     /* a friend: beside it, a nuzzle */
            const bun_t *o = &B[best];
            x = clampf(o->x + (o->x > b->x ? -1 : 1) * 15 * s, L.x0 + 14 * k, L.x1 - 14 * k);
            face = o->x > x ? 1 : -1; act = ACT_NUZZLE;
        } else {                                                             /* alone: up at the front, looking out at you */
            x = floor_spot(t, i, ux(rndr(0.3f, 0.7f)), 12 * s); act = ACT_UP;
        }
        break; }
    case GOAL_INSPECT_REEF: {
        const int kt = kit_any(i);                                           /* a mother: to the nest */
        if (kt >= 0 && rnd() < 0.6f) { x = nest_x() + (rnd() < 0.5f ? -1 : 1) * 16 * k; face = x < nest_x() ? 1 : -1; act = ACT_TEND; break; }
        const float r = rnd();
        if (r < 0.25f && has(t, IT_TUNNEL)) { loc = LOC_TUNNEL; act = ACT_SIT; break; }
        if (r < 0.40f && has(t, IT_STICKS)) { const float sx = ux(U_STICKS); x = floor_spot(t, i, sx - 8 * s, 8 * s); face = 1; act = ACT_CHEW; break; }
        if (r < 0.65f) { loc = LOC_ROOF; x = house_cx() + rndr(-0.3f, 0.3f) * HOUSE_W * k; act = ACT_UP; break; }   /* the lookout */
        x = floor_spot(t, i, ux(rndr(0.1f, 0.9f)), 12 * s); act = ACT_GROOM; break; }
    case GOAL_REST:
        if (has(t, IT_RUG) && rnd() < 0.35f) { x = floor_spot(t, i, ux(rndr(U_RUG0 + 0.03f, U_RUG1 - 0.03f)), 14 * s); act = ACT_FLOP; break; }
        if (rnd() < 0.7f) { loc = LOC_HOUSE; x = house_cx() + rndr(-6, 6) * k; act = ACT_SLEEP; break; }
        x = floor_spot(t, i, rnd() < 0.5f ? ux(0.03f) + 12 * s : ux(0.97f) - 12 * s, 12 * s); act = ACT_SLEEP; break;   /* a corner */
    case GOAL_DART_PLAY:
        if (has(t, IT_BALL) && rnd() < 0.4f) { ball_tick(0); x = g_ball_x + (rnd() < 0.5f ? -1 : 1) * 12 * s; face = g_ball_x > x ? 1 : -1; act = ACT_PUSH; pace = 1.4f; break; }
        if (rnd() < 0.45f) { x = rnd() < 0.5f ? ux(rndr(0.05f, 0.25f)) : ux(rndr(0.6f, 0.8f)); pace = 2.2f; act = ACT_BINKY; break; }   /* zoomies, then a binky */
        x = floor_spot(t, i, b->x + rndr(-60, 60) * k, 12 * s); act = ACT_BINKY; break;                                              /* binkies where it is */
    case GOAL_EXPLORE: default: {
        const float r = rnd();
        if (r < 0.35f) { x = floor_spot(t, i, ux(rndr(0.05f, 0.95f)), 12 * s); act = ACT_DIG; break; }                 /* dig in the bedding */
        if (r < 0.50f) { loc = LOC_ROOF; x = house_cx() + rndr(-0.3f, 0.3f) * HOUSE_W * k; act = ACT_SIT; break; }   /* up on the roof */
        if (r < 0.62f && has(t, IT_TUNNEL)) { loc = LOC_TUNNEL; act = ACT_SIT; break; }
        if (r < 0.72f && has(t, IT_BALL)) { ball_tick(0); x = g_ball_x + (rnd() < 0.5f ? -1 : 1) * 12 * s; face = g_ball_x > x ? 1 : -1; act = ACT_PUSH; break; }
        x = ux(rndr(0.05f, 0.95f)); act = ACT_SIT; break; }                                                          /* a sniff round */
    }
    if (loc == LOC_FLOOR && b->loc == LOC_FLOOR && fabsf(x - b->x) > 90 * k && rnd() < 0.10f) hear(SND_PATTER, 220 + (int)(rnd() * 30));   /* (feet, a run across) */
    walk_to(b, f, loc, x);
    b->goal = (int)f->goal.id; b->face_at = face; b->pace = pace;
    b->act = act;                             /* (what it will do on arrival: walking shows it hopping) */
}

static float dwell_for(int goal, int act) {
    if (act == ACT_DIG) return rndr(4, 9);
    if (act == ACT_BINKY) return rndr(2.5f, 4.5f);
    switch (goal) {
    case GOAL_EXPLORE:    return rndr(3, 7);
    case GOAL_DART_PLAY:  return rndr(2, 4);
    case GOAL_REST:       return rndr(20, 40);
    default:              return rndr(6, 12);
    }
}

static void arrive(tank_t *t, int i) {
    bun_t *b = &B[i];
    b->walking = false; b->loc = b->to_loc; b->inhop = false; b->lift = 0; b->ang = 0;
    b->hidden = b->loc == LOC_HOUSE || b->loc == LOC_TUNNEL;
    b->roof = b->loc == LOC_ROOF;
    if (b->face_at) b->face = b->face_at;
    b->dwell = dwell_for(b->goal, b->act);
    b->binky = rndr(0.2f, 0.8f);
    if (b->act == ACT_PUSH && has(t, IT_BALL) && fabsf(b->x - g_ball_x) < 26 * L.k) { g_ball_v = (g_ball_x >= b->x ? 1 : -1) * rndr(45, 80) * L.k; hear(SND_KNOCK, 250 + (int)(rnd() * 40)); }
    if (b->loc == LOC_HAND) { b->act = ACT_PETTED; b->face = b->seat == 0 ? 1 : -1; }
}

static void bun_start(const tank_t *t, int i) {
    bun_t *b = &B[i];
    memset(b, 0, sizeof *b);
    b->init = true; b->uid = t->fish[i].uid;
    b->face = rnd() < 0.5f ? -1 : 1;
    const fish_t *f = &t->fish[i];
    b->loc = LOC_FLOOR; b->x = ux(rndr(0.30f, 0.80f)); b->y = floor_at(b->x);
    b->goal = (int)f->goal.id;
    b->dwell = rndr(0.5f, 3); b->anim = rndr(0, 10); b->pace = 1;
    g_drop_in[i] = rndr(40, 100);
}

/* the courting pair's places: side by side by the nest (the tell, and the spawning). False: bunny i goes its own way */
static bool pair_place(const tank_t *t, int i, float *x, int8_t *face) {
    const int a = t->court_a, c = t->court_b;
    if ((i != a && i != c) || a < 0 || c < 0 || !tank_swims(t, a) || !tank_swims(t, c)) return false;
    if (t->fish[i].hunger >= 8.0f) return false;
    if (t->spawning || (t->courting && t->court_active > 0 && !t->night)) {
        *x = nest_x() + (i == a ? -20.0f : 20.0f) * L.k; *face = i == a ? 1 : -1;
        return true;
    }
    return false;
}
void cage_nest_site(float *cx, float *cy, float *r) { layout(); *cx = nest_x(); *cy = L.floor_y - 6 * L.k; *r = 40 * L.k; }

/* the next hop of a walk: toward its next point - a hop's length along the floor (or the roof), or one jump up or down */
static void hop_next(bun_t *b, const fish_t *f) {
    const pt_t *p = &b->p[b->pi];
    const float s = bun_scale(f), k = L.k;
    const float dx = p->x - b->x, dy = p->y - b->y;
    if (fabsf(dx) < 0.5f && fabsf(dy) < 0.5f) {                           /* there: the point's doings */
        if (p->fl & PF_OUT) b->hidden = false;
        if (p->fl & PF_ROOF) b->roof = true; else if (!(p->fl & PF_IN)) b->roof = false;
        b->pi++;
        return;
    }
    const float hop = 8 * s * b->pace;
    b->inhop = true; b->hu = 0; b->hx0 = b->x; b->hy0 = b->y;
    if (fabsf(dx) > 0.5f) b->face = dx > 0 ? 1 : -1;
    if ((p->fl & PF_JUMP) || fabsf(dy) > 4 * k) {                          /* a jump: up onto the roof, or down off it */
        b->hx1 = p->x; b->hy1 = p->y; b->hdur = 0.48f; b->hh = 10 * k + fmaxf(0, b->y - p->y) * 0.35f;
    } else {
        const float l = fminf(fabsf(dx), hop);
        b->hx1 = fabsf(dx) <= hop + 0.5f ? p->x : b->x + (dx > 0 ? l : -l);
        b->hy1 = fabsf(dx) <= hop + 0.5f ? p->y : (b->roof ? roof_y() : floor_at(b->hx1));
        b->hdur = (0.20f + 0.10f * l / fmaxf(hop, 1)) / sqrtf(b->pace);
        b->hh = (2.5f + 3.5f * l / fmaxf(hop, 1)) * s * 0.55f * (b->pace > 1.5f ? 0.8f : 1.0f);
    }
    if (p->fl & PF_IN) b->hidden = true;                                    /* (in through the door: behind its front from here) */
}

void cage_tick(tank_t *t, float dt) {
    if (!g_on) return;
    layout();
    g_clock += dt;
    ball_tick(dt);
    memset(t->algae, 0, sizeof t->algae);              /* (the cage has no glass to film: its mess is the droppings) */
    {   const float want = t->night ? 1.0f : 0.0f, step = dt / COVER_S;
        g_cover = g_cover < want ? fminf(want, g_cover + step) : fmaxf(want, g_cover - step); }
    C.water -= dt / (3 * 24 * 3600.0f); if (C.water < 0) C.water = 0;   /* a full bottle runs dry in three days untouched */
    {   int loose = 0; for (int q = 0; q < C.n; q++) loose += !(C.kind[q] & DROP_LITTER);
        const int mess = C.n - 24 + 2 * loose;                           /* a messy cage (the floor's count twice): the bunnies a touch uneasy */
        if (mess > 0) for (int i = 0; i < N_FISH_SLOTS; i++) if (tank_swims(t, i)) t->fish[i].stress = fminf(10, t->fish[i].stress + 0.002f * dt * mess / 30.0f); }
    for (int q = 0; q < MAX_FOOD; q++) {                                /* a pellet dropped in through the top lands in the bedding */
        food_t *p = &t->food[q];
        if (!p->alive) continue;
        p->x = clampf(p->x, L.x0 + 8 * L.k, L.x1 - 8 * L.k);
        if (p->y < L.top + 2 * L.k) p->y = L.top + 2 * L.k;
        if (p->y > floor_at(p->x) - 1.5f * L.k) p->y = floor_at(p->x) - 1.5f * L.k;
    }
    if (t->spawning) { g_since_spawn = 0; g_eggs = t->spawn_danced >= 7 ? 2 : t->spawn_danced >= 2.5f ? 1 : 0; }
    else { g_since_spawn += dt; if (g_since_spawn > 4) g_eggs = 0; }
    {   const bool was = g_hand;                                         /* THE HAND */
        g_hand = t->hold_time >= HAND_AFTER_S && !t->night && !t->startled && hand_ok(t->hold_x, t->hold_y);
        if (g_hand && !was) { g_hand_x = t->hold_x; g_hand_y = t->hold_y; }
        if (g_hand && fabsf(t->hold_x - g_hand_x) + fabsf(t->hold_y - g_hand_y) > 6 * L.k) g_hand = false;
        int seated = 0; bool taken[HAND_SEATS] = { false, false };
        for (int i = 0; i < N_FISH_SLOTS; i++) if (B[i].init && tank_swims(t, i) && (B[i].loc == LOC_HAND || (B[i].walking && B[i].to_loc == LOC_HAND))) {
            if (!g_hand) { if (!B[i].walking) { B[i].loc = LOC_FLOOR; choose(t, i); } }   /* lifted: off they hop */
            else { seated++; if (B[i].seat >= 0 && B[i].seat < HAND_SEATS) taken[B[i].seat] = true; }
        }
        while (g_hand && seated < HAND_SEATS) {                           /* the most trusting comes first */
            int best = -1;
            for (int i = 0; i < N_FISH_SLOTS; i++) {
                if (!tank_swims(t, i) || !B[i].init || B[i].walking || B[i].loc == LOC_HAND || B[i].nest_s > 0) continue;
                const fish_t *f = &t->fish[i];
                if (f->trust < HAND_TRUST || f->hunger >= HAND_HUNGER || f->stage < STAGE_JUV) continue;
                if (t->spawning && (i == t->court_a || i == t->court_b)) continue;
                if (best < 0 || f->trust > t->fish[best].trust) best = i;
            }
            if (best < 0) break;
            bun_t *b = &B[best];
            b->seat = taken[0] ? 1 : 0; taken[b->seat] = true;
            walk_to(b, &t->fish[best], LOC_HAND, g_hand_x);
            b->goal = (int)t->fish[best].goal.id; b->act = ACT_PETTED; b->face_at = 0; b->pace = 1.2f;
            hear(SND_PATTER, 270);
            seated++;
        }
    }
    for (int i = 0; i < N_FISH_SLOTS; i++) {
        bun_t *b = &B[i];
        if (!tank_swims(t, i)) { b->init = false; continue; }
        fish_t *f = &t->fish[i];
        if (!b->init || b->uid != f->uid) {
            bun_start(t, i);
            float nest = 0;
            if (g_since_spawn < 3 && f->stage == STAGE_FRY) { nest = NEST_S; g_eggs = 0; g_since_spawn = 1e9f; }   /* born of the spawning: a kit */
            for (int q = 0; q < N_FISH_SLOTS; q++)                        /* (kits as loaded: where they had got to) */
                if (g_kits_kept[q].uid && g_kits_kept[q].uid == f->uid) { nest = g_kits_kept[q].nest_s; g_kits_kept[q].uid = 0; }
            if (nest > 0) {                                               /* in the nest, side by side */
                int sib = 0;
                for (int j = 0; j < N_FISH_SLOTS; j++) if (j != i && B[j].init && B[j].nest_s > 0) sib++;
                b->x = nest_x() + ((sib % 3) - 1) * 7 * L.k; b->y = floor_at(b->x) - 2 * L.k; b->nest_s = nest; b->face = sib & 1 ? -1 : 1;
            }
        }
        b->anim += dt;
        if (b->walking) {                                                 /* hopping: along its points */
            if (b->inhop) {
                b->hu += dt / b->hdur * (t->night ? 0.7f : 1.0f);
                const float u = fminf(1, b->hu);
                b->x = b->hx0 + (b->hx1 - b->hx0) * u; b->y = b->hy0 + (b->hy1 - b->hy0) * u;
                b->lift = b->hh * 4 * u * (1 - u);
                b->ang = (0.5f - u) * 0.35f * (b->pace > 1.5f ? 1.3f : 1.0f);
                if (b->hu >= 1) {
                    b->inhop = false; b->lift = 0; b->ang = 0;
                    b->pause = rndr(0.04f, 0.16f) / b->pace;
                    if ((b->snd -= 1) <= 0) { b->snd = rndr(6, 14); if (rnd() < 0.3f) hear(SND_PATTER, 230 + (int)(rnd() * 40)); }
                }
            } else if (b->pause > 0) b->pause -= dt;
            else if (b->pi >= b->np) arrive(t, i);
            else hop_next(b, f);
            if (b->walking && b->to_loc == LOC_HAND && b->pi >= b->np - 1 && !b->inhop) b->face = b->seat == 0 ? 1 : -1;
        } else {                                                          /* at its place */
            const bool changed = (int)f->goal.id != b->goal;
            b->dwell -= dt;
            if (changed) { b->goal = (int)f->goal.id; b->dwell = fminf(b->dwell, rndr(0.2f, 1.2f)); }
            b->y = b->loc == LOC_ROOF ? roof_y() : floor_at(b->x) - (b->nest_s > 0 ? 2 * L.k : 0);
            b->lift = 0; b->ang = 0;
            if (b->nest_s > 0) b->nest_s -= dt;
            if (b->act == ACT_BINKY && !t->night && b->nest_s <= 0) {    /* BINKIES: up, a twist, down */
                b->binky -= dt;
                if (b->binky <= 0 && b->binky > -0.55f) { const float u = -b->binky / 0.55f; b->lift = 24 * L.k * 4 * u * (1 - u); b->ang = sinf(u * (float)M_PI * 2) * 0.6f * b->face; }
                else if (b->binky <= -0.55f) { b->binky = rndr(0.6f, 1.4f); if (rnd() < 0.5f) b->face = -b->face; }
            }
            float px; int8_t pf;
            const bool paired = pair_place(t, i, &px, &pf);
            if (paired) {                                                 /* the pair: by the nest together */
                if (b->loc != LOC_FLOOR || fabsf(b->x - px) > 4 * L.k) { walk_to(b, f, LOC_FLOOR, px); b->act = ACT_TEND; b->face_at = pf; b->pace = 1; }
                else { b->face = pf; b->act = ACT_TEND; b->dwell = fmaxf(b->dwell, 1); }
            } else if (b->nest_s > 0) {                                   /* a kit, in the nest: fed there */
                b->dwell = fmaxf(b->dwell, 1); b->act = ACT_SLEEP;
                f->hunger = fminf(f->hunger, 3.0f);
            } else if (b->dwell <= 0) {
                const bool stay = (b->loc == LOC_HAND && g_hand) || (!changed && (b->goal == GOAL_REST || b->goal == GOAL_INSPECT_REEF ||
                                  (b->goal == GOAL_SEEK_FOOD && (b->act == ACT_HAY || b->act == ACT_EAT) && f->hunger > 1.5f && (b->act != ACT_HAY || C.hay > 0))));
                if (stay) b->dwell = dwell_for(b->goal, b->act);
                else choose(t, i);
            }
            if ((b->act == ACT_HAY || b->act == ACT_EAT) && !b->walking) {  /* a bite: food at its mouth, which tank.c eats as a meal */
                const bool at_rack = b->act == ACT_HAY && fabsf(b->x - hay_x()) < 30 * L.k;
                const bool at_veg = b->act == ACT_EAT && has(t, IT_VEG) && fabsf(b->x - ux(U_VEG)) < 30 * L.k && C.veg > 0;
                if (f->hunger > 1.5f && (at_rack ? C.hay > 0 : at_veg)) {
                    static float bite_t[N_FISH_SLOTS]; bite_t[i] += dt;
                    if (bite_t[i] > 1.4f) {
                        bite_t[i] = 0;
                        if (at_veg) { C.veg--; f->hunger = fmaxf(0, f->hunger - 1.2f); }
                        else for (int q = 0; q < MAX_FOOD; q++) {
                            food_t *p = &t->food[q];
                            if (p->alive) continue;
                            memset(p, 0, sizeof *p);
                            p->alive = true; p->x = b->x + b->face * 8 * bun_scale(f); p->y = b->y - 9 * bun_scale(f);
                            if (C.from_you > 0) { C.from_you--; p->from_player = true; }
                            C.hay -= HAY_PER_BITE; if (C.hay < 0) C.hay = 0;
                            break;
                        }
                    }
                }
            }
            if (b->act == ACT_DRINK || b->act == ACT_LAP) {
                const bool bowl = b->act == ACT_LAP && has(t, IT_BOWL);
                if (bowl) f->stress = fmaxf(0, f->stress - 0.15f * dt);
                else if (C.water > 0) { C.water -= WATER_PER_S * dt; if (C.water < 0) C.water = 0; }
                else f->stress = fminf(10, f->stress + 0.05f * dt);
            }
            if (b->act == ACT_CHEW && has(t, IT_STICKS)) f->stress = fmaxf(0, f->stress - 0.15f * dt);
            if (b->act == ACT_DIG && !t->night && (b->snd -= dt) <= 0) { b->snd = rndr(4, 8); hear(SND_SCRATCH, 250 + (int)(rnd() * 40)); }
            if (b->act == ACT_NIBBLE && !t->night) {                    /* at a tuft: it nibbles */
                for (int m = 0; m < GRASS_N && m < tank_veg_beds(t); m++)
                    if (fabsf(b->x - grass_x(m)) < 14 * L.k && t->veg_growth[m] > VEG_NUB + 0.01f) {
                        tank_veg_set(t, m, fmaxf(VEG_NUB, t->veg_growth[m] - GRASS_PECK_S * dt));
                        f->hunger = fmaxf(0, f->hunger - GRASS_FEED_S * dt);
                    }
            }
        }
        if (!t->night && b->nest_s <= 0 && (g_drop_in[i] -= dt) <= 0) {   /* now and then, droppings: mostly in the litter box */
            g_drop_in[i] = rndr(60, 140);
            drop_at(b->x + rndr(-10, 10) * L.k, rnd() < 0.72f);
        }
        const float s = bun_scale(f);
        f->x = b->x; f->y = b->y - b->lift - 6 * s; f->facing = b->face;   /* the fish is where the bunny is (its body's middle) */
    }
}

static bool in_box(float x, float y, float x0, float y0, float x1, float y1) { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
static void blanket_box(float *x0, float *y0, float *x1, float *y1) {   /* the folded blanket by day, over the roof's wire */
    *x0 = ux(U_BLANKET) - 26 * L.k; *x1 = ux(U_BLANKET) + 26 * L.k; *y0 = 0; *y1 = L.top + 7 * L.k;
}
static void flip_light(tank_t *t) {
    const bool dark = tank_light_off_kept(t);
    if (t->light_override) t->light_on = dark;
    else if (!t->light_auto) { t->light_manual_off = !dark; if (!dark) t->light_tip_seen = true; }
    else if (dark) t->idle_s = 0;
    else { t->idle_s = (float)t->light_idle_s + 1; t->still_hush = STILL_HUSH_S; }
}
static void hay_box(float *x0, float *y0, float *x1, float *y1)    { const float x = hay_x(); *x0 = x - 26 * L.k; *x1 = x + 26 * L.k; *y1 = L.floor_y - 22 * L.k; *y0 = *y1 - 46 * L.k; }
static void bottle_box(float *x0, float *y0, float *x1, float *y1) { const float x = bottle_x(); *x0 = x - 10 * L.k; *x1 = x + 10 * L.k; *y1 = spout_y(); *y0 = *y1 - 70 * L.k; }
static void veg_box(float *x0, float *y0, float *x1, float *y1)    { const float x = ux(U_VEG); *x0 = x - 15 * L.k; *x1 = x + 15 * L.k; *y1 = L.floor_y + 1 * L.k; *y0 = *y1 - 12 * L.k; }
bool cage_tap(tank_t *t, float x, float y) {
    if (!g_on) return false;
    layout();
    const float k = L.k;
    if (tank_light_off_kept(t)) {                                              /* covered: lift it */
        if (g_cover > 0.5f) { flip_light(t); tank_handled(t); return true; }
    } else if (g_cover < 0.05f) {
        float x0, y0, x1, y1; blanket_box(&x0, &y0, &x1, &y1);
        if (in_box(x, y, x0 - 6 * k, y0, x1 + 6 * k, y1 + 8 * k)) { flip_light(t); tank_handled(t); return true; }
    }
    float x0, y0, x1, y1;
    hay_box(&x0, &y0, &x1, &y1);
    if (in_box(x, y, x0 - 6 * k, y0 - 6 * k, x1 + 6 * k, y1 + 6 * k)) {        /* the hay rack: filled */
        C.hay = 1; C.from_you = FROM_YOU_BITES;
        t->feed_open = true;
        tank_handled(t); tank_emit(TEV_FEED, -1);
        return true;
    }
    bottle_box(&x0, &y0, &x1, &y1);
    if (in_box(x, y, x0 - 6 * k, y0 - 6 * k, x1 + 6 * k, y1 + 6 * k)) {        /* the water bottle: refilled */
        C.water = 1;
        tank_handled(t); tank_emit(TEV_FEED, -1); hear(SND_SPLASH, 300);
        return true;
    }
    if (has(t, IT_VEG)) {                                                         /* the veg bowl: filled */
        veg_box(&x0, &y0, &x1, &y1);
        if (in_box(x, y, x0 - 4 * k, y0 - 10 * k, x1 + 4 * k, y1 + 6 * k)) { C.veg = VEG_BOWL; tank_handled(t); hear(SND_PATTER, 300); return true; }
    }
    return false;
}
/* THE SCISSORS: a mostly sideways stroke across a tuft cuts it at the height it crosses (never under VEG_NUB) */
void cage_cut(tank_t *t, float x, float y) {
    static bool cut_this_stroke;
    if (!g_on) return;
    layout();
    if (!t->drag_has_prev) { cut_this_stroke = false; return; }
    if (t->tool != TOOL_SCISSORS) return;
    const float px = t->drag_px, py = t->drag_py;
    if (fabsf(x - px) < fabsf(y - py) || fabsf(x - px) < 0.5f) return;
    int cuts = 0;
    for (int m = 0; m < GRASS_N && m < tank_veg_beds(t); m++) {
        const float mx = grass_x(m), base = grass_base(), len = grass_len(t, m);
        if (fminf(px, x) > mx + 8 * L.k || fmaxf(px, x) < mx - 8 * L.k) continue;
        const float u = (mx - px) / (x - px), yc = py + (y - py) * (u < 0 ? 0 : u > 1 ? 1 : u);
        if (yc < base - len || yc > base) continue;
        const float g = fmaxf(VEG_NUB, ((base - yc) / TANK_H - GRASS_LEN0) / GRASS_LEN1);
        if (g < t->veg_growth[m] - 0.01f) { tank_veg_set(t, m, g); cuts++; }
    }
    if (cuts) { tank_handled(t); tank_emit(TEV_SNIP, -1); if (!cut_this_stroke) { cut_this_stroke = true; t->trims++; } }
}
/* a stroke along the floor (or through the litter box) sweeps the droppings up */
void cage_wipe(tank_t *t, float x, float y) {
    if (!g_on) return;
    layout();
    if (x < L.x0 || x > L.x1 || fabsf(y - L.floor_y) > 30 * L.k) return;
    if (!t->drag_has_prev || fabsf(x - t->drag_px) + fabsf(y - t->drag_py) < 1) return;
    int gone = 0;
    for (int i = 0; i < C.n; ) {
        if (fabsf(C.dx[i] - x) < 18 * L.k) { C.dx[i] = C.dx[C.n - 1]; C.kind[i] = C.kind[C.n - 1]; C.n--; gone++; }
        else i++;
    }
    if (gone) tank_handled(t);
}

/* ---- THE WORDS -------------------------------------------------------------------------------------------------- */
static const struct { const char *tank, *cage; } WORDS[] = {
    { "FISH", "BUNNY" }, { "FISHES", "BUNNIES" }, { "FRY", "KIT" }, { "TANK", "CAGE" }, { "TANKS", "CAGES" },
    { "SWIM", "HOP" }, { "SWIMS", "HOPS" }, { "SWIMMING", "HOPPING" }, { "SWAM", "HOPPED" }, { "SWIMMER", "HOPPER" },
    { "AQUARIUM", "HUTCH" }, { "FIN", "EAR" }, { "FINS", "EARS" },
    { "BUBBLES", "DRINK" },                    /* (the bubbles' badge: FIRST DRINK, at the water bottle) */
    /* what pocket-cage itself says, where its words reach the bunnies (the cage's lines in render.c, setup.c, the menus) */
    { "BIRD", "BUNNY" }, { "BIRDS", "BUNNIES" }, { "CHICK", "KIT" }, { "CHICKS", "KITS" },
    { "FEATHER", "CARROT" }, { "FEATHERS", "CARROTS" }, { "MILLET", "GRASS" }, { "FLY", "HOP" }, { "FLIES", "HOPS" },
    /* ... and pocket-ant-farm's, should a line of the farm's reach it */
    { "ANT", "BUNNY" }, { "ANTS", "BUNNIES" }, { "FARM", "CAGE" }, { "FARMS", "CAGES" },
};
/* THE PHRASES: what the words alone can't say - the sand dollars, the sea floor, the tank's pieces - before the word
 * pass, the longest that fits at each word, whole words only */
static const struct { const char *tank, *cage; } PHRASES[] = {
    /* the money */
    { "SAND DOLLARS", "CARROTS" }, { "SAND DOLLAR", "CARROT" }, { "SUGAR CUBES", "CARROTS" }, { "SUGAR CUBE", "CARROT" },
    /* the bedding, the hay, the top */
    { "WILL BE BORN IN THE GRASS", "WILL BE BORN IN THE NEST" }, { "DOWN IN THE GRASS.", "IN THE NEST." },
    { "IN AT THE SURFACE.", "IN THROUGH THE TOP." }, { "TAP THE SURFACE TO FEED", "TAP THE HAY RACK TO FEED" },
    { "TAP THE WATER AT THE TOP", "TAP THE HAY RACK TO FILL" }, { "OF THE TANK TO DROP FOOD.", "IT WITH FRESH HAY." },
    { "WIPE THE GLASS WITH THE", "STROKE A FINGER ALONG" }, { "SPONGE UNDER A FISH'S CARD.", "THE FLOOR TO SWEEP IT." },
    { "UNLOCKABLE CRITTERS CAN", "A CLEAN CAGE KEEPS" }, { "HELP KEEP IT CLEAN.", "YOUR BUNNIES HAPPY." },
    { "SEAGRASS", "GRASS" }, { "SWORD PLANT", "DANDELIONS" }, { "THE PLANTS", "THE GRASS" },
    { "IN THE SAND", "IN THE BEDDING" }, { "ON THE SAND", "ON THE BEDDING" }, { "AT THE SAND", "AT THE BEDDING" },
    { "THE SAND", "THE BEDDING" }, { "THE SEABED", "THE FLOOR" }, { "THE SURFACE", "THE TOP" },
    { "ALGAE COVERAGE", "DROPPINGS" }, { "ALGAE GRAZED SO FAR", "GRASS NIBBLED SO FAR" }, { "TOO MUCH ALGAE TO EAT", "TOO MESSY TO KEEP UP" },
    { "ALGAE", "MESS" },
    /* the tank's pieces as the cage's (BUN_ITEM) and the bunnies' doings by them */
    { "NAPS IN THE CASTLE OR CAVE", "NAPS IN ITS HOUSE" }, { "ROOSTING IN THE CASTLE", "RESTING IN THE TUNNEL" },
    { "ROOSTING IN THE CAVE", "RESTING IN ITS HOUSE" }, { "HIDING IN THE CASTLE", "HIDING IN THE TUNNEL" },
    { "IN THE CASTLE", "IN THE TUNNEL" }, { "THE CASTLE", "THE TUNNEL" }, { "CASTLE", "TUNNEL" },
    { "THE CAVE", "THE HOUSE" }, { "CLIMBING THE VOLCANO", "CHASING THE BALL" }, { "THE VOLCANO", "THE BALL" },
    { "VOLCANO", "BALL" }, { "UNDER THE CORAL", "ON THE RUG" }, { "THE CORAL", "THE RUG" },
    { "THE REEF CLUSTER", "THE WATER BOWL" }, { "REEF CLUSTER", "WATER BOWL" }, { "OR THE FISH WILL SWIM HOME", "OR THE BUNNIES WILL HOP HOME" },
    { "THE REEF", "THE TOYS" }, { "SEAHORSE", "BRUSH" }, { "SNAIL", "CHEW STICKS" },
    { "ADRIFT", "WANDERING" }, { "TAP A SHELL", "TAP A CARROT" }, { "THE SCHOOL IS FULL", "THE CAGE IS FULL" }, { "SCHOOL", "WARREN" },
    /* the tank's backgrounds by name, should one be said: the cage's beddings in their place (BED, above) */
    { "OPEN WATER", "HAY" }, { "ATLANTIS", "SHAVINGS" }, { "KELP FOREST", "PAPER" }, { "TWILIGHT DEEP", "STRAW" }, { "LAGOON", "BLUE FLEECE" },
    { "ROCK RIDGES", "PINK FLEECE" }, { "REEF WALLS", "MEADOW" }, { "GROTTO", "WOODCHIP" }, { "SUNKEN SHIP", "SNOW" }, { "MANGROVES", "SUNNY" },
    { "REEF", "TOYS" },
    /* the tank's web site: the cage has none of its own yet */
    { "GET HELP AT", "GET HELP ON" }, { "POCKETANK.COM/HELP", "THE BUNNY CAGE'S GITHUB" }, { "FROM POCKETANK.COM/INSTALL", "WITH ITS INSTALLER" },
    { "REINSTALL AT POCKETANK.COM", "REINSTALL POCKET BUNNY CAGE" }, { "POCKET TANK", "POCKET BUNNY CAGE" },
    { "POCKET ANT FARM", "POCKET BUNNY CAGE" }, { "AN ANT FARM", "A BUNNY CAGE" }, { "ANT FARM", "BUNNY CAGE" }, { "AN ANT", "A BUNNY" }, { "POCKET CAGE", "POCKET BUNNY CAGE" },
    { "NEW FRY", "NEW KIT" }, { "START OVER WITH TWO FRY", "START OVER WITH ONE KIT" },
    /* side by side */
    { "THE TANKS DRIFTED", "THE CAGES MOVED APART" }, { "FAR WATERS", "FAR AWAY" },
    /* the new traits (tank.c's mutations), said of a bunny */
    { "BANNER FIN", "LONG EARS" }, { "FEELERS", "LONG WHISKERS" }, { "BELLY LIGHTS", "SHINY COAT" },
    { "BUMPY CAP", "TUFTED HEAD" }, { "BIG LIPS", "BIG CHEEKS" }, { "GILL PLUMES", "FLUFFY FEET" }, { "FINLETS", "FLUFFY TAIL" },
    /* the cage's own lines (pocket-cage's render.c, setup.c), said of the bunny cage */
    { "HANG THE SWING", "PLACE THE HOUSE" }, { "TAP THE CUP AND THE DISH", "TAP THE HAY AND THE BOTTLE" },
    { "SCISSORS TRIM THE MILLET", "SCISSORS TRIM THE GRASS" }, { "TAP THE CLOTH FOR THE NIGHT", "TAP THE BLANKET AT NIGHT" },
    { "MAPLE ROOST", "MAPLE WARREN" }, { "THE NEST BOX", "THE NEST" }, { "NEST BOX", "NEST" }, { "THE SEED CUP", "THE HAY RACK" },
    { "SEED CUP", "HAY RACK" }, { "WATER DISH", "WATER BOTTLE" },
};
static bool is_letter(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
static bool phrase_pass(const char *s, char *o, size_t cap) {
    size_t n = 0; bool changed = false;
    for (const char *p = s; *p; ) {
        size_t best = 0; const char *to = NULL;
        if (is_letter(*p) && (p == s || !is_letter(p[-1])))
            for (unsigned k = 0; k < sizeof PHRASES / sizeof *PHRASES; k++) {
                const char *f = PHRASES[k].tank; size_t l = strlen(f), i = 0;
                if (l <= best) continue;
                while (i < l && p[i] && (is_letter(f[i]) ? (p[i] & ~0x20) == f[i] : p[i] == f[i])) i++;
                if (i == l && !(is_letter(f[l - 1]) && is_letter(p[l]))) { best = l; to = PHRASES[k].cage; }
            }
        if (!to) { if (n + 1 >= cap) return false; o[n++] = *p++; continue; }
        const bool lower = p[0] >= 'a', title = !lower && best > 1 && p[1] >= 'a';
        const size_t tl = strlen(to);
        if (n + tl >= cap) return false;
        for (size_t i = 0; i < tl; i++) o[n + i] = (char)((lower || (title && i && to[i - 1] != ' ')) && is_letter(to[i]) ? to[i] | 0x20 : to[i]);
        n += tl; p += best; changed = true;
    }
    o[n] = 0;
    return changed;
}
static bool word_is(const char *a, const char *b, size_t len) {
    if (strlen(b) != len) return false;
    for (size_t i = 0; i < len; i++) if ((a[i] & ~0x20) != b[i]) return false;
    return true;
}
/* is the FISH (or FRY) at [w, e) many? After ALL, TWO ... or a number (a %d too), or before ARE, WERE, GROW */
static bool many_fish(const char *s, const char *w, const char *e) {
    const char *q = w; while (q > s && q[-1] == ' ') q--;
    if (q > s && ((q[-1] >= '0' && q[-1] <= '9') || (q[-1] == 'd' && q - 1 > s && q[-2] == '%'))) return true;
    const char *b = q; while (b > s && is_letter(b[-1])) b--;
    static const char *const BEFORE[] = { "ALL", "TWO", "THREE", "FOUR", "FIVE", "SIX", "MANY", "MORE", "OTHER", "BOTH", "SOME", "FEW" };
    for (unsigned i = 0; i < sizeof BEFORE / sizeof *BEFORE; i++) if (word_is(b, BEFORE[i], (size_t)(q - b))) return true;
    while (*e == ' ') e++;
    size_t l = 0; while (is_letter(e[l])) l++;
    return word_is(e, "ARE", l) || word_is(e, "WERE", l) || word_is(e, "GROW", l);
}
/* a family and a kind side by side ("LOP BIG", "FLUFFY  MARKED  BARS") say the breed ("FRENCH LOP") */
static bool species_pass(const char *s, char *o, size_t cap) {
    size_t n = 0; bool changed = false;
    for (const char *p = s; *p; ) {
        int sh = -1, fi = -1; size_t used = 0;
        if (p == s || !is_letter(p[-1]))
            for (int a = 0; a < SHAPE_N && sh < 0; a++) {
                const size_t la = strlen(BUN_SHAPE_NAMES[a]);
                if (strncmp(p, BUN_SHAPE_NAMES[a], la) || is_letter(p[la])) continue;
                size_t sp = la; while (p[sp] == ' ' && sp < la + 2) sp++;
                if (sp == la) continue;
                for (int c = 0; c < FINS_N; c++) {
                    const size_t lb = strlen(BUN_FINS_NAMES[c]);
                    if (!strncmp(p + sp, BUN_FINS_NAMES[c], lb) && !is_letter(p[sp + lb])) { sh = a; fi = c; used = sp + lb; break; }
                }
            }
        if (sh >= 0) {
            const char *nm = BREED[sh * FINS_N + fi].name; const size_t l = strlen(nm);
            if (n + l >= cap) return false;
            memcpy(o + n, nm, l); n += l; p += used; changed = true;
        } else { if (n + 1 >= cap) return false; o[n++] = *p++; }
    }
    o[n] = 0;
    return changed;
}
const char *cage_words(const char *s) {
    if (!g_on || !s) return s;
    static char ring[8][256]; static unsigned turn;
    static char pre[8][256], ph[8][256];
    const unsigned slot = turn & 7;
    if (phrase_pass(s, ph[slot], sizeof ph[slot])) s = ph[slot];
    if (species_pass(s, pre[slot], sizeof pre[slot])) s = pre[slot];
    char *o = ring[turn++ & 7]; size_t n = 0;
    for (const char *p = s; *p; ) {
        if (!is_letter(*p) || (p > s && is_letter(p[-1]))) { if (n + 1 >= sizeof ring[0]) return s; o[n++] = *p++; continue; }
        size_t len = 0; while (is_letter(p[len])) len++;
        const char *to = NULL; unsigned which = 0;
        for (unsigned w = 0; w < sizeof WORDS / sizeof *WORDS && !to; w++) {
            if (strlen(WORDS[w].tank) != len) continue;
            size_t i = 0; while (i < len && (p[i] & ~0x20) == WORDS[w].tank[i]) i++;
            if (i == len) { to = WORDS[w].cage; which = w; }
        }
        if (!to) { if (n + len >= sizeof ring[0]) return s; memcpy(o + n, p, len); n += len; p += len; continue; }
        if (which == 0 && many_fish(s, p, p + len)) to = "BUNNIES";         /* FISH is one or many; a bunny is not */
        if (which == 2 && many_fish(s, p, p + len)) to = "KITS";            /* nor is a kit (TWO FRY) */
        const bool lower = p[0] >= 'a', title = lower ? false : len > 1 && p[1] >= 'a';
        const size_t tl = strlen(to);
        if (strchr("AEIOU", to[0]) && n >= 2 && o[n - 1] == ' ' && (o[n - 2] | 0x20) == 'a' && (n == 2 || !is_letter(o[n - 3]))) {
            if (n + 1 + tl >= sizeof ring[0]) return s;                   /* A FIN, AN EAR: the article before the cage's word */
            o[n - 1] = o[n - 2] == 'a' ? 'n' : 'N'; o[n++] = ' ';
        }
        if (n + tl >= sizeof ring[0]) return s;
        for (size_t i = 0; i < tl; i++) o[n + i] = (char)(lower || (title && i && to[i - 1] != ' ') ? (is_letter(to[i]) ? to[i] | 0x20 : to[i]) : to[i]);
        n += tl; p += len;
    }
    o[n] = 0;
    return o;
}

int cage_autokeep(tank_t *t) {
    if (!g_on) return 0;
    int did = 0;
    if (!t->autofeed_off && C.hay < AK_CAGE_LOW) { C.hay = 1; did |= 1; }
    if (C.water < AK_CAGE_LOW) { C.water = 1; did |= 2; }
    if (C.n >= AK_CAGE_DIRTY) { C.n = 0; did |= 4; }
    if (has(t, IT_VEG) && C.veg == 0) { C.veg = VEG_BOWL; did |= 8; }   /* (the veg bowl, empty) */
    return did;
}
bool cage_bird_bathing(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init && !B[i].walking && (B[i].act == ACT_DRINK || B[i].act == ACT_LAP); }
bool cage_ball_rolling(void) { return fabsf(g_ball_v) > 4 * L.k; }
bool cage_bird_on_finger(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init && !B[i].walking && B[i].loc == LOC_HAND; }
bool cage_bird_in_nest(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init && !B[i].walking && B[i].loc == LOC_FLOOR && fabsf(B[i].x - nest_x()) < 34 * L.k; }
int  cage_nest_eggs(void) { return (int)g_eggs; }
float cage_cover(void) { return g_cover; }
void cage_cover_toggle(tank_t *t) { flip_light(t); tank_handled(t); }
void cage_cover_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; blanket_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
float cage_seed_level(void) { return C.hay; }
float cage_water_level(void) { return C.water; }
int   cage_droppings(void) { return C.n; }
void  cage_seed_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; hay_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
void  ants_seeds_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; veg_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
void  cage_water_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; bottle_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
void  cage_set_swing_x(float x) {
    layout();
    g_house_u = clampf(((x - L.x0) / (L.x1 - L.x0) - HS_LO) / (HS_HI - HS_LO), 0, 1);
    for (int i = 0; i < N_FISH_SLOTS; i++) if (B[i].init && (B[i].loc == LOC_HOUSE || B[i].loc == LOC_ROOF)) B[i].init = false;   /* (the house moved: who was in it or on it starts again) */
}
void  cage_swing_box(float *x0, float *y0, float *x1, float *y1) { layout(); *x0 = house_x0(); *x1 = house_x1(); *y0 = roof_y() - 6 * L.k; *y1 = L.floor_y; }
/* (tests) the bunny's own: where it is */
int   bunny_loc(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init ? B[i].loc : -1; }
int   bunny_act(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init && !B[i].walking ? B[i].act : -1; }
bool  bunny_hidden(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init && B[i].hidden; }
float bunny_lift(int i) { return i >= 0 && i < N_FISH_SLOTS && B[i].init ? B[i].lift : 0; }
void  bunny_house(float *x0, float *x1, float *roof) { layout(); *x0 = house_x0(); *x1 = house_x1(); *roof = roof_y(); }
float bunny_house_u(void) { return g_house_u; }

/* THE CAGE'S SHAPE: wide, always - there is no tall cage, so no twin and no TALL / WIDE question (antfarm.h's calls, for
 * the hooks the farm put into the sim and the setup) */
bool ants_shape_wide(void) { return true; }
void ants_shape_offer(bool on) { (void)on; }
bool ants_shape_offered(void) { return false; }
void ants_shape_pick(bool wide) { (void)wide; }
int  ants_shape_take(void) { return -1; }
void ants_new_farm(void) {
    layout();
    C.hay = 1; C.water = 1; C.n = 0; C.from_you = 0; C.veg = VEG_BOWL;
    g_house_u = 0.35f;
    memset(g_kits_kept, 0, sizeof g_kits_kept);
    g_ball_x = -1; g_eggs = 0;
    for (int i = 0; i < N_FISH_SLOTS; i++) B[i].init = false;
}

/* the chores' state, kept beside the save (the sim: bunny.dat) */
typedef struct {
    uint32_t magic; float hay, water; int32_t n; uint16_t x[DROP_MAX]; uint8_t kind[DROP_MAX]; float house; int32_t veg;
    struct { uint32_t uid; float nest_s; } kits[N_FISH_SLOTS];
} bunny_save_t;
#define BUNNY_MAGIC 0x31434250u   /* "PBC1" */
_Static_assert(sizeof(bunny_save_t) <= 1024, "the cage's state must fit the platforms' 1024-byte buffer (sim/main.c sim_cage_save)");
int  cage_state_size(void) { return (int)sizeof(bunny_save_t); }
void cage_state_get(void *buf) {
    layout();
    bunny_save_t S; memset(&S, 0, sizeof S);
    S.magic = BUNNY_MAGIC; S.hay = C.hay; S.water = C.water; S.n = C.n; S.house = g_house_u; S.veg = C.veg;
    for (int i = 0; i < C.n; i++) { const float u = (C.dx[i] - L.x0) / (L.x1 - L.x0); S.x[i] = (uint16_t)(65535 * clampf(u, 0, 1)); S.kind[i] = C.kind[i]; }
    int nk = 0;
    for (int i = 0; i < N_FISH_SLOTS && nk < N_FISH_SLOTS; i++) if (B[i].init && B[i].nest_s > 0) { S.kits[nk].uid = B[i].uid; S.kits[nk].nest_s = B[i].nest_s; nk++; }
    for (int q = 0; q < N_FISH_SLOTS && nk < N_FISH_SLOTS; q++) if (g_kits_kept[q].uid) { S.kits[nk].uid = g_kits_kept[q].uid; S.kits[nk].nest_s = g_kits_kept[q].nest_s; nk++; }
    memcpy(buf, &S, sizeof S);
}
bool cage_state_set(const void *buf, int n) {
    bunny_save_t S;
    if (n != (int)sizeof S) return false;
    memcpy(&S, buf, sizeof S);
    if (S.magic != BUNNY_MAGIC || S.n < 0 || S.n > DROP_MAX || !(S.hay >= 0 && S.hay <= 1) || !(S.water >= 0 && S.water <= 1) ||
        !(S.house >= 0 && S.house <= 1) || S.veg < 0 || S.veg > VEG_BOWL) return false;
    for (int q = 0; q < N_FISH_SLOTS; q++) if (!(S.kits[q].nest_s >= 0 && S.kits[q].nest_s <= NEST_S)) return false;
    layout();
    C.hay = S.hay; C.water = S.water; C.n = S.n; C.from_you = 0; C.veg = S.veg;
    g_house_u = S.house;
    for (int i = 0; i < C.n; i++) { C.dx[i] = L.x0 + (L.x1 - L.x0) * S.x[i] / 65535.0f; C.kind[i] = (uint8_t)((S.kind[i] & 3) % 3 | (S.kind[i] & DROP_LITTER)); }
    for (int q = 0; q < N_FISH_SLOTS; q++) { g_kits_kept[q].uid = S.kits[q].nest_s > 0 ? S.kits[q].uid : 0; g_kits_kept[q].nest_s = S.kits[q].nest_s; }
    for (int i = 0; i < N_FISH_SLOTS; i++) B[i].init = false;
    return true;
}

/* ---- drawing ------------------------------------------------------------------------------------------------- */

static uint16_t *g_fb; static int g_stride; static float g_dim;
static int g_ox, g_oy, g_w = TANK_W, g_h = TANK_H;

static uint32_t mix(uint32_t a, uint32_t b, float t) {
    t = clampf(t, 0, 1);
    const int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255, br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
    return ((uint32_t)(ar + (br - ar) * t) << 16) | ((uint32_t)(ag + (bg - ag) * t) << 8) | (uint32_t)(ab + (bb - ab) * t);
}
static uint32_t shade(uint32_t c, float f) { return mix(0, c, f > 1 ? 1 : f); }
static uint32_t tint(uint32_t c, float f) { return mix(c, 0xffffff, f); }
static bool g_sil; static uint32_t g_sil_c;     /* SILHOUETTE: every colour drawn as g_sil_c (a bunny's outline) */
static uint16_t pk(uint32_t c) {
    if (g_sil) c = g_sil_c;
    int r = (int)(((c >> 16) & 255) * g_dim), g = (int)(((c >> 8) & 255) * g_dim), b = (int)((c & 255) * g_dim * (g_dim < 1 ? 1.15f : 1));
    if (b > 255) b = 255;
    return FB_SWAP16((uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)));
}
static void hspan(int x0, int x1, int y, uint16_t c) {
    x0 -= g_ox; x1 -= g_ox; y -= g_oy;
    if (y < 0 || y >= g_h) return;
    if (x0 < 0) x0 = 0;
    if (x1 > g_w - 1) x1 = g_w - 1;
    uint16_t *row = g_fb + (size_t)y * g_stride;
    for (int x = x0; x <= x1; x++) row[x] = c;
}
static void rect(float x0, float y0, float x1, float y1, uint32_t c) {
    const uint16_t p = pk(c);
    for (int y = (int)floorf(y0); y < (int)ceilf(y1); y++) hspan((int)floorf(x0), (int)ceilf(x1) - 1, y, p);
}
static void ellipse(float cx, float cy, float rx, float ry, uint32_t c) {
    if (rx <= 0 || ry <= 0) return;
    const uint16_t p = pk(c);
    for (int y = (int)floorf(cy - ry); y <= (int)ceilf(cy + ry); y++) {
        const float v = (y + 0.5f - cy) / ry; if (v * v > 1) continue;
        const float h = rx * sqrtf(1 - v * v);
        hspan((int)lroundf(cx - h), (int)lroundf(cx + h) - 1, y, p);
    }
}
/* an ellipse turned by ang (radians): each row's span solved from the turned equation */
static void rellipse(float cx, float cy, float rx, float ry, float ang, uint32_t c) {
    if (rx <= 0 || ry <= 0) return;
    if (fabsf(ang) < 0.02f) { ellipse(cx, cy, rx, ry, c); return; }
    const uint16_t p = pk(c);
    const float co = cosf(ang), si = sinf(ang), irx = 1 / (rx * rx), iry = 1 / (ry * ry);
    const float Aq = co * co * irx + si * si * iry, ext = fmaxf(rx, ry);
    for (int y = (int)floorf(cy - ext); y <= (int)ceilf(cy + ext); y++) {
        const float dy = y + 0.5f - cy;
        const float Bq = 2 * dy * co * si * (irx - iry), Cq = dy * dy * (si * si * irx + co * co * iry) - 1;
        const float disc = Bq * Bq - 4 * Aq * Cq; if (disc < 0) continue;
        const float r = sqrtf(disc), d0 = (-Bq - r) / (2 * Aq), d1 = (-Bq + r) / (2 * Aq);
        hspan((int)lroundf(cx + d0), (int)lroundf(cx + d1) - 1, y, p);
    }
}
static void tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) {
    const uint16_t p = pk(c);
    const int ya = (int)floorf(fminf(y0, fminf(y1, y2))), yb = (int)ceilf(fmaxf(y0, fmaxf(y1, y2)));
    const float X[3] = { x0, x1, x2 }, Y[3] = { y0, y1, y2 };
    for (int y = ya; y <= yb; y++) {
        const float yc = y + 0.5f; float lo = 1e9f, hi = -1e9f;
        for (int e = 0; e < 3; e++) {
            const float xa = X[e], ya2 = Y[e], xb = X[(e + 1) % 3], yb2 = Y[(e + 1) % 3];
            if ((yc < ya2) == (yc < yb2)) continue;
            const float x = xa + (yc - ya2) / (yb2 - ya2) * (xb - xa);
            if (x < lo) lo = x;
            if (x > hi) hi = x;
        }
        if (lo <= hi) hspan((int)lroundf(lo), (int)lroundf(hi) - 1, y, p);
    }
}
static void line(float x0, float y0, float x1, float y1, float w, uint32_t c) {
    const float dx = x1 - x0, dy = y1 - y0, d = sqrtf(dx * dx + dy * dy);
    if (d < 0.01f) { ellipse(x0, y0, w * 0.5f, w * 0.5f, c); return; }
    const float nx = -dy / d * w * 0.5f, ny = dx / d * w * 0.5f;
    tri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c);
    tri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}
static void cap_line(float x0, float y0, float x1, float y1, float w, uint32_t c) {   /* a line with round ends */
    line(x0, y0, x1, y1, w, c); ellipse(x0, y0, w * 0.5f, w * 0.5f, c); ellipse(x1, y1, w * 0.5f, w * 0.5f, c);
}
static uint32_t hash2(int x, int y) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }

static const uint32_t WIRE = 0xb8bcc4, WIRE_D = 0x8a8e98, WIRE_L = 0xe4e8ee, WOOD = 0xb88a54, WOOD_D = 0x8a5e30, WOOD_L = 0xd8b07c;
static uint32_t g_wall = 0xf2e8d6, g_bed = 0xe0c878, g_bed_d = 0xb89a48;
static uint32_t TRAY = 0x5aa8c8, TRAY_D = 0x3a7e9c, TRAY_L = 0x8acae0;

/* the room behind the wire: its wall, a skirting board; the back of the cage's wire over it */
static void draw_back(const tank_t *t) {
    const float k = L.k;
    const int bg = t->bg_now < BG_N ? t->bg_now : 0;
    g_wall = BED[bg].wall; g_bed = BED[bg].bed; g_bed_d = BED[bg].bed_d;
    for (int y = 0; y < TANK_H; y++) {
        const uint16_t a = pk(mix(tint(g_wall, 0.15f), shade(g_wall, 0.9f), (float)y / TANK_H));
        if (y - g_oy < 0 || y - g_oy >= g_h) continue;
        uint16_t *row = g_fb + (size_t)(y - g_oy) * g_stride;
        for (int x = 0; x < TANK_W; x++) if (x - g_ox >= 0 && x - g_ox < g_w) row[x - g_ox] = a;
    }
    rect(0, L.floor_y - 30 * k, TANK_W, L.floor_y - 22 * k, shade(g_wall, 0.86f));   /* the skirting board, seen through the wire */
    /* the back wire: uprights, and two rails across */
    for (float x = L.x0 + 9 * k; x < L.x1; x += 15 * k) rect(x, L.top, x + 1.2f * k, L.floor_y, mix(g_wall, WIRE_D, 0.45f));
    for (int r = 0; r < 2; r++) { const float y = L.top + (L.floor_y - L.top) * (r ? 0.62f : 0.30f); rect(L.x0, y, L.x1, y + 1.4f * k, mix(g_wall, WIRE_D, 0.5f)); }
}
/* the bedding in the tray, and the tray's front below it */
static void draw_floor(void) {
    const float k = L.k;
    for (int x = 0; x < TANK_W; x++) {
        const float top = floor_at(x + 0.5f);
        for (int y = (int)top; y < (int)L.tray && y < TANK_H; y++) {
            const uint32_t h = hash2(x, y);
            uint32_t c = mix(g_bed, g_bed_d, (y - top) / (L.tray - top) * 0.6f);
            if ((h & 15) == 0) c = shade(c, 0.82f);
            else if ((h & 15) == 1) c = tint(c, 0.25f);
            else if ((h & 63) == 2) c = g_bed_d;
            if (y < top + 1.5f * k) c = tint(c, 0.2f);                          /* the top's light */
            if (y - g_oy >= 0 && y - g_oy < g_h && x - g_ox >= 0 && x - g_ox < g_w) g_fb[(size_t)(y - g_oy) * g_stride + (x - g_ox)] = pk(c);
        }
    }
    /* hay strands and curls on the bedding */
    for (int i = 0; i < (int)(TANK_W / (9 * k)); i++) {
        const uint32_t h = hash2(i, 77);
        const float x = (float)(h % (uint32_t)TANK_W), y = floor_at(x) + (float)((h >> 12) % 5) * k, a = ((h >> 20) % 100) * 0.0314f;
        line(x, y, x + cosf(a) * 6 * k, y + sinf(a) * 1.5f * k, 0.8f * k, (h >> 8) & 1 ? tint(g_bed, 0.3f) : shade(g_bed, 0.75f));
    }
}
static void draw_tray(void) {
    const float k = L.k;
    rect(0, L.tray, TANK_W, TANK_H, TRAY);
    rect(0, L.tray, TANK_W, L.tray + 2.5f * k, TRAY_L);                          /* its rim */
    rect(0, TANK_H - 4 * k, TANK_W, TANK_H, TRAY_D);
    for (float x = 18 * k; x < TANK_W; x += 120 * k) rect(x, L.tray + 8 * k, x + 54 * k, L.tray + 10 * k, mix(TRAY, TRAY_L, 0.5f));   /* its moulding */
}
/* the wire roof along the top, and the wire's sides */
static void draw_roof(void) {
    const float k = L.k;
    rect(0, 0, TANK_W, L.top, WIRE_D);
    for (float x = 2 * k; x < TANK_W; x += 7 * k) rect(x, 0, x + 1.6f * k, L.top, WIRE_L);
    rect(0, L.top - 2 * k, TANK_W, L.top, WIRE);
    rect(0, 0, L.x0, L.tray, WIRE); rect(L.x1, 0, TANK_W, L.tray, WIRE);         /* the corner posts */
    rect(0, 0, L.x0 * 0.4f, L.tray, WIRE_L); rect(TANK_W - L.x0 * 0.4f, 0, TANK_W, L.tray, WIRE_D);
}

/* THE HOUSE: a wooden house with a pitched-flat roof and an arched door; its inside dark behind the door */
static bool in_door(float x, float y) {                                         /* the arch: a round top on straight sides */
    const float hc = house_cx(), hw = door_hw(), base = L.floor_y + 1 * L.k, top = base - door_h();
    if (y > base || fabsf(x - hc) > hw) return false;
    if (y >= top + hw) return true;
    const float dy = top + hw - y; return dy <= hw && fabsf(x - hc) <= sqrtf(hw * hw - dy * dy);
}
static void draw_house_back(void) {
    const float k = L.k, x0 = house_x0(), x1 = house_x1(), y0 = roof_y() + 6 * k;
    rect(x0 + 4 * k, y0, x1 - 4 * k, L.floor_y + 2 * k, 0x3a2a1c);             /* its inside, in the shade */
    rect(x0 + 4 * k, L.floor_y - 3 * k, x1 - 4 * k, L.floor_y + 2 * k, shade(g_bed, 0.45f));
}
static void draw_house_front(void) {
    const float k = L.k, x0 = house_x0(), x1 = house_x1(), y0 = roof_y() + 6 * k, y1 = L.floor_y + 2 * k;
    for (int y = (int)y0; y < (int)y1; y++) {                                  /* the front's boards, round the door */
        const int plank = (int)((y - y0) / (9 * k));
        const uint32_t c = plank & 1 ? WOOD : mix(WOOD, WOOD_L, 0.25f);
        const uint16_t pc = pk(c), pd = pk(WOOD_D);
        const bool seam = fmodf(y - y0, 9 * k) < 0.9f * k;
        int run = -1;
        for (int x = (int)x0; x <= (int)x1; x++) {
            const bool hole = in_door(x + 0.5f, y + 0.5f);
            if (!hole && run < 0) run = x;
            if ((hole || x == (int)x1) && run >= 0) { hspan(run, hole ? x - 1 : x, y, seam ? pd : pc); run = -1; }
        }
    }
    {   const float hc = house_cx(), hw = door_hw(), base = L.floor_y + 1 * L.k, top = base - door_h();   /* the door's frame */
        for (int a = 0; a <= 12; a++) { const float an = (float)M_PI * a / 12; ellipse(hc - cosf(an) * (hw + 1.2f * k), top + hw - sinf(an) * (hw + 1.2f * k), 1.5f * k, 1.5f * k, WOOD_D); }
        rect(hc - hw - 2.7f * k, top + hw, hc - hw, base, WOOD_D); rect(hc + hw, top + hw, hc + hw + 2.7f * k, base, WOOD_D); }
    rect(x0 - 5 * k, roof_y(), x1 + 5 * k, roof_y() + 7 * k, WOOD_D);         /* the roof: a thick board that overhangs */
    rect(x0 - 5 * k, roof_y(), x1 + 5 * k, roof_y() + 2 * k, WOOD_L);
    rect(x0, y0, x0 + 2.5f * k, y1, WOOD_D); rect(x1 - 2.5f * k, y0, x1, y1, shade(WOOD_D, 0.85f));
}
/* the nest: hay heaped with a hollow, tufts of fur */
static void draw_nest(bool any) {
    const float k = L.k, x = nest_x(), y = L.floor_y + 1 * k;
    if (!any && g_eggs <= 0) return;
    ellipse(x, y - 4 * k, 24 * k, 8 * k, shade(0xe0c070, 0.8f));
    for (int i = 0; i < 14; i++) { const uint32_t h = hash2(i, 9); const float a = (h % 100) * 0.0314f, r = 16 + (h >> 8) % 8;
        line(x + cosf(a) * r * k * 0.9f, y - 4 * k + sinf(a) * 5 * k, x + cosf(a + 0.4f) * r * k, y - 6 * k + sinf(a + 0.4f) * 4 * k, 1.1f * k, (h >> 4) & 1 ? 0xe8cc80 : 0xc8a858); }
    ellipse(x, y - 6 * k, 15 * k, 4.5f * k, 0x9a7a40);                          /* its hollow */
    for (int i = 0; i < 5; i++) ellipse(x - 12 * k + i * 6 * k, y - 8.5f * k + (i & 1) * k, 2.4f * k, 1.6f * k, 0xf4f0ea);   /* the mother's fur */
}

/* the hay rack: a wire basket on the back wire, hay sticking out */
static void draw_hay(void) {
    const float k = L.k, x = hay_x();
    float x0, y0, x1, y1; hay_box(&x0, &y0, &x1, &y1);
    const float fill = C.hay;
    if (fill > 0.01f) {                                                         /* the hay in it, as much as there is */
        const float hy = y1 - (y1 - y0) * (0.15f + 0.8f * fill);
        rect(x0 + 2 * k, hy, x1 - 2 * k, y1, 0xc8b060);
        for (int i = 0; i < (int)(30 * fill) + 4; i++) {
            const uint32_t h = hash2(i, 31); const float sx = x0 + 3 * k + (h % 100) / 100.0f * (x1 - x0 - 6 * k), a = -1.2f + ((h >> 8) % 100) * 0.024f;
            line(sx, hy + ((h >> 16) % 8) * k, sx + cosf(a) * 9 * k, hy + ((h >> 16) % 8) * k + sinf(a) * 9 * k, 1.0f * k, (h >> 4) & 1 ? 0xe0cc78 : 0xa89040);
        }
        for (int i = 0; i < 6; i++) { const uint32_t h = hash2(i, 51); const float sx = x0 + 4 * k + (h % 100) / 100.0f * (x1 - x0 - 8 * k);   /* strands hanging below */
            line(sx, y1, sx + ((int)(h >> 8) % 5 - 2) * k, y1 + (4 + (h >> 12) % 6) * k, 0.9f * k, 0xd8c070); }
    }
    for (float sx = x0; sx <= x1 + 0.5f; sx += 6.5f * k) rect(sx, y0, sx + 1.3f * k, y1, WIRE_D);   /* the basket's wires */
    rect(x0, y0, x1, y0 + 1.6f * k, WIRE); rect(x0, y1 - 1.6f * k, x1, y1, WIRE);
    rect(x0, (y0 + y1) * 0.5f, x1, (y0 + y1) * 0.5f + 1.2f * k, WIRE);
    (void)x;
}
/* the water bottle: hung on the wire, its spout down at a bunny's height, a ball in its tip */
static void draw_bottle(void) {
    const float k = L.k, x = bottle_x();
    float x0, y0, x1, y1; bottle_box(&x0, &y0, &x1, &y1);
    const float by0 = y0 + 4 * k, by1 = y1 - 14 * k;                          /* the bottle itself */
    rect(x - 2 * k, y0, x + 2 * k, by0 + 6 * k, WIRE_D);                       /* its holder */
    cap_line(x, by0 + 6 * k, x, by1 - 6 * k, 15 * k, 0xdceaf2);
    const float wl = by0 + (by1 - by0) * (1 - C.water);
    if (C.water > 0.01f) cap_line(x, fmaxf(wl, by0 + 6 * k), x, by1 - 6 * k, 12 * k, 0x7ab8e8);
    line(x - 4 * k, by0 + 6 * k, x - 4 * k, by1 - 8 * k, 1.4f * k, 0xffffff);  /* its glint */
    rect(x - 5 * k, by1 - 2 * k, x + 5 * k, by1 + 4 * k, 0x4a8ac8);            /* the cap */
    line(x, by1 + 4 * k, x + 3 * k, y1, 2.6f * k, 0xb8bcc0);                   /* the spout */
    ellipse(x + 3 * k, y1, 1.6f * k, 1.6f * k, 0x9aa0a8);
    rect(x - 9 * k, (by0 + by1) * 0.5f - 1 * k, x + 9 * k, (by0 + by1) * 0.5f + 1 * k, WIRE_D);   /* its strap round the wire */
}
/* the litter box in the corner: a low tray of pellets, droppings in it */
static void draw_litter_back(void) {
    const float k = L.k, x0 = litter_x0(), x1 = litter_x1(), y1 = L.floor_y + 2 * k, y0 = y1 - 18 * k;
    rect(x0, y0, x1, y1, 0xe8e0d0);
    rect(x0 + 3 * k, y0 + 3 * k, x1 - 3 * k, y1, 0xc8b890);                   /* the litter */
    for (int i = 0; i < 40; i++) { const uint32_t h = hash2(i, 13); ellipse(x0 + 4 * k + (h % 100) / 100.0f * (x1 - x0 - 8 * k), y0 + 4 * k + ((h >> 8) % 3) * k, 1.4f * k, 1.0f * k, (h >> 16) & 1 ? 0xb4a478 : 0xd8c8a0); }
    for (int i = 0; i < C.n; i++) if (C.kind[i] & DROP_LITTER) {
        const float x = clampf(C.dx[i], x0 + 6 * k, x1 - 6 * k), y = y0 + 4.5f * k + (i % 3) * 0.8f * k;
        ellipse(x, y, 1.9f * k, 1.7f * k, (C.kind[i] & 3) == 1 ? 0x6a5034 : 0x5a4028);
    }
}
static void draw_litter_front(void) {
    const float k = L.k, x0 = litter_x0(), x1 = litter_x1(), y1 = L.floor_y + 2 * k, y0 = y1 - 10 * k;
    rect(x0, y0, x1, y1, 0xf0a868); rect(x0, y0, x1, y0 + 2 * k, 0xf8c898);    /* its front, low */
    rect(x0, y1 - 1.5f * k, x1, y1, 0xc87840);
}
/* droppings on the floor */
static void draw_droppings(void) {
    const float k = L.k;
    for (int i = 0; i < C.n; i++) if (!(C.kind[i] & DROP_LITTER)) {
        const float x = C.dx[i], y = floor_at(x) - 1.2f * k;
        ellipse(x, y, 2.0f * k, 1.8f * k, (C.kind[i] & 3) == 1 ? 0x6a5034 : 0x5a4028);
        ellipse(x - 0.6f * k, y - 0.6f * k, 0.7f * k, 0.5f * k, 0x8a7050);
    }
}
static void draw_grass(const tank_t *t) {
    const float k = L.k, px0 = ux(U_GRASS0), px1 = ux(U_GRASS1), base = grass_base();
    rect(px0, base - 1 * k, px1, L.floor_y + 2 * k, 0x6a4a2a);                /* the planter: soil in a wooden trough */
    for (int m = 0; m < GRASS_N && m < tank_veg_beds(t); m++) {
        const float x = grass_x(m), len = grass_len(t, m);
        const float sway = sinf((float)t->clock * 0.8f + m * 1.9f) * 1.5f * k * len / (0.1f * TANK_H);
        if (m == 3) {                                                          /* the dandelions */
            for (int j = 0; j < 5; j++) {
                const float a = (j - 2) * 0.5f; line(x, base, x + sinf(a) * 9 * k, base - 3 * k + fabsf(cosf(a)) * 1 * k, 2.4f * k, 0x4a9a3a);   /* the leaves */
            }
            for (int j = 0; j < 3; j++) {
                const float sx = x + (j - 1) * 6 * k, h = len * (0.7f + 0.15f * j), tx = sx + sway * 0.6f, ty = base - h;
                line(sx, base, tx, ty, 1.0f * k, 0x5a9a3a);
                ellipse(tx, ty, 3.6f * k, 3.0f * k, 0xf8c820); ellipse(tx, ty, 2.0f * k, 1.6f * k, 0xf0a810);
            }
            continue;
        }
        for (int j = 0; j < 9; j++) {                                          /* blades */
            const float sx = x + (j - 4) * 1.6f * k, h = len * (0.55f + 0.45f * (float)((j * 5) % 9) / 8.0f);
            const float tx = sx + sway + (j - 4) * 1.2f * k, ty = base - h;
            line(sx, base, (sx + tx) * 0.5f, base - h * 0.5f, 1.4f * k, j & 1 ? 0x5aa03a : 0x6ab844);
            line((sx + tx) * 0.5f, base - h * 0.5f, tx, ty, 1.0f * k, j & 1 ? 0x5aa03a : 0x7ac852);
        }
    }
    rect(px0 - 2 * k, base, px1 + 2 * k, L.floor_y + 2 * k, WOOD);
    rect(px0 - 2 * k, base, px1 + 2 * k, base + 1.5f * k, WOOD_L);
    rect(px0 - 2 * k, L.floor_y, px1 + 2 * k, L.floor_y + 2 * k, WOOD_D);
}
/* THE TOYS: the shop's pieces, at a box (x, y) of side z for the shop's pictures, or at their places */
static void sticks_at(float x, float y, float z) {                                 /* a bundle of apple-wood sticks, (x, y) its foot */
    for (int i = 0; i < 4; i++) { const float a = -0.18f + i * 0.12f; line(x + (i - 1.5f) * z * 0.08f, y, x + (i - 1.5f) * z * 0.08f + sinf(a) * z, y - cosf(a) * z, z * 0.09f, i & 1 ? 0x8a6038 : 0x7a5028);
        ellipse(x + (i - 1.5f) * z * 0.08f + sinf(a) * z, y - cosf(a) * z, z * 0.045f, z * 0.045f, 0xd8b888); }
    rect(x - z * 0.2f, y - z * 0.45f, x + z * 0.2f, y - z * 0.38f, 0xc83a30);       /* the twine */
}
static void tunnel_back(float x0, float x1, float y, float h) { rect(x0, y - h, x1, y, 0x4a3a20); }
static void tunnel_front(float x0, float x1, float y, float h) {               /* woven grass: a tube lying on the floor, its two mouths */
    rect(x0 + h * 0.25f, y - h, x1 - h * 0.25f, y, 0xc8a860);
    for (float x = x0 + h * 0.3f; x < x1 - h * 0.3f; x += h * 0.22f) line(x, y - h, x + h * 0.08f, y, h * 0.06f, 0xa88840);   /* the weave */
    for (int r = 1; r < 4; r++) rect(x0 + h * 0.25f, y - h + r * h * 0.25f, x1 - h * 0.25f, y - h + r * h * 0.25f + h * 0.04f, 0xb09048);
    for (int e = 0; e < 2; e++) {                                                  /* the mouths, seen at a slant */
        const float ex = e ? x1 - h * 0.25f : x0 + h * 0.25f;
        ellipse(ex, y - h * 0.5f, h * 0.27f, h * 0.5f, 0xd8b870);
        ellipse(ex + (e ? 0.04f : -0.04f) * h, y - h * 0.5f, h * 0.17f, h * 0.4f, 0x3a2a14);
    }
}
static void rug_at(float x0, float x1, float y, float h, uint32_t c) {
    rect(x0, y - h, x1, y + h * 0.4f, c); rect(x0, y - h, x1, y - h * 0.7f, tint(c, 0.3f));
    for (float x = x0 + h; x < x1 - h * 0.5f; x += h * 1.6f) rect(x, y - h * 0.4f, x + h * 0.6f, y - h * 0.1f, shade(c, 0.85f));
    for (float x = x0; x <= x1; x += h * 0.5f) line(x, y + h * 0.4f, x, y + h * 0.9f, h * 0.15f, tint(c, 0.2f));   /* its fringe */
}
static void bowl_at(float x, float y, float z, bool water, int veg) {           /* a heavy crock bowl, (x, y) its foot */
    rect(x - z * 0.5f, y - z * 0.35f, x + z * 0.5f, y, 0xd86a4a);
    rect(x - z * 0.55f, y - z * 0.38f, x + z * 0.55f, y - z * 0.3f, 0xe88a6a);
    if (water) { ellipse(x, y - z * 0.36f, z * 0.45f, z * 0.07f, 0x7ab8e8); return; }
    static const uint32_t VC[3] = { 0xf08a20, 0x5ab040, 0x8acc50 };             /* carrot, kale, lettuce */
    for (int i = 0; i < veg && i < 12; i++) { const float sx = x - z * 0.4f + (i % 6) * z * 0.16f, sy = y - z * 0.4f - (i / 6) * z * 0.1f;
        ellipse(sx, sy, z * 0.09f, z * 0.06f, VC[i % 3]); }
}
static void brush_at(float x, float y, float z) {                                  /* a soft brush hung by its handle, (x, y) its hook */
    line(x, y, x, y + z * 0.5f, z * 0.12f, 0x9a6a38);
    rect(x - z * 0.3f, y + z * 0.5f, x + z * 0.3f, y + z * 0.72f, 0xb07a44);
    for (int i = 0; i < 7; i++) line(x - z * 0.27f + i * z * 0.09f, y + z * 0.72f, x - z * 0.27f + i * z * 0.09f, y + z * 0.95f, z * 0.05f, 0xf0e8d8);
    ellipse(x, y, z * 0.07f, z * 0.07f, WIRE_D);
}
static void ball_at(float x, float y, float r, float spin) {                       /* a willow ball, (x, y) its middle */
    ellipse(x, y, r, r, 0xc8a060);
    for (int i = 0; i < 3; i++) { const float a = spin + i * 1.047f; rellipse(x, y, r * 0.95f, r * 0.35f, a, 0xa07a40); rellipse(x, y, r * 0.8f, r * 0.22f, a, 0xd8b878); }
    ellipse(x - r * 0.35f, y - r * 0.4f, r * 0.25f, r * 0.18f, 0xe8cc90);
}
static void draw_toys_floor(const tank_t *t) {
    const float k = L.k;
    if (has(t, IT_RUG)) rug_at(ux(U_RUG0), ux(U_RUG1), L.floor_y + 1 * k, 4 * k, tank_coral_rgb(t));
    if (has(t, IT_STICKS)) sticks_at(ux(U_STICKS), L.floor_y + 1 * k, 26 * k);
    if (has(t, IT_BOWL)) bowl_at(ux(U_BOWL), L.floor_y + 1.5f * k, 22 * k, true, 0);
    if (has(t, IT_VEG)) bowl_at(ux(U_VEG), L.floor_y + 1.5f * k, 26 * k, false, C.veg);
    if (has(t, IT_BRUSH)) brush_at(ux(U_BRUSH), L.top + 16 * k, 34 * k);
}
static void draw_ball(const tank_t *t) {
    if (has(t, IT_BALL)) { const float x = g_ball_x < 0 ? ux(0.36f) : g_ball_x; ball_at(x, floor_at(x) - 8 * L.k, 8.5f * L.k, g_ball_spin); }
}
/* the food on the floor (a dropped pellet, a bite at a mouth) */
static void draw_food(const tank_t *t) {
    const float k = L.k;
    for (int i = 0; i < MAX_FOOD; i++) {
        const food_t *p = &t->food[i];
        if (!p->alive) continue;
        rellipse(p->x, p->y, 2.2f * k, 1.1f * k, 0.3f, 0x8aa040);              /* a green pellet (or a wisp of hay) */
        ellipse(p->x - 0.6f * k, p->y - 0.3f * k, 0.8f * k, 0.4f * k, 0xb8cc70);
    }
}

/* ---- a bunny ---------------------------------------------------------------------------------------------------
 * Drawn in its own frame: x forward (the way it faces), y down, its feet at (0, 0), in units of s, turned by its tilt
 * about its body's middle. Its breed is its fish's body (the family: upright, lop, fluffy) and fins (the kind: plain,
 * big, marked); its coat is its fish's colour read as a rabbit's, so a family looks like a family. */
typedef struct { float ox, oy, s; int face; float co, si, ang, py; } bf_t;
static float BXf(const bf_t *F, float lx, float ly) { ly -= F->py; return F->ox + (F->face * lx * F->co - ly * F->si) * F->s; }
static float BYf(const bf_t *F, float lx, float ly) { ly -= F->py; return F->oy + F->py * F->s + (F->face * lx * F->si + ly * F->co) * F->s; }
static void b_ell(const bf_t *F, float x, float y, float rx, float ry, float tilt, uint32_t c) { rellipse(BXf(F, x, y), BYf(F, x, y), rx * F->s, ry * F->s, F->ang + F->face * tilt, c); }
static void b_line(const bf_t *F, float x0, float y0, float x1, float y1, float w, uint32_t c) { line(BXf(F, x0, y0), BYf(F, x0, y0), BXf(F, x1, y1), BYf(F, x1, y1), w * F->s, c); }

/* a rabbit's coat for the tank's colours: each swatch read as a coat (teal a blue-grey, coral an orange, green a chestnut
 * agouti, violet a lilac, gold a fawn, pink an opal, blue a blue, white a white, charcoal a black), a little of the swatch
 * kept; another colour mixed toward a brown */
static uint32_t coat(uint32_t c) {
    static const uint32_t TO[LOOK_N] = { 0x8a96a6, 0xd88448, 0x9a7650, 0xb4a2b6, 0xe8c88e, 0xd4ae9c, 0x7a889c, 0xf4f0ea, 0x34302e };
    for (int i = 0; i < LOOK_N; i++) if ((LOOK_COLORS[i] & 0xffffff) == (c & 0xffffff)) return mix(TO[i], c, 0.14f);
    return mix(0xa88660, c, 0.35f);
}

typedef struct { float x, y, ang, lift, anim, hu; int face, act, kit; bool walking, inhop; } pose_t;
static void draw_bunny_s(const fish_t *f, const pose_t *P, float s) {
    const int br = breed_of(f);
    const uint32_t own = f->color ? f->color & 0xffffff : 0xa88660, acc = f->accent ? f->accent & 0xffffff : 0xf4f0ea;
    uint32_t fur = coat(own), mark = coat(acc);
    if (mark == fur) mark = tint(fur, 0.6f);
    const uint32_t dark = shade(fur, 0.72f), light = tint(fur, 0.35f), far = shade(fur, 0.62f), ink = 0x1a1414, pink = 0xf0a0a8;
    const float ear = BREED[br].ear, fluff = BREED[br].fluff;
    const bool lop = BREED[br].lop, kitpink = P->kit == KIT_PINK;
    bf_t F0 = { P->x, P->y - P->lift, s, P->face, cosf(P->ang), sinf(P->ang), P->ang, -6.0f }, *F = &F0;
    if (P->kit) {                                                             /* a kit in the nest: a curled bean, bare or furred */
        const uint32_t kc = kitpink ? 0xf4b8b4 : fur;
        b_ell(F, 0, -2.6f, 4.2f, 2.8f, 0, kc);
        b_ell(F, 3.2f, -3.0f, 2.2f, 1.9f, 0, kitpink ? 0xf8c4c0 : light);
        b_ell(F, 2.0f, -5.0f, 0.6f, 1.3f, -0.6f, kitpink ? 0xe8a0a0 : dark);  /* (ear nubs, flat) */
        b_line(F, 3.6f, -3.4f, 4.4f, -3.4f, 0.25f, ink);                      /* eyes shut */
        return;
    }
    const int act = P->act;
    const bool sleep = act == ACT_SLEEP, flop = act == ACT_FLOP, up = act == ACT_UP || act == ACT_DRINK || act == ACT_HAY || act == ACT_PETTED;
    const bool down = act == ACT_EAT || act == ACT_LAP || act == ACT_NIBBLE || act == ACT_NUZZLE || act == ACT_DIG || act == ACT_TEND || act == ACT_CHEW || act == ACT_PUSH;
    const float chew = (act == ACT_EAT || act == ACT_HAY || act == ACT_NIBBLE || act == ACT_CHEW) ? sinf(P->anim * 16) : 0;
    const float twitch = sleep || flop ? 0 : (sinf(P->anim * 7) > 0.6f ? 0.25f : 0);
    if (flop) {                                                               /* FLOPPED: over on its side, legs out behind */
        b_ell(F, -7.5f, -1.2f, 4.0f, 1.0f, 0, far);                           /* a hind foot, stretched back */
        b_ell(F, -1.0f, -3.4f, 9.0f, 3.6f, 0, fur);
        b_ell(F, -1.0f, -2.2f, 7.0f, 1.8f, 0, light);
        b_ell(F, -9.4f, -4.0f, 1.8f, 1.8f, 0, fluff ? 0xffffff : tint(fur, 0.7f));
        b_ell(F, 8.6f, -3.6f, 3.6f, 3.0f, 0, fur);
        b_ell(F, 4.6f, -5.2f, 4.4f, 1.3f, -0.15f, lop ? dark : fur);          /* the ears, laid back */
        b_line(F, 9.0f, -4.4f, 10.2f, -4.4f, 0.3f, ink);
        b_ell(F, 11.6f, -3.2f, 0.5f, 0.4f, 0, pink);
        return;
    }
    /* the body: a loaf low and round; sat up, its front raised; hopping, stretched */
    const float hu = P->inhop ? P->hu : -1;
    float stretch = hu >= 0 ? sinf(hu * (float)M_PI) : 0;
    const float rear = up ? 3.0f : 0, lean = down ? 1.4f : 0;
    const float hx = 6.6f + stretch * 1.8f - (up ? 0.8f : 0), hy = -9.2f - rear * 1.6f + lean * 1.9f + (sleep ? 1.2f : 0);   /* the head */
    /* far ear and far feet first */
    if (!lop) b_ell(F, hx - 1.9f, hy - 4.6f * ear, 1.25f, 3.9f * ear, -0.42f + (sleep ? -0.6f : 0), far);
    if (hu >= 0) b_ell(F, -6.0f - stretch * 3.0f, -1.6f + stretch * 0.6f, 3.2f, 0.95f, 0.5f * stretch, far);
    if (fluff == 2) b_ell(F, -0.8f, -6.0f - rear * 0.6f, 10.6f, 7.0f + rear * 0.5f, -rear * 0.1f, tint(fur, 0.12f));   /* (an angora's halo) */
    b_ell(F, -3.6f - stretch * 1.0f, -5.4f, 6.4f, 5.6f, 0, fur);              /* the haunch */
    b_ell(F, 0.8f + stretch * 1.2f, -5.6f - rear * 1.2f, 5.8f, 4.6f + rear * 0.6f, -0.2f * rear - 0.05f * stretch, fur);   /* the chest */
    b_ell(F, -1.2f, -3.2f, 6.0f, 1.8f, 0, light);                             /* the belly's light */
    if (BREED[br].spots) for (int q = 0; q < 4; q++) b_ell(F, -5.0f + q * 2.6f, -7.6f + (q & 1) * 2.2f, 1.6f, 1.2f, 0, mark);   /* broken spots */
    if (f->pattern == PATTERN_BARS || BREED[br].spots == 2) {                 /* a band round its middle (the Dutch's saddle, or bars) */
        b_ell(F, -1.6f, -6.8f, 2.4f, 4.4f, 0.15f, mark);
        b_ell(F, -1.6f, -3.2f, 2.0f, 1.4f, 0, mark);
    }
    b_ell(F, -9.4f - stretch * 0.8f, -6.4f + stretch * 0.5f, 1.9f, 1.8f, 0, fluff ? 0xffffff : tint(fur, 0.75f));   /* the tail, a puff */
    /* the feet: the big hind foot along the ground, the front paws (forward in a hop, raised when sat up) */
    if (hu >= 0) b_ell(F, -6.4f - stretch * 3.4f, -1.2f + stretch * 0.4f, 3.4f, 1.0f, 0.5f * stretch, dark);
    else b_ell(F, -3.0f, -0.95f, 3.6f, 1.0f, 0, dark);
    if (up) { b_ell(F, 3.6f, -6.8f - rear, 1.0f, 1.5f, 0.3f, dark); b_ell(F, 4.6f, -6.4f - rear, 1.0f, 1.5f, 0.3f, fur); }
    else if (act == ACT_GROOM) { const float w = sinf(P->anim * 9) * 0.8f; b_ell(F, hx + 1.4f, hy + 1.6f + w, 1.0f, 1.6f, 0.4f, fur); b_ell(F, hx + 0.6f, hy + 1.9f - w, 1.0f, 1.6f, 0.4f, dark); }
    else if (act == ACT_DIG) { const float w = sinf(P->anim * 22) * 1.2f; b_ell(F, 5.0f + w, -1.2f, 1.6f, 0.9f, 0, dark); b_ell(F, 5.6f - w, -1.0f, 1.6f, 0.9f, 0, fur); }
    else b_ell(F, 4.8f + stretch * 3.2f, -1.0f - stretch * 1.4f, 1.7f, 0.95f, -0.3f * stretch, fur);
    /* the head: cheek, muzzle, eye, nose, whiskers, ears */
    if (fluff == 1) b_ell(F, hx - 1.2f, hy + 0.2f, 4.6f, 4.4f, 0, tint(fur, 0.18f));   /* a lionhead's mane */
    b_ell(F, hx, hy, 3.8f, 3.3f, -0.1f, fur);
    b_ell(F, hx + 2.6f, hy + 1.0f, 1.9f, 1.6f, 0, light);                     /* the muzzle */
    if (f->pattern == PATTERN_MASK) b_ell(F, hx + 2.2f, hy + 0.3f, 2.0f, 2.2f, 0, mark);   /* a blaze on its nose */
    if (f->pattern == PATTERN_EYEBAND) b_ell(F, hx + 1.0f, hy - 0.7f, 1.5f, 1.3f, 0, mark);   /* rings round its eyes */
    if (sleep) b_line(F, hx + 0.4f, hy - 0.6f, hx + 1.8f, hy - 0.5f, 0.35f, ink);
    else { b_ell(F, hx + 1.1f, hy - 0.7f, 0.8f, 0.85f, 0, ink); b_ell(F, hx + 1.35f, hy - 1.0f, 0.28f, 0.28f, 0, 0xffffff); }
    b_ell(F, hx + 3.9f + twitch * 0.3f, hy + 0.5f, 0.55f, 0.45f, 0, pink);    /* the nose, twitching */
    b_line(F, hx + 3.2f, hy + 1.7f + chew * 0.25f, hx + 2.2f, hy + 1.9f + chew * 0.25f, 0.3f, shade(fur, 0.5f));   /* the mouth */
    for (int w = 0; w < 2; w++) b_line(F, hx + 3.6f, hy + 0.9f, hx + 6.4f, hy + 0.2f + w * 1.4f, 0.12f, shade(light, 0.7f));
    if (lop) {                                                                /* LOP: the ears hang down the cheeks */
        b_ell(F, hx - 1.0f, hy + 1.6f * ear, 1.5f, 3.7f * ear, 0.25f, dark);
        b_ell(F, hx - 1.4f, hy - 2.4f, 2.0f, 1.3f, 0, fur);                   /* (the crown they fall from) */
    } else {                                                                  /* UPRIGHT: up and back, pink inside; flat back asleep */
        const float tilt = -0.32f + (sleep ? -0.7f : 0) + (act == ACT_UP ? 0.12f : 0) + twitch * 0.2f;
        b_ell(F, hx - 0.9f, hy - 4.4f * ear, 1.35f, 4.0f * ear, tilt, fur);
        b_ell(F, hx - 0.8f, hy - 4.3f * ear, 0.6f, 3.0f * ear, tilt, mix(pink, fur, 0.35f));
        if (fluff == 2) b_ell(F, hx - 1.9f, hy - 8.0f * ear, 0.8f, 1.2f, tilt, 0xffffff);   /* (an angora's ear tufts) */
    }
    (void)far;
}
/* a bunny with its OUTLINE: its silhouette a pixel out each way in a dark edge, then the bunny */
#define BUN_EDGE 0x2a2018
static void draw_bunny_edged(const fish_t *f, const pose_t *P, float s) {
    const int ox = g_ox, oy = g_oy;
    static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    g_sil = true; g_sil_c = BUN_EDGE;
    for (int d = 0; d < 4; d++) { g_ox = ox - D[d][0]; g_oy = oy - D[d][1]; draw_bunny_s(f, P, s); }
    g_sil = false; g_ox = ox; g_oy = oy;
    draw_bunny_s(f, P, s);
}
static pose_t pose_of(const bun_t *b) {
    pose_t P; memset(&P, 0, sizeof P);
    P.x = b->x; P.y = b->y; P.ang = b->ang; P.lift = b->lift; P.anim = b->anim; P.face = b->face;
    P.act = b->walking ? ACT_SIT : b->act; P.walking = b->walking; P.inhop = b->inhop || b->lift > 0.5f;
    P.hu = b->inhop ? fminf(1, b->hu) : b->lift > 0.5f ? 0.5f : 0;
    P.kit = kit_of(b);
    return P;
}
/* the bedding a digging bunny kicks up behind it */
static void draw_dig(const bun_t *b, float s) {
    for (int g = 0; g < 4; g++) {
        const float ph = fmodf(b->anim * 2.4f + g * 0.25f, 1.0f);
        ellipse(b->x - b->face * (2 + ph * 14) * s, b->y - 2 * s - 10 * s * ph * (1 - ph), 0.7f * s, 0.5f * s, tint(g_bed, 0.1f));
    }
}

/* the keeper's hand, lowered in through the roof */
static void draw_hand(const tank_t *t) {
    if (t->hold_time < 0.4f || t->night) return;
    const float k = L.k, x = g_hand ? g_hand_x : t->hold_x;
    if (!hand_ok(x, g_hand ? g_hand_y : t->hold_y)) return;
    const float tip = g_hand ? hand_tip() : fminf(t->hold_y, L.floor_y - 34 * k);
    rect(x - 13 * k, 0, x + 13 * k, tip - 24 * k, 0x5a7ab8);                   /* the sleeve */
    rect(x - 13 * k, tip - 30 * k, x + 13 * k, tip - 24 * k, 0x4a6aa0);
    ellipse(x, tip - 12 * k, 12 * k, 14 * k, 0xf0c8a8);                         /* the back of the hand */
    for (int i = 0; i < 4; i++) cap_line(x - 8.4f * k + i * 5.6f * k, tip - 6 * k, x - 8.6f * k + i * 5.8f * k, tip + (i == 1 || i == 2 ? 6 : 3) * k, 4.6f * k, i & 1 ? 0xf0c8a8 : 0xe8bc9c);
    ellipse(x - 2 * k, tip - 16 * k, 6 * k, 3 * k, 0xf8dcc4);
}
/* the folded blanket by day, on the roof's wire */
static void blanket_stripes(float x0, float y0, float x1, float y1, float k) {
    rect(x0, y0, x1, y1, 0x6a8ac0);
    for (float x = x0 + 3 * k; x < x1; x += 12 * k) rect(x, y0, x + 3 * k, y1, 0xe8d8a8);
    for (float y = y0 + 3 * k; y < y1; y += 12 * k) rect(x0, y, x1, y + 2.5f * k, 0xc85a4a);
}
static void draw_blanket(void) {
    if (g_cover >= 0.05f) return;
    float x0, y0, x1, y1; blanket_box(&x0, &y0, &x1, &y1);
    blanket_stripes(x0, y0, x1, y1, L.k);
    rect(x0, y1 - 1.5f * L.k, x1, y1, 0x3a5a8a);
}
/* THE COVER: the blanket drawn down over the cage for the night, a fringe at its hem */
static void draw_cover(void) {
    if (g_cover <= 0) return;
    const float k = L.k, e = g_cover * g_cover * (3 - 2 * g_cover);
    const float reach = TANK_H * e;
    blanket_stripes(0, 0, TANK_W, reach, k * 1.6f);
    if (reach > 4 * k) for (float x = 0; x < TANK_W; x += 5 * k) line(x, reach - 1 * k, x + 1 * k, reach + 4 * k, 1.4f * k, 0xe8d8a8);
}

/* THE SHOP'S PICTURES: the piece in a 32 x 32 box at (x, y) times sc; lit or locked (dim) */
void cage_item_icon(uint16_t *fb, int stride, int ox, int oy, int w, int h, int x, int y, int sc, int item, bool lit, const tank_t *t) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = ox; g_oy = oy; g_w = w; g_h = h; g_dim = lit ? 1.0f : 0.4f;
    const float z = 32.0f * sc, X = (float)x, Y = (float)y, q = z / 32;
    switch (item) {
    case IT_DANDELION:
        for (int j = 0; j < 3; j++) { const float sx = X + (9 + j * 7) * q, ty = Y + (7 + (j & 1) * 6) * q; line(sx, Y + z - 3 * q, sx + q, ty, 1.3f * q, 0x4a8a3a);
            ellipse(sx + q, ty, 4 * q, 3.4f * q, 0xf8c820); ellipse(sx + q, ty, 2.2f * q, 1.8f * q, 0xf0a810); }
        for (int j = 0; j < 3; j++) line(X + 16 * q, Y + z - 2 * q, X + (6 + j * 10) * q, Y + z - 7 * q, 3 * q, 0x4a9a3a);
        break;
    case IT_STICKS: sticks_at(X + z * 0.5f, Y + z * 0.92f, z * 0.8f); break;
    case IT_TUNNEL: tunnel_back(X + 2 * q, X + z - 2 * q, Y + z * 0.8f, z * 0.5f); tunnel_front(X + 2 * q, X + z - 2 * q, Y + z * 0.8f, z * 0.5f); break;
    case IT_RUG:    rug_at(X + 3 * q, X + z - 3 * q, Y + z * 0.62f, 6 * q, t ? tank_coral_rgb(t) : 0xd86a8a); break;
    case IT_BOWL:   bowl_at(X + z * 0.5f, Y + z * 0.8f, z * 0.8f, true, 0); break;
    case IT_BRUSH:  brush_at(X + z * 0.5f, Y + 3 * q, z * 0.9f); break;
    case IT_BALL:   ball_at(X + z * 0.5f, Y + z * 0.55f, 11 * q, 0.6f); break;
    case IT_VEG:    bowl_at(X + z * 0.5f, Y + z * 0.82f, z * 0.85f, false, VEG_BOWL); break;
    default: break;
    }
}
/* a bedding's swatch: the room's wall, the wire, the bedding below */
void cage_bg_icon(uint16_t *fb, int stride, int ox, int oy, int w, int h, int x, int y, int sc, int bg, bool lit) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = ox; g_oy = oy; g_w = w; g_h = h; g_dim = lit ? 1.0f : 0.4f;
    bg = (unsigned)bg < BG_N ? bg : 0;
    const float z = 32.0f * sc, q = z / 32;
    rect((float)x, (float)y, x + z, y + 20 * q, BED[bg].wall);
    for (float sx = x + 3 * q; sx < x + z; sx += 6 * q) rect(sx, (float)y, sx + q, y + 20 * q, mix(BED[bg].wall, WIRE_D, 0.45f));
    for (int r = 20; r < 32; r++) rect((float)x, y + r * q, x + z, y + (r + 1) * q, mix(BED[bg].bed, BED[bg].bed_d, (r - 20) / 12.0f));
    rect((float)x, y + 28 * q, x + z, y + z, TRAY);
}

/* A BUNNY AS A PICTURE (render.c's draw_still: the cards, the keeper's rows, the setup's and family pages): side on,
 * facing right, sat on a strip of bedding, about the size the fish's picture was; (x, y) its body's middle */
void cage_draw_still(uint16_t *fb, int stride, int ox, int oy, int w, int h, float x, float y, float size, const fish_t *f, float room, double clock) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = ox; g_oy = oy; g_w = w; g_h = h; g_dim = 1;
    float s = size * 1.35f * BREED[breed_of(f)].size * (f->stage == STAGE_FRY ? 0.7f : f->stage == STAGE_JUV ? 0.85f : 1.0f);
    const float wide = 23;                                             /* its length at s = 1, the tail to the whiskers */
    if (room > 0 && wide * s > room * 30 * size) s = room * 30 * size / wide;
    pose_t P; memset(&P, 0, sizeof P);
    P.x = x - 0.5f * s; P.y = y + 6 * s; P.face = 1; P.anim = (float)fmod(clock, 1000.0); P.act = ACT_SIT;
    rect(P.x - 13 * s, P.y, P.x + 13 * s, P.y + 1.6f * s, 0xd8c070);   /* its strip of bedding */
    draw_bunny_edged(f, &P, s);
}
/* a bunny alone, outlined: for the pictures (the selftest's sprites). pose 0 sitting, 1 hopping (up), 2 hopping (landing),
 * 3 asleep, 4 eating, 5 sat up, 6 flopped; (x, y) its feet */
void cage_draw_sprite(uint16_t *fb, int stride, int w, int h, float x, float y, float s, const fish_t *f, int face, int pose) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = 0; g_oy = 0; g_w = w; g_h = h; g_dim = 1;
    pose_t P; memset(&P, 0, sizeof P);
    P.x = x; P.y = y; P.face = face < 0 ? -1 : 1;
    P.inhop = pose == 1 || pose == 2; P.hu = pose == 1 ? 0.35f : 0.7f; P.walking = P.inhop; P.ang = pose == 1 ? 0.06f : pose == 2 ? -0.06f : 0;
    P.act = pose == 3 ? ACT_SLEEP : pose == 4 ? ACT_EAT : pose == 5 ? ACT_UP : pose == 6 ? ACT_FLOP : ACT_SIT;
    draw_bunny_edged(f, &P, s);
}

void cage_render(const tank_t *t, uint16_t *fb, int stride) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = g_oy = 0; g_w = TANK_W; g_h = TANK_H;
    g_dim = t->night ? 0.42f : setup_active() ? 0.38f : 1.0f;   /* the setup's light words need the dark the tank's water gave them */
    draw_back(t);
    draw_hay();
    draw_bottle();
    draw_floor();
    bool kits = false;
    for (int i = 0; i < N_FISH_SLOTS; i++) if (tank_swims(t, i) && B[i].init && B[i].nest_s > 0) kits = true;
    draw_nest(kits);
    draw_house_back();
    if (has(t, IT_TUNNEL)) tunnel_back(tun_x0(), tun_x1(), L.floor_y + 1 * L.k, 26 * L.k);
    /* the bunnies inside the house and the tunnel: behind their fronts */
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < N_FISH_SLOTS; i++) {
            if (!tank_swims(t, i) || !B[i].init || !B[i].hidden) continue;
            const bool tun = B[i].loc == LOC_TUNNEL || (B[i].walking && B[i].to_loc == LOC_TUNNEL) || (B[i].walking && B[i].x > tun_x0() - 4 * L.k && B[i].x < tun_x1() + 4 * L.k);
            if (tun != (pass == 1)) continue;
            bun_t *b = &B[i]; const fish_t *f = &t->fish[i];
            if (!b->walking && b->act == ACT_SIT && (t->night || f->energy < 4)) b->act = ACT_SLEEP;
            pose_t P = pose_of(b); draw_bunny_edged(f, &P, bun_scale(f));
        }
    draw_house_front();
    if (has(t, IT_TUNNEL)) tunnel_front(tun_x0(), tun_x1(), L.floor_y + 1 * L.k, 26 * L.k);
    draw_litter_back();
    draw_grass(t);
    draw_toys_floor(t);
    draw_droppings();
    draw_food(t);
    for (int pass = 0; pass < 3; pass++)                 /* the kits, the bunnies at their places, then the hopping ones over them */
        for (int i = 0; i < N_FISH_SLOTS; i++) {
            if (!tank_swims(t, i) || !B[i].init || B[i].hidden) continue;
            bun_t *b = &B[i];
            const int want = b->nest_s > 0 ? 0 : b->walking ? 2 : 1;
            if (want != pass) continue;
            const fish_t *f = &t->fish[i];
            if (!b->walking && b->act == ACT_SIT && (t->night || (b->goal == GOAL_REST && f->energy < 4))) b->act = ACT_SLEEP;
            else if (b->act == ACT_SLEEP && !t->night && b->goal != GOAL_REST && b->nest_s <= 0) b->act = ACT_SIT;
            pose_t P = pose_of(b); float sc = bun_scale(f);
            if (P.kit) sc = L.k * 2.2f;                                     /* (a kit at its own size, in the nest) */
            draw_bunny_edged(f, &P, sc);
            if (!b->walking && b->act == ACT_DIG && !t->night) draw_dig(b, sc);
        }
    draw_ball(t);
    draw_litter_front();
    draw_hand(t);
    draw_tray();
    draw_roof();
    draw_blanket();
    draw_cover();
}

#endif
