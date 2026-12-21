/* antfarm.c - THE ANT FARM (pocket-ant-farm, 2026-12-19): cage.h's calls, answered by an ant farm (docs/ANT_PLAN.md).
 *
 * pocket-ant-farm is pocket-cage's fork, and under PT_ANTS this file stands where cage.c stands: the same calls, so
 * every hook the cage put into the tank (render.c, tank.c, the setup, the shop, the auto-keeper, the sim, Android)
 * reaches the farm instead. The tank's own game goes on underneath unchanged - the model's goals, hunger, growth,
 * trust, breeding, the saves - and this layer decides where each ant is and draws it.
 *
 * The farm: two panes of glass in a wooden frame, soil between them up to the surface, air above it under the lid.
 * The colony digs: a planned network of tunnels and chambers (the store, the nursery, the rest chamber, the queen's,
 * a deep chamber) is dug out a little at a time by the ants that go exploring, and kept. Each fish is an ant, and the
 * model's goal is read as an ant's errand:
 *
 *   seek_food      the honey on its bottle cap (a crumb on the surface first, the store if the honey is gone, the grass)
 *   visit_bubbles  the water tube's cotton (or the shop's sponge)
 *   follow_friend  walk to a friend and touch antennae
 *   inspect_reef   groom the queen, tend the nursery, or visit a shop piece (the twig, the moss stone)
 *   rest           the rest chamber (or the deepest dug one), still
 *   dart_play      haul: a grain from the digging face up to the spoil heap (or push the pebble, or patrol the top)
 *   explore        dig at the face of the next tunnel, or wander
 *
 * Everything is measured from the world's size (TANK_W x TANK_H), so the same farm stands in the pocket rectangle,
 * the watch's portrait glass and the tall tablet world. K is the drawing scale: 1 in the tall 410 x 656 world.
 *
 * THE FARM'S SHAPE (2026-12-19): a farm is TALL (portrait: the 410 x 656 world) or WIDE (landscape: a wide world, the
 * P4's 640 x 400 or the W3's 1152 x 720), picked on a new farm's WELCOME page and kept: the two are two builds, and the
 * platform starts the one the farm's shape names (sim/main.c: the twin). A wide world lays the same plan out wide: the
 * tunnels run flatter, the rooms keep their size (K), the ants theirs. */
#include "cage.h"
#include "antfarm.h"
#include "setup.h"
#if defined(PT_CAGE) && defined(PT_ANTS) && !defined(PT_BUNNY)   /* (pocket-bunny-cage: under PT_BUNNY, bunnycage.c answers cage.h and antfarm.h) */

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
    float cl, cr, cx;                 /* the frame's inner sides and middle */
    float sx0, sx1;                   /* the soil's left and right */
    float lid, lid_b;                 /* the lid's top and its underside */
    float surf;                       /* the soil's surface (before the spoil heap) */
    float floor_y;                    /* the soil's bottom, on the stand */
} L;

/* THE ENTRANCE: where the colony first dug, chosen by the keeper (the setup's PICK THE ENTRANCE page, in place of the
 * tank's bubbles and the cage's swing): from EN_LO to EN_HI of the width, the middle by default. The tunnels' plan is
 * laid out from it */
#define EN_LO 0.30f
#define EN_HI 0.70f
static float g_entr_u = 0.5f;          /* 0 .. 1 across EN_LO .. EN_HI */

/* THE PLAN: the tunnels and chambers the colony digs, in the order it digs them (a node's parent always first). Each
 * node is a tunnel from its parent to it; a chamber is a tunnel ending in a room. du: across the soil from the entrance
 * (toward the wider side: s), v: down from the surface (0) to the soil's bottom (1); a chamber's half-width and half-
 * height in the same units */
enum { R_NONE, R_STORE, R_NURSERY, R_REST, R_QUEEN, R_DEEP, R_SIDE };
#define N_NODE 14            /* the plan's own nodes */
#define N_MAX  30            /* and with the branches grown on past it (THE PLAN GROWS ON, below) */
typedef struct { float du, v; int parent; uint8_t role; float rx, ry; } plan_t;
static const plan_t PLAN0[N_NODE] = {
    {  0.00f, 0.00f, -1, R_NONE,    0,      0      },   /*  0 the entrance, on the surface */
    {  0.05f, 0.09f,  0, R_NONE,    0,      0      },   /*  1 the first shaft */
    {  0.22f, 0.13f,  1, R_STORE,   0.085f, 0.030f },   /*  2 the store */
    { -0.03f, 0.24f,  1, R_NONE,    0,      0      },   /*  3 */
    { -0.22f, 0.29f,  3, R_NURSERY, 0.100f, 0.034f },   /*  4 the nursery */
    {  0.07f, 0.40f,  3, R_NONE,    0,      0      },   /*  5 */
    {  0.27f, 0.45f,  5, R_REST,    0.090f, 0.030f },   /*  6 the rest chamber */
    { -0.02f, 0.56f,  5, R_NONE,    0,      0      },   /*  7 */
    { -0.30f, 0.52f,  7, R_NONE,    0,      0      },   /*  8 a side tunnel, a dead end */
    {  0.06f, 0.70f,  7, R_NONE,    0,      0      },   /*  9 */
    { -0.14f, 0.80f,  9, R_QUEEN,   0.110f, 0.036f },   /* 10 the queen's chamber */
    {  0.30f, 0.74f,  9, R_NONE,    0,      0      },   /* 11 */
    {  0.22f, 0.90f, 11, R_DEEP,    0.080f, 0.028f },   /* 12 the deep chamber */
    {  0.40f, 0.21f,  2, R_NONE,    0,      0      },   /* 13 a tunnel on past the store */
};
static plan_t PLAN[N_MAX]; static int g_nn;        /* the plan as it stands: PLAN0, then the branches grown on (g_nn nodes) */
static bool g_full;                                /* no room left in the soil for another branch (found again after a load) */
static void plan_reset(void) { memcpy(PLAN, PLAN0, sizeof PLAN0); g_nn = N_NODE; g_full = false; }
static struct { float x, y, rx, ry; } N[N_MAX];    /* laid out: a node's point (a chamber's: the middle of its floor) */
static float g_dig[N_MAX];                        /* how much of each is dug: 0 .. 1 (a chamber: its tunnel, then its room) */
#define DIG_PX_S   1.6f      /* seconds of one ant's digging a pixel of tunnel (x K) */
#define DIG_ROOM_S 0.22f     /* ... and a square pixel of room */
#define TUN_W      13.0f     /* a tunnel's width (x K) */

#define WIDE_FARM (TANK_W > TANK_H)
#define ROOM_W (346.5f * 1.15f)   /* a room's size from the plan's shares: the tall world's soil (346.5 x 396.9 at K 1), so a */
#define ROOM_H (396.9f * 1.45f)   /* room is as big in either shape */
static float soil_h(void) { return L.floor_y - L.surf; }
static void plan_layout(void) {
    const float ue = EN_LO + (EN_HI - EN_LO) * g_entr_u, s = ue <= 0.5f ? 1.0f : -1.0f;   /* (the plan reaches toward the wider side) */
    const float sw = L.sx1 - L.sx0, sh = soil_h() * 0.94f;
    for (int i = 0; i < g_nn; i++) {
        const float u = clampf(ue + s * PLAN[i].du, 0.07f, 0.93f);
        N[i].x = L.sx0 + sw * u; N[i].y = L.surf + sh * (WIDE_FARM ? 0.08f + 0.92f * PLAN[i].v : PLAN[i].v);   /* (wide: shallow soil,
                                                                                    the top room kept clear of the surface) */
        N[i].rx = PLAN[i].rx * ROOM_W * L.k; N[i].ry = PLAN[i].ry * ROOM_H * L.k * (WIDE_FARM ? 0.8f : 1.0f);
    }
    N[0].y = L.surf;
}
static void layout(void) {
    if (!g_nn) plan_reset();
    if (L.ok) return;
    const float W = TANK_W, H = TANK_H;
    L.k = WIDE_FARM ? fminf(W / 656.0f, H / 410.0f) : fminf(W / 410.0f, H / 656.0f);
    /* THE FARM FILLS THE WORLD (2026-12-19): the posts against its sides, the lid along its top, the stand along its
       bottom (their overhangs past the edge, cut off) - no wall or table round it. The air over the soil is as high as
       when the farm stood in the room (the lid at 11.5% of the height, the surface at 30%); the soil has the rest */
    L.cl = 6 * L.k; L.cr = W - 6 * L.k; L.cx = W * 0.5f;
    L.sx0 = L.cl + 1; L.sx1 = L.cr - 1;
    L.lid = 0; L.lid_b = L.lid + 9 * L.k;
    L.surf = L.lid_b + H * 0.185f - 9 * L.k;
    L.floor_y = H - 14 * L.k;
    plan_layout();
    L.ok = true;
}
static bool is_room(int i) { return PLAN[i].role != R_NONE; }
static float tun_len(int i) { const int p = PLAN[i].parent; if (p < 0) return 0; const float dx = N[i].x - N[p].x, dy = N[i].y - N[p].y; return sqrtf(dx * dx + dy * dy); }
static float tun_cost(int i) { return tun_len(i) / L.k * DIG_PX_S; }
static float room_cost(int i) { return is_room(i) ? (float)M_PI * N[i].rx * N[i].ry / (L.k * L.k) * DIG_ROOM_S : 0; }
static float tun_frac(int i) { const float a = tun_cost(i), b = room_cost(i); return a + b > 0 ? a / (a + b) : 1; }   /* the share of its digging that is the tunnel */
static bool reachable(int i) { return i == 0 || (reachable(PLAN[i].parent) && g_dig[i] >= tun_frac(i) - 1e-4f); }
static bool usable(int i) { return reachable(i) && g_dig[i] >= 1 - 1e-4f; }
static float room_open(int i) { const float f = tun_frac(i); return g_dig[i] <= f ? 0 : f >= 1 ? 1 : (g_dig[i] - f) / (1 - f); }   /* 0 .. 1 */
/* a room's size as dug so far */
static void room_now(int i, float *rx, float *ry) { const float o = room_open(i); *rx = N[i].rx * (0.3f + 0.7f * o); *ry = N[i].ry * (0.45f + 0.55f * o); }
/* the tunnel's end as dug so far (its face) */
static void tun_end(int i, float *x, float *y) {
    const int p = PLAN[i].parent; const float f = tun_frac(i), u = f > 0 ? clampf(g_dig[i] / f, 0, 1) : 1;
    *x = N[p].x + (N[i].x - N[p].x) * u; *y = N[p].y + (N[i].y - N[p].y) * u;
}
static int role_node(int role) { for (int i = 0; i < g_nn; i++) if (PLAN[i].role == role) return i; return -1; }
/* the dug room for a role, else the deepest dug one (the store is dug first), else the first shaft */
static int room_for(int role) {
    const int r = role_node(role);
    if (r >= 0 && usable(r)) return r;
    int best = -1;
    for (int i = 0; i < g_nn; i++) if (is_room(i) && usable(i) && (best < 0 || N[i].y > N[best].y)) best = i;
    return best >= 0 ? best : 1;
}
/* the faces being dug: the first two nodes in the plan not yet dug whose parent is reachable */
static int frontiers(int *out, int max) {
    int n = 0;
    for (int i = 1; i < g_nn && n < max; i++) if (g_dig[i] < 1 && reachable(PLAN[i].parent)) out[n++] = i;
    return n;
}
float ants_dug(void) { float s = 0; for (int i = 1; i < N_NODE; i++) s += g_dig[i]; return s / (N_NODE - 1); }   /* (the plan's own) */
static float grown_dug(void) { float s = 0; for (int i = N_NODE; i < g_nn; i++) s += g_dig[i]; return s; }      /* (the branches', in nodes) */
void ants_dig_to(float frac) {
    layout();
    g_nn = N_NODE; g_full = false; for (int i = N_NODE; i < N_MAX; i++) g_dig[i] = 0;   /* (the plan's own: no branches grown on) */
    frac = clampf(frac, 0, 1);
    float want = frac * (N_NODE - 1);                                 /* in the plan's order, as the colony digs */
    g_dig[0] = 1;
    for (int i = 1; i < N_NODE; i++) { g_dig[i] = clampf(want, 0, 1); want -= g_dig[i]; }
    if (g_dig[1] < 1) g_dig[1] = 1;                                    /* (the first shaft is always there) */
}

/* THE PLAN GROWS ON (phase 2): with every tunnel and chamber of the plan dug, the colony goes on. A new tunnel branches
 * from one of the deepest places dug (now and then ending in a small side chamber) out into soil that no tunnel or room
 * comes near, and is dug as the plan's own were; only when it is through does the next branch start. When the soil has
 * no room for another (or the plan is N_MAX nodes), the farm is full. The branches are kept in the save */
#define GROW_TRIES 30
static float pt_seg(float px, float py, float ax, float ay, float bx, float by) {   /* a point's distance from a segment */
    const float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    const float u = l2 > 0 ? clampf(((px - ax) * dx + (py - ay) * dy) / l2, 0, 1) : 0;
    const float ex = ax + dx * u - px, ey = ay + dy * u - py;
    return sqrtf(ex * ex + ey * ey);
}
/* is (qx, qy) at least gap clear of the plan's first n nodes - their tunnels and their rooms? A branch leaves from node
 * p: p's own tunnels are let off within near of it, and p's room (it leaves from its floor) */
static bool pt_clear(float qx, float qy, float gap, int n, int p, float near) {
    const bool by_p = p >= 0 && hypotf(qx - N[p].x, qy - N[p].y) < near;
    for (int i = 1; i < n; i++) {
        const int q = PLAN[i].parent;
        if (by_p && (i == p || q == p)) continue;
        if (pt_seg(qx, qy, N[q].x, N[q].y, N[i].x, N[i].y) < gap) return false;
        if (is_room(i) && i != p) {
            const float cy = N[i].y - N[i].ry * 0.45f, ex = (qx - N[i].x) / (N[i].rx + gap), ey = (qy - cy) / (N[i].ry + gap);
            if (ex * ex + ey * ey < 1) return false;
        }
    }
    return true;
}
/* a branch from p to (x, y), a room (rx, ry) at its end if rx > 0: inside the soil, and clear of the first n nodes */
static bool branch_fits(int n, int p, float x, float y, float rx, float ry) {
    const float k = L.k, gap = TUN_W * k * 2.0f, sw = L.sx1 - L.sx0, sh = soil_h();
    if (x - rx - TUN_W * k < L.sx0 + 0.08f * sw || x + rx + TUN_W * k > L.sx1 - 0.08f * sw) return false;
    if (y - 1.45f * ry - TUN_W * k < L.surf + 0.12f * sh || y + 0.55f * ry + TUN_W * k > L.floor_y - 0.03f * sh) return false;
    const float len = hypotf(x - N[p].x, y - N[p].y);
    if (len < 34 * k) return false;
    {   const float a = atan2f(y - N[p].y, x - N[p].x);                     /* away from p's own tunnels: 50 degrees or more */
        for (int i = 1; i < n; i++) {
            const int o = i == p ? PLAN[p].parent : PLAN[i].parent == p ? i : -1;
            if (o < 0) continue;
            float d = fabsf(atan2f(N[o].y - N[p].y, N[o].x - N[p].x) - a);
            if (d > (float)M_PI) d = 2 * (float)M_PI - d;
            if (d < 0.87f) return false;
        } }
    const int steps = (int)(len / (3 * k)) + 1;
    for (int j = 1; j <= steps; j++) {                                     /* along the tunnel */
        const float u = (float)j / steps;
        if (!pt_clear(N[p].x + (x - N[p].x) * u, N[p].y + (y - N[p].y) * u, gap, n, p, gap * 1.4f)) return false;
    }
    if (rx > 0)                                                            /* round its room */
        for (int j = 0; j < 20; j++) {
            const float a = j * (float)M_PI / 10, cy = y - ry * 0.45f;
            if (!pt_clear(x + cosf(a) * rx, cy + sinf(a) * ry, gap, n, -1, 0)) return false;
        }
    return true;
}
static bool grow(void) {
    if (g_full || g_nn >= N_MAX) return false;
    int order[N_MAX], no = 0;                                              /* the places dug, deepest first */
    for (int i = 1; i < g_nn; i++) if (usable(i)) {
        int j = no++;
        while (j > 0 && N[order[j - 1]].y < N[i].y) { order[j] = order[j - 1]; j--; }
        order[j] = i;
    }
    const float ue = EN_LO + (EN_HI - EN_LO) * g_entr_u, s = ue <= 0.5f ? 1.0f : -1.0f;
    const float sw = L.sx1 - L.sx0, sh = soil_h() * 0.94f, rs = WIDE_FARM ? 0.8f : 1.0f;
    for (int room = rnd() < 0.5f; room >= 0; room--)
        for (int o = 0; o < no; o++) {
            const int p = order[o];
            for (int tr = 0; tr < GROW_TRIES; tr++) {
                const float x = N[p].x + (rnd() < 0.5f ? -1 : 1) * rndr(0.10f, 0.30f) * sw, y = N[p].y + rndr(-0.05f, 0.12f) * sh;
                const float rx = room ? rndr(0.055f, 0.075f) * ROOM_W * L.k : 0, ry = room ? rndr(0.022f, 0.028f) * ROOM_H * L.k * rs : 0;
                if (!branch_fits(g_nn, p, x, y, rx, ry)) continue;
                plan_t *q = &PLAN[g_nn];
                const float v = (y - L.surf) / sh;
                q->parent = p; q->role = room ? R_SIDE : R_NONE;
                q->du = ((x - L.sx0) / sw - ue) * s; q->v = WIDE_FARM ? (v - 0.08f) / 0.92f : v;
                q->rx = room ? rx / (ROOM_W * L.k) : 0; q->ry = room ? ry / (ROOM_H * L.k * rs) : 0;
                g_dig[g_nn++] = 0;
                plan_layout();
                return true;
            }
        }
    g_full = true;
    return false;
}
/* the farm's own test calls: the plan's size now; dig everything and grow until full; every branch clear of those before it */
int ants_nodes(void) { layout(); return g_nn; }
int ants_grow_all(void) {
    layout();
    for (;;) { for (int i = 0; i < g_nn; i++) g_dig[i] = 1; if (!grow()) break; }
    for (int i = 0; i < g_nn; i++) g_dig[i] = 1;
    return g_nn;
}
bool ants_plan_clear(void) {
    layout();
    for (int i = N_NODE; i < g_nn; i++) {
        const int p = PLAN[i].parent;
        if (p < 0 || p >= i || !branch_fits(i, p, N[i].x, N[i].y, N[i].rx, N[i].ry)) return false;
    }
    return true;
}

