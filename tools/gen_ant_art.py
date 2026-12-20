#!/usr/bin/env python3
"""gen_ant_art.py - draw the ant farm's own pictures into assets/ant_icons/ (pocket-ant-farm, 2026-12-19).

The tank's pictures that show a fish, a sand dollar or the sea (and the cage's birds, cages and feathers in their place)
get an ant farm's instead: the ants' badges, the farm's badges, the money (a sugar cube), the menu's farms, the card's
personality poles. The ants are the farm's own, cut from the sim's sprite sheets (sim/selftest_ants.c's "sprites_*"
shots: cage_draw_sprite in common/antfarm.c, outlined as in the farm); the props round them are drawn here, outlined
the same way (the helpers are tools/gen_cage_art.py's).

    cd sim && make ANTS=1 TALL=1 && CAGE_SHOT=/tmp/art/a ./antsim-tall --selftest-ants
    python3 tools/gen_ant_art.py /tmp/art/a                                    # -> assets/ant_icons/*.png
    python3 tools/gen_cage_icons.py assets/ant_icons common/ant_icons ant_icon  # -> common/ant_icons.c / .h

Each picture is named for the tank icon it stands for, as the cage's are (render.c's cage_pic pairs them up).
"""
import os, sys
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_cage_art import (layer, outlined, disc, hand_open, finger, sparkle, put, EDGE, GOLD_L, WOOD, WOOD_D, WOOD_L,  # noqa: E402
                          SKIN, WATER, WATER_L, TEAL, RED, WHITE)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "ant_icons")

SUGAR, SUGAR_D, SUGAR_L = (246, 244, 236, 255), (200, 196, 186, 255), (255, 255, 255, 255)
HONEY, HONEY_D, HONEY_L = (236, 168, 40, 255), (184, 112, 20, 255), (252, 210, 110, 255)
CAP, CAP_D = (214, 58, 50, 255), (150, 34, 30, 255)
SAND, SAND_D, SAND_L = (226, 196, 140, 255), (184, 150, 96, 255), (240, 218, 172, 255)
TUNNEL = (120, 92, 58, 255)
GRASS, GRASS_D = (110, 176, 70, 255), (70, 126, 44, 255)
SLEEVE, SLEEVE_D, SLEEVE_L = (46, 96, 58, 255), (30, 66, 40, 255), (74, 132, 86, 255)
STONE, STONE_D = (150, 150, 156, 255), (104, 104, 112, 255)
EGG = (250, 248, 236, 255)
GLASS = (200, 228, 240, 255)

# ---- the ants -------------------------------------------------------------------------------------------------------
SPECIES = {"black": 0, "wood": 1, "fire": 2, "weaver": 3}
POSES = {"stand": 0, "walk": 1, "walk2": 2, "sleep": 3, "eat": 4, "standleft": 5}
SIZES = {"s": 70, "m": 120, "l": 150, "xl": 180}      # the sheets' scales (x 100): an ant ~11, 19, 24, 28 px long
SHEETS = {}


def sheet(prefix, size):
    if size not in SHEETS:
        SHEETS[size] = Image.open(f"{prefix}_sprites_{SIZES[size]}.ppm").convert("RGBA")
    return SHEETS[size]


def ant(prefix, species="black", pose="stand", size="m", flip=False):
    """the ant cut from its cell: (sprite, feet x, feet y) - the feet in the sprite's own pixels"""
    sh = sheet(prefix, size)
    r, c = SPECIES[species], POSES[pose]
    cell = sh.crop((64 * c, 64 * r, 64 * c + 64, 64 * r + 64))
    px = cell.load()
    for y in range(64):
        for x in range(64):
            p = px[x, y]
            if p[0] > 240 and p[1] < 16 and p[2] > 240:
                px[x, y] = (0, 0, 0, 0)
    bb = cell.getbbox()
    spr = cell.crop(bb)
    fx, fy = 36 - bb[0], 44 - bb[1]
    if flip:
        spr = spr.transpose(Image.FLIP_LEFT_RIGHT)
        fx = spr.width - 1 - fx
    return spr, fx, fy


def put_ant(img, prefix, feet_x, feet_y, **kw):
    spr, fx, fy = ant(prefix, **kw)
    put(img, spr, feet_x - fx, feet_y - fy)
    return spr.width, spr.height


