#!/usr/bin/env python3
"""gen_bunny_art.py - draw the bunny cage's own pictures into assets/bunny_icons/ (pocket-bunny-cage, 2026-12-20).

The tank's pictures that show a fish, a sand dollar or the sea (and the ant farm's ants, sugar and farms in their
place) get a bunny cage's instead: the bunnies' badges, the cage's badges, the money (a carrot), the menu's cages, the
card's personality poles. The bunnies are the cage's own, cut from the sim's sprite sheets (sim/selftest_bunny.c's
"sprites_*" shots: cage_draw_sprite in common/bunnycage.c, outlined as in the cage); the props round them are drawn
here, outlined the same way (the helpers are tools/gen_cage_art.py's).

    cd sim && make BUNNY=1 && CAGE_SHOT=/tmp/art/b ./bunnysim --selftest-bunny
    python3 tools/gen_bunny_art.py /tmp/art/b                                       # -> assets/bunny_icons/*.png
    python3 tools/gen_cage_icons.py assets/bunny_icons common/bunny_icons bunny_icon  # -> common/bunny_icons.c / .h

Each picture is named for the tank icon it stands for, as the ant farm's are (render.c's CAGE_ICON pairs them up).
"""
import os, sys
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_cage_art import (layer, outlined, disc, hand_open, finger, sparkle, put, GOLD_L, WOOD, WOOD_D, WOOD_L,  # noqa: E402
                          WATER, WATER_L, TEAL, RED, WHITE)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "bunny_icons")

CARROT, CARROT_D, CARROT_L = (240, 130, 40, 255), (190, 88, 24, 255), (255, 176, 90, 255)
LEAF, LEAF_D = (98, 178, 72, 255), (60, 124, 44, 255)
HAY, HAY_D, HAY_L = (226, 196, 110, 255), (176, 144, 64, 255), (246, 226, 150, 255)
GRASS, GRASS_D = (110, 186, 70, 255), (70, 132, 44, 255)
WIRE, WIRE_D = (176, 182, 192, 255), (120, 126, 138, 255)
TRAY, TRAY_D = (84, 158, 196, 255), (56, 116, 150, 255)
BLANKET, BLANKET_D, BLANKET_L = (58, 90, 150, 255), (40, 64, 110, 255), (210, 80, 70, 255)
BOTTLE = (150, 206, 240, 255)
BALL, BALL_D = (230, 80, 90, 255), (170, 50, 60, 255)
KIT = (244, 186, 186, 255)

# ---- the bunnies ----------------------------------------------------------------------------------------------------
BREEDS = {"fawn": 0, "white": 1, "black": 2, "dutch": 3}
POSES = {"sit": 0, "hop": 1, "land": 2, "sleep": 3, "eat": 4, "up": 5, "flop": 6, "sitleft": 7}
SIZES = {"s": 50, "m": 80, "l": 100, "xl": 130}       # the sheets' scales (x 100)
CELL, FEET_X, FEET_Y = 80, 40, 64
SHEETS = {}


def sheet(prefix, size):
    if size not in SHEETS:
        SHEETS[size] = Image.open(f"{prefix}_sprites_{SIZES[size]}.ppm").convert("RGBA")
    return SHEETS[size]


def bunny(prefix, breed="fawn", pose="sit", size="m", flip=False):
    """the bunny cut from its cell: (sprite, feet x, feet y) - the feet in the sprite's own pixels"""
    sh = sheet(prefix, size)
    r, c = BREEDS[breed], POSES[pose]
    cell = sh.crop((CELL * c, CELL * r, CELL * c + CELL, CELL * r + CELL))
    px = cell.load()
    for y in range(CELL):
        for x in range(CELL):
            p = px[x, y]
            if p[0] > 240 and p[1] < 16 and p[2] > 240:
                px[x, y] = (0, 0, 0, 0)
    bb = cell.getbbox()
    spr = cell.crop(bb)
    fx, fy = FEET_X - bb[0], min(FEET_Y, bb[3] - 1) - bb[1]
    if flip:
        spr = spr.transpose(Image.FLIP_LEFT_RIGHT)
        fx = spr.width - 1 - fx
    return spr, fx, fy


def put_bunny(img, prefix, feet_x, feet_y, **kw):
    spr, fx, fy = bunny(prefix, **kw)
    put(img, spr, int(round(feet_x - fx)), int(round(feet_y - fy)))
    return spr.width, spr.height