/* THE SURFACE: the soil's top, a little uneven, and the spoil heap round the entrance growing as the colony digs */
static float heap_amt(void) { return fminf(1.4f, ants_dug() + 0.025f * grown_dug()); }   /* (the branches add to it, a little) */
static float heap_h(void) { return (3 + 13 * heap_amt()) * L.k; }
static float heap_w(void) { return (20 + 34 * heap_amt()) * L.k; }
static float surf_at(float x) {
    const float k = L.k;
    float y = L.surf + 1.2f * k * sinf(x * 0.05f / k) + 0.7f * k * sinf(x * 0.13f / k + 1.0f);
    const float d = fabsf(x - N[0].x), w = heap_w();
    if (d < w) y -= heap_h() * (0.5f + 0.5f * cosf((float)M_PI * d / w));
    return y;
}
float ants_surface_y(float x) { layout(); return surf_at(x); }

/* places on the surface, as shares of the soil's width */
static float sx_at(float u) { return L.sx0 + (L.sx1 - L.sx0) * u; }
#define U_MIDDEN  0.06f
#define U_FEEDER  0.17f
#define U_SEEDS   0.235f
#define U_SUGAR   0.28f
#define U_MOSS    0.40f
#define U_TWIG    0.60f
#define U_SPONGE  0.70f
#define U_TUBE0   0.76f
#define U_TUBE1   0.95f
static float feeder_x(void) { return sx_at(U_FEEDER); }
static float tube_x0(void)  { return sx_at(U_TUBE0); }      /* the cotton's end */
static float tube_x1(void)  { return sx_at(U_TUBE1); }
static float seeds_x(void)  { return sx_at(U_SEEDS); }
/* the twig (the shop's): leaning on the surface, its foot right, its top left */
static void twig_ends(float *x0, float *y0, float *x1, float *y1) { *x0 = sx_at(U_TWIG); *y0 = surf_at(*x0); *x1 = *x0 - 34 * L.k; *y1 = *y0 - 40 * L.k; }

/* ---- the ants ------------------------------------------------------------------------------------------------ */

enum { LOC_SURF, LOC_NODE, LOC_SEG, LOC_FINGER, LOC_TWIG };          /* where an ant is: on the surface, in a node (a room or a
                                                                         junction), in a tunnel being dug (at its face), on the
                                                                         keeper's finger, on the twig */
enum { ACT_STAND, ACT_EAT, ACT_DRINK, ACT_SLEEP, ACT_GROOM, ACT_DIG, ACT_TEND, ACT_GREET, ACT_PUSH, ACT_NIBBLE, ACT_CLING, ACT_PICK };
enum { JOB_NONE, JOB_HAUL_GET, JOB_HAUL_DROP, JOB_STOCK, JOB_SEED_GET };   /* a two-leg errand: to the face for a grain, then the
                                                                         heap; the feeder's crumb (or a seed from the dish) down
                                                                         to the store */
enum { CARRY_NONE, CARRY_GRAIN, CARRY_FOOD, CARRY_SEED };
#define MAXP 24
#define ANT_UP 3.3f          /* the feet below the body's middle (x the ant's scale) */

typedef struct { float x, y; bool surf; } pt_t;
typedef struct {
    bool     init;
    uint32_t uid;
    float    x, y;               /* the body's middle */
    int8_t   face;               /* +1 right, -1 left */
    float    ang;                /* the body's tilt (radians, after the facing) */
    int      loc, node;          /* where it is (LOC_*), and the node (LOC_NODE, LOC_SEG) */
    bool     walking;
    pt_t     p[MAXP]; int np, pi; /* the walk: its points, the one it is heading for */
    int      to_loc, to_node;    /* the walk's end */
    int      act, goal, job, carry, seat;
    int8_t   face_at;            /* the way to face on arrival (0: as it walked) */
    float    dwell, anim, step, speed, nest_s, dig_snd;
} ant_t;
static ant_t A[N_FISH_SLOTS];

/* ---- THE CHORES ---- */
#define DROP_MAX 64
#define HONEY_PER_SIP 0.02f                  /* 50 sips to a full cap */
#define WATER_PER_S   0.0025f                /* 400 s of drinking to a full tube */
#define FROM_YOU_SIPS 4                      /* a refill is a feeding: its first sips are meals from you */
#define STORE_MAX     24
/* THE SEEDS (phase 2, the shop's): a jar lid of grass seeds on the top. The harvesters (the slender family: pavement
 * ants, harvesters, fire ants) carry them down to the store, one at a time; the others now and then. A stored seed is a
 * meal; a tap on the lid fills it again */
#define SEED_DISH      12
#define SEED_STORE_MAX 24
static struct { float honey, water; int n; float dx[DROP_MAX]; uint8_t kind[DROP_MAX]; int from_you; int stored; int seeds, seeds_stored; } C = { 1, 1, 0, {0}, {0}, 0, 0, SEED_DISH, 0 };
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

/* refuse on the surface: husks, bits of shell - the ants put it out; a stroke along the top tidies it */
static void drop_at(float x) {
    if (C.n >= DROP_MAX) return;
    C.dx[C.n] = clampf(x, L.sx0 + 5 * L.k, L.sx1 - 5 * L.k);
    C.kind[C.n] = (uint8_t)(rnd() * 3);
    C.n++;
}

void cage_set_on(bool on) { g_on = on; if (!on) memset(A, 0, sizeof A); }
bool cage_on(void) { return g_on; }
static float ant_scale(const fish_t *f) { return L.k * 1.2f * (f->size > 0.45f ? f->size : 0.45f); }   /* (a grown ant ~20 px long on the 410 px farm) */
bool cage_bird_perched(int i) { return i >= 0 && i < N_FISH_SLOTS && A[i].init && !A[i].walking; }
void cage_bird_feet(int i, float *x, float *y) { *x = A[i].x; *y = A[i].y + ANT_UP * L.k * 0.6f; }
void cage_inside(float *x0, float *x1, float *top, float *floor_y) { layout(); *x0 = L.cl; *x1 = L.cr; *top = L.lid_b; *floor_y = L.floor_y; }
bool ants_ant_digging(int i) { return i >= 0 && i < N_FISH_SLOTS && A[i].init && !A[i].walking && A[i].act == ACT_DIG; }
bool ants_ant_carrying(int i) { return i >= 0 && i < N_FISH_SLOTS && A[i].init && A[i].carry != CARRY_NONE; }
int  ants_stored(void) { return C.stored; }

/* THE GRASS (the tank's grass beds): tufts growing from the surface, the 4th the shop's clover. An ant at a tuft's foot
 * nibbles its seeds (it feeds a little, the tuft gets shorter); the scissors trim them */
#define GRASS_N      4
#define GRASS_LEN0   0.02f     /* a tuft's height at growth 0, of TANK_H ... */
#define GRASS_LEN1   0.11f     /* ... and what a bed's whole growth adds */
#define GRASS_PECK_S 0.004f
#define GRASS_FEED_S 0.05f
static float grass_x(int m) { static const float U[GRASS_N] = { 0.33f, 0.52f, 0.86f, 0.46f }; return sx_at(U[m]); }
static float grass_len(const tank_t *t, int m) { if (m >= tank_veg_beds(t)) return 0; return (GRASS_LEN0 + GRASS_LEN1 * t->veg_growth[m]) * TANK_H; }
void cage_millet_spot(const tank_t *t, int m, float *x, float *top, float *len) {
    layout(); *x = grass_x(m); *len = grass_len(t, m); *top = surf_at(*x) - *len;   /* (top: the tuft's tip; it grows up from the surface) */
}

/* ---- THE SHOP: the tank's catalogue said of an ant farm. The same rows, prices, bits and saves ---- */
static const struct { const char *name, *w1, *w2; } ANT_ITEM[SD_ITEM_COUNT] = {
    /* 0 PLANT   */ { "CLOVER",      "A CLOVER PATCH TO NIBBLE,",  "ITS SEEDS FEED THE COLONY" },
    /* 1 SNAIL   */ { "SUGAR LUMP",  "A LUMP OF SUGAR ON TOP,",    "IT KEEPS THE COLONY CALM" },
    /* 2 CASTLE  */ { "TWIG",        "A TWIG TO CLIMB,",           "A LOOKOUT OVER THE FARM" },
    /* 3 CORAL   */ { "MOSS STONE",  "A STONE GROWN WITH MOSS,",   "IN A COLOUR OF YOUR OWN" },
    /* 4 CLUSTER */ { "SPONGE",      "A DAMP SPONGE ON TOP,",      "A SECOND PLACE TO DRINK" },
    /* 5 SHRIMP  */ { NULL, NULL, NULL },
    /* 6 URCHIN  */ { NULL, NULL, NULL },
    /* 7 SEAHORSE*/ { "MAGNIFIER",   "A MAGNIFYING GLASS,",        "TRUST GROWS TWICE AS FAST" },
    /* 8 PUMPKIN */ { NULL, NULL, NULL },
    /* 9 VOLCANO */ { "PEBBLE",      "A ROUND PEBBLE,",            "THEY HEAVE IT ALONG THE TOP" },
    /* 10 CRAB   */ { NULL, NULL, NULL },
    /* 11 OCTOPUS*/ { NULL, NULL, NULL },
    /* 12 TREE   */ { "SEEDS",       "A LID OF GRASS SEEDS,",      "THE HARVESTERS STORE THEM" },
};
enum { IT_CLOVER = 0, IT_SUGAR = 1, IT_TWIG = 2, IT_MOSS = 3, IT_SPONGE = 4, IT_LENS = 7, IT_PEBBLE = 9, IT_SEEDS = 12 };
const sd_item_t *cage_item(int i) {
    static sd_item_t it[SD_ITEM_COUNT];
    if (i < 0 || i >= SD_ITEM_COUNT) return NULL;
    if (!g_on) return &SD_ITEMS[i];
    if (!ANT_ITEM[i].name) return NULL;
    it[i] = SD_ITEMS[i]; it[i].name = ANT_ITEM[i].name; it[i].words = ANT_ITEM[i].w1; it[i].words2 = ANT_ITEM[i].w2;
    return &it[i];
}
bool cage_item_hidden(int i) { return g_on && i >= 0 && i < SD_ITEM_COUNT && !ANT_ITEM[i].name; }
static bool has(const tank_t *t, int i) { return (t->sd_unlocks & SD_ITEMS[i].bit) && !(t->sd_shelved & SD_ITEMS[i].bit); }
static bool harvester(const fish_t *f) { return f->shape % SHAPE_N == SHAPE_SLENDER; }
/* an ant off to the seed dish: a harvester most times, another now and then - while the dish has seeds and the store room */
static bool seeds_wanted(const tank_t *t, const fish_t *f) {
    return has(t, IT_SEEDS) && C.seeds > 0 && C.seeds_stored < SEED_STORE_MAX && usable(role_node(R_STORE)) && rnd() < (harvester(f) ? 0.7f : 0.15f);
}
int ants_seeds(void) { return C.seeds; }
int ants_seeds_stored(void) { return C.seeds_stored; }

/* THE SOILS: the backgrounds, what fills the farm between its panes (the cage's walls, the tank's waters) */
static const struct { const char *name, *w1, *w2; uint32_t top, bot; } SOIL[BG_N] = {
    { "SAND",       "FINE PALE SAND,",       "THE FARM'S FIRST FILL",      0xe6d2a0, 0xc8a868 },
    { "LOAM",       "A RICH BROWN LOAM,",    "SOFT TO DIG",                0x9a7a54, 0x6a5038 },
    { "RED CLAY",   "A DEEP RED CLAY,",      "THE TUNNELS HOLD THEIR SHAPE", 0xc8805a, 0x925034 },
    { "GARDEN",     "DARK GARDEN SOIL,",     "AS UNDER A FLOWER BED",      0x6e5640, 0x463424 },
    { "BLUE GEL",   "A CLEAR BLUE GEL,",     "THE TUNNELS GLOW THROUGH",   0x9ad4f0, 0x5aa0d0 },
    { "GREEN GEL",  "A CLEAR GREEN GEL,",    "LIKE A LIME JELLY",          0xa8e4a8, 0x62b474 },
    { "DESERT",     "A WARM DESERT SAND,",   "THE HARVESTERS' OWN",        0xf0d4a4, 0xd8a670 },
    { "VOLCANIC",   "A BLACK VOLCANIC GRIT,", "THE ANTS STAND OUT",        0x60605e, 0x363638 },
    { "CHALK",      "A WHITE CHALK,",        "BRIGHT AS A CLIFF",          0xf2eee2, 0xccc6b6 },
    { "PEAT",       "A DARK SOFT PEAT,",     "FROM AN OLD BOG",            0x54402e, 0x2e2218 },
    { "GOLD SAND",  "A GOLDEN SAND,",        "LIKE A SUNNY BEACH",         0xf0d274, 0xcc9c3c },
};
const char *cage_bg_name(int bg) { return SOIL[(unsigned)bg < BG_N ? bg : 0].name; }
void cage_bg_words(int bg, const char **l1, const char **l2) { bg = (unsigned)bg < BG_N ? bg : 0; *l1 = SOIL[bg].w1; *l2 = SOIL[bg].w2; }
static bool gel(int bg) { return bg == 4 || bg == 5; }

/* the pebble (the shop's): it rolls when an ant heaves it */
static float g_peb_x = -1, g_peb_v, g_peb_spin;
static void pebble_tick(float dt) {
    if (g_peb_x < 0) g_peb_x = sx_at(0.50f);
    g_peb_x += g_peb_v * dt; g_peb_spin += g_peb_v * dt / (4 * L.k);
    g_peb_v *= expf(-2.2f * dt);
    const float lo = L.sx0 + 8 * L.k, hi = tube_x0() - 6 * L.k;
    if (g_peb_x < lo) { g_peb_x = lo; g_peb_v = fabsf(g_peb_v) * 0.4f; }
    if (g_peb_x > hi) { g_peb_x = hi; g_peb_v = -fabsf(g_peb_v) * 0.4f; }
}

/* THE NURSERY (breeding): the courting pair goes to the nursery together; the spawning (progression.c's) has them
 * side by side by the egg pile - tank.c counts the dance there (cage_nest_site) - and eggs appear.
 * THE BROOD IN STAGES (phase 2): the young ant is born an EGG in the nursery, hatches a LARVA that grows as the nurses
 * feed it, spins a COCOON (the pupa), and comes out a CALLOW - pale, still soft - that stays a little before it walks
 * out to work. The nurses (the ants tending the nursery) go to the brood; the brood is fed by them, never hungry */
#define EGG_S    40.0f
#define LARVA_S  120.0f
#define PUPA_S   90.0f
#define CALLOW_S 30.0f
#define NEST_S   (EGG_S + LARVA_S + PUPA_S + CALLOW_S)
enum { BROOD_NONE, BROOD_EGG, BROOD_LARVA, BROOD_PUPA, BROOD_CALLOW };
static float g_since_spawn = 1e9f, g_eggs;
static struct { uint32_t uid; float nest_s; } g_brood_kept[N_FISH_SLOTS];   /* the brood as loaded, taken up as each ant starts */
static int brood_of(const ant_t *a) {
    if (a->nest_s <= 0) return BROOD_NONE;
    const float e = NEST_S - a->nest_s;
    return e < EGG_S ? BROOD_EGG : e < EGG_S + LARVA_S ? BROOD_LARVA : e < EGG_S + LARVA_S + PUPA_S ? BROOD_PUPA : BROOD_CALLOW;
}
static float larva_grown(const ant_t *a) { return clampf((NEST_S - a->nest_s - EGG_S) / LARVA_S, 0, 1); }
static int brood_any(int self) {                 /* one of the brood still in the nursery (egg, larva, cocoon), or -1 */
    int pick[N_FISH_SLOTS], n = 0;
    for (int j = 0; j < N_FISH_SLOTS; j++) if (j != self && A[j].init && brood_of(&A[j]) >= BROOD_EGG && brood_of(&A[j]) <= BROOD_PUPA) pick[n++] = j;
    return n ? pick[(int)(rnd() * n) % n] : -1;
}
bool ants_ant_nursing(int i) {                    /* (tests) at the nursery's brood, tending it */
    if (i < 0 || i >= N_FISH_SLOTS || !A[i].init || A[i].walking || A[i].act != ACT_TEND || A[i].nest_s > 0 || A[i].loc != LOC_NODE) return false;
    for (int j = 0; j < N_FISH_SLOTS; j++)
        if (j != i && A[j].init && A[j].nest_s > 0 && A[j].node == A[i].node && fabsf(A[j].x - A[i].x) < 14 * L.k) return true;
    return false;
}
int ants_brood_stage(int i) { return i >= 0 && i < N_FISH_SLOTS && A[i].init ? brood_of(&A[i]) : BROOD_NONE; }

/* THE FINGER (hand-taming): a finger held still in the air over the soil for FINGER_AFTER_S is a place for up to
 * FINGER_SEATS ants that trust the keeper FINGER_TRUST or more and are not too hungry: they climb onto it, one each
 * side; it lifts, they climb down */
#define FINGER_AFTER_S  2.7f
#define FINGER_TRUST    6.0f
#define FINGER_HUNGER   7.5f
#define FINGER_SEATS    2
static bool g_finger; static float g_finger_x, g_finger_y;
static bool finger_ok(float x, float y) {
    return x > L.sx0 + 14 * L.k && x < tube_x0() - 8 * L.k && y > L.lid_b + 22 * L.k && y < surf_at(x) + 12 * L.k;
}
static float finger_tip(void) { return fminf(g_finger_y, surf_at(g_finger_x) - 12 * L.k); }