# ---- the props ------------------------------------------------------------------------------------------------------
def cube(size):
    """THE MONEY: a sugar cube, seen from a corner, a glint on its top"""
    img = layer(size, size); lay = layer(size, size); d = ImageDraw.Draw(lay)
    s = size
    top = [(s * 0.50, s * 0.10), (s * 0.90, s * 0.30), (s * 0.50, s * 0.50), (s * 0.10, s * 0.30)]
    left = [(s * 0.10, s * 0.30), (s * 0.50, s * 0.50), (s * 0.50, s * 0.92), (s * 0.10, s * 0.72)]
    right = [(s * 0.50, s * 0.50), (s * 0.90, s * 0.30), (s * 0.90, s * 0.72), (s * 0.50, s * 0.92)]
    d.polygon(top, fill=SUGAR_L); d.polygon(left, fill=SUGAR); d.polygon(right, fill=SUGAR_D)
    if s >= 24:                                       # the grains: a few specks on the sides
        for fx, fy in ((0.22, 0.48), (0.32, 0.66), (0.66, 0.56), (0.78, 0.44), (0.70, 0.74)):
            d.point((s * fx, s * fy), fill=(222, 218, 206, 255) if fx < 0.5 else (176, 172, 162, 255))
    outlined(img, lay)
    if s >= 24:
        sparkle(ImageDraw.Draw(img), int(s * 0.62), int(s * 0.24), max(1, s // 20), WHITE)
    return img


def honey_cap(d, cx, y, w=14):
    """the bottle cap of honey: a red cap, honey heaped gold in it; y its rim"""
    d.rectangle((cx - w // 2, y, cx + w // 2, y + 4), fill=CAP)
    d.line((cx - w // 2, y + 4, cx + w // 2, y + 4), fill=CAP_D)
    d.ellipse((cx - w // 2 + 1, y - 2, cx + w // 2 - 1, y + 2), fill=HONEY)
    d.point((cx - 2, y - 1), fill=HONEY_L)


def drop(d, x, y, r=2):
    """a drop of honey, its point up"""
    d.polygon([(x, y - 2 * r), (x - r, y), (x + r, y)], fill=HONEY)
    disc(d, x, y, r, HONEY)
    d.point((x - 1, y - 1), fill=HONEY_L)


def tuft(d, x, y0, y1, blades=4):
    """a grass tuft from its foot (x, y1) up to y0"""
    for k in range(blades):
        dx = (k - (blades - 1) / 2) * 2
        d.line((x + dx * 0.3, y1, x + dx, y0 + abs(dx)), fill=GRASS if k % 2 else GRASS_D)


def farm(d, x0, y0, x1, y1, tunnel=True):
    """a small ant farm: a wooden frame, sand behind its glass, a tunnel dug through"""
    d.rectangle((x0, y0, x1, y1), fill=WOOD)
    d.rectangle((x0 + 2, y0 + 3, x1 - 2, y1 - 2), fill=GLASS)
    sy = y0 + 3 + (y1 - y0) // 3
    d.rectangle((x0 + 2, sy, x1 - 2, y1 - 2), fill=SAND)
    d.line((x0, y0, x1, y0), fill=WOOD_L)
    if tunnel:
        mx = (x0 + x1) // 2
        d.line((mx, sy, mx - 2, sy + 4), fill=TUNNEL)
        d.line((mx - 2, sy + 4, x1 - 4, y1 - 4), fill=TUNNEL)
        d.line((mx - 1, sy + 6, x0 + 4, sy + 7), fill=TUNNEL)


def heart(d, hx, hy, hr):
    disc(d, hx - hr, hy, hr, RED); disc(d, hx + hr, hy, hr, RED)
    d.polygon([(hx - 2 * hr - 0.5, hy), (hx + 2 * hr + 0.5, hy), (hx, hy + 2 * hr + 1)], fill=RED)


def make(prefix):
    P = {}

    # the money
    P["ms_sand_dollar"] = cube(32)
    P["foot_sand_dollar"] = cube(36)
    P["shop_sand_dollar_64"] = cube(64)
    P["shop_sand_dollar_16"] = cube(16)

    # FIRST MEAL FROM YOU: a drop of honey on an open hand, an ant at it
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    hand_open(d, 1, 27, 1.0)
    drop(d, 12, 21, 2)
    outlined(img, lay)
    put_ant(img, prefix, 24, 23, species="wood", pose="eat", size="m", flip=True)
    P["ms_first_meal"] = img

    # FIRST HOLD: the ant climbs onto a finger
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    finger(d, 0, 24, 26)
    outlined(img, lay)
    put_ant(img, prefix, 17, 23, species="black", pose="walk", size="m", flip=True)
    P["ms_first_hold_approach"] = img

    # FIRST GRASS (the seagrass's): an ant at a grass tuft
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((1, 26, 30, 29), fill=SAND); d.line((1, 26, 30, 26), fill=SAND_L)
    tuft(d, 9, 4, 26, 5)
    outlined(img, lay)
    put_ant(img, prefix, 22, 26, species="fire", pose="eat", size="m", flip=True)
    P["ms_first_seagrass"] = img

    # FIRST FOLLOW: one ant after another, along a tunnel
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((0, 22, 31, 29), fill=SAND); d.rectangle((0, 15, 31, 21), fill=TUNNEL)
    img.alpha_composite(lay)
    put_ant(img, prefix, 23, 21, species="black", pose="walk", size="s")
    put_ant(img, prefix, 9, 21, species="wood", pose="walk2", size="s")
    P["ms_first_follow"] = img

    # FIRST DART: a quick run, the dust behind
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    for k, yy in enumerate((13, 17, 21)):
        d.line((1 + 2 * k, yy, 8 + k, yy), fill=SAND_D)
    img.alpha_composite(lay)
    put_ant(img, prefix, 20, 23, species="fire", pose="walk", size="l")
    P["ms_first_dart"] = img

    # THE FARM's: FIRST FEEDING - a fresh drop on the honey cap
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    honey_cap(d, 16, 21, 20)
    drop(d, 16, 12, 3)
    outlined(img, lay)
    P["ms_first_feeding"] = img

    # FIRST TRIMMING: the scissors (the tool's own picture) by a grass tuft
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    tuft(d, 24, 3, 27, 5)
    outlined(img, lay)
    sc = Image.open(os.path.join(ROOT, "assets", "icons", "tool_scissors.png")).convert("RGBA")
    img.alpha_composite(sc, (0, 32 - sc.height))
    P["ms_first_trimming"] = img

    # FIRST TIDY (the glass's cleaning): the top swept clear - the sand smooth, a shine over it
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((2, 18, 29, 28), fill=SAND)
    d.line((2, 18, 29, 18), fill=SAND_L)
    d.line((8, 23, 12, 26), fill=TUNNEL); d.line((12, 26, 22, 25), fill=TUNNEL)
    outlined(img, lay)
    d2 = ImageDraw.Draw(img)
    sparkle(d2, 7, 9, 2, WHITE); sparkle(d2, 24, 7, 2, WHITE); sparkle(d2, 17, 13, 1, WHITE)
    P["ms_first_glass_cleaning"] = img

    # FIRST QUIET NIGHT: the farm in its card sleeve, the moon up
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((4, 9, 26, 28), fill=SLEEVE)
    d.rectangle((3, 7, 27, 9), fill=WOOD)
    for fx in (10, 16, 22):
        d.line((fx, 10, fx, 28), fill=SLEEVE_D)
    d.line((5, 11, 5, 27), fill=SLEEVE_L)
    d.rectangle((2, 28, 28, 29), fill=WOOD_D)
    outlined(img, lay)
    lay = layer(32, 32); d = ImageDraw.Draw(lay)
    disc(d, 27, 4, 4, (250, 236, 150, 255)); disc(d, 29, 2, 3, (0, 0, 0, 0))
    img.alpha_composite(lay)
    P["ms_first_quiet_night"] = img

    # FIRST PLAY: an ant heaving the pebble
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    disc(d, 24, 22, 6, STONE)
    d.arc((19, 17, 29, 27), 200, 290, fill=(196, 196, 204, 255))
    d.point((22, 19), fill=(210, 210, 216, 255))
    outlined(img, lay)
    put_ant(img, prefix, 12, 28, species="weaver", pose="walk", size="m")
    P["ms_first_play_session"] = img

    # CHANGED SOMEONE: an ant, a sparkle round it
    img = layer(32, 32)
    put_ant(img, prefix, 16, 24, species="weaver", pose="stand", size="l")
    d2 = ImageDraw.Draw(img)
    sparkle(d2, 26, 6, 2, GOLD_L); sparkle(d2, 5, 9, 2, GOLD_L); sparkle(d2, 28, 20, 1, GOLD_L)
    P["ms_tank_changed_someone"] = img

    # FIRST DRINK (the bubbles'): an ant at the water tube's damp cotton, drops by it
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((2, 12, 20, 19), fill=(206, 226, 236, 255))
    d.rectangle((3, 14, 18, 18), fill=WATER)
    d.line((3, 14, 18, 14), fill=WATER_L)
    d.rectangle((20, 12, 25, 19), fill=WHITE)
    outlined(img, lay)
    put_ant(img, prefix, 26, 29, species="black", pose="eat", size="s", flip=True)
    lay = layer(32, 32); d = ImageDraw.Draw(lay)
    for x, y in ((27, 21), (29, 17), (24, 23)):
        d.rectangle((x, y, x, y + 1), fill=WATER_L)
    img.alpha_composite(lay)
    P["ms_first_splash"] = img

    # FIRST LOOKOUT (the reef's): an ant up on the moss stone, the twig behind it
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.line((24, 30, 27, 3), fill=WOOD, width=3)
    d.line((26, 12, 30, 9), fill=WOOD, width=2)
    d.ellipse((2, 17, 24, 30), fill=STONE)
    d.ellipse((4, 16, 20, 22), fill=GRASS)
    for x, y in ((7, 18), (12, 17), (16, 19)):
        d.point((x, y), fill=GRASS_D)
    d.arc((4, 20, 22, 30), 20, 120, fill=STONE_D)
    outlined(img, lay)
    put_ant(img, prefix, 13, 17, species="black", pose="stand", size="m")
    P["ms_first_reef"] = img

    # FIRST SALE: an ant and a sugar cube
    img = layer(32, 32)
    put_ant(img, prefix, 12, 27, species="wood", pose="stand", size="m")
    img.alpha_composite(cube(15), (17, 15))
    P["ms_first_sale"] = img

    # THE MAGNIFIER (the seahorse's): an ant seen big through the glass
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.line((21, 21, 29, 29), fill=WOOD_D, width=3)
    img.alpha_composite(lay)
    lens = layer(32, 32); dl = ImageDraw.Draw(lens)
    dl.ellipse((2, 2, 24, 24), fill=(214, 236, 246, 255))
    outlined(img, lens)
    put_ant(img, prefix, 13, 17, species="fire", pose="stand", size="m")
    ring = layer(32, 32); dr = ImageDraw.Draw(ring)
    dr.ellipse((1, 1, 25, 25), outline=(120, 124, 134, 255), width=2)
    dr.arc((6, 6, 20, 20), 200, 250, fill=WHITE)
    img.alpha_composite(ring)
    P["ms_seahorse_fed"] = img

    # THE MENU: MY FARMS (the tanks on a shelf)
    img = layer(36, 36); lay = layer(36, 36); d = ImageDraw.Draw(lay)
    d.rectangle((1, 29, 34, 32), fill=WOOD)
    d.line((1, 29, 34, 29), fill=WOOD_L)
    farm(d, 2, 8, 16, 28)
    farm(d, 19, 12, 33, 28)
    outlined(img, lay)
    P["foot_my_tanks"] = img

    # SIDE BY SIDE (settings' link): two farms and the signal between
    img = layer(36, 36); lay = layer(36, 36); d = ImageDraw.Draw(lay)
    farm(d, 1, 14, 14, 31)
    farm(d, 22, 14, 35, 31)
    outlined(img, lay)
    d2 = ImageDraw.Draw(img)
    for r in (3, 6, 9):
        d2.arc((18 - r, 12 - r, 18 + r, 12 + r), 220, 320, fill=TEAL)
    disc(d2, 18, 12, 1, TEAL)
    P["settings_link"] = img

    # GIVE: an ant on an open hand
    img = layer(36, 36); lay = layer(36, 36); d = ImageDraw.Draw(lay)
    hand_open(d, 3, 31, 1.6)
    outlined(img, lay)
    put_ant(img, prefix, 20, 24, species="wood", pose="stand", size="l")
    P["tool_give"] = img

    # BREED: two ants by their eggs, a heart over them
    def brood_pair(n, big):
        img = layer(n, n); lay = layer(n, n); d = ImageDraw.Draw(lay)
        cy = n - 2                                    # the eggs along the foot, the pair over them
        r = 2 if big else 1
        for k in range(3):
            ex = n / 2 + (k - 1) * (2 * r + 2)
            d.ellipse((ex - r, cy - 2 * r - 1, ex + r, cy), fill=EGG)
        outlined(img, lay)
        ay = cy - 2 * r - 3
        put_ant(img, prefix, n * 0.27, ay, species="black", pose="stand", size="s")
        put_ant(img, prefix, n * 0.78, ay, species="wood", pose="standleft", size="s")
        d2 = ImageDraw.Draw(img)
        heart(d2, n / 2, 6 if big else 4, 2 if big else 1)
        return img
    P["shop_breed"] = brood_pair(32, True)
    P["tool_breed"] = brood_pair(24, False)

    # THE SUGAR LUMP (the snail's card)
    img = layer(32, 32)
    img.alpha_composite(cube(26), (3, 4))
    P["snail_upright"] = img

    # THE CARD's personality poles, 16 / 24 / 32 (the vicons': shy-bold, solo-social, cautious-curious)
    for n, sz, s2 in ((16, "s", "s"), (24, "m", "s"), (32, "l", "s")):
        # SHY: an ant peeking out from behind a grass tuft
        img = layer(n, n)
        put_ant(img, prefix, n * 0.62, n - 2, species="black", pose="standleft", size=sz)
        lay = layer(n, n); d = ImageDraw.Draw(lay)
        tuft(d, int(n * 0.3), 1, n - 2, 4 if n > 16 else 3)
        outlined(img, lay)
        P[f"vi_shy_{n}"] = img
        # BOLD: an ant up front, a shout over it
        img = layer(n, n)
        put_ant(img, prefix, n * 0.45, n - 2, species="fire", pose="stand", size=sz)
        d2 = ImageDraw.Draw(img)
        d2.line((n - 3, 1, n - 3, n * 0.3), fill=(255, 214, 80, 255)); d2.point((n - 3, n * 0.3 + 2), fill=(255, 214, 80, 255))
        P[f"vi_bold_{n}"] = img
        # SOLO: one ant
        img = layer(n, n)
        put_ant(img, prefix, n * 0.5, n - 2, species="black", pose="stand", size=sz)
        P[f"vi_solo_{n}"] = img
        # SOCIAL: two ants, feelers touching
        img = layer(n, n)
        put_ant(img, prefix, n * 0.30, n - 2, species="black", pose="stand", size=s2)
        put_ant(img, prefix, n * 0.74, n - 2, species="wood", pose="standleft", size=s2)
        P[f"vi_social_{n}"] = img
        # CAUTIOUS: an ant asleep, curled
        img = layer(n, n)
        put_ant(img, prefix, n * 0.5, n - 2, species="weaver", pose="sleep", size=sz)
        P[f"vi_cautious_{n}"] = img
        # CURIOUS: an ant and a question over it
        img = layer(n, n)
        put_ant(img, prefix, n * 0.4, n - 2, species="weaver", pose="stand", size=sz)
        d2 = ImageDraw.Draw(img)
        q = max(1, n // 16)
        x0, y0 = n - 5 * q, 1
        d2.line((x0, y0, x0 + 2 * q, y0), fill=WHITE); d2.line((x0 + 3 * q, y0 + q, x0 + 3 * q, y0 + 2 * q), fill=WHITE)
        d2.line((x0 + q, y0 + 3 * q, x0 + 2 * q, y0 + 3 * q), fill=WHITE); d2.line((x0 + q, y0 + 4 * q, x0 + q, y0 + 4 * q), fill=WHITE)
        d2.point((x0 + q, y0 + 6 * q), fill=WHITE)
        P[f"vi_curious_{n}"] = img

    os.makedirs(OUT, exist_ok=True)
    for name, img in P.items():
        img.save(os.path.join(OUT, name + ".png"))
    print(f"wrote {len(P)} pictures to assets/ant_icons/")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    make(sys.argv[1])
