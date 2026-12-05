#!/usr/bin/env python3
"""Ten colours a script may name, found for one ground, so that they stay apart for colour-blind eyes too.

    python3 tools/palette/search.py folio-night [--seed 1] [--rounds 12]      # one of the grounds below

Each name keeps to its own stretch of the colour circle (so "blue" is a blue) and to a lightness and a strength
that suit the look (a yellow is light, a brown dark; Folio's are printed inks, Instrument's are signals), is
clear of the ground by the contrast asked for, and the search pushes the closest pair apart, measured as
check.py measures it: CIEDE2000 under normal sight and under full protan, deutan and tritan simulation.
What it prints was the starting point of each theme in themes/: the colours were then looked at on the stage.
(The order the ten are given out in is one for every look, in rm/raymanim.hpp: a kind of thing keeps its colour's
name whatever the look.)
"""
import importlib.util
import math
import pathlib
import random
import sys

_spec = importlib.util.spec_from_file_location('check', pathlib.Path(__file__).with_name('check.py'))
check = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(check)

# name: its stretch of the colour circle, as hue in CIELAB's LCh (a stretch may pass 360)
HUE = {'blue': (245, 290), 'orange': (48, 72), 'green': (132, 168), 'red': (15, 42), 'yellow': (80, 102),
       'purple': (298, 330), 'teal': (178, 222), 'pink': (335, 372), 'brown': (40, 72), 'lime': (106, 128)}
# how light each name is: on a dark ground, and as ink on a light one (clear of the paper by 3:1 means L* under 57)
LIGHT = {
    'night': {'yellow': (80, 90), 'lime': (76, 88), 'orange': (68, 78), 'pink': (68, 80), 'teal': (68, 82), 'green': (62, 76),
              'blue': (62, 74), 'purple': (60, 72), 'red': (56, 66), 'brown': (52, 64)},
    'day': {'yellow': (52, 57), 'lime': (50, 57), 'orange': (48, 56), 'pink': (44, 54), 'teal': (38, 50), 'green': (34, 46),
            'red': (34, 44), 'blue': (22, 38), 'purple': (28, 40), 'brown': (18, 30)},
}
# a ground: its colour, day or night, the contrast every colour keeps against it, how strong its colours are
# (chroma from, to), and the look's accent ("here, now": the pointer, a lit term), which the ten keep clear of too
# (but for yellow where the accent is itself the look's yellow). Brown is always the quiet one, and a dark teal
# cannot be strong on any screen
GROUNDS = {
    'folio-night': ('#1C1915', 'night', 4.5, (24, 50), '#F2C230'), 'folio-day': ('#F4EFE4', 'day', 3.0, (30, 72), '#BE400B'),
    'instrument-night': ('#141414', 'night', 4.5, (40, 88), '#FF5B1F'), 'instrument-day': ('#E8E6E1', 'day', 3.0, (36, 80), '#B73B09'),
    'slate-night': ('#161B26', 'night', 4.5, (36, 72), '#F0CC5C'), 'slate-day': ('#F3F5F8', 'day', 3.0, (34, 76), '#B4530A'),
}
QUIET = {'brown': (14, 34), 'teal': (16, 44)}
CALM = {'folio-night': ('teal',)}  # a ground on which a name is kept quiet though the screen could make it loud
VIEWS = list(check.CVD)


def from_lch(L, C, h):
    a, b = C * math.cos(math.radians(h)), C * math.sin(math.radians(h))
    fy = (L + 16) / 116
    fx, fz = fy + a / 500, fy - b / 200
    inv = lambda t: t ** 3 if t ** 3 > 216 / 24389 else (116 * t - 16) / (24389 / 27)
    x, y, z = 0.95047 * inv(fx), inv(fy), 1.08883 * inv(fz)
    rgb = (3.2404542 * x - 1.5371385 * y - 0.4985314 * z, -0.9692660 * x + 1.8760108 * y + 0.0415560 * z,
           0.0556434 * x - 0.2040259 * y + 1.0572252 * z)
    if min(rgb) < -1e-4 or max(rgb) > 1 + 1e-4:
        return None  # not a colour a screen can show
    return [min(1, max(0, c)) for c in rgb]