# ---- the props ------------------------------------------------------------------------------------------------------
def carrot(size):
    """THE MONEY: a carrot, its point down-left, its leaves up-right, a glint along it"""
    img = layer(size, size); lay = layer(size, size); d = ImageDraw.Draw(lay)
    s = size
    body = [(s * 0.10, s * 0.90), (s * 0.52, s * 0.30), (s * 0.70, s * 0.48)]
    d.polygon(body, fill=CARROT)
    disc(d, s * 0.61, s * 0.39, s * 0.13, CARROT)
    for k in (0.38, 0.55, 0.72):                          # the rings round it
        x, y = s * (0.10 + (0.61 - 0.10) * k), s * (0.90 + (0.39 - 0.90) * k)
        d.line((x - s * 0.05, y - s * 0.04, x + s * 0.02, y + s * 0.03), fill=CARROT_D)
    for (x1, y1) in ((0.86, 0.10), (0.94, 0.26), (0.74, 0.06)):
        d.line((s * 0.66, s * 0.34, s * x1, s * y1), fill=LEAF, width=max(1, s // 10))
    outlined(img, lay)
    if s >= 24:
        d2 = ImageDraw.Draw(img)
        d2.line((s * 0.30, s * 0.62, s * 0.50, s * 0.38), fill=CARROT_L)
        sparkle(d2, int(s * 0.32), int(s * 0.30), max(1, s // 20), WHITE)
    return img


def tuft(d, x, y0, y1, blades=4, fill=GRASS, dark=GRASS_D):
    """a grass tuft from its foot (x, y1) up to y0"""
    for k in range(blades):
        dx = (k - (blades - 1) / 2) * 2
        d.line((x + dx * 0.3, y1, x + dx, y0 + abs(dx)), fill=fill if k % 2 else dark)


def hay_pile(d, x0, x1, y):
    """a heap of hay along y, a few straws sticking out"""
    d.ellipse((x0, y - (x1 - x0) // 3, x1, y + (x1 - x0) // 6), fill=HAY)
    for k in range(5):
        x = x0 + 2 + k * (x1 - x0 - 4) // 4
        d.line((x, y - 1, x + (2 if k % 2 else -2), y - (x1 - x0) // 3 - 1), fill=HAY_D if k % 2 else HAY_L)


def hutch(d, x0, y0, x1, y1):
    """a small bunny cage: wire over a blue tray, a little wooden house inside"""
    d.rectangle((x0, y0, x1, y1), fill=(236, 230, 214, 255))
    for x in range(x0 + 2, x1, 3):
        d.line((x, y0, x, y1 - 3), fill=WIRE)
    d.rectangle((x0, y0, x1, y0 + 1), fill=WIRE_D)
    d.rectangle((x0, y1 - 3, x1, y1), fill=TRAY)
    d.line((x0, y1, x1, y1), fill=TRAY_D)
    hx = x0 + 2; hw = max(5, (x1 - x0) // 3); hh = max(4, (y1 - y0) // 3)
    d.rectangle((hx, y1 - 3 - hh, hx + hw, y1 - 4), fill=WOOD)
    d.line((hx - 1, y1 - 3 - hh, hx + hw + 1, y1 - 3 - hh), fill=WOOD_L)
    d.rectangle((hx + hw // 2 - 1, y1 - 3 - hh // 2, hx + hw // 2 + 1, y1 - 4), fill=WOOD_D)


def bottle(d, x, y0, y1):
    """the water bottle hung on the wire, its spout down"""
    d.rectangle((x - 3, y0, x + 3, y1), fill=BOTTLE)
    d.rectangle((x - 2, y0 + (y1 - y0) // 3, x + 2, y1 - 1), fill=WATER)
    d.line((x - 2, y0 + (y1 - y0) // 3, x + 2, y0 + (y1 - y0) // 3), fill=WATER_L)
    d.rectangle((x - 2, y1 + 1, x + 2, y1 + 2), fill=TRAY_D)
    d.line((x, y1 + 3, x, y1 + 5), fill=WIRE_D)


def heart(d, hx, hy, hr):
    disc(d, hx - hr, hy, hr, RED); disc(d, hx + hr, hy, hr, RED)
    d.polygon([(hx - 2 * hr - 0.5, hy), (hx + 2 * hr + 0.5, hy), (hx, hy + 2 * hr + 1)], fill=RED)


def make(prefix):
    P = {}

    # the money
    P["ms_sand_dollar"] = carrot(32)
    P["foot_sand_dollar"] = carrot(36)
    P["shop_sand_dollar_64"] = carrot(64)
    P["shop_sand_dollar_16"] = carrot(16)

    # FIRST MEAL FROM YOU: a dandelion leaf on an open hand, a bunny nibbling it
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    hand_open(d, 12, 29, 1.0)
    d.ellipse((14, 19, 24, 23), fill=LEAF); d.line((15, 21, 23, 21), fill=LEAF_D)
    outlined(img, lay)
    put_bunny(img, prefix, 9, 29, breed="fawn", pose="eat", size="s")
    P["ms_first_meal"] = img

    # FIRST HOLD: the bunny sat up by a finger, sniffing it
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    finger(d, 20, 14, 32)
    outlined(img, lay)
    put_bunny(img, prefix, 11, 30, breed="white", pose="up", size="m")
    P["ms_first_hold_approach"] = img

    # FIRST GRASS (the seagrass's): a bunny at a grass tuft
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((1, 27, 30, 30), fill=HAY); d.line((1, 27, 30, 27), fill=HAY_L)
    tuft(d, 25, 6, 27, 5)
    outlined(img, lay)
    put_bunny(img, prefix, 12, 28, breed="dutch", pose="eat", size="m")
    P["ms_first_seagrass"] = img

    # FIRST FOLLOW: one bunny hopping after another
    img = layer(32, 32)
    put_bunny(img, prefix, 22, 29, breed="fawn", pose="hop", size="s")
    put_bunny(img, prefix, 7, 25, breed="black", pose="land", size="s")
    P["ms_first_follow"] = img

    # FIRST DART (the zoomies): a binky high in the air, speed lines behind
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    for k, yy in enumerate((12, 17, 22)):
        d.line((1 + 2 * k, yy, 7 + k, yy), fill=HAY_D)
    img.alpha_composite(lay)
    put_bunny(img, prefix, 19, 26, breed="dutch", pose="hop", size="m")
    P["ms_first_dart"] = img

    # THE CAGE's: FIRST FEEDING - the hay rack filled, hay heaped
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((5, 6, 27, 22), fill=HAY)
    for x in range(6, 27, 3):
        d.line((x, 6, x, 22), fill=WIRE_D)
    d.line((5, 6, 27, 6), fill=WIRE_D); d.line((5, 22, 27, 22), fill=WIRE_D)
    for k in range(6):
        d.line((7 + k * 3, 5, 8 + k * 3 + (1 if k % 2 else -1), 1), fill=HAY_L if k % 2 else HAY_D)
    hay_pile(d, 4, 28, 28)
    outlined(img, lay)
    P["ms_first_feeding"] = img

    # FIRST TRIMMING: the scissors (the tool's own picture) by a grass tuft
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    tuft(d, 24, 3, 27, 5)
    outlined(img, lay)
    sc = Image.open(os.path.join(ROOT, "assets", "icons", "tool_scissors.png")).convert("RGBA")
    img.alpha_composite(sc, (0, 32 - sc.height))
    P["ms_first_trimming"] = img

    # FIRST TIDY (the glass's cleaning): the litter box swept clean - fresh bedding, a shine over it
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((3, 18, 28, 28), fill=(238, 150, 110, 255))
    d.rectangle((5, 18, 26, 22), fill=HAY)
    d.line((3, 18, 28, 18), fill=(250, 190, 150, 255))
    outlined(img, lay)
    d2 = ImageDraw.Draw(img)
    sparkle(d2, 7, 9, 2, WHITE); sparkle(d2, 24, 7, 2, WHITE); sparkle(d2, 16, 12, 1, WHITE)
    P["ms_first_glass_cleaning"] = img

    # FIRST QUIET NIGHT: the cage under its blanket, the moon up
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rounded_rectangle((3, 9, 27, 28), 4, fill=BLANKET)
    for fx in (9, 15, 21):
        d.line((fx, 10, fx, 27), fill=BLANKET_L)
    d.line((4, 15, 26, 15), fill=BLANKET_D); d.line((4, 22, 26, 22), fill=BLANKET_D)
    d.rectangle((2, 27, 28, 29), fill=TRAY)
    outlined(img, lay)
    lay = layer(32, 32); d = ImageDraw.Draw(lay)
    disc(d, 27, 4, 4, (250, 236, 150, 255)); disc(d, 29, 2, 3, (0, 0, 0, 0))
    img.alpha_composite(lay)
    P["ms_first_quiet_night"] = img

    # FIRST PLAY: a bunny nosing the ball
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    disc(d, 25, 24, 5, BALL)
    d.arc((20, 19, 30, 29), 200, 290, fill=(255, 160, 160, 255))
    d.line((21, 24, 29, 24), fill=BALL_D)
    outlined(img, lay)
    put_bunny(img, prefix, 11, 29, breed="white", pose="sit", size="m")
    P["ms_first_play_session"] = img

    # CHANGED SOMEONE: a bunny, a sparkle round it
    img = layer(32, 32)
    put_bunny(img, prefix, 16, 27, breed="black", pose="sit", size="m")
    d2 = ImageDraw.Draw(img)
    sparkle(d2, 26, 6, 2, GOLD_L); sparkle(d2, 5, 9, 2, GOLD_L); sparkle(d2, 28, 20, 1, GOLD_L)
    P["ms_tank_changed_someone"] = img

    # FIRST DRINK (the bubbles'): a bunny sat up at the bottle's spout
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    bottle(d, 24, 2, 16)
    outlined(img, lay)
    put_bunny(img, prefix, 13, 30, breed="fawn", pose="up", size="s")
    lay = layer(32, 32); d = ImageDraw.Draw(lay)
    for x, y in ((24, 22), (23, 25)):
        d.rectangle((x, y, x, y + 1), fill=WATER_L)
    img.alpha_composite(lay)
    P["ms_first_splash"] = img

    # FIRST LOOKOUT (the reef's): a bunny up on the house's roof
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rectangle((4, 20, 28, 30), fill=WOOD)
    d.rectangle((2, 18, 30, 20), fill=WOOD_L)
    d.ellipse((12, 23, 20, 33), fill=WOOD_D)
    for y in (24, 27):
        d.line((5, y, 11, y), fill=WOOD_D); d.line((21, y, 27, y), fill=WOOD_D)
    outlined(img, lay)
    put_bunny(img, prefix, 16, 18, breed="dutch", pose="sit", size="s")
    P["ms_first_reef"] = img

    # FIRST SALE: a bunny and a carrot
    img = layer(32, 32)
    put_bunny(img, prefix, 11, 29, breed="fawn", pose="sit", size="m")
    img.alpha_composite(carrot(16), (16, 13))
    P["ms_first_sale"] = img

    # THE WARREN (the seahorse's): a bunny peeking from its tunnel
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.ellipse((1, 10, 31, 34), fill=(196, 150, 90, 255))
    d.ellipse((7, 15, 25, 34), fill=(70, 46, 30, 255))
    for x in (6, 11, 16, 21, 26):
        d.line((x, 11, x + 1, 14), fill=(160, 118, 66, 255))
    outlined(img, lay)
    put_bunny(img, prefix, 16, 31, breed="white", pose="sit", size="s")
    P["ms_seahorse_fed"] = img

    # THE MENU: MY CAGES (the cages on a shelf)
    img = layer(36, 36); lay = layer(36, 36); d = ImageDraw.Draw(lay)
    d.rectangle((1, 29, 34, 32), fill=WOOD)
    d.line((1, 29, 34, 29), fill=WOOD_L)
    hutch(d, 2, 9, 17, 28)
    hutch(d, 19, 13, 34, 28)
    outlined(img, lay)
    P["foot_my_tanks"] = img

    # SIDE BY SIDE (settings' link): two cages and the signal between
    img = layer(36, 36); lay = layer(36, 36); d = ImageDraw.Draw(lay)
    hutch(d, 1, 15, 14, 31)
    hutch(d, 22, 15, 35, 31)
    outlined(img, lay)
    d2 = ImageDraw.Draw(img)
    for r in (3, 6, 9):
        d2.arc((18 - r, 12 - r, 18 + r, 12 + r), 220, 320, fill=TEAL)
    disc(d2, 18, 12, 1, TEAL)
    P["settings_link"] = img

    # GIVE: a bunny held on an open hand
    img = layer(36, 36); lay = layer(36, 36); d = ImageDraw.Draw(lay)
    hand_open(d, 3, 33, 1.6)
    outlined(img, lay)
    put_bunny(img, prefix, 18, 27, breed="fawn", pose="sit", size="m")
    P["tool_give"] = img

    # BREED: two bunnies by their nest of kits, a heart over them
    def nest_pair(n, big):
        img = layer(n, n); lay = layer(n, n); d = ImageDraw.Draw(lay)
        cy = n - 2
        hay_pile(d, int(n * 0.30), int(n * 0.70), cy)
        r = 2 if big else 1
        for k in range(2):
            ex = n / 2 + (k - 0.5) * (2 * r + 2)
            d.ellipse((ex - r - 1, cy - 2 * r - 2, ex + r + 1, cy - 1), fill=KIT)
        outlined(img, lay)
        put_bunny(img, prefix, n * 0.17, cy, breed="fawn", pose="sit", size="s")
        put_bunny(img, prefix, n * 0.84, cy, breed="white", pose="sitleft", size="s")
        d2 = ImageDraw.Draw(img)
        heart(d2, n / 2, 4 if big else 3, 2 if big else 1)
        return img
    P["shop_breed"] = nest_pair(32, True)
    P["tool_breed"] = nest_pair(24, False)

    # THE HAY BALE (the snail's card)
    img = layer(32, 32); lay = layer(32, 32); d = ImageDraw.Draw(lay)
    d.rounded_rectangle((3, 8, 29, 27), 3, fill=HAY)
    for y in range(11, 26, 3):
        d.line((5, y, 27, y + (1 if y % 2 else -1)), fill=HAY_D)
    d.line((11, 8, 11, 27), fill=(160, 60, 40, 255), width=2); d.line((21, 8, 21, 27), fill=(160, 60, 40, 255), width=2)
    d.line((4, 9, 28, 9), fill=HAY_L)
    outlined(img, lay)
    P["snail_upright"] = img

    # THE CARD's personality poles, 16 / 24 / 32 (the vicons': shy-bold, solo-social, cautious-curious)
    for n, sz, s2 in ((16, "s", "s"), (24, "s", "s"), (32, "m", "s")):
        # SHY: a bunny peeking out from behind a grass tuft
        img = layer(n, n)
        put_bunny(img, prefix, n * 0.66, n - 1, breed="white", pose="sitleft", size=sz)
        lay = layer(n, n); d = ImageDraw.Draw(lay)
        tuft(d, int(n * 0.28), 1, n - 1, 4 if n > 16 else 3)
        outlined(img, lay)
        P[f"vi_shy_{n}"] = img
        # BOLD: a bunny sat up tall, a shout over it
        img = layer(n, n)
        put_bunny(img, prefix, n * 0.42, n - 1, breed="dutch", pose="up", size=sz)
        d2 = ImageDraw.Draw(img)
        d2.line((n - 3, 1, n - 3, n * 0.3), fill=(255, 214, 80, 255)); d2.point((n - 3, n * 0.3 + 2), fill=(255, 214, 80, 255))
        P[f"vi_bold_{n}"] = img
        # SOLO: one bunny
        img = layer(n, n)
        put_bunny(img, prefix, n * 0.5, n - 1, breed="fawn", pose="sit", size=sz)
        P[f"vi_solo_{n}"] = img
        # SOCIAL: two bunnies, noses together
        img = layer(n, n)
        if n == 16:
            put_bunny(img, prefix, 8, n - 1, breed="fawn", pose="sit", size="s")
        else:
            put_bunny(img, prefix, n * 0.28, n - 1, breed="fawn", pose="sit", size=s2)
            put_bunny(img, prefix, n * 0.74, n - 1, breed="black", pose="sitleft", size=s2)
        d2 = ImageDraw.Draw(img)
        if n == 16:
            heart(d2, 12, 2, 1)
        P[f"vi_social_{n}"] = img
        # CAUTIOUS: a bunny asleep, loafed
        img = layer(n, n)
        put_bunny(img, prefix, n * 0.5, n - 1, breed="black", pose="sleep", size=sz)
        P[f"vi_cautious_{n}"] = img
        # CURIOUS: a bunny sat up and a question over it
        img = layer(n, n)
        put_bunny(img, prefix, n * 0.36, n - 1, breed="white", pose="up", size=sz)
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
    print(f"wrote {len(P)} pictures to assets/bunny_icons/")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    make(sys.argv[1])
