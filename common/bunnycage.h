/* bunnycage.h - THE BUNNY CAGE's own calls (pocket-bunny-cage, 2026-12-20; docs/BUNNY_PLAN.md).
 *
 * Under PT_BUNNY the cage's calls (cage.h) and the ant farm's (antfarm.h: the shape, a new cage) are answered by
 * common/bunnycage.c: the tank is drawn and lived in as a bunny cage. These few are the cage's own, for the self-test. */
#ifndef POCKET_BUNNY_CAGE_H
#define POCKET_BUNNY_CAGE_H

#include <stdbool.h>

/* where bunny i is: 0 the floor, 1 the house's roof, 2 inside the house, 3 inside the tunnel, 4 by the keeper's hand (-1: none) */
enum { BUNNY_FLOOR, BUNNY_ROOF, BUNNY_HOUSE, BUNNY_TUNNEL, BUNNY_HAND };
int   bunny_loc(int i);
/* what bunny i is doing at its place (-1: hopping, or none): bunnycage.c's ACT_* order */
enum { BUNNY_SIT, BUNNY_EAT, BUNNY_HAY, BUNNY_DRINK, BUNNY_SLEEP, BUNNY_GROOM, BUNNY_DIG, BUNNY_TEND, BUNNY_NUZZLE, BUNNY_PUSH,
       BUNNY_NIBBLE, BUNNY_PETTED, BUNNY_UP, BUNNY_BINKY, BUNNY_CHEW, BUNNY_FLOP, BUNNY_LAP };
int   bunny_act(int i);
bool  bunny_hidden(int i);                   /* inside the house or the tunnel: drawn behind its front */
float bunny_lift(int i);                     /* how high in the air (a hop, a binky) */
void  bunny_house(float *x0, float *x1, float *roof);
float bunny_house_u(void);

#endif
