/* antfarm.h - THE ANT FARM's own calls (pocket-ant-farm, 2026-12-19; docs/ANT_PLAN.md).
 *
 * Under PT_ANTS the cage's calls (cage.h) are answered by common/antfarm.c: the tank is drawn and lived in as an ant
 * farm, two panes of glass with soil between them. These few are the farm's own, for the sim and its self-test. */
#ifndef POCKET_ANT_FARM_ANTFARM_H
#define POCKET_ANT_FARM_ANTFARM_H

#include <stdbool.h>

/* THE TUNNELS: how much of the colony's plan is dug (0 a fresh farm's first shaft .. 1 every tunnel and chamber), and
 * set it (the sim's ANTS_DUG=<0..1> for pictures; the self-test). Saved with the chores' state */
float ants_dug(void);
void  ants_dig_to(float frac);
/* (tests) ant i is digging at the tunnels' face; carrying a grain of sand or a crumb; resting in a chamber; and how many
 * crumbs are stored in the store chamber */
bool  ants_ant_digging(int i);
bool  ants_ant_carrying(int i);
int   ants_stored(void);
/* (tests) the farm's places: the soil's surface at x, the feeder's (the honey cap's) and the water tube's mouth's x */
float ants_surface_y(float x);

/* PHASE 2 (tests). THE PLAN GROWS ON: the plan's nodes now (14, the plan's own, until it is all dug; then branches grow
 * on, up to 30); dig all of it and grow branches until the soil is full (the count); every branch clear of the others.
 * THE BROOD: ant i's stage in the nursery (0 none, 1 egg, 2 larva, 3 cocoon, 4 callow); ant i tending the brood. THE SEEDS: the seed lid's
 * seeds and the store's, and where to tap the lid */
int   ants_nodes(void);
int   ants_grow_all(void);
bool  ants_plan_clear(void);
int   ants_brood_stage(int i);
bool  ants_ant_nursing(int i);
int   ants_seeds(void);
int   ants_seeds_stored(void);
void  ants_seeds_spot(float *x, float *y);

/* THE FARM'S SHAPE (2026-12-19): TALL (portrait, the 410 x 656 world) or WIDE (landscape, a wide world). The two are
 * two builds; a new farm's WELCOME page offers the other when the platform can start it (ants_shape_offer), and the
 * keeper's pick is taken by the platform once (ants_shape_take: 1 wide, 0 tall, -1 none), which keeps it and starts the
 * other build. ants_new_farm: a new farm's soil, undug, with fresh honey and water (a reset, the other build's start) */
bool ants_shape_wide(void);
void ants_shape_offer(bool on);
bool ants_shape_offered(void);
void ants_shape_pick(bool wide);
int  ants_shape_take(void);
void ants_new_farm(void);

#endif