/* ---- the walks --------------------------------------------------------------------------------------------- */

static float floor_of(int i) { return N[i].y + 1.5f * L.k; }          /* a room's floor (an ant's feet) */
/* a node's anchor in the tree (where a walk leaves it for the tunnels): the surface's is the entrance */
static int anchor(int loc, int node) { return loc == LOC_NODE ? node : loc == LOC_SEG ? PLAN[node].parent : 0; }
static void addp(ant_t *a, float x, float y, bool surf) {
    if (a->np >= MAXP) return;
    if (a->np > 0 && fabsf(a->p[a->np - 1].x - x) < 0.3f && fabsf(a->p[a->np - 1].y - y) < 0.3f) return;
    a->p[a->np].x = x; a->p[a->np].y = y; a->p[a->np].surf = surf; a->np++;
}
static void addn(ant_t *a, int n) { addp(a, N[n].x, N[n].y, false); }
static void finger_seat(int seat, float s, float *x, float *y) {
    const float side = seat == 0 ? -1.0f : 1.0f;
    *x = g_finger_x + side * (4.5f * L.k + ANT_UP * s * 0.8f); *y = finger_tip() - 3 * L.k - 9 * s;
}
/* a walk from where the ant is to (loc, node) at x (the surface, a room's floor) - through the tunnels, up to their
 * common node and down again. The walk's points are the tunnels' middles; on the surface they follow its rise */
static void walk_to(ant_t *a, const fish_t *f, int loc, int node, float x) {
    const float s = ant_scale(f), up = ANT_UP * s;
    a->np = 0; a->pi = 0;
    int fl = a->loc;
    if (fl == LOC_FINGER) { addp(a, a->x, surf_at(a->x) - up, true); fl = LOC_SURF; }   /* (down to the surface first) */
    if (fl == LOC_TWIG) { float x0, y0, x1, y1; twig_ends(&x0, &y0, &x1, &y1); addp(a, x0, y0 - up, true); fl = LOC_SURF; }
    const int target_on_top = loc == LOC_SURF || loc == LOC_FINGER || loc == LOC_TWIG;
    if (!(fl == LOC_SURF && target_on_top)) {
        /* out of where it is */
        if (fl == LOC_SURF) { addp(a, N[0].x, surf_at(N[0].x) - up, true); addn(a, 0); }
        else if (fl == LOC_NODE) { if (is_room(a->node)) addp(a, N[a->node].x, floor_of(a->node) - up, false); addn(a, a->node); }
        else if (fl == LOC_SEG) addn(a, PLAN[a->node].parent);
        /* through the tree: up from one anchor to the common node, down to the other */
        const int ka = anchor(fl, a->node), kb = target_on_top ? 0 : anchor(loc, node);
        int up_a[N_MAX], na = 0, up_b[N_MAX], nb = 0;
        for (int n = ka; n >= 0; n = PLAN[n].parent) up_a[na++] = n;
        for (int n = kb; n >= 0; n = PLAN[n].parent) up_b[nb++] = n;
        int lca = 0;
        for (int i = 0; i < na; i++) { bool in_b = false; for (int j = 0; j < nb; j++) if (up_b[j] == up_a[i]) in_b = true; if (in_b) { lca = up_a[i]; break; } }
        for (int i = 0; i < na; i++) { addn(a, up_a[i]); if (up_a[i] == lca) break; }
        int j0 = 0; while (j0 < nb && up_b[j0] != lca) j0++;
        for (int j = j0 - 1; j >= 0; j--) addn(a, up_b[j]);
        if (target_on_top) addp(a, N[0].x, surf_at(N[0].x) - up, true);
    }
    /* into where it goes */
    if (loc == LOC_SURF) addp(a, x, surf_at(x) - up, true);
    else if (loc == LOC_FINGER) { float fx, fy; finger_seat(a->seat, s, &fx, &fy); addp(a, fx, surf_at(fx) - up, true); addp(a, fx, fy, false); }
    else if (loc == LOC_TWIG) { float x0, y0, x1, y1; twig_ends(&x0, &y0, &x1, &y1); addp(a, x0, y0 - up, true);
                                const float u = 0.85f; addp(a, x0 + (x1 - x0) * u, y0 + (y1 - y0) * u - up, false); }
    else if (loc == LOC_NODE) { if (is_room(node)) addp(a, x, floor_of(node) - up, false); else addn(a, node); }
    else if (loc == LOC_SEG) { float ex, ey; tun_end(node, &ex, &ey); const int p = PLAN[node].parent;
                               const float dx = ex - N[p].x, dy = ey - N[p].y, d = sqrtf(dx * dx + dy * dy) + 1e-3f, back = fminf(5 * s, d * 0.5f);
                               addp(a, ex - dx / d * back, ey - dy / d * back, false); }
    a->to_loc = loc; a->to_node = node;
    a->walking = a->np > 0; a->act = ACT_STAND;
    if (!a->walking) { a->loc = loc; a->node = node; }
}

/* a free x on the surface near want (the others' spots kept apart) */
static float surf_spot(const tank_t *t, int self, float want, float gap) {
    for (int n = 0; n < 10; n++) {
        const float x = clampf(want + (n & 1 ? 1 : -1) * gap * (float)((n + 1) / 2), L.sx0 + 8 * L.k, L.sx1 - 8 * L.k);
        bool free_ = true;
        for (int j = 0; j < N_FISH_SLOTS; j++) {
            if (j == self || !tank_swims(t, j) || !A[j].init) continue;
            const int jl = A[j].walking ? A[j].to_loc : A[j].loc;
            const float jx = A[j].walking ? A[j].p[A[j].np - 1].x : A[j].x;
            if (jl == LOC_SURF && fabsf(jx - x) < gap) free_ = false;
        }
        if (free_) return x;
    }
    return want;
}
static float room_spot(int node, float want) {
    float rx, ry; room_now(node, &rx, &ry); (void)ry;
    const float m = rx * 0.7f;
    return want < -1e8f ? N[node].x + rndr(-m, m) : clampf(want, N[node].x - m, N[node].x + m);
}

/* what the goal asks of an ant: a place, and what it does there */
static void choose(const tank_t *t, int i) {
    ant_t *a = &A[i];
    const fish_t *f = &t->fish[i];
    const float k = L.k;
    int loc = LOC_SURF, node = 0, act = ACT_STAND, job = JOB_NONE; float x = sx_at(rnd()); int8_t face = 0;
    int fr[2]; const int nf = frontiers(fr, 2);
    switch ((int)f->goal.id) {
    case GOAL_SEEK_FOOD: {
        int best = -1; float bd = 1e9f;
        for (int q = 0; q < MAX_FOOD; q++)
            if (t->food[q].alive && t->food[q].age > 0.5f && t->food[q].y >= surf_at(t->food[q].x) - 3 * k) { const float d = fabsf(t->food[q].x - a->x); if (d < bd) { bd = d; best = q; } }
        if (best >= 0) { x = t->food[best].x; act = ACT_EAT; break; }                          /* a crumb on the top */
        if (harvester(f) && C.seeds_stored > 0 && usable(role_node(R_STORE)) && rnd() < 0.4f) { loc = LOC_NODE; node = role_node(R_STORE); x = room_spot(node, -1e9f); act = ACT_EAT; break; }   /* (its seeds) */
        if (C.honey > 0.01f) { x = surf_spot(t, i, feeder_x() + (rnd() < 0.5f ? -1 : 1) * 11 * k, 8 * k); face = x < feeder_x() ? 1 : -1; act = ACT_EAT; break; }
        if ((C.stored > 0 || C.seeds_stored > 0) && usable(role_node(R_STORE))) { loc = LOC_NODE; node = role_node(R_STORE); x = room_spot(node, -1e9f); act = ACT_EAT; break; }
        for (int m = 0; m < GRASS_N; m++) if (grass_len(t, m) > 0.04f * TANK_H) { x = grass_x(m) + (rnd() < 0.5f ? -1 : 1) * 4 * k; face = x < grass_x(m) ? 1 : -1; act = ACT_NIBBLE; break; }
        if (act == ACT_STAND) { x = surf_spot(t, i, feeder_x() + 11 * k, 8 * k); face = -1; act = ACT_EAT; }   /* (at the empty cap: it waits) */
        break; }
    case GOAL_VISIT_BUBBLES:
        if (has(t, IT_SPONGE) && rnd() < 0.5f) { x = surf_spot(t, i, sx_at(U_SPONGE) - 9 * k, 7 * k); face = 1; act = ACT_DRINK; break; }
        x = surf_spot(t, i, tube_x0() - 5 * k, 7 * k); face = 1; act = ACT_DRINK; break;   /* the water tube's cotton */
    case GOAL_FOLLOW_FRIEND: {
        int best = -1; float bd = 1e9f;
        for (int j = 0; j < N_FISH_SLOTS; j++) {
            if (j == i || !tank_swims(t, j) || !A[j].init || A[j].walking || A[j].loc == LOC_FINGER || A[j].loc == LOC_TWIG) continue;
            const float d = fabsf(A[j].x - a->x) + fabsf(A[j].y - a->y);
            if (d < bd) { bd = d; best = j; }
        }
        if (best >= 0) {
            const ant_t *b = &A[best];
            loc = b->loc == LOC_SEG ? LOC_NODE : b->loc; node = b->loc == LOC_SEG ? PLAN[b->node].parent : b->node;
            x = b->x + (rnd() < 0.5f ? -1 : 1) * 9 * k;
            if (loc == LOC_NODE && is_room(node)) x = room_spot(node, x);
            face = b->x > x ? 1 : -1; act = ACT_GREET;
        } else { loc = LOC_NODE; node = room_for(R_REST); x = room_spot(node, -1e9f); }
        break; }
    case GOAL_INSPECT_REEF: {
        const int b = brood_any(i);                                                              /* a nurse: to the brood */
        if (b >= 0 && rnd() < 0.6f) { loc = LOC_NODE; node = A[b].node; x = room_spot(node, A[b].x + (rnd() < 0.5f ? -1 : 1) * 8 * k); face = x < A[b].x ? 1 : -1; act = ACT_TEND; break; }
        const float r = rnd();
        if (r < 0.2f && has(t, IT_TWIG)) { loc = LOC_TWIG; act = ACT_STAND; break; }
        if (r < 0.3f && has(t, IT_MOSS)) { x = sx_at(U_MOSS) + 10 * k; face = -1; act = ACT_GROOM; break; }
        if (r < 0.65f) { loc = LOC_NODE; node = room_for(R_QUEEN); x = room_spot(node, N[node].x + (rnd() < 0.5f ? -1 : 1) * 12 * k); face = x < N[node].x ? 1 : -1; act = ACT_GROOM; break; }
        loc = LOC_NODE; node = room_for(R_NURSERY); x = room_spot(node, -1e9f); act = ACT_TEND; break; }
    case GOAL_REST:
        loc = LOC_NODE; node = room_for(R_REST); x = room_spot(node, -1e9f); act = ACT_SLEEP; break;
    case GOAL_DART_PLAY:
        if (seeds_wanted(t, f)) { x = surf_spot(t, i, seeds_x() + (rnd() < 0.5f ? -1 : 1) * 8 * k, 6 * k); face = x < seeds_x() ? 1 : -1; act = ACT_PICK; job = JOB_SEED_GET; break; }   /* a seed for the store */
        if (has(t, IT_PEBBLE) && rnd() < 0.4f) { pebble_tick(0); x = g_peb_x + (rnd() < 0.5f ? -1 : 1) * 8 * k; face = g_peb_x > x ? 1 : -1; act = ACT_PUSH; break; }
        if (nf > 0) { loc = LOC_SEG; node = fr[(int)(rnd() * nf) % nf]; act = ACT_DIG; job = JOB_HAUL_GET; break; }   /* a grain for the heap */
        x = sx_at(rndr(0.1f, 0.9f)); break;                                                                      /* a run along the top */
    case GOAL_EXPLORE: default:
        if (rnd() < (harvester(f) ? 0.5f : 0.3f) && seeds_wanted(t, f)) { x = surf_spot(t, i, seeds_x() + (rnd() < 0.5f ? -1 : 1) * 8 * k, 6 * k); face = x < seeds_x() ? 1 : -1; act = ACT_PICK; job = JOB_SEED_GET; break; }
        if (nf > 0 && rnd() < 0.65f) { loc = LOC_SEG; node = fr[(int)(rnd() * nf) % nf]; act = ACT_DIG; break; }  /* dig */
        if (has(t, IT_TWIG) && rnd() < 0.2f) { loc = LOC_TWIG; break; }
        if (has(t, IT_PEBBLE) && rnd() < 0.25f) { pebble_tick(0); x = g_peb_x + (rnd() < 0.5f ? -1 : 1) * 8 * k; face = g_peb_x > x ? 1 : -1; act = ACT_PUSH; break; }   /* the pebble */
        if (rnd() < 0.5f) { x = sx_at(rndr(0.08f, 0.92f)); break; }                                                 /* the top */
        {   int pick[N_MAX], np = 0; for (int n = 1; n < g_nn; n++) if (usable(n)) pick[np++] = n;              /* a dug place below */
            if (np) { loc = LOC_NODE; node = pick[(int)(rnd() * np) % np]; x = is_room(node) ? room_spot(node, -1e9f) : N[node].x; } }
        break;
    }
    /* a room being dug (its tunnel done): dig its walls from inside it */
    if (loc == LOC_SEG && g_dig[node] >= tun_frac(node) - 1e-4f) { loc = LOC_NODE; x = room_spot(node, N[node].x + (rnd() < 0.5f ? -1 : 1) * 1e4f); face = x > N[node].x ? 1 : -1; }
    if (loc == LOC_SURF && a->loc == LOC_SURF && fabsf(x - a->x) > 60 * k && rnd() < 0.08f) hear(SND_PATTER, 244 + (int)(rnd() * 30));   /* (feet, along the top) */
    walk_to(a, f, loc, node, x);
    a->goal = (int)f->goal.id; a->job = job; a->face_at = face;
    a->act = act;                             /* (what it will do on arrival: walking shows it walking) */
}

static float dwell_for(int goal, int act) {
    if (act == ACT_DIG) return rndr(8, 16);
    switch (goal) {
    case GOAL_EXPLORE:    return rndr(3, 7);
    case GOAL_DART_PLAY:  return rndr(1.5f, 3.5f);
    case GOAL_REST:       return rndr(20, 40);
    default:              return rndr(6, 12);
    }
}

static void arrive(tank_t *t, int i) {
    ant_t *a = &A[i];
    a->walking = false; a->loc = a->to_loc; a->node = a->to_node;
    if (a->face_at) a->face = a->face_at;
    a->dwell = dwell_for(a->goal, a->act);
    if (a->job == JOB_HAUL_GET) a->dwell = rndr(1.5f, 2.5f);           /* a grain, quickly */
    if (a->job == JOB_SEED_GET) a->dwell = rndr(1.2f, 2.2f);           /* a seed picked from the lid */
    if (a->job == JOB_HAUL_DROP) {                                      /* the grain onto the heap */
        a->carry = CARRY_NONE; a->job = JOB_NONE; a->act = ACT_STAND; a->dwell = rndr(0.5f, 1.5f);
    }
    if (a->job == JOB_STOCK) {                                          /* the crumb into the store */
        if (a->carry == CARRY_FOOD && C.stored < STORE_MAX) C.stored++;
        if (a->carry == CARRY_SEED && C.seeds_stored < SEED_STORE_MAX) C.seeds_stored++;
        a->carry = CARRY_NONE; a->job = JOB_NONE; a->act = ACT_STAND; a->dwell = rndr(1, 3);
    }
    if (a->act == ACT_PUSH && has(t, IT_PEBBLE) && fabsf(a->x - g_peb_x) < 14 * L.k) { g_peb_v = (g_peb_x >= a->x ? 1 : -1) * rndr(25, 45) * L.k; hear(SND_KNOCK, 236 + (int)(rnd() * 40)); }
    if (a->loc == LOC_FINGER) { a->act = ACT_CLING; a->face = a->seat == 0 ? 1 : -1; }
    if (a->carry != CARRY_NONE && a->job == JOB_NONE) a->carry = CARRY_NONE;    /* (an errand given up: what it carried, dropped) */
}

static void ant_start(const tank_t *t, int i) {
    ant_t *a = &A[i];
    memset(a, 0, sizeof *a);
    a->init = true; a->uid = t->fish[i].uid;
    a->face = rnd() < 0.5f ? -1 : 1;
    const fish_t *f = &t->fish[i];
    const float s = ant_scale(f);
    if (rnd() < 0.5f) { a->loc = LOC_SURF; a->x = sx_at(rndr(0.15f, 0.85f)); a->y = surf_at(a->x) - ANT_UP * s; }
    else { a->loc = LOC_NODE; a->node = room_for(R_STORE); a->x = room_spot(a->node, -1e9f); a->y = floor_of(a->node) - ANT_UP * s; }
    a->goal = (int)f->goal.id;
    a->dwell = rndr(0.5f, 3); a->anim = rndr(0, 10);
    a->speed = (30 + 12 * rnd()) * L.k;
    g_drop_in[i] = rndr(40, 100);
}

/* the courting pair's places: side by side in the nursery (the tell), and by the egg pile (the spawning). False: ant i
 * goes its own way */
static int nest_node(void) { return room_for(R_NURSERY); }
static bool pair_place(const tank_t *t, int i, float *x, int8_t *face) {
    const int a = t->court_a, b = t->court_b;
    if ((i != a && i != b) || a < 0 || b < 0 || !tank_swims(t, a) || !tank_swims(t, b)) return false;
    if (t->fish[i].hunger >= 8.0f) return false;
    const int n = nest_node();
    if (t->spawning || (t->courting && t->court_active > 0 && !t->night)) {
        *x = N[n].x + (i == a ? -6.0f : 6.0f) * L.k; *face = i == a ? 1 : -1;
        return true;
    }
    return false;
}
void cage_nest_site(float *cx, float *cy, float *r) {
    layout();
    const int n = nest_node();
    *cx = N[n].x; *cy = floor_of(n) - 4 * L.k; *r = 24 * L.k;
}