def to_hex(rgb):
    enc = lambda c: round(255 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055))
    return '#' + ''.join(f'{enc(c):02X}' for c in rgb)


def seen_labs(rgb):
    return [check.lab(check.seen(rgb, v)) for v in VIEWS]


def luminance(rgb):
    return 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]


def search(which, seed, steps=14000):
    ground, mode, floor, strength, accent = GROUNDS[which]
    rnd = random.Random(seed)
    g = luminance(check.linear(ground))
    # (a little over the floor: a colour is written down in 8 bits a channel, and must still clear it)
    clear = lambda rgb: (max(luminance(rgb), g) + 0.05) / (min(luminance(rgb), g) + 0.05) >= floor + 0.08

    def pick(name, near=None, step=1.0):
        (h0, h1), (l0, l1), (c0, c1) = HUE[name], LIGHT[mode][name], strength
        if name in QUIET and (name == 'brown' or mode == 'day' or name in CALM.get(which, ())):
            c0, c1 = QUIET[name]
        for _ in range(400):
            if near:
                L = near[0] + rnd.gauss(0, 6 * step)
                C = near[1] + rnd.gauss(0, 12 * step)
                h = near[2] + rnd.gauss(0, 8 * step)
            else:
                L, C, h = rnd.uniform(l0, l1), rnd.uniform(c0, c1), rnd.uniform(h0, h1)
            if not (h0 <= h <= h1 and c0 <= C <= c1 and l0 <= L <= l1):
                continue
            rgb = from_lch(L, C, h % 360)
            if rgb and clear(rgb):
                return (L, C, h), rgb
        return None

    names = list(HUE)
    lch, labs = {}, {'accent': seen_labs(check.linear(accent))}
    for n in names:
        lch[n], rgb = pick(n)
        labs[n] = seen_labs(rgb)
    dist = lambda a, b: min(check.de2000(labs[a][v], labs[b][v]) for v in range(len(VIEWS)))
    hue = math.degrees(math.atan2(*reversed(check.lab(check.linear(accent))[1:]))) % 360
    kin = 'yellow' if HUE['yellow'][0] - 12 <= hue <= HUE['yellow'][1] + 12 else None  # the accent is this look's yellow
    d = {(a, b): dist(a, b) for i, a in enumerate(names) for b in names[i + 1:] + ['accent'] if (a, b) != (kin, 'accent')}
    # the closest pair counts most, the next ones a little: a search on the minimum alone stalls on one pair
    score = lambda dd: sum(math.exp(-x / 2.5) for x in dd.values())
    best = score(d)
    for t in range(steps):
        n = rnd.choice(names)
        got = pick(n, lch[n], 1.0 - 0.85 * t / steps)
        if not got:
            continue
        old = lch[n], labs[n]
        lch[n], labs[n] = got[0], seen_labs(got[1])
        trial = dict(d)
        for m in names + ['accent']:
            if m != n and (n, m) != (kin, 'accent'):
                trial[(n, m) if (n, m) in d else (m, n)] = dist(n, m)
        s = score(trial)
        if s < best:
            best, d = s, trial
        else:
            lch[n], labs[n] = old
    return min(d.values()), {n: to_hex(from_lch(lch[n][0], lch[n][1], lch[n][2] % 360)) for n in names}


if __name__ == '__main__':
    args = sys.argv[1:]
    opt = lambda k, d: type(d)(args[args.index(k) + 1]) if k in args else d
    which = args[0]
    ground, _, floor, _, accent = GROUNDS[which]
    seed, rounds = opt('--seed', 1), opt('--rounds', 12)
    worst, colours = max((search(which, seed + r) for r in range(rounds)), key=lambda x: x[0])
    print(f'{which}: on {ground}, every colour at least {floor}:1 against it; closest pair, the accent {accent} among them, {worst:.1f}')
    for n in HUE:
        print(f'{n:7} {colours[n]}')
    check.report('  as check.py reads the ten', ground, [colours[n] for n in HUE])
