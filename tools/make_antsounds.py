#!/usr/bin/env python3
"""make_antsounds.py - pocket-ant-farm's sounds, made from numbers (no recordings, no service).

The farm is a quiet thing to keep: soil, small feet, a card sleeve. This writes the farm's cues into
assets/sounds/ as canonical clips (16 kHz mono s16, the speaker's band, peak -1 dBFS, 5 ms fades), ready for

    python3 tools/make_sounds.py build

The farm's own cues (appended to make_sounds.py's CUES, after the cage's): scratch (digging at a tunnel's face,
three variants), patter (a soft tick of feet), knock (the pebble heaved). And the tank's cues - which pocket-cage
had made birds' - said of an ant farm: feed (a drop of honey), light_on / light_off (the card sleeve lifted / slid
down), wipe (a fingertip along the top), eat (a nibble, three variants), spook (the colony scattering), investigate
(antennae, tick-tick), welcome (a little kalimba tune), arrival (a cocoon opening, a rising phrase), stage_up (a
phrase climbing), splash (water into the tube). The cage's own (song, flap, bell) stay as tools/make_birdsong.py
made them: nothing in the farm asks for them. The UI's, the crab's and the drop-in's stay.

Deterministic: the same numbers every run (a fixed seed per cue). The shaping helpers are make_birdsong.py's.

    python3 tools/make_antsounds.py            # every cue
    python3 tools/make_antsounds.py scratch    # some
"""
import os, sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_birdsong as mb   # noqa: E402  (its helpers: t_of, env, sweep, noise, bandpass, place, chirp, finish, write)

RATE = mb.RATE
t_of, env, noise, bandpass, place, chirp = mb.t_of, mb.env, mb.noise, mb.bandpass, mb.place, mb.chirp


def grit(rng, sec, lo, hi, crackle=0.35):
    """grains of soil moving: band-limited noise, roughened by random crackle"""
    n = noise(sec, rng)
    c = (rng.random(len(n)) < crackle * 0.02) * rng.standard_normal(len(n)) * 6
    return bandpass(n + c, lo, hi)


def tick(rng, f=4200, sec=0.012, d=420):
    """one tiny foot (or antenna) on a hard surface: a click and a short ring"""
    t = t_of(sec)
    return np.sin(2 * np.pi * f * t) * np.exp(-t * d) * 0.6 + rng.standard_normal(len(t)) * np.exp(-t * d * 2.2) * 0.5


def pluck(f, sec=0.55, decay=7.0):
    """a kalimba's tine: the note, its inharmonic overtone dying fast, a soft attack"""
    t = t_of(sec)
    x = np.sin(2 * np.pi * f * t) * np.exp(-t * decay) + 0.28 * np.sin(2 * np.pi * f * 2.76 * t) * np.exp(-t * decay * 3)
    return x * env(len(t), 0.002, 0.05)


# ------------------------------------------------------------------ the farm's own
def c_scratch(rng, v):   # digging at the face: a few short scrapes of soil
    out = np.zeros(int(0.42 * RATE))
    at = 0.0
    for i in range(3 + v):
        sec = 0.025 + 0.02 * rng.random()
        s = grit(rng, sec, 1300 + 250 * v, 5200) * env(int(sec * RATE), 0.004, sec * 0.6)
        place(out, s * (0.6 + 0.4 * rng.random()), at)
        at += 0.055 + 0.035 * rng.random()
    return out


def c_patter(rng):       # a soft tick of feet, coming and going
    out = np.zeros(int(0.34 * RATE))
    at, n = 0.0, 11
    for i in range(n):
        a = np.sin(np.pi * (i + 0.5) / n)
        place(out, tick(rng, 3600 + 900 * rng.random()) * a, at)
        at += 0.018 + 0.016 * rng.random()
    return out


def c_knock(rng):        # the pebble heaved: a knock of stone on soil, a little roll
    out = np.zeros(int(0.4 * RATE))
    t = t_of(0.12)
    k = np.sin(2 * np.pi * 950 * t) * np.exp(-t * 45) + 0.45 * np.sin(2 * np.pi * 1730 * t) * np.exp(-t * 70)
    place(out, k + 0.4 * grit(rng, 0.12, 900, 4000) * np.exp(-t * 90), 0.0)
    for i, at in enumerate((0.13, 0.21, 0.27)):
        place(out, grit(rng, 0.03, 1200, 4500) * env(int(0.03 * RATE), 0.003, 0.02) * (0.35 - 0.08 * i), at)
    return out


# ------------------------------------------------------------------ the tank's cues, said of an ant farm
def c_feed(rng):         # a drop of honey into the cap: a soft plip, and a smaller one
    out = np.zeros(int(0.3 * RATE))
    place(out, chirp(1300, 2300, 0.05, 0.6, r=0.8, harm=(1, 0.15)), 0.0)
    place(out, chirp(1700, 2700, 0.035, 0.6, r=0.8, harm=(1, 0.1)) * 0.45, 0.11)
    return out


def sleeve(rng, sec, f0, f1):   # card on wood: a papery slide
    s = mb.swish(rng, sec, f0, f1)
    return s * (0.75 + 0.25 * np.sin(2 * np.pi * 37 * t_of(sec)) ** 2)


def c_light_off(rng):    # the sleeve slid down over the glass, seated with a soft tap
    out = np.zeros(int(0.62 * RATE))
    place(out, sleeve(rng, 0.48, 2600, 1100), 0.0)
    t = t_of(0.08)
    place(out, np.sin(2 * np.pi * 760 * t) * np.exp(-t * 60) * 0.5, 0.47)
    return out