static void face_and_tilt(ant_t *a, float dx, float dy) {
    if (fabsf(dx) > 0.25f * fabsf(dy) && fabsf(dx) > 1e-3f) a->face = dx > 0 ? 1 : -1;
    a->ang = a->face > 0 ? atan2f(dy, dx) : atan2f(-dy, -dx);
}

void cage_tick(tank_t *t, float dt) {
    if (!g_on) return;
    layout();
    g_clock += dt;
    if (g_dig[0] < 1 || g_dig[1] < 1) { g_dig[0] = 1; g_dig[1] = 1; }
    if (!g_full && g_nn < N_MAX) {                                      /* THE PLAN GROWS ON: all of it dug, a new branch */
        bool all = true; for (int i = 1; i < g_nn && all; i++) all = g_dig[i] >= 1;
        if (all) grow();
    }
    pebble_tick(dt);
    memset(t->algae, 0, sizeof t->algae);              /* (the farm's glass is never filmed: its mess is the refuse on top) */
    {   const float want = t->night ? 1.0f : 0.0f, step = dt / COVER_S;
        g_cover = g_cover < want ? fminf(want, g_cover + step) : fmaxf(want, g_cover - step); }
    C.water -= dt / (3 * 24 * 3600.0f); if (C.water < 0) C.water = 0;   /* a full tube dries in three days untouched */
    if (C.n > 30)                                                       /* a messy top: the colony a touch uneasy */
        for (int i = 0; i < N_FISH_SLOTS; i++) if (tank_swims(t, i)) t->fish[i].stress = fminf(10, t->fish[i].stress + 0.002f * dt * (C.n - 30) / 30.0f);
    for (int q = 0; q < MAX_FOOD; q++) {                                /* a crumb dropped in through the lid comes to rest on the soil */
        food_t *p = &t->food[q];
        if (!p->alive) continue;
        p->x = clampf(p->x, L.sx0 + 6 * L.k, L.sx1 - 6 * L.k);
        if (p->y < L.lid_b + 2 * L.k) p->y = L.lid_b + 2 * L.k;
        if (p->y > surf_at(p->x) - 1.5f * L.k) p->y = surf_at(p->x) - 1.5f * L.k;
    }
    if (t->spawning) { g_since_spawn = 0; g_eggs = t->spawn_danced >= 7 ? 2 : t->spawn_danced >= 2.5f ? 1 : 0; }
    else { g_since_spawn += dt; if (g_since_spawn > 4) g_eggs = 0; }
    {   const bool was = g_finger;                                     /* THE FINGER */
        g_finger = t->hold_time >= FINGER_AFTER_S && !t->night && !t->startled && finger_ok(t->hold_x, t->hold_y);
        if (g_finger && !was) { g_finger_x = t->hold_x; g_finger_y = t->hold_y; }
        if (g_finger && fabsf(t->hold_x - g_finger_x) + fabsf(t->hold_y - g_finger_y) > 6 * L.k) g_finger = false;
        int seated = 0; bool taken[FINGER_SEATS] = { false, false };
        for (int i = 0; i < N_FISH_SLOTS; i++) if (A[i].init && tank_swims(t, i) && (A[i].loc == LOC_FINGER || (A[i].walking && A[i].to_loc == LOC_FINGER))) {
            if (!g_finger) { if (!A[i].walking) choose(t, i); }          /* lifted: down they climb */
            else { seated++; if (A[i].seat >= 0 && A[i].seat < FINGER_SEATS) taken[A[i].seat] = true; }
        }
        while (g_finger && seated < FINGER_SEATS) {                       /* the most trusting comes first */
            int best = -1;
            for (int i = 0; i < N_FISH_SLOTS; i++) {
                if (!tank_swims(t, i) || !A[i].init || A[i].walking || A[i].loc == LOC_FINGER) continue;
                const fish_t *f = &t->fish[i];
                if (f->trust < FINGER_TRUST || f->hunger >= FINGER_HUNGER || f->stage < STAGE_JUV) continue;
                if (t->spawning && (i == t->court_a || i == t->court_b)) continue;
                if (best < 0 || f->trust > t->fish[best].trust) best = i;
            }
            if (best < 0) break;
            ant_t *a = &A[best];
            a->seat = taken[0] ? 1 : 0; taken[a->seat] = true;
            walk_to(a, &t->fish[best], LOC_FINGER, 0, g_finger_x);
            a->goal = (int)t->fish[best].goal.id; a->job = JOB_NONE; a->act = ACT_CLING; a->face_at = 0;
            hear(SND_PATTER, 270);
            seated++;
        }
    }
    for (int i = 0; i < N_FISH_SLOTS; i++) {
        ant_t *a = &A[i];
        if (!tank_swims(t, i)) { a->init = false; continue; }
        fish_t *f = &t->fish[i];
        if (!a->init || a->uid != f->uid) {
            ant_start(t, i);
            float nest = 0;
            if (g_since_spawn < 3 && f->stage == STAGE_FRY) { nest = NEST_S; g_eggs = 0; g_since_spawn = 1e9f; }   /* born of the spawning: an egg */
            for (int k = 0; k < N_FISH_SLOTS; k++)                       /* (brood as loaded: where it had got to) */
                if (g_brood_kept[k].uid && g_brood_kept[k].uid == f->uid) { nest = g_brood_kept[k].nest_s; g_brood_kept[k].uid = 0; }
            if (nest > 0) {                                              /* in the nursery, left of the queen's egg pile */
                const int n = nest_node(); int sib = 0;
                for (int j = 0; j < N_FISH_SLOTS; j++) if (j != i && A[j].init && A[j].nest_s > 0) sib++;
                a->loc = LOC_NODE; a->node = n; a->x = N[n].x - (15 + 6 * (sib % 3)) * L.k; a->y = floor_of(n) - ANT_UP * ant_scale(f);
                a->nest_s = nest; a->face = 1;
            }
        }
        a->anim += dt;
        const float s = ant_scale(f);
        if (a->walking) {                                                /* walking: along its points */
            float left = a->speed * dt * (t->night ? 0.6f : 1.0f) * (a->carry ? 0.8f : 1.0f);
            while (left > 0 && a->pi < a->np) {
                pt_t *p = &a->p[a->pi];
                const bool on_top = p->surf && (a->pi == 0 ? a->loc == LOC_SURF : a->p[a->pi - 1].surf);   /* (a stretch along the top) */
                const float ty = p->surf ? surf_at(p->x) - ANT_UP * s : p->y;
                const float dx = p->x - a->x, dy = ty - a->y, d = sqrtf(dx * dx + dy * dy);
                if (d > 0.01f) face_and_tilt(a, dx, dy);
                if (d <= left) { a->x = p->x; a->y = ty; left -= d; a->pi++; }
                else { a->x += dx / d * left; a->y += dy / d * left; left = 0; }
                if (on_top) a->y = surf_at(a->x) - ANT_UP * s;            /* (over the heap's rise) */
            }
            a->step += dt * a->speed / (2.2f * s) * (t->night ? 0.6f : 1.0f);
            if (a->to_loc == LOC_FINGER && a->pi == a->np - 1) a->face = a->seat == 0 ? 1 : -1;   /* (up the finger, its legs to it) */
            if (a->pi >= a->np) arrive(t, i);
        } else {                                                         /* at its place */
            const bool changed = (int)f->goal.id != a->goal;
            a->dwell -= dt;
            if (changed) { a->goal = (int)f->goal.id; a->dwell = fminf(a->dwell, rndr(0.2f, 1.2f)); }
            if (a->loc == LOC_SURF) { a->y = surf_at(a->x) - ANT_UP * s; const float sl = surf_at(a->x + 2) - surf_at(a->x - 2); a->ang = atan2f(sl * a->face, 4); }
            else if (a->loc == LOC_NODE && is_room(a->node)) a->ang = 0;
            else if (a->loc == LOC_FINGER) a->ang = a->face > 0 ? -(float)M_PI / 2 : (float)M_PI / 2;
            if (a->nest_s > 0) a->nest_s -= dt;
            float px; int8_t pf;
            const bool paired = pair_place(t, i, &px, &pf);
            if (paired) {                                                /* the pair: in the nursery together */
                const int n = nest_node();
                if (a->loc != LOC_NODE || a->node != n || fabsf(a->x - px) > 4 * L.k) { walk_to(a, f, LOC_NODE, n, px); a->act = ACT_TEND; a->job = JOB_NONE; a->face_at = pf; }
                else { a->face = pf; a->act = ACT_TEND; a->dwell = fmaxf(a->dwell, 1); }
            } else if (a->nest_s > 0) {                                  /* the brood, tended in the nursery: fed by the nurses */
                a->dwell = fmaxf(a->dwell, 1); a->act = ACT_STAND;
                f->hunger = fminf(f->hunger, 3.0f);
            } else if (a->act == ACT_DIG) {                              /* DIGGING: the face moves on as it digs */
                const int n = a->node;
                if (n > 0 && n < g_nn && g_dig[n] < 1 && !t->night) {
                    const bool tunnel = a->loc == LOC_SEG;
                    const float before = g_dig[n], lim = tunnel ? tun_frac(n) : 1.0f;
                    g_dig[n] = fminf(lim, g_dig[n] + dt / (tun_cost(n) + room_cost(n)) * (0.6f + 0.4f * f->energy / 10.0f));
                    if (tunnel) {                                        /* follow the face */
                        float ex, ey; tun_end(n, &ex, &ey); const int p = PLAN[n].parent;
                        const float dx = ex - N[p].x, dy = ey - N[p].y, d = sqrtf(dx * dx + dy * dy) + 1e-3f, back = fminf(5 * s, d * 0.5f);
                        a->x = ex - dx / d * back; a->y = ey - dy / d * back; if (d > 1) face_and_tilt(a, dx, dy);
                        if (g_dig[n] >= lim - 1e-4f) a->loc = LOC_NODE;          /* (the tunnel through: it stands in the node) */
                    }
                    if ((a->dig_snd -= dt) <= 0) { a->dig_snd = rndr(5, 9); hear(SND_SCRATCH, 236 + (int)(rnd() * 40)); }
                    if (g_dig[n] >= lim - 1e-4f && before < lim - 1e-4f) a->dwell = fminf(a->dwell, 0.4f);   /* that stretch done */
                } else a->dwell = fminf(a->dwell, 0.3f);
                if (a->dwell <= 0) {
                    if (a->job == JOB_HAUL_GET || rnd() < 0.5f) {          /* a grain up to the heap */
                        a->carry = CARRY_GRAIN;
                        walk_to(a, f, LOC_SURF, 0, N[0].x + (rnd() < 0.5f ? -1 : 1) * rndr(0.3f, 0.8f) * heap_w());
                        a->job = JOB_HAUL_DROP; a->act = ACT_STAND; a->face_at = 0;
                    } else choose(t, i);
                }
            } else if (a->job == JOB_SEED_GET) {                         /* at the seed dish: a seed, down to the store */
                if (a->dwell <= 0) {
                    const int st = role_node(R_STORE);
                    if (C.seeds > 0 && usable(st) && C.seeds_stored < SEED_STORE_MAX) {
                        C.seeds--; a->carry = CARRY_SEED;
                        walk_to(a, f, LOC_NODE, st, room_spot(st, -1e9f));
                        a->job = JOB_STOCK; a->act = ACT_STAND; a->face_at = 0;
                    } else { a->job = JOB_NONE; choose(t, i); }
                }
            } else if (a->dwell <= 0) {
                const bool stay = (a->loc == LOC_FINGER && g_finger) || (!changed && (a->goal == GOAL_REST || a->goal == GOAL_INSPECT_REEF ||
                                  (a->goal == GOAL_SEEK_FOOD && a->act == ACT_EAT && f->hunger > 1.5f && (a->loc != LOC_SURF || C.honey > 0 || fabsf(a->x - feeder_x()) > 20 * L.k))));
                if (stay) a->dwell = dwell_for(a->goal, a->act);
                else if (a->act == ACT_EAT && a->loc == LOC_SURF && fabsf(a->x - feeder_x()) < 20 * L.k && C.honey > 0.2f && C.stored < STORE_MAX && usable(role_node(R_STORE)) && rnd() < 0.5f) {
                    C.honey = fmaxf(0, C.honey - 0.01f);                  /* a crumb of the honey down to the store */
                    const int n = role_node(R_STORE);
                    walk_to(a, f, LOC_NODE, n, room_spot(n, -1e9f));
                    a->carry = CARRY_FOOD; a->job = JOB_STOCK; a->act = ACT_STAND; a->face_at = 0;
                }
                else choose(t, i);
            }
            if (a->act == ACT_EAT && !a->walking) {                      /* a sip: food at its mouth, which tank.c eats as a meal */
                const bool at_cap = a->loc == LOC_SURF && fabsf(a->x - feeder_x()) < 20 * L.k;
                const bool at_store = a->loc == LOC_NODE && PLAN[a->node].role == R_STORE;
                if (f->hunger > 1.5f && (at_cap ? C.honey > 0 : at_store ? C.stored + C.seeds_stored > 0 : false)) {
                    static float sip_t[N_FISH_SLOTS]; sip_t[i] += dt;
                    if (sip_t[i] > 1.4f) {
                        sip_t[i] = 0;
                        if (at_store) { if (C.stored > 0) C.stored--; else C.seeds_stored--; f->hunger = fmaxf(0, f->hunger - 1.2f); }   /* (below the top: eaten from the store) */
                        else for (int q = 0; q < MAX_FOOD; q++) {
                            food_t *p = &t->food[q];
                            if (p->alive) continue;
                            memset(p, 0, sizeof *p);
                            p->alive = true; p->x = a->x + a->face * 6 * s; p->y = a->y - 1 * s;
                            if (C.from_you > 0) { C.from_you--; p->from_player = true; }
                            C.honey -= HONEY_PER_SIP; if (C.honey < 0) C.honey = 0;
                            break;
                        }
                    }
                }
            }
            if (a->act == ACT_DRINK) {
                const bool sponge = has(t, IT_SPONGE) && fabsf(a->x - sx_at(U_SPONGE)) < 16 * L.k;
                if (sponge) f->stress = fmaxf(0, f->stress - 0.15f * dt);
                else if (C.water > 0) { C.water -= WATER_PER_S * dt; if (C.water < 0) C.water = 0; }
                else f->stress = fminf(10, f->stress + 0.05f * dt);
            }
            if (has(t, IT_SUGAR) && a->loc == LOC_SURF && fabsf(a->x - sx_at(U_SUGAR)) < 14 * L.k) f->stress = fmaxf(0, f->stress - 0.15f * dt);
            if (a->act == ACT_NIBBLE && !t->night) {                    /* at a tuft's foot: its seeds */
                for (int m = 0; m < GRASS_N && m < tank_veg_beds(t); m++)
                    if (fabsf(a->x - grass_x(m)) < 8 * L.k && t->veg_growth[m] > VEG_NUB + 0.01f) {
                        tank_veg_set(t, m, fmaxf(VEG_NUB, t->veg_growth[m] - GRASS_PECK_S * dt));
                        f->hunger = fmaxf(0, f->hunger - GRASS_FEED_S * dt);
                    }
            }
        }
        if (!t->night && a->nest_s <= 0 && (g_drop_in[i] -= dt) <= 0) {   /* now and then, refuse put out on the top */
            g_drop_in[i] = rndr(60, 140);
            drop_at(a->loc == LOC_SURF ? a->x + rndr(-12, 12) * L.k : sx_at(U_MIDDEN) + rndr(-14, 14) * L.k);
        }
        f->x = a->x; f->y = a->y; f->facing = a->face;                   /* the fish is where the ant is */
    }
}

