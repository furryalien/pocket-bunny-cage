/* cage.h - THE BIRD CAGE (pocket-cage, 2026-12-13; docs/CAGE_PLAN.md phase 1).
 *
 * Under PT_CAGE the tank is drawn and lived in as a bird cage. The tank's own
 * game goes on underneath unchanged - the model's goals, hunger, growth,
 * trust, the saves, the pages - and this layer only decides where each bird
 * is and draws it:
 *
 *  cage_tick   after tank_tick, every frame: each swimming fish is a bird that
 *              acts on its goal (seed cup, water dish, a toy, a friend's perch,
 *              the swing, the top perch to roost), flies there in an arc and
 *              sits. The fish's x / y follow the bird, so a tap, food and a
 *              friend's distance all find it where it is drawn. A bird at the
 *              seed cup drops seed into its own beak: tank.c's eating takes it
 *              as a meal (hunger, growth, the meal counts).
 *  cage_render the whole frame: the wall, the cage, the perches and toys, the
 *              seed, the birds. render_tank hands its frame over when the cage
 *              is on.
 *
 * Off by default: a PT_CAGE build's self-tests draw and run the tank as
 * upstream's (the sim turns the cage on for its window). */
#ifndef POCKET_CAGE_CAGE_H
#define POCKET_CAGE_CAGE_H

#include <stdbool.h>
#include <stdint.h>

struct tank;

void cage_set_on(bool on);
bool cage_on(void);
void cage_tick(struct tank *t, float dt);
void cage_render(const struct tank *t, uint16_t *fb, int stride);

/* THE CHORES (phase 1). The seed cup and the water dish empty as the birds eat and drink, and droppings gather on
 * the floor. tank.c hands its glass touches over first (PT_CAGE): a tap on the cup or the dish fills it (cage_tap,
 * true: the tap was the cage's), a stroke along the floor cleans it (cage_wipe). */
bool  cage_tap(struct tank *t, float x, float y);
void  cage_wipe(struct tank *t, float x, float y);
float cage_seed_level(void);                 /* 0..1 */
float cage_water_level(void);                /* 0..1 */
int   cage_droppings(void);
void  cage_seed_spot(float *x, float *y);    /* (the self-test) a point on the cup, on the dish */
void  cage_water_spot(float *x, float *y);
/* the chores' state, kept beside the save (the sim: cage.dat). get fills buf (cage_state_size bytes); set takes it
 * back (false: not a cage state - left as it was) */
int   cage_state_size(void);
void  cage_state_get(void *buf);
bool  cage_state_set(const void *buf, int n);

/* (the self-test) bird i: perched (not in flight), and where its feet are */
bool cage_bird_perched(int i);
void cage_bird_feet(int i, float *x, float *y);
/* (the self-test) the cage's inside: x from x0 to x1, y from top to the floor */
void cage_inside(float *x0, float *x1, float *top, float *floor_y);

#endif