def c_light_on(rng):     # the sleeve lifted off
    return sleeve(rng, 0.42, 1200, 2900)


def c_wipe(rng):         # a fingertip along the top: one soft stroke through grit
    sec = 0.28
    return grit(rng, sec, 1800, 5600, 0.2) * env(int(sec * RATE), 0.05, 0.15)


def c_eat(rng, v):       # a nibble: two or three tiny bites
    out = np.zeros(int(0.14 * RATE))
    for i in range(2 + (v == 2)):
        place(out, tick(rng, 3000 + 400 * v + 250 * i, 0.016, 300) * (1 - 0.25 * i), 0.04 * i + 0.006 * v)
    return out


def c_spook(rng):        # the colony scattering: a soft thump, then a rush of feet
    out = np.zeros(int(0.5 * RATE))
    t = t_of(0.1)
    place(out, np.sin(2 * np.pi * 700 * t) * np.exp(-t * 40) * 0.8, 0.0)
    at = 0.03
    for i in range(26):
        place(out, tick(rng, 3400 + 1400 * rng.random()) * (1 - i / 30), at)
        at += 0.008 + 0.012 * rng.random()
    return out


def c_investigate(rng):  # antennae: tick-tick, and a small question
    out = np.zeros(int(0.42 * RATE))
    place(out, tick(rng, 3900, 0.014, 350), 0.0)
    place(out, tick(rng, 4300, 0.014, 350) * 0.8, 0.07)
    place(out, pluck(1760, 0.26, 12) * 0.5, 0.15)
    place(out, pluck(2093, 0.22, 14) * 0.45, 0.22)
    return out


NOTES = {"C6": 1046.5, "D6": 1174.7, "E6": 1318.5, "G6": 1568.0, "A6": 1760.0, "C7": 2093.0, "E7": 2637.0, "G7": 3136.0}


def tune(seq, gap, tail=0.8):
    out = np.zeros(int((len(seq) * gap + tail) * RATE))
    for i, (n, a) in enumerate(seq):
        place(out, pluck(NOTES[n], tail + 0.2) * a, i * gap)
    return out


def c_welcome(rng):      # a little kalimba tune
    return tune([("C6", 0.8), ("E6", 0.8), ("G6", 0.85), ("E6", 0.6), ("A6", 0.8), ("G6", 0.7), ("C7", 0.9)], 0.17, 0.9)


def c_arrival(rng):      # a cocoon opening (a tiny tear, a pop), and a phrase rising
    out = np.zeros(int(1.2 * RATE))
    place(out, grit(rng, 0.06, 2500, 6000) * env(int(0.06 * RATE), 0.01, 0.04) * 0.5, 0.0)
    place(out, chirp(1500, 2600, 0.03, r=0.6, harm=(1,)) * 0.6, 0.07)
    place(out, tune([("E6", 0.7), ("G6", 0.75), ("C7", 0.85), ("E7", 0.6)], 0.12, 0.7), 0.2)
    return out


def c_stage_up(rng):     # grown: a phrase climbing, the top note held
    return tune([("C6", 0.7), ("E6", 0.75), ("G6", 0.8), ("C7", 0.9), ("G7", 0.5)], 0.11, 0.8)


def c_splash(rng):       # water poured into the tube: a short trickle of bubbles
    out = np.zeros(int(0.5 * RATE))
    place(out, bandpass(noise(0.42, rng), 1200, 4200) * env(int(0.42 * RATE), 0.03, 0.2) * 0.12, 0.0)
    at = 0.0
    for i in range(12):
        f = 1400 + 1800 * rng.random()
        place(out, chirp(f, f * 1.5, 0.02 + 0.015 * rng.random(), 0.5, r=0.7, harm=(1,)) * (0.5 + 0.4 * rng.random()), at)
        at += 0.02 + 0.03 * rng.random()
    return out


CUES = {
    "scratch": [lambda r: c_scratch(r, 0), lambda r: c_scratch(r, 1), lambda r: c_scratch(r, 2)],
    "patter": [c_patter], "knock": [c_knock],
    "feed": [c_feed], "light_on": [c_light_on], "light_off": [c_light_off], "wipe": [c_wipe],
    "eat": [lambda r: c_eat(r, 0), lambda r: c_eat(r, 1), lambda r: c_eat(r, 2)],
    "spook": [c_spook], "investigate": [c_investigate], "welcome": [c_welcome], "arrival": [c_arrival], "stage_up": [c_stage_up],
    "splash": [c_splash],
}


def main(names):
    for cue in names or CUES:
        makers = CUES[cue]
        for fn in os.listdir(mb.DST):           # a cue's old clips (and variants) go: these are its clips now
            if fn == f"{cue}.wav" or (fn.startswith(f"{cue}-") and fn.endswith(".wav") and fn[len(cue) + 1:-4].isdigit()):
                os.remove(os.path.join(mb.DST, fn))
        for v, make in enumerate(makers, 1):
            rng = np.random.default_rng(sum(map(ord, cue)) * 37 + v + 1000)
            x = mb.finish(make(rng))
            name = f"{cue}.wav" if len(makers) == 1 else f"{cue}-{v}.wav"
            mb.write(os.path.join(mb.DST, name), x)
            print(f"{name}: {len(x) / RATE:.2f} s")


if __name__ == "__main__":
    bad = [a for a in sys.argv[1:] if a not in CUES]
    if bad:
        sys.exit(f"not a farm cue: {' '.join(bad)} (the cues: {' '.join(CUES)})")
    main(sys.argv[1:])