static bool in_box(float x, float y, float x0, float y0, float x1, float y1) { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
static void card_box(float *x0, float *y0, float *x1, float *y1) {    /* the folded cover by day: a card lying on the lid */
    *x0 = L.cx - 64 * L.k; *x1 = L.cx - 18 * L.k; *y0 = L.lid + 1.5f * L.k; *y1 = *y0 + 6 * L.k;   /* (on its face: the lid is the world's top) */
}
static void flip_light(tank_t *t) {
    const bool dark = tank_light_off_kept(t);
    if (t->light_override) t->light_on = dark;
    else if (!t->light_auto) { t->light_manual_off = !dark; if (!dark) t->light_tip_seen = true; }
    else if (dark) t->idle_s = 0;
    else { t->idle_s = (float)t->light_idle_s + 1; t->still_hush = STILL_HUSH_S; }
}
static void feeder_box(float *x0, float *y0, float *x1, float *y1) { const float x = feeder_x(), y = surf_at(x); *x0 = x - 9 * L.k; *x1 = x + 9 * L.k; *y0 = y - 6 * L.k; *y1 = y + 2 * L.k; }
static void seeds_box(float *x0, float *y0, float *x1, float *y1) { const float x = seeds_x(), y = surf_at(x); *x0 = x - 6 * L.k; *x1 = x + 6 * L.k; *y0 = y - 5 * L.k; *y1 = y + 2 * L.k; }
static void tube_box(float *x0, float *y0, float *x1, float *y1) { *x0 = tube_x0(); *x1 = tube_x1(); *y1 = surf_at((*x0 + *x1) / 2) + 1 * L.k; *y0 = *y1 - 11 * L.k; }
bool cage_tap(tank_t *t, float x, float y) {
    if (!g_on) return false;
    layout();
    const float k = L.k;
    if (tank_light_off_kept(t)) {                                              /* covered: lift it */
        if (g_cover > 0.5f && in_box(x, y, L.cl - 8 * k, L.lid - 12 * k, L.cr + 8 * k, L.floor_y + 8 * k)) { flip_light(t); tank_handled(t); return true; }
    } else if (g_cover < 0.05f) {
        float x0, y0, x1, y1; card_box(&x0, &y0, &x1, &y1);
        if (in_box(x, y, x0 - 8 * k, y0 - 10 * k, x1 + 8 * k, y1 + 6 * k)) { flip_light(t); tank_handled(t); return true; }
    }
    float x0, y0, x1, y1;
    feeder_box(&x0, &y0, &x1, &y1);
    if (in_box(x, y, x0 - 6 * k, y0 - 14 * k, x1 + 6 * k, y1 + 8 * k)) {        /* the honey cap: a fresh drop */
        C.honey = 1; C.from_you = FROM_YOU_SIPS;
        t->feed_open = true;
        tank_handled(t); tank_emit(TEV_FEED, -1);
        return true;
    }
    tube_box(&x0, &y0, &x1, &y1);
    if (in_box(x, y, x0 - 4 * k, y0 - 10 * k, x1 + 4 * k, y1 + 6 * k)) {        /* the water tube: refilled */
        C.water = 1;
        tank_handled(t); tank_emit(TEV_FEED, -1); hear(SND_SPLASH, 300);
        return true;
    }
    if (has(t, IT_SEEDS)) {                                                       /* the seed lid: filled */
        seeds_box(&x0, &y0, &x1, &y1);
        if (in_box(x, y, x0 - 3 * k, y0 - 10 * k, x1 + 3 * k, y1 + 6 * k)) { C.seeds = SEED_DISH; tank_handled(t); hear(SND_PATTER, 300); return true; }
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
        const float mx = grass_x(m), base = surf_at(mx), len = grass_len(t, m);
        if (fminf(px, x) > mx + 6 * L.k || fmaxf(px, x) < mx - 6 * L.k) continue;
        const float u = (mx - px) / (x - px), yc = py + (y - py) * (u < 0 ? 0 : u > 1 ? 1 : u);
        if (yc < base - len || yc > base) continue;
        const float g = fmaxf(VEG_NUB, ((base - yc) / TANK_H - GRASS_LEN0) / GRASS_LEN1);
        if (g < t->veg_growth[m] - 0.01f) { tank_veg_set(t, m, g); cuts++; }
    }
    if (cuts) { tank_handled(t); tank_emit(TEV_SNIP, -1); if (!cut_this_stroke) { cut_this_stroke = true; t->trims++; } }
}
/* a stroke along the top tidies the refuse away */
void cage_wipe(tank_t *t, float x, float y) {
    if (!g_on) return;
    layout();
    if (x < L.sx0 || x > L.sx1 || fabsf(y - surf_at(x)) > 26 * L.k) return;
    if (!t->drag_has_prev || fabsf(x - t->drag_px) + fabsf(y - t->drag_py) < 1) return;
    int gone = 0;
    for (int i = 0; i < C.n; ) {
        if (fabsf(C.dx[i] - x) < 16 * L.k) { C.dx[i] = C.dx[C.n - 1]; C.kind[i] = C.kind[C.n - 1]; C.n--; gone++; }
        else i++;
    }
    if (gone) tank_handled(t);
}

/* ---- THE WORDS -------------------------------------------------------------------------------------------------- */
static const struct { const char *tank, *farm; } WORDS[] = {
    { "FISH", "ANT" }, { "FISHES", "ANTS" }, { "FRY", "YOUNG ANT" }, { "TANK", "FARM" }, { "TANKS", "FARMS" },
    { "SWIM", "CRAWL" }, { "SWIMS", "CRAWLS" }, { "SWIMMING", "CRAWLING" }, { "SWAM", "CRAWLED" }, { "SWIMMER", "CRAWLER" },
    { "PELLET", "CRUMB" }, { "PELLETS", "CRUMBS" }, { "AQUARIUM", "FORMICARIUM" },
    { "FIN", "LEG" }, { "FINS", "LEGS" },
    { "BUBBLES", "DRINK" },                    /* (the bubbles' badge: FIRST DRINK, at the water tube) */
    /* what pocket-cage itself says, where its words reach the farm (the cage's lines in render.c, setup.c, the menus) */
    { "BIRD", "ANT" }, { "BIRDS", "ANTS" }, { "CHICK", "YOUNG ANT" }, { "CHICKS", "YOUNG ANTS" }, { "CAGE", "FARM" }, { "CAGES", "FARMS" },
    { "FEATHER", "SUGAR CUBE" }, { "FEATHERS", "SUGAR CUBES" }, { "MILLET", "GRASS" }, { "FLY", "CRAWL" }, { "FLIES", "CRAWLS" },
};
/* THE PHRASES: what the words alone can't say - the sand dollars, the sea floor, the tank's pieces - before the word
 * pass, the longest that fits at each word, whole words only */
static const struct { const char *tank, *farm; } PHRASES[] = {
    /* the money */
    { "SAND DOLLARS", "SUGAR CUBES" }, { "SAND DOLLAR", "SUGAR CUBE" },
    /* the soil, the honey, the top */
    { "WILL BE BORN IN THE GRASS", "WILL HATCH IN THE NURSERY" }, { "DOWN IN THE GRASS.", "IN THE NURSERY." },
    { "IN AT THE SURFACE.", "IN THROUGH THE LID." }, { "TAP THE SURFACE TO FEED", "TAP THE HONEY TO FEED" },
    { "TAP THE WATER AT THE TOP", "TAP THE HONEY CAP TO FILL" }, { "OF THE TANK TO DROP FOOD.", "IT WITH A DROP OF HONEY." },
    { "WIPE THE GLASS WITH THE", "STROKE A FINGER ALONG" }, { "SPONGE UNDER A FISH'S CARD.", "THE TOP TO TIDY IT." },
    { "UNLOCKABLE CRITTERS CAN", "A TIDY FARM KEEPS" }, { "HELP KEEP IT CLEAN.", "YOUR ANTS HAPPY." },
    { "SEAGRASS", "GRASS" }, { "SWORD PLANT", "CLOVER" }, { "THE PLANTS", "THE GRASS" },
    { "IN THE SAND", "IN THE SOIL" }, { "ON THE SAND", "ON THE SOIL" }, { "AT THE SAND", "AT THE SOIL" },
    { "THE SAND", "THE SOIL" }, { "THE SEABED", "THE SOIL" }, { "THE SURFACE", "THE TOP" },
    { "ALGAE COVERAGE", "REFUSE" }, { "ALGAE GRAZED SO FAR", "GRASS SEEDS SO FAR" }, { "TOO MUCH ALGAE TO EAT", "TOO MESSY TO KEEP UP" },
    { "ALGAE", "MESS" },
    /* the tank's pieces as the farm's (ANT_ITEM) and the ants' doings by them */
    { "NAPS IN THE CASTLE OR CAVE", "NAPS IN THE REST CHAMBER" }, { "ROOSTING IN THE CASTLE", "RESTING DOWN DEEP" },
    { "ROOSTING IN THE CAVE", "RESTING IN THE NURSERY" }, { "HIDING IN THE CASTLE", "HIDING BY THE TWIG" },
    { "IN THE CASTLE", "ON THE TWIG" }, { "THE CASTLE", "THE TWIG" }, { "CASTLE", "TWIG" },
    { "THE CAVE", "THE NURSERY" }, { "CLIMBING THE VOLCANO", "HEAVING THE PEBBLE" }, { "THE VOLCANO", "THE PEBBLE" },
    { "VOLCANO", "PEBBLE" }, { "UNDER THE CORAL", "BY THE MOSS STONE" }, { "THE CORAL", "THE MOSS STONE" },
    { "THE REEF CLUSTER", "THE SPONGE" }, { "REEF CLUSTER", "SPONGE" }, { "OR THE FISH WILL SWIM HOME", "OR THE ANTS WILL CRAWL HOME" },
    { "THE REEF", "THE SPONGE" }, { "SEAHORSE", "MAGNIFIER" }, { "SNAIL", "SUGAR LUMP" },
    { "ADRIFT", "WANDERING" }, { "TAP A SHELL", "TAP A CHAMBER" }, { "THE SCHOOL IS FULL", "THE FARM IS FULL" }, { "SCHOOL", "COLONY" },
    /* the tank's backgrounds by name, should one be said: the farm's soils in their place (SOIL, above) */
    { "OPEN WATER", "SAND" }, { "ATLANTIS", "LOAM" }, { "KELP FOREST", "RED CLAY" }, { "TWILIGHT DEEP", "GARDEN" }, { "LAGOON", "BLUE GEL" },
    { "ROCK RIDGES", "GREEN GEL" }, { "REEF WALLS", "DESERT" }, { "GROTTO", "VOLCANIC" }, { "SUNKEN SHIP", "CHALK" }, { "MANGROVES", "GOLD SAND" },
    { "REEF", "MOSS" },
    /* the tank's web site: the farm has none of its own yet */
    { "GET HELP AT", "GET HELP ON" }, { "POCKETANK.COM/HELP", "THE ANT FARM'S GITHUB" }, { "FROM POCKETANK.COM/INSTALL", "WITH ITS INSTALLER" },
    { "REINSTALL AT POCKETANK.COM", "REINSTALL POCKET ANT FARM" }, { "POCKET TANK", "POCKET ANT FARM" },
    { "NEW FRY", "NEW ANT" },   /* (the label keeps its 7 letters: NEW YOUNG ANT ran into the badges beside it) */
    { "START OVER WITH TWO FRY", "START OVER WITH TWO ANTS" },   /* (the reset prompt's line: TWO YOUNG ANTS ran past its box) */
    /* side by side */
    { "THE TANKS DRIFTED", "THE FARMS MOVED APART" }, { "FAR WATERS", "FAR AWAY" },
    /* the new traits (tank.c's mutations), said of an ant */
    { "BANNER FIN", "LONG LEGS" }, { "FEELERS", "LONG ANTENNAE" }, { "BELLY LIGHTS", "SHINY GASTER" },
    { "BUMPY CAP", "BUMPY HEAD" }, { "BIG LIPS", "BIG JAWS" }, { "GILL PLUMES", "HAIRY LEGS" }, { "FINLETS", "STINGER" },
    /* the cage's own lines (pocket-cage's render.c, setup.c), said of the farm */
    { "HANG THE SWING", "PICK THE ENTRANCE" }, { "TAP THE CUP AND THE DISH", "TAP THE HONEY AND THE TUBE" },
    { "SWEEP THE FLOOR CLEAN", "STROKE THE TOP TIDY" }, { "SCISSORS TRIM THE MILLET", "SCISSORS TRIM THE GRASS" },
    { "TAP THE CLOTH FOR THE NIGHT", "TAP THE CARD FOR THE NIGHT" }, { "THE CAGE IS COVERED", "THE FARM IS COVERED" },
    { "MAPLE ROOST", "MAPLE HILL" }, { "THE NEST BOX", "THE NURSERY" }, { "NEST BOX", "NURSERY" }, { "THE SEED CUP", "THE HONEY" },
    { "SEED CUP", "HONEY CAP" }, { "WATER DISH", "WATER TUBE" },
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
                if (i == l && !(is_letter(f[l - 1]) && is_letter(p[l]))) { best = l; to = PHRASES[k].farm; }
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

/* THE SPECIES: family (the body gene: CLASSIC a garden ant, SLENDER a harvester, BULBOUS a carpenter) x kind (the fins
 * gene: CLASSIC plain, VEIL major - a big head, SAIL banded) */
static const struct {
    const char *name;
    uint32_t base, gaster;   /* the head and thorax's colour, the gaster's (mixed with the ant's own inherited colours) */
    float    head, fat;      /* the head's size, the gaster's */
    uint8_t  nodes;          /* the waist: one node (formicines) or two (myrmicines) */
    bool     spines, bands, pot;   /* spines on the thorax; bands on the gaster; a honeypot's swollen amber gaster */
} SPECIES[SHAPE_N * FINS_N] = {
    /* the garden ants */
    { "BLACK ANT",    0x2a2420, 0x221c18, 1.00f, 1.00f, 1, false, false, false },
    { "WOOD ANT",     0xa04a28, 0x241c18, 1.15f, 1.05f, 1, false, false, false },
    { "YELLOW ANT",   0xd8a040, 0xc89030, 0.95f, 1.00f, 1, false, true,  false },
    /* the harvesters */
    { "PAVEMENT ANT", 0x4a3426, 0x3a2a20, 1.05f, 0.95f, 2, true,  false, false },
    { "HARVESTER",    0x8a3a1e, 0x6a2c18, 1.40f, 1.00f, 2, true,  false, false },
    { "FIRE ANT",     0xc0582a, 0x5a2a1a, 1.05f, 0.95f, 2, false, true,  false },
    /* the carpenters */
    { "CARPENTER",    0x1c1a1a, 0x161414, 1.15f, 1.10f, 1, false, false, false },
    { "HONEYPOT",     0x9a6a38, 0xe8a838, 1.00f, 1.70f, 1, false, true,  true  },
    { "WEAVER",       0xe08a38, 0xd07a30, 1.00f, 0.90f, 1, false, false, false },
};
static int species_of(const fish_t *f) { return (f->shape % SHAPE_N) * FINS_N + f->fins % FINS_N; }
static const char *const ANT_SHAPE_NAMES[SHAPE_N] = { "GARDEN", "HARVESTER", "CARPENTER" };
static const char *const ANT_FINS_NAMES[FINS_N]   = { "PLAIN", "MAJOR", "BANDED" };
const char *const *cage_shape_names(void) { return g_on ? ANT_SHAPE_NAMES : NULL; }
const char *const *cage_fins_names(void)  { return g_on ? ANT_FINS_NAMES : NULL; }
const char *cage_species_name(int shape, int fins) { return SPECIES[(shape % SHAPE_N + SHAPE_N) % SHAPE_N * FINS_N + (fins % FINS_N + FINS_N) % FINS_N].name; }
/* a family and a kind side by side ("GARDEN MAJOR", "CARPENTER  BANDED  BARS") say the species ("WOOD ANT") */
static bool species_pass(const char *s, char *o, size_t cap) {
    size_t n = 0; bool changed = false;
    for (const char *p = s; *p; ) {
        int sh = -1, fi = -1; size_t used = 0;
        if (p == s || !is_letter(p[-1]))
            for (int a = 0; a < SHAPE_N && sh < 0; a++) {
                const size_t la = strlen(ANT_SHAPE_NAMES[a]);
                if (strncmp(p, ANT_SHAPE_NAMES[a], la) || is_letter(p[la])) continue;
                size_t sp = la; while (p[sp] == ' ' && sp < la + 2) sp++;
                if (sp == la) continue;
                for (int b = 0; b < FINS_N; b++) {
                    const size_t lb = strlen(ANT_FINS_NAMES[b]);
                    if (!strncmp(p + sp, ANT_FINS_NAMES[b], lb) && !is_letter(p[sp + lb])) { sh = a; fi = b; used = sp + lb; break; }
                }
            }
        if (sh >= 0) {
            const char *nm = SPECIES[sh * FINS_N + fi].name; const size_t l = strlen(nm);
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
            if (i == len) { to = WORDS[w].farm; which = w; }
        }
        if (!to) { if (n + len >= sizeof ring[0]) return s; memcpy(o + n, p, len); n += len; p += len; continue; }
        if (which == 0 && many_fish(s, p, p + len)) to = "ANTS";            /* FISH is one or many; an ant is not */
        if (which == 2 && many_fish(s, p, p + len)) to = "YOUNG ANTS";      /* nor is a young ant (TWO FRY) */
        const bool lower = p[0] >= 'a', title = lower ? false : len > 1 && p[1] >= 'a';
        const size_t tl = strlen(to);
        if (strchr("AEIOU", to[0]) && n >= 2 && o[n - 1] == ' ' && (o[n - 2] | 0x20) == 'a' && (n == 2 || !is_letter(o[n - 3]))) {
            if (n + 1 + tl >= sizeof ring[0]) return s;                   /* A FISH, AN ANT: the article before the farm's word */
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
    if (!t->autofeed_off && C.honey < AK_CAGE_LOW) { C.honey = 1; did |= 1; }
    if (C.water < AK_CAGE_LOW) { C.water = 1; did |= 2; }
    if (C.n >= AK_CAGE_DIRTY) { C.n = 0; did |= 4; }
    if (has(t, IT_SEEDS) && C.seeds == 0) { C.seeds = SEED_DISH; did |= 8; }   /* (the seed lid, empty) */
    return did;
}
bool cage_bird_bathing(int i) { return i >= 0 && i < N_FISH_SLOTS && A[i].init && !A[i].walking && A[i].act == ACT_DRINK; }
bool cage_ball_rolling(void) { return fabsf(g_peb_v) > 4 * L.k; }
bool cage_bird_on_finger(int i) { return i >= 0 && i < N_FISH_SLOTS && A[i].init && !A[i].walking && A[i].loc == LOC_FINGER; }
bool cage_bird_in_nest(int i) { const int n = nest_node(); return i >= 0 && i < N_FISH_SLOTS && A[i].init && !A[i].walking && A[i].loc == LOC_NODE && A[i].node == n; }
int  cage_nest_eggs(void) { return (int)g_eggs; }
float cage_cover(void) { return g_cover; }
void cage_cover_toggle(tank_t *t) { flip_light(t); tank_handled(t); }
void cage_cover_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; card_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
float cage_seed_level(void) { return C.honey; }
float cage_water_level(void) { return C.water; }
int   cage_droppings(void) { return C.n; }
void  cage_seed_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; feeder_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
void  ants_seeds_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; seeds_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
void  cage_water_spot(float *x, float *y) { layout(); float x0, y0, x1, y1; tube_box(&x0, &y0, &x1, &y1); *x = (x0 + x1) / 2; *y = (y0 + y1) / 2; }
void  cage_set_swing_x(float x) {
    layout();
    g_entr_u = clampf(((x - L.sx0) / (L.sx1 - L.sx0) - EN_LO) / (EN_HI - EN_LO), 0, 1);   /* (shares of the soil's width, as the plan) */
    plan_layout();
    for (int i = 0; i < N_FISH_SLOTS; i++) A[i].init = false;          /* (the tunnels moved: the ants start again where they stand) */
}
void  cage_swing_box(float *x0, float *y0, float *x1, float *y1) {
    layout();
    *x0 = N[0].x - 12 * L.k; *x1 = N[0].x + 12 * L.k; *y0 = L.lid_b; *y1 = L.surf + 24 * L.k;
}

/* THE FARM'S SHAPE: this build's, and the keeper's pick on a new farm's WELCOME page */
static bool g_shape_offer; static int g_shape_ask = -1;
bool ants_shape_wide(void) { return WIDE_FARM; }
void ants_shape_offer(bool on) { g_shape_offer = on; }
bool ants_shape_offered(void) { return g_shape_offer; }
void ants_shape_pick(bool wide) { if (g_shape_offer && wide != WIDE_FARM) g_shape_ask = wide; }
int  ants_shape_take(void) { const int a = g_shape_ask; g_shape_ask = -1; return a; }
void ants_new_farm(void) {
    layout();
    C.honey = 1; C.water = 1; C.n = 0; C.from_you = 0; C.stored = 0; C.seeds = SEED_DISH; C.seeds_stored = 0;
    plan_reset(); g_entr_u = 0.5f; plan_layout();
    memset(g_dig, 0, sizeof g_dig); g_dig[0] = g_dig[1] = 1;
    memset(g_brood_kept, 0, sizeof g_brood_kept);
    g_peb_x = -1; g_eggs = 0;
    for (int i = 0; i < N_FISH_SLOTS; i++) A[i].init = false;
}

/* the chores' state, and the tunnels: kept beside the save. PAF2 (phase 2) adds the branches grown on, the seeds and the
 * brood to phase 1's PAF1, which is still read (a farm from then has no branches, a full seed lid and no brood) */
typedef struct { uint32_t magic; float honey, water; int32_t n; uint16_t x[DROP_MAX]; uint8_t kind[DROP_MAX]; float entr; float dig[N_NODE]; int32_t stored; } farm_save1_t;
typedef struct {
    farm_save1_t a;
    int32_t nn;                                                                    /* the plan's nodes: N_NODE .. N_MAX */
    struct { float du, v, rx, ry, dig; int8_t parent; uint8_t role; uint8_t pad[2]; } br[N_MAX - N_NODE];   /* the branches */
    int32_t seeds, seeds_stored;
    struct { uint32_t uid; float nest_s; } brood[N_FISH_SLOTS];
} farm_save_t;
#define FARM_MAGIC1 0x31464150u   /* "PAF1" */
#define FARM_MAGIC  0x32464150u   /* "PAF2" */
_Static_assert(sizeof(farm_save_t) <= 1024, "the farm's state must fit the platforms' 1024-byte buffer (sim/main.c sim_cage_save)");
int  cage_state_size(void) { return (int)sizeof(farm_save_t); }
void cage_state_get(void *buf) {
    layout();
    farm_save_t S; memset(&S, 0, sizeof S);
    S.a.magic = FARM_MAGIC; S.a.honey = C.honey; S.a.water = C.water; S.a.n = C.n; S.a.entr = g_entr_u; S.a.stored = C.stored;
    for (int i = 0; i < C.n; i++) { const float u = (C.dx[i] - L.sx0) / (L.sx1 - L.sx0); S.a.x[i] = (uint16_t)(65535 * clampf(u, 0, 1)); S.a.kind[i] = C.kind[i]; }
    for (int i = 0; i < N_NODE; i++) S.a.dig[i] = g_dig[i];
    S.nn = g_nn;
    for (int i = N_NODE; i < g_nn; i++) {
        S.br[i - N_NODE].du = PLAN[i].du; S.br[i - N_NODE].v = PLAN[i].v; S.br[i - N_NODE].rx = PLAN[i].rx; S.br[i - N_NODE].ry = PLAN[i].ry;
        S.br[i - N_NODE].dig = g_dig[i]; S.br[i - N_NODE].parent = (int8_t)PLAN[i].parent; S.br[i - N_NODE].role = PLAN[i].role;
    }
    S.seeds = C.seeds; S.seeds_stored = C.seeds_stored;
    int nb = 0;
    for (int i = 0; i < N_FISH_SLOTS && nb < N_FISH_SLOTS; i++) if (A[i].init && A[i].nest_s > 0) { S.brood[nb].uid = A[i].uid; S.brood[nb].nest_s = A[i].nest_s; nb++; }
    for (int k = 0; k < N_FISH_SLOTS && nb < N_FISH_SLOTS; k++) if (g_brood_kept[k].uid) { S.brood[nb].uid = g_brood_kept[k].uid; S.brood[nb].nest_s = g_brood_kept[k].nest_s; nb++; }   /* (loaded, not yet started) */
    memcpy(buf, &S, sizeof S);
}
bool cage_state_set(const void *buf, int n) {
    farm_save_t S; memset(&S, 0, sizeof S);
    if (n == (int)sizeof(farm_save1_t)) { memcpy(&S.a, buf, sizeof S.a); if (S.a.magic != FARM_MAGIC1) return false; S.nn = N_NODE; S.seeds = SEED_DISH; }
    else if (n == (int)sizeof S) { memcpy(&S, buf, sizeof S); if (S.a.magic != FARM_MAGIC) return false; }
    else return false;
    if (S.a.n < 0 || S.a.n > DROP_MAX || !(S.a.honey >= 0 && S.a.honey <= 1) || !(S.a.water >= 0 && S.a.water <= 1) ||
        !(S.a.entr >= 0 && S.a.entr <= 1) || S.a.stored < 0 || S.a.stored > STORE_MAX) return false;
    for (int i = 0; i < N_NODE; i++) if (!(S.a.dig[i] >= 0 && S.a.dig[i] <= 1)) return false;
    if (S.nn < N_NODE || S.nn > N_MAX || S.seeds < 0 || S.seeds > SEED_DISH || S.seeds_stored < 0 || S.seeds_stored > SEED_STORE_MAX) return false;
    for (int i = N_NODE; i < S.nn; i++) {
        const int j = i - N_NODE;
        if (S.br[j].parent < 1 || S.br[j].parent >= i || (S.br[j].role != R_NONE && S.br[j].role != R_SIDE) || !(S.br[j].dig >= 0 && S.br[j].dig <= 1) ||
            !(S.br[j].du >= -1 && S.br[j].du <= 1) || !(S.br[j].v >= -0.2f && S.br[j].v <= 1.2f) || !(S.br[j].rx >= 0 && S.br[j].rx <= 0.2f) || !(S.br[j].ry >= 0 && S.br[j].ry <= 0.2f)) return false;
    }
    for (int k = 0; k < N_FISH_SLOTS; k++) if (!(S.brood[k].nest_s >= 0 && S.brood[k].nest_s <= NEST_S)) return false;
    layout();
    C.honey = S.a.honey; C.water = S.a.water; C.n = S.a.n; C.from_you = 0; C.stored = S.a.stored; C.seeds = S.seeds; C.seeds_stored = S.seeds_stored;
    plan_reset();
    for (int i = N_NODE; i < S.nn; i++) {
        const int j = i - N_NODE;
        PLAN[i].du = S.br[j].du; PLAN[i].v = S.br[j].v; PLAN[i].rx = S.br[j].rx; PLAN[i].ry = S.br[j].ry; PLAN[i].parent = S.br[j].parent; PLAN[i].role = S.br[j].role;
        g_dig[i] = S.br[j].dig;
    }
    g_nn = S.nn;
    g_entr_u = S.a.entr; plan_layout();
    for (int i = 0; i < C.n; i++) { C.dx[i] = L.sx0 + (L.sx1 - L.sx0) * S.a.x[i] / 65535.0f; C.kind[i] = S.a.kind[i] % 3; }
    for (int i = 0; i < N_NODE; i++) g_dig[i] = S.a.dig[i];
    g_dig[0] = g_dig[1] = 1;
    for (int k = 0; k < N_FISH_SLOTS; k++) { g_brood_kept[k].uid = S.brood[k].nest_s > 0 ? S.brood[k].uid : 0; g_brood_kept[k].nest_s = S.brood[k].nest_s; }
    for (int i = 0; i < N_FISH_SLOTS; i++) A[i].init = false;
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
static bool g_sil; static uint32_t g_sil_c;     /* SILHOUETTE: every colour drawn as g_sil_c (an ant's outline) */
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

/* the room behind: a plain wall, the table the farm stands on */
static const uint32_t WALL_TOP = 0xeee4d0, WALL_BOT = 0xd8c8a8, WOOD = 0xa8743e, WOOD_D = 0x7a5028, WOOD_L = 0xc89660;
static void draw_room(void) {
    const float k = L.k;
    for (int y = 0; y < TANK_H; y++) {
        const uint16_t a = pk(mix(WALL_TOP, WALL_BOT, (float)y / TANK_H));
        uint16_t *row = g_fb + (size_t)y * g_stride;
        for (int x = 0; x < TANK_W; x++) row[x] = a;
    }
    const float table = L.floor_y + 14 * k;
    rect(0, table, TANK_W, TANK_H, 0x8a6a4a);                       /* the table */
    rect(0, table, TANK_W, table + 2 * k, 0xa88866);
    ellipse(L.cx, table + 3 * k, (L.cr - L.cl) * 0.56f, 3 * k, 0x6a4e34);   /* the farm's shadow on it */
}

/* the soil, the tunnels and the rooms */
static uint32_t g_soil_top = 0xe6d2a0, g_soil_bot = 0xc8a868; static bool g_gel;
static uint32_t soil_at(float y) { return mix(g_soil_top, g_soil_bot, (y - L.surf) / soil_h()); }
static uint32_t tunnel_c(float y) { return g_gel ? tint(soil_at(y), 0.35f) : shade(soil_at(y), 0.50f); }
static void draw_air_and_soil(const tank_t *t) {
    const float k = L.k;
    const int bg = t->bg_now < BG_N ? t->bg_now : 0;
    g_soil_top = SOIL[bg].top; g_soil_bot = SOIL[bg].bot; g_gel = gel(bg);
    const int x0 = (int)L.cl, x1 = (int)L.cr;
    for (int x = x0; x < x1; x++) {
        const float top = surf_at(x + 0.5f);
        for (int y = (int)L.lid_b; y < (int)top && y < TANK_H; y++) {       /* the air: the wall seen through the glass, a little blue */
            const uint32_t c = mix(mix(WALL_TOP, WALL_BOT, (float)y / TANK_H), 0xc8dce8, 0.28f);
            g_fb[(size_t)(y - g_oy) * g_stride + (x - g_ox)] = pk(c);
        }
        for (int y = (int)top; y < (int)L.floor_y && y < TANK_H; y++) {   /* the soil, grains in it */
            const uint32_t h = hash2(x, y);
            uint32_t c = soil_at((float)y);
            if (g_gel) c = mix(c, 0xffffff, 0.10f * sinf(x * 0.02f + y * 0.05f));
            else if ((h & 15) == 0) c = shade(c, 0.78f);
            else if ((h & 15) == 1) c = tint(c, 0.22f);
            else if ((h & 63) == 2) c = shade(c, 0.6f);
            if (y < top + 2 * k) c = shade(c, 0.88f);                       /* the top's edge */
            g_fb[(size_t)(y - g_oy) * g_stride + (x - g_ox)] = pk(c);
        }
    }
}
static void draw_tunnels(void) {
    const float k = L.k, w = TUN_W * k;
    for (int pass = 0; pass < 2; pass++) {                                  /* the rims, then the hollows over them */
        const float grow = pass == 0 ? 1.6f * k : 0;
        cap_line(N[0].x, N[0].y, N[0].x, surf_at(N[0].x) + w * 0.5f, w * 0.8f + grow,               /* the entrance's shaft, up through the heap */
                 pass == 0 ? shade(soil_at(L.surf), g_gel ? 0.85f : 0.72f) : tunnel_c(L.surf));
        for (int i = 1; i < g_nn; i++) {
            if (g_dig[i] <= 0 || !reachable(PLAN[i].parent)) continue;
            const int p = PLAN[i].parent; float ex, ey; tun_end(i, &ex, &ey);
            const uint32_t c = pass == 0 ? shade(soil_at(ey), g_gel ? 0.85f : 0.72f) : tunnel_c((N[p].y + ey) * 0.5f);
            cap_line(N[p].x, N[p].y, ex, ey, w + grow, c);
            if (is_room(i) && room_open(i) > 0) {
                float rx, ry; room_now(i, &rx, &ry);
                const float cy = N[i].y - ry * 0.45f;
                ellipse(N[i].x, cy, rx + grow * 0.7f, ry + grow * 0.7f, pass == 0 ? shade(soil_at(cy), g_gel ? 0.85f : 0.72f) : tunnel_c(cy));
                if (pass == 1) {                                             /* its floor: flat, of loose soil */
                    const float fy = N[i].y + 2.5f * k;
                    const uint16_t fc = pk(shade(soil_at(fy), g_gel ? 0.95f : 0.82f));
                    for (int y = (int)fy; y <= (int)(cy + ry); y++) {
                        const float v = (y + 0.5f - cy) / ry; if (v * v > 1) continue;
                        const float h = rx * sqrtf(1 - v * v);
                        hspan((int)lroundf(N[i].x - h), (int)lroundf(N[i].x + h) - 1, y, fc);
                    }
                }
            }
        }
    }
    {   /* the entrance: a dark hole in the heap */
        const float ex = N[0].x, ey = surf_at(ex);
        ellipse(ex, ey + 1 * k, 5.5f * k, 2.6f * k, shade(soil_at(L.surf), 0.35f));
    }
}
/* the faces being dug: loose grains by the end */
static void draw_faces(void) {
    const float k = L.k;
    for (int i = 1; i < g_nn; i++) {
        if (g_dig[i] >= 1 || g_dig[i] <= 0 || !reachable(PLAN[i].parent)) continue;
        float ex, ey; tun_end(i, &ex, &ey);
        for (int g = 0; g < 4; g++) { const uint32_t h = hash2(i * 7 + g, 31); ellipse(ex + ((int)(h & 7) - 3) * 0.6f * k, ey + ((int)((h >> 3) & 7) - 2) * 0.5f * k, 0.9f * k, 0.8f * k, tint(soil_at(ey), 0.15f)); }
    }
}

/* the fixtures on the top: the honey cap, the water tube, the midden */
static void draw_fixtures(const tank_t *t) {
    const float k = L.k;
    {   /* the honey: a red bottle cap, a drop of honey in it */
        const float x = feeder_x(), y = surf_at(x);
        rect(x - 9 * k, y - 5 * k, x + 9 * k, y + 1 * k, 0xc83a30);
        rect(x - 9 * k, y - 5 * k, x + 9 * k, y - 4 * k, 0xe86a5a);
        for (int i = 0; i < 6; i++) rect(x - 8.5f * k + i * 3.2f * k, y - 4 * k, x - 7.5f * k + i * 3.2f * k, y + 1 * k, 0xa02a24);   /* its ridges */
        if (C.honey > 0.01f) {
            const float r = (2.5f + 5.0f * C.honey) * k;
            ellipse(x, y - 5 * k, r, (1.3f + 1.6f * C.honey) * k, 0xe0a020);
            ellipse(x - r * 0.3f, y - 5.6f * k, r * 0.35f, 0.7f * k, 0xf8d878);
        }
    }
    {   /* the water tube: a test tube lying on the top, water in it, a cotton plug at its mouth */
        const float x0 = tube_x0(), x1 = tube_x1(), y = surf_at((x0 + x1) / 2) - 5 * k, r = 5 * k;
        cap_line(x0 + 3 * k, y, x1 - r, y, 2 * r, 0xd8e8f0);
        const float wl = x0 + 6 * k + (x1 - x0 - 6 * k - r) * (1 - C.water);
        if (C.water > 0.01f) cap_line(wl, y + 0.8f * k, x1 - r, y + 0.8f * k, 2 * r - 2.5f * k, 0x6aaee0);
        line(x0 + 6 * k, y - r + 1.2f * k, x1 - r, y - r + 1.2f * k, 0.9f * k, 0xffffff);   /* its glint */
        ellipse(x0 + 4 * k, y, 4.2f * k, 4.6f * k, 0xf4f2ec);                               /* the cotton */
        ellipse(x0 + 3 * k, y - 1.2f * k, 2.2f * k, 2.0f * k, 0xffffff);
        ellipse(x0 + 5.2f * k, y + 1.6f * k, 1.8f * k, 1.6f * k, C.water > 0.01f ? 0xc8dcea : 0xe8e4da);   /* (damp while there is water) */
    }
    {   /* the midden: the colony's corner, and the refuse put out on the top */
        for (int i = 0; i < C.n; i++) {
            const float x = C.dx[i], y = surf_at(x) - 0.6f * k;
            const uint32_t c = C.kind[i] == 0 ? 0x5a4632 : C.kind[i] == 1 ? 0x8a7650 : 0x3a3028;
            if (C.kind[i] == 2) tri(x - 1.8f * k, y + 0.5f * k, x + 1.8f * k, y + 0.5f * k, x, y - 1.6f * k, c);   /* a bit of husk */
            else ellipse(x, y, (1.6f + 0.4f * C.kind[i]) * k, 1.0f * k, c);
        }
    }
    (void)t;
}
static void draw_grass(const tank_t *t) {
    const float k = L.k;
    for (int m = 0; m < GRASS_N && m < tank_veg_beds(t); m++) {
        const float x = grass_x(m), base = surf_at(x) + 1 * k, len = grass_len(t, m);
        const float sway = sinf((float)t->clock * 0.8f + m * 1.9f) * 1.5f * k * len / (0.1f * TANK_H);
        if (m == 3) {                                                          /* the clover */
            for (int j = 0; j < 4; j++) {
                const float sx = x + (j - 1.5f) * 4 * k, h = len * (0.7f + 0.1f * j), tx = sx + sway * 0.6f, ty = base - h;
                line(sx, base, tx, ty, 0.9f * k, 0x4a8a3a);
                for (int l = 0; l < 3; l++) { const float a = l * 2.094f + j; ellipse(tx + cosf(a) * 2 * k, ty + sinf(a) * 1.6f * k, 1.9f * k, 1.6f * k, l & 1 ? 0x5aa84a : 0x4a9a3e); }
            }
            continue;
        }
        for (int j = 0; j < 7; j++) {                                          /* blades, seed heads on the tallest */
            const float sx = x + (j - 3) * 1.6f * k, h = len * (0.55f + 0.45f * (float)((j * 5) % 7) / 6.0f);
            const float tx = sx + sway + (j - 3) * 1.4f * k, ty = base - h;
            line(sx, base, (sx + tx) * 0.5f, base - h * 0.5f, 1.3f * k, j & 1 ? 0x5a9a3a : 0x6aae44);
            line((sx + tx) * 0.5f, base - h * 0.5f, tx, ty, 0.9f * k, j & 1 ? 0x5a9a3a : 0x7abe52);
            if (h > 0.6f * len && len > 0.05f * TANK_H) for (int sd = 0; sd < 3; sd++) ellipse(tx + (sd & 1 ? 1 : -1) * 0.8f * k, ty + sd * 1.6f * k, 0.9f * k, 1.1f * k, 0xc8b060);
        }
    }
}
/* THE TOYS: the shop's pieces on the top, at a box (x, y) of side z for the shop's pictures, or at their places */
static void sugar_at(float x, float y, float z) {                                  /* a sugar lump, (x, y) its foot */
    rect(x - z * 0.5f, y - z, x + z * 0.5f, y, 0xf4f4f0);
    rect(x - z * 0.5f, y - z, x + z * 0.5f, y - z * 0.8f, 0xffffff);
    rect(x + z * 0.25f, y - z, x + z * 0.5f, y, 0xd8d8d4);
    for (int i = 0; i < 4; i++) rect(x - z * 0.35f + i * z * 0.2f, y - z * 0.6f + (i & 1) * z * 0.2f, x - z * 0.28f + i * z * 0.2f, y - z * 0.53f + (i & 1) * z * 0.2f, 0xdcdcd8);
}
static void twig_at(float x0, float y0, float x1, float y1, float w) {
    line(x0, y0, x1, y1, w, 0x7a5430); line(x0, y0 - w * 0.25f, x1, y1 - w * 0.25f, w * 0.35f, 0x9a7048);
    const float mx = x0 + (x1 - x0) * 0.55f, my = y0 + (y1 - y0) * 0.55f;
    line(mx, my, mx - w * 1.5f, my - w * 2.6f, w * 0.5f, 0x7a5430);                 /* a side twig */
    ellipse(mx - w * 1.6f, my - w * 2.8f, w * 0.9f, w * 0.5f, 0x6a9a3a);            /* a leaf on it */
}
static void moss_at(float x, float y, float z, uint32_t moss) {                    /* a stone, its top grown with moss */
    ellipse(x, y - z * 0.35f, z * 0.6f, z * 0.38f, 0x8a8a86);
    ellipse(x - z * 0.15f, y - z * 0.48f, z * 0.32f, z * 0.15f, 0xa8a8a2);
    ellipse(x - z * 0.05f, y - z * 0.62f, z * 0.42f, z * 0.14f, moss);
    for (int i = 0; i < 5; i++) ellipse(x - z * 0.4f + i * z * 0.2f, y - z * 0.62f - (i & 1) * z * 0.06f, z * 0.08f, z * 0.07f, tint(moss, 0.3f));
}
static void sponge_at(float x, float y, float z) {
    rect(x - z * 0.55f, y - z * 0.45f, x + z * 0.55f, y, 0xe8c840);
    rect(x - z * 0.55f, y - z * 0.45f, x + z * 0.55f, y - z * 0.36f, 0xf8e070);
    for (int i = 0; i < 7; i++) { const uint32_t h = hash2(i, 5); ellipse(x - z * 0.45f + (h % 9) * z * 0.1f, y - z * 0.1f - ((h >> 4) % 3) * z * 0.1f, z * 0.05f, z * 0.04f, 0xb89820); }
}
static void lens_at(float x, float y, float z) {                                   /* a magnifying glass, (x, y) its handle's foot */
    line(x, y, x - z * 0.35f, y - z * 0.55f, z * 0.14f, 0x3a2a20);
    ellipse(x - z * 0.55f, y - z * 0.85f, z * 0.36f, z * 0.36f, 0x8a8a90);
    ellipse(x - z * 0.55f, y - z * 0.85f, z * 0.29f, z * 0.29f, 0xd4e8f0);
    ellipse(x - z * 0.64f, y - z * 0.95f, z * 0.08f, z * 0.06f, 0xffffff);
}
static void seeds_at(float x, float y, float z, int n) {                           /* a jar lid, (x, y) its foot, heaped with seeds */
    rect(x - z * 0.5f, y - z * 0.24f, x + z * 0.5f, y, 0x8a98a4);
    rect(x - z * 0.5f, y - z * 0.24f, x + z * 0.5f, y - z * 0.17f, 0xb4c2cc);
    static const signed char COL[12] = { 0, 2, 4, 1, 3, 0, 2, 4, 1, 3, 2, 2 }, ROW[12] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2 };
    for (int i = 0; i < n && i < 12; i++) {                                         /* (the heap fills from the lid up) */
        const float sx = x - z * 0.34f + COL[i] * z * 0.17f + (ROW[i] & 1) * z * 0.04f + (i == 11) * z * 0.12f, sy = y - z * 0.27f - ROW[i] * z * 0.1f;
        ellipse(sx, sy + z * 0.02f, z * 0.11f, z * 0.075f, 0x8a7040);
        ellipse(sx, sy, z * 0.1f, z * 0.065f, i & 1 ? 0xe4cc94 : 0xccb070);
    }
}
static void pebble_at(float x, float y, float r, float spin) {                     /* (x, y) its middle */
    ellipse(x, y, r, r * 0.9f, 0x9a9690);
    ellipse(x + cosf(spin) * r * 0.4f, y + sinf(spin) * r * 0.3f, r * 0.22f, r * 0.18f, 0x7a7670);
    ellipse(x - r * 0.35f, y - r * 0.4f, r * 0.3f, r * 0.2f, 0xc0bcb4);
}
static void draw_toys(const tank_t *t) {
    const float k = L.k;
    if (has(t, IT_SUGAR)) { const float x = sx_at(U_SUGAR); sugar_at(x, surf_at(x) + 1 * k, 9 * k); }
    if (has(t, IT_MOSS)) { const float x = sx_at(U_MOSS); moss_at(x, surf_at(x) + 1.5f * k, 18 * k, tank_coral_rgb(t)); }
    if (has(t, IT_SPONGE)) { const float x = sx_at(U_SPONGE); sponge_at(x, surf_at(x) + 1 * k, 16 * k); }
    if (has(t, IT_TWIG)) { float x0, y0, x1, y1; twig_ends(&x0, &y0, &x1, &y1); twig_at(x0, y0 + 1 * k, x1, y1, 2.6f * k); }
    if (has(t, IT_SEEDS)) { const float x = seeds_x(); seeds_at(x, surf_at(x) + 1 * k, 13 * k, C.seeds); }
    if (has(t, IT_PEBBLE)) { const float x = g_peb_x < 0 ? sx_at(0.5f) : g_peb_x; pebble_at(x, surf_at(x) - 5.5f * k, 7 * k, g_peb_spin); }
}
static void draw_toys_front(const tank_t *t) {
    if (has(t, IT_LENS)) lens_at(L.cr - 4 * L.k, L.floor_y + 9 * L.k, 40 * L.k);   /* standing on the frame's foot, leaning on the glass */
}
/* the food on the top (a dropped crumb, a sip at a mouth) */
static void draw_food(const tank_t *t) {
    const float k = L.k;
    for (int i = 0; i < MAX_FOOD; i++) {
        const food_t *p = &t->food[i];
        if (!p->alive) continue;
        ellipse(p->x, p->y, 1.5f * k, 1.1f * k, 0xd8a040);
        ellipse(p->x - 0.4f * k, p->y - 0.3f * k, 0.6f * k, 0.4f * k, 0xf8d888);
    }
}
/* the store's crumbs, the nursery's eggs, the queen */
static void draw_queen(void);
static void draw_rooms_life(void) {
    const float k = L.k;
    const int st = role_node(R_STORE);
    if (usable(st)) for (int i = 0; i < C.stored; i++) {                    /* the store: a heap of crumbs and honeydew */
        const float x = N[st].x + ((i % 8) - 3.5f) * 2.6f * k + ((i / 8) & 1) * 1.3f * k, y = floor_of(st) - 0.8f * k - (i / 8) * 1.8f * k;
        ellipse(x, y, 1.4f * k, 1.1f * k, i & 1 ? 0xd8a040 : 0xc89038);
    }
    if (usable(st)) for (int i = 0; i < C.seeds_stored; i++) {               /* ... and beside it the harvesters' seeds */
        const float x = N[st].x - 17 * k + ((i % 6) - 2.5f) * 2.2f * k + ((i / 6) & 1) * 1.1f * k, y = floor_of(st) - 0.7f * k - (i / 6) * 1.5f * k;
        ellipse(x, y, 1.2f * k, 0.8f * k, i & 1 ? 0xdcc490 : 0xc4a86c);
    }
    const int nn = nest_node();
    {   const int eggs = 5 + (int)g_eggs * 3;                                  /* the nursery: the queen's eggs, piled */
        if (room_open(nn) > 0.3f || nn != role_node(R_NURSERY))
            for (int i = 0; i < eggs; i++) {
                const float x = N[nn].x + 10 * k + ((i % 4) - 1.5f) * 2.6f * k + ((i / 4) & 1) * 1.3f * k, y = floor_of(nn) - 1.6f * k - (i / 4) * 2.2f * k;
                ellipse(x, y, 1.5f * k, 1.9f * k, 0xb8ae98);                          /* (an edge, so a pile reads as eggs) */
                ellipse(x, y, 1.1f * k, 1.5f * k, 0xf8f4e8);
            } }
    draw_queen();
}

/* ---- an ant ---------------------------------------------------------------------------------------------------
 * Drawn in its own frame: x forward (the way it faces), y down, the body's middle at (0, 0), its feet at y = ANT_UP,
 * in units of s, turned by its tilt. Its species is its fish's body (the family) and fins (the kind); its colours are
 * its fish's own mixed into the species', so a family looks like a family. */
typedef struct { float ox, oy, s; int face; float co, si, ang; } af_t;
static float AXf(const af_t *F, float lx, float ly) { return F->ox + (F->face * lx * F->co - ly * F->si) * F->s; }
static float AYf(const af_t *F, float lx, float ly) { return F->oy + (F->face * lx * F->si + ly * F->co) * F->s; }
static void a_ell(const af_t *F, float x, float y, float rx, float ry, float tilt, uint32_t c) { rellipse(AXf(F, x, y), AYf(F, x, y), rx * F->s, ry * F->s, F->ang + F->face * tilt, c); }
static void a_line(const af_t *F, float x0, float y0, float x1, float y1, float w, uint32_t c) { line(AXf(F, x0, y0), AYf(F, x0, y0), AXf(F, x1, y1), AYf(F, x1, y1), w * F->s, c); }
static void a_tri(const af_t *F, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) { tri(AXf(F, x0, y0), AYf(F, x0, y0), AXf(F, x1, y1), AYf(F, x1, y1), AXf(F, x2, y2), AYf(F, x2, y2), c); }

typedef struct { float x, y, ang, anim, step, grown; int face, act, carry, brood; bool walking, queen; } pose_t;
static void a_legs(const af_t *F, const pose_t *P, bool near, uint32_t c) {
    static const float CX[3] = { 1.5f, 0.8f, 0.0f }, KX[3] = { 3.1f, 0.9f, -2.3f }, FX[3] = { 4.1f, 0.9f, -3.6f };
    const bool still = !P->walking, tucked = P->act == ACT_SLEEP;
    for (int l = 0; l < 3; l++) {
        const float ph = P->step + (near ? 0 : (float)M_PI) + (l & 1 ? (float)M_PI : 0);
        const float sw = still ? 0 : 0.9f * sinf(ph), lift = still ? 0 : 0.6f * fmaxf(0, cosf(ph));
        float fx = FX[l] + sw + (near ? 0.2f : -0.2f), fy = ANT_UP - lift, kx = KX[l] + sw * 0.5f, ky = -1.2f;
        if (tucked) { fx = CX[l] + (FX[l] - CX[l]) * 0.5f; fy = ANT_UP - 0.9f; kx = CX[l] + (KX[l] - CX[l]) * 0.6f; ky = 0.2f; }
        a_line(F, CX[l], 0.6f, kx, ky, 0.6f, c);
        a_line(F, kx, ky, fx, fy, 0.5f, c);
    }
}
static void draw_ant_s(const fish_t *f, const pose_t *P, float s) {
    const int spc = species_of(f);
    const uint32_t own = f->color ? f->color & 0xffffff : 0x806040, acc = f->accent ? f->accent & 0xffffff : tint(own, 0.5f);
    const float callow = f->stage == STAGE_FRY ? 0.55f : f->stage == STAGE_JUV ? 0.2f : 0;   /* the young are pale */
    uint32_t body = mix(SPECIES[spc].base, own, 0.28f), gast = mix(SPECIES[spc].gaster, own, 0.22f);
    if (P->queen) { body = shade(body, 0.85f); gast = shade(gast, 0.8f); }
    body = mix(body, 0xe8d8c0, callow); gast = mix(gast, 0xe8d8c0, callow);
    const uint32_t leg = shade(body, 0.8f), far = shade(leg, 0.6f), dark = 0x100c0a;
    const af_t F0 = { P->x, P->y, s, P->face, cosf(P->ang), sinf(P->ang), P->ang }, *F = &F0;
    if (P->brood == BROOD_EGG) {                                            /* an egg: pearly, on end */
        a_ell(F, 0, ANT_UP - 1.9f, 1.35f, 1.9f, 0, 0xfaf6ec);
        a_ell(F, -0.4f, ANT_UP - 2.7f, 0.45f, 0.6f, 0, 0xffffff);
        return;
    }
    if (P->brood == BROOD_LARVA) {                                          /* a larva: a pale curled grub, growing as it is fed */
        const float g = 0.75f + 0.45f * P->grown;
        for (int i = 0; i < 4; i++) a_ell(F, (-2.4f + i * 1.6f) * g, ANT_UP - (ANT_UP - 1.6f + (i == 3) * 0.6f) * g, (1.6f - 0.1f * i) * g, 1.5f * g, 0, i & 1 ? 0xf4ecd8 : 0xfcf6e8);
        a_ell(F, 3.3f * g, ANT_UP - (ANT_UP - 0.6f) * g, 1.0f * g, 0.9f * g, 0, 0xe8dcc0);
        return;
    }
    if (P->brood == BROOD_PUPA) {                                           /* a cocoon: a silk case, the head's end darker */
        a_ell(F, -0.3f, ANT_UP - 1.8f, 4.4f, 1.8f, 0, 0xe4cc98);
        a_ell(F, 3.2f, ANT_UP - 1.8f, 1.1f, 1.3f, 0, 0xc4a466);
        for (int b = 0; b < 3; b++) a_line(F, -2.6f + b * 1.7f, ANT_UP - 3.2f, -2.8f + b * 1.7f, ANT_UP - 0.4f, 0.3f, 0xd0b47c);
        a_ell(F, -1.2f, ANT_UP - 2.9f, 1.6f, 0.4f, 0, 0xf4e4c0);
        return;
    }
    const float hs = SPECIES[spc].head, fat = SPECIES[spc].fat * (P->queen ? 1.5f : 1.0f);
    const bool sleep = P->act == ACT_SLEEP, busy = P->act == ACT_DIG || P->act == ACT_EAT || P->act == ACT_DRINK || P->act == ACT_NIBBLE || P->act == ACT_PICK;
    const float bob = busy ? 0.35f * sinf(P->anim * 12) : 0, low = sleep ? 0.7f : 0;
    a_legs(F, P, false, far);                                               /* the far legs */
    {   /* the antennae: elbowed, waving */
        const float wv = sleep ? 0 : sinf(P->anim * (P->act == ACT_GREET || P->act == ACT_GROOM ? 9.0f : 3.0f)) * 0.7f;
        const float hx = 4.1f + bob * hs, hy = -0.9f + low;
        const float ex = hx + 0.3f, ey = hy - 2.6f * hs, tx = sleep ? hx + 2.4f : hx + 3.0f + wv * 0.4f, ty = sleep ? hy + 0.6f : ey - 0.5f + wv;
        a_line(F, hx + 0.6f, hy - 1.0f * hs, ex, ey, 0.42f, far);
        a_line(F, ex, ey, tx, ty, 0.38f, far);
    }
    const float ga = P->queen ? 0.15f : 0.28f;
    a_ell(F, -5.0f * (0.85f + 0.15f * fat), -0.3f + low * 0.5f, 3.4f * fat, 2.55f * fat, ga, gast);   /* the gaster */
    if (SPECIES[spc].pot) a_ell(F, -5.5f, -0.9f, 1.6f * fat, 0.9f * fat, ga, tint(gast, 0.45f));       /* (a honeypot's: full, it shines) */
    if (SPECIES[spc].bands || f->pattern == PATTERN_BARS)                    /* bands: the species', or the inherited bars */
        for (int b = 0; b < 3; b++) a_line(F, -3.6f - b * 1.6f, -2.3f * fat + 0.3f, -3.9f - b * 1.6f, 2.0f * fat - 0.3f, 0.5f, mix(gast, acc, 0.6f));
    a_ell(F, -5.6f, -1.3f + low * 0.5f, 1.1f * fat, 0.5f * fat, ga, tint(gast, 0.35f));                /* its shine */
    if (SPECIES[spc].nodes == 2) { a_ell(F, -2.2f, 0.2f + low, 0.8f, 0.85f, 0, body); a_ell(F, -1.2f, 0.0f + low, 0.75f, 0.8f, 0, body); }
    else a_ell(F, -1.75f, 0.0f + low, 0.75f, 1.05f, 0, body);                                           /* the waist's node */
    a_ell(F, 0.7f, -0.3f + low, 2.35f, 1.25f, -0.15f, body);                                            /* the thorax */
    if (P->queen) a_ell(F, 0.9f, -1.0f + low, 1.6f, 0.7f, -0.1f, shade(body, 0.8f));                    /* (a queen's: broad, wing scars) */
    if (SPECIES[spc].spines) a_tri(F, -0.4f, -1.2f + low, 0.2f, -1.3f + low, -1.0f, -2.5f + low, body);
    const float hx = 4.1f + bob * hs, hy = -0.9f + low + bob * 0.5f;
    a_ell(F, hx, hy, 1.9f * hs, 1.65f * hs, -0.1f, body);                                               /* the head */
    a_ell(F, hx - 0.5f * hs, hy - 0.9f * hs, 0.9f * hs, 0.45f * hs, -0.1f, tint(body, 0.3f));
    {   const float open = P->act == ACT_DIG ? 0.6f * (0.5f + 0.5f * sinf(P->anim * 14)) : 0.15f;        /* the mandibles */
        a_tri(F, hx + 1.4f * hs, hy + 0.2f, hx + 1.5f * hs, hy + 0.9f, hx + 2.7f * hs, hy + 0.7f + open, leg);
        a_tri(F, hx + 1.4f * hs, hy + 0.5f, hx + 1.5f * hs, hy + 1.1f, hx + 2.5f * hs, hy + 1.3f - open, shade(leg, 0.8f)); }
    if (!sleep) a_ell(F, hx + 0.6f * hs, hy - 0.5f * hs, 0.5f, 0.55f, 0, dark);                         /* the eye */
    else a_line(F, hx + 0.2f * hs, hy - 0.4f * hs, hx + 1.0f * hs, hy - 0.4f * hs, 0.3f, dark);
    if (P->carry == CARRY_GRAIN) a_ell(F, hx + 3.2f * hs, hy + 0.9f, 1.4f, 1.2f, 0, tint(g_soil_top, 0.05f));   /* in its jaws */
    if (P->carry == CARRY_FOOD) a_ell(F, hx + 3.0f * hs, hy + 0.9f, 1.3f, 1.2f, 0, 0xe0a030);
    if (P->carry == CARRY_SEED) a_ell(F, hx + 3.1f * hs, hy + 0.9f, 1.4f, 0.85f, 0.3f, 0xd8c08a);
    a_legs(F, P, true, leg);                                                /* the near legs */
    if (P->act == ACT_DIG && !P->walking) {                                 /* digging: grains flicked back */
        for (int g = 0; g < 3; g++) {
            const float ph = fmodf(P->anim * 2.2f + g * 0.33f, 1.0f);
            a_ell(F, 5.0f - ph * 9.0f, 2.2f - 3.5f * ph * (1 - ph), 0.45f, 0.4f, 0, tint(g_soil_top, 0.1f));
        }
    }
}
/* an ant with its OUTLINE: its silhouette a pixel out each way in a dark edge, then the ant */
#define ANT_EDGE 0x281c14
static void draw_ant_edged(const fish_t *f, const pose_t *P, float s) {
    const int ox = g_ox, oy = g_oy;
    static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    g_sil = true; g_sil_c = ANT_EDGE;
    for (int d = 0; d < 4; d++) { g_ox = ox - D[d][0]; g_oy = oy - D[d][1]; draw_ant_s(f, P, s); }
    g_sil = false; g_ox = ox; g_oy = oy;
    draw_ant_s(f, P, s);
}
static const tank_t *g_t;                       /* (the frame being drawn: the queen takes its first ant's colours) */
static void draw_queen(void) {
    const int q = room_for(R_QUEEN);
    fish_t g; memset(&g, 0, sizeof g);
    g.stage = STAGE_ADULT; g.size = 1;
    for (int i = 0; g_t && i < N_FISH_SLOTS; i++) if (tank_swims(g_t, i)) { g.shape = g_t->fish[i].shape; g.fins = g_t->fish[i].fins; g.color = g_t->fish[i].color; break; }
    pose_t P; memset(&P, 0, sizeof P);
    const float s = L.k * 1.25f;
    P.face = -1; P.x = N[q].x - 2 * L.k; P.y = floor_of(q) - ANT_UP * s; P.anim = g_clock; P.queen = true; P.act = ACT_STAND;
    draw_ant_edged(&g, &P, s);
}
static pose_t pose_of(const ant_t *a) {
    pose_t P; memset(&P, 0, sizeof P);
    P.x = a->x; P.y = a->y; P.ang = a->ang; P.anim = a->anim; P.step = a->step; P.face = a->face;
    P.act = a->walking ? ACT_STAND : a->act; P.carry = a->carry; P.walking = a->walking;
    P.brood = brood_of(a); P.grown = larva_grown(a);
    return P;
}

/* the keeper's finger, down through the lid's feeding hole */
static void draw_finger(const tank_t *t) {
    if (t->hold_time < 0.4f || t->night) return;
    const float k = L.k, x = g_finger ? g_finger_x : t->hold_x;
    if (!finger_ok(x, g_finger ? g_finger_y : t->hold_y)) return;
    const float tip = g_finger ? finger_tip() : fminf(t->hold_y, surf_at(x) - 12 * k);
    line(x + 1 * k, 0, x + 1 * k, tip, 10 * k, 0xc89878);
    line(x, 0, x, tip, 9 * k, 0xf0c8a8);
    line(x - 2.6f * k, 0, x - 2.6f * k, tip, 2.2f * k, 0xf8dcc4);
    ellipse(x, tip, 4.5f * k, 4.5f * k, 0xf0c8a8);
    ellipse(x, tip + 0.5f * k, 2.6f * k, 2.4f * k, 0xf8e4dc);                 /* the nail (seen from the front) */
    for (int i = 1; i <= 2; i++) { const float cy = tip - (16 + 3 * i) * k; line(x - 3.5f * k, cy, x + 3.5f * k, cy - 1 * k, 0.8f * k, 0xd0a888); }
}
/* the frame: the posts, the lid with its air holes, the stand */
static void draw_frame(void) {
    const float k = L.k;
    rect(L.cl - 6 * k, L.lid, L.cl, L.floor_y, WOOD); rect(L.cl - 6 * k, L.lid, L.cl - 4.5f * k, L.floor_y, WOOD_L);   /* the posts */
    rect(L.cr, L.lid, L.cr + 6 * k, L.floor_y, WOOD); rect(L.cr + 4.5f * k, L.lid, L.cr + 6 * k, L.floor_y, WOOD_D);
    rect(L.cl - 8 * k, L.lid, L.cr + 8 * k, L.lid_b, WOOD);                                                            /* the lid */
    rect(L.cl - 8 * k, L.lid, L.cr + 8 * k, L.lid + 1.5f * k, WOOD_L);
    for (float x = L.cl + 14 * k; x < L.cr - 10 * k; x += 16 * k) ellipse(x, (L.lid + L.lid_b) * 0.5f + 0.5f * k, 1.6f * k, 1.2f * k, WOOD_D);   /* its air holes */
    rect(L.cl - 12 * k, L.floor_y, L.cr + 12 * k, L.floor_y + 14 * k, WOOD);                                            /* the stand */
    rect(L.cl - 12 * k, L.floor_y, L.cr + 12 * k, L.floor_y + 2 * k, WOOD_L);
    rect(L.cl - 12 * k, L.floor_y + 12 * k, L.cr + 12 * k, L.floor_y + 14 * k, WOOD_D);
}
/* the glass: a soft glint across it */
static void draw_glass(void) {
    const float k = L.k;
    for (int g = 0; g < 2; g++) {
        const float x0 = L.cl + (0.14f + 0.5f * g) * (L.cr - L.cl), w = (g ? 4 : 8) * k;
        for (int y = (int)L.lid_b; y < (int)L.floor_y; y += 1) {
            const float x = x0 + (y - L.lid_b) * 0.18f;
            if (x + w > L.cr) break;
            for (int xx = (int)x; xx < (int)(x + w); xx++) {
                uint16_t *p = &g_fb[(size_t)(y - g_oy) * g_stride + (xx - g_ox)];
                uint16_t v = FB_SWAP16(*p);
                int r = (v >> 11) & 31, gg = (v >> 5) & 63, b = v & 31;
                r += (31 - r) / 14; gg += (63 - gg) / 14; b += (31 - b) / 14;
                *p = FB_SWAP16((uint16_t)((r << 11) | (gg << 5) | b));
            }
        }
    }
}
/* the folded cover by day: a dark card lying on the lid, its label */
static void draw_card(void) {
    if (g_cover >= 0.05f) return;
    float x0, y0, x1, y1; card_box(&x0, &y0, &x1, &y1);
    const float k = L.k;
    rect(x0, y0, x1, y1, 0x2e4a34); rect(x0, y0, x1, y0 + 1.2f * k, 0x4a6e50);
    rect(x0 + 4 * k, y0 + 2 * k, x1 - 4 * k, y1 - 1.5f * k, 0xe8d8a8);
}
/* THE COVER: a dark green card sleeve slid down over the glass, a label on it */
static void draw_cover(void) {
    if (g_cover <= 0) return;
    const float k = L.k, e = g_cover * g_cover * (3 - 2 * g_cover);
    const float x0 = L.cl - 6 * k, x1 = L.cr + 6 * k, top = L.lid - 2 * k, bottom = L.floor_y + 4 * k;
    const float reach = top + (bottom - top) * e;
    rect(x0, top, x1, reach, 0x2e4a34);
    rect(x0, top, x0 + 2 * k, reach, 0x4a6e50); rect(x1 - 2 * k, top, x1, reach, 0x1e3424);
    rect(x0, reach - 2 * k, x1, reach, 0x1e3424);
    const float ly = top + (bottom - top) * 0.42f;                           /* the label, once the sleeve is past it */
    if (reach > ly + 26 * k) {
        rect(L.cx - 44 * k, ly, L.cx + 44 * k, ly + 24 * k, 0xe8d8a8);
        rect(L.cx - 44 * k, ly, L.cx + 44 * k, ly + 2 * k, 0xc8b480);
        for (int i = 0; i < 3; i++) {                                          /* three little ants on it */
            fish_t g; memset(&g, 0, sizeof g); g.stage = STAGE_ADULT; g.size = 1; g.color = 0x3a2a20;
            pose_t P; memset(&P, 0, sizeof P); P.face = 1; P.x = L.cx + (i - 1) * 24 * k; P.y = ly + 12 * k; P.step = i * 1.3f; P.walking = true;
            draw_ant_s(&g, &P, k * 0.9f);
        }
    }
}

/* THE SHOP'S PICTURES: the piece in a 32 x 32 box at (x, y) times sc; lit or locked (dim) */
void cage_item_icon(uint16_t *fb, int stride, int ox, int oy, int w, int h, int x, int y, int sc, int item, bool lit, const tank_t *t) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = ox; g_oy = oy; g_w = w; g_h = h; g_dim = lit ? 1.0f : 0.4f;
    const float z = 32.0f * sc, X = (float)x, Y = (float)y, q = z / 32;
    switch (item) {
    case IT_CLOVER:
        for (int j = 0; j < 3; j++) { const float sx = X + (10 + j * 6) * q, ty = Y + (8 + (j & 1) * 5) * q; line(sx, Y + z - 3 * q, sx + q, ty, 1.2f * q, 0x4a8a3a);
            for (int l = 0; l < 3; l++) { const float a = l * 2.094f + j; ellipse(sx + q + cosf(a) * 3 * q, ty + sinf(a) * 2.5f * q, 2.8f * q, 2.4f * q, l & 1 ? 0x5aa84a : 0x4a9a3e); } }
        break;
    case IT_SUGAR:  sugar_at(X + z * 0.5f, Y + z * 0.8f, z * 0.5f); break;
    case IT_TWIG:   twig_at(X + z * 0.85f, Y + z * 0.85f, X + z * 0.15f, Y + z * 0.25f, 3 * q); break;
    case IT_MOSS:   moss_at(X + z * 0.5f, Y + z * 0.9f, z * 0.9f, t ? tank_coral_rgb(t) : 0x6ab04a); break;
    case IT_SPONGE: sponge_at(X + z * 0.5f, Y + z * 0.75f, z * 0.75f); break;
    case IT_LENS:   lens_at(X + z * 0.85f, Y + z * 0.92f, z * 0.95f); break;
    case IT_PEBBLE: pebble_at(X + z * 0.5f, Y + z * 0.55f, 11 * q, 0.6f); break;
    case IT_SEEDS:  seeds_at(X + z * 0.5f, Y + z * 0.78f, z * 0.9f, SEED_DISH); break;
    default: break;
    }
}
/* a soil's swatch: the soil, a tunnel and a room in it, the lid over it */
void cage_bg_icon(uint16_t *fb, int stride, int ox, int oy, int w, int h, int x, int y, int sc, int bg, bool lit) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = ox; g_oy = oy; g_w = w; g_h = h; g_dim = lit ? 1.0f : 0.4f;
    bg = (unsigned)bg < BG_N ? bg : 0;
    const float z = 32.0f * sc, q = z / 32;
    for (int r = 0; r < (int)z; r++) rect((float)x, (float)(y + r), x + z, (float)(y + r + 1), r < 8 * q ? mix(WALL_TOP, 0xc8dce8, 0.3f) : mix(SOIL[bg].top, SOIL[bg].bot, (r - 8 * q) / (z - 8 * q)));
    const uint32_t tc = gel(bg) ? tint(SOIL[bg].top, 0.35f) : shade(SOIL[bg].top, 0.5f);
    cap_line(x + 12 * q, y + 8 * q, x + 18 * q, y + 20 * q, 3.5f * q, tc);
    ellipse(x + 22 * q, y + 23 * q, 6 * q, 3 * q, tc);
    rect((float)x, (float)y, x + z, y + 2.5f * q, WOOD);
}

/* AN ANT AS A PICTURE (render.c's draw_still: the cards, the keeper's rows, the setup's and family pages): side on,
 * facing right, on a strip of soil, about the size the fish's picture was */
void cage_draw_still(uint16_t *fb, int stride, int ox, int oy, int w, int h, float x, float y, float size, const fish_t *f, float room, double clock) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = ox; g_oy = oy; g_w = w; g_h = h; g_dim = 1;
    float s = size * 1.5f * (f->stage == STAGE_FRY ? 0.7f : f->stage == STAGE_JUV ? 0.85f : 1.0f);
    const float wide = 17;                                             /* its length at s = 1, the gaster's end to the jaws */
    if (room > 0 && wide * s > room * 30 * size) s = room * 30 * size / wide;
    pose_t P; memset(&P, 0, sizeof P);
    P.x = x - 0.5f * s; P.y = y; P.face = 1; P.anim = (float)fmod(clock, 1000.0); P.act = ACT_STAND;
    rect(P.x - 10 * s, P.y + ANT_UP * s, P.x + 10 * s, P.y + (ANT_UP + 1.6f) * s, 0xb89a68);   /* its strip of soil */
    draw_ant_edged(f, &P, s);
}
/* an ant alone, outlined: for the pictures (the selftest's sprites). pose 0 standing, 1 walking, 2 walking (the other
 * step), 3 asleep, 4 eating; (x, y) its feet */
void cage_draw_sprite(uint16_t *fb, int stride, int w, int h, float x, float y, float s, const fish_t *f, int face, int pose) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = 0; g_oy = 0; g_w = w; g_h = h; g_dim = 1;
    pose_t P; memset(&P, 0, sizeof P);
    P.x = x; P.y = y - ANT_UP * s; P.face = face < 0 ? -1 : 1;
    P.walking = pose == 1 || pose == 2; P.step = pose == 2 ? (float)M_PI * 0.5f : -(float)M_PI * 0.5f;
    P.act = pose == 3 ? ACT_SLEEP : pose == 4 ? ACT_EAT : ACT_STAND;
    draw_ant_edged(f, &P, s);
}

void cage_render(const tank_t *t, uint16_t *fb, int stride) {
    layout();
    g_fb = fb; g_stride = stride; g_ox = g_oy = 0; g_w = TANK_W; g_h = TANK_H; g_t = t;
    g_dim = t->night ? 0.42f : setup_active() ? 0.38f : 1.0f;   /* the setup's light words need the dark the tank's water gave them */
    draw_room();
    draw_air_and_soil(t);
    draw_tunnels();
    draw_faces();
    draw_rooms_life();
    draw_grass(t);
    draw_fixtures(t);
    draw_toys(t);
    draw_food(t);
    draw_finger(t);
    for (int pass = 0; pass < 2; pass++)                  /* the ants at their places, then the walking ones over them */
        for (int i = 0; i < N_FISH_SLOTS; i++) {
            if (!tank_swims(t, i) || !A[i].init) continue;
            if (A[i].walking != (pass == 1)) continue;
            ant_t *a = &A[i];
            const fish_t *f = &t->fish[i];
            if (!a->walking && a->act == ACT_STAND && (t->night || (a->goal == GOAL_REST && f->energy < 4))) a->act = ACT_SLEEP;
            else if (a->act == ACT_SLEEP && !t->night && a->goal != GOAL_REST) a->act = ACT_STAND;
            pose_t P = pose_of(a); float sc = ant_scale(f);
            if (P.brood >= BROOD_EGG && P.brood <= BROOD_PUPA) {        /* the brood: drawn at its own size, on the nursery's floor */
                sc = L.k * (P.brood == BROOD_EGG ? 1.5f : 1.2f);         /* (the cocoon about the size of the callow it makes) */
                if (a->loc == LOC_NODE) P.y = floor_of(a->node) - ANT_UP * sc;
            }
            draw_ant_edged(f, &P, sc);
        }
    draw_glass();
    draw_frame();
    draw_toys_front(t);
    draw_card();
    draw_cover();
}

#endif
