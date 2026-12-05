#!/usr/bin/env python3
"""How far apart a palette's colours are, for normal and colour-blind eyes, and how they stand on their ground.

    python3 tools/palette/check.py themes/*.theme     # the looks: exit 1 if one breaks the bar (make test runs this)
    python3 tools/palette/check.py                    # the palettes below, for comparison
    python3 tools/palette/check.py '#161B26' '#58A6FF' '#F08A4C' ...   # a ground, then its colours

Worst pair = the smallest CIEDE2000 distance between any two colours. Colour-blindness is simulated at its
fullest (Machado, Oliveira and Fernandes 2009, severity 1.0, in linear RGB): most colour-blind viewers see more
than this. Contrast is WCAG 2 against the ground. Rules of thumb (ours, not from a source): under about 6 two
lines get confused; 8 to 10 is what the published colour-blind-safe sets reach with seven colours.

The bar a look must clear, in each of its versions: the ten colours a script may name and the accent ("here,
now") are at least APART from each other under every kind of sight, and each of the ten stands at least 4.5:1
from a dark ground or 3:1 from a light one (as a word a colour is drawn darker there: `legible` in rm/raymanim).
Where the accent is itself the look's yellow, the yellow named beside it is its kin and is not held apart from it.
"""
import itertools
import math
import sys

CVD = {
    'normal': ((1, 0, 0), (0, 1, 0), (0, 0, 1)),
    'protan': ((0.152286, 1.052583, -0.204868), (0.114503, 0.786281, 0.099216), (-0.003882, -0.048116, 1.051998)),
    'deutan': ((0.367322, 0.860646, -0.227968), (0.280085, 0.672501, 0.047413), (-0.011820, 0.042940, 0.968881)),
    'tritan': ((1.255528, -0.076749, -0.178779), (-0.078411, 0.930809, 0.147602), (0.004733, 0.691367, 0.303900)),
}

APART = 6.0
NAMES = ('blue', 'orange', 'green', 'red', 'yellow', 'purple', 'teal', 'pink', 'brown', 'lime')
PALETTES = {
    # name: (ground, colours in category order)
    'the first palette (until 2026-12-05)': ('#161B26', '#58A6FF #F08A4C #6ACC82 #B088F5 #F0CC5C #48CCCC #EE80C0 #C49668 #BEE05A #EE6262'),
    'okabe-ito': ('#FFFFFF', '#E69F00 #56B4E9 #009E73 #F0E442 #0072B2 #D55E00 #CC79A7'),
}


def linear(hex_):
    h = hex_.lstrip('#')
    out = []
    for i in (0, 2, 4):
        c = int(h[i:i + 2], 16) / 255
        out.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return out


def seen(rgb, kind):
    return [min(1, max(0, sum(m * c for m, c in zip(row, rgb)))) for row in CVD[kind]]


def lab(rgb):
    r, g, b = rgb
    x = (0.4124564 * r + 0.3575761 * g + 0.1804375 * b) / 0.95047
    y = 0.2126729 * r + 0.7151522 * g + 0.0721750 * b
    z = (0.0193339 * r + 0.1191920 * g + 0.9503041 * b) / 1.08883
    f = lambda t: t ** (1 / 3) if t > 216 / 24389 else (24389 / 27 * t + 16) / 116
    return 116 * f(y) - 16, 500 * (f(x) - f(y)), 200 * (f(y) - f(z))


def de2000(p, q):
    (L1, a1, b1), (L2, a2, b2) = p, q
    cbar = (math.hypot(a1, b1) + math.hypot(a2, b2)) / 2
    g = 0.5 * (1 - math.sqrt(cbar ** 7 / (cbar ** 7 + 25 ** 7)))
    a1, a2 = a1 * (1 + g), a2 * (1 + g)
    c1, c2 = math.hypot(a1, b1), math.hypot(a2, b2)
    h1 = math.degrees(math.atan2(b1, a1)) % 360 if c1 else 0
    h2 = math.degrees(math.atan2(b2, a2)) % 360 if c2 else 0
    dL, dC = L2 - L1, c2 - c1
    dh = 0 if c1 * c2 == 0 else (h2 - h1 + 180) % 360 - 180
    dH = 2 * math.sqrt(c1 * c2) * math.sin(math.radians(dh / 2))
    Lb, Cb = (L1 + L2) / 2, (c1 + c2) / 2
    if c1 * c2 == 0:
        hb = h1 + h2
    elif abs(h1 - h2) <= 180:
        hb = (h1 + h2) / 2
    else:
        hb = (h1 + h2 + 360) / 2 if h1 + h2 < 360 else (h1 + h2 - 360) / 2
    t = (1 - 0.17 * math.cos(math.radians(hb - 30)) + 0.24 * math.cos(math.radians(2 * hb))
         + 0.32 * math.cos(math.radians(3 * hb + 6)) - 0.20 * math.cos(math.radians(4 * hb - 63)))
    sl = 1 + 0.015 * (Lb - 50) ** 2 / math.sqrt(20 + (Lb - 50) ** 2)
    sc, sh = 1 + 0.045 * Cb, 1 + 0.015 * Cb * t
    rt = (-2 * math.sqrt(Cb ** 7 / (Cb ** 7 + 25 ** 7))
          * math.sin(math.radians(60 * math.exp(-((hb - 275) / 25) ** 2))))
    return math.sqrt((dL / sl) ** 2 + (dC / sc) ** 2 + (dH / sh) ** 2 + rt * (dC / sc) * (dH / sh))


def luminance(hex_):
    r, g, b = linear(hex_)
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    hi, lo = sorted((luminance(a), luminance(b)), reverse=True)
    return (hi + 0.05) / (lo + 0.05)


def worst(colours, kind):
    labs = {c: lab(seen(linear(c), kind)) for c in colours}
    return min((de2000(labs[a], labs[b]), a, b) for a, b in itertools.combinations(colours, 2))


def report(name, ground, colours):
    print(f'{name}: {len(colours)} colours on {ground}')
    print('  contrast  ' + '  '.join(f'{c} {contrast(c, ground):.1f}' for c in colours))
    for kind in CVD:
        d, a, b = worst(colours, kind)
        print(f'  {kind:7} worst pair {d:5.1f}  {a} / {b}')


def versions(text):
    """A theme file's versions: {'day': {key: value}, 'night': {...}} (what stands before both belongs to both)."""
    both, out, section = {}, {}, None
    for line in text.split('\n'):
        words = line.split()
        if not words or words[0].startswith('#'):
            continue
        if words[0] in ('[day]', '[night]'):
            section = words[0][1:-1]
            out[section] = dict(both)
        elif len(words) >= 2:
            (out[section] if section else both)[words[0]] = words[1]
    return out or {'day': both}


def check_theme(path):
    """Print how each version of a look stands; return what breaks the bar."""
    broken = []
    for version, t in versions(open(path).read()).items():
        name, ground, accent = f'{path} [{version}]', t['ground'], t.get('accent')
        colours = {n: t[n] for n in NAMES if n in t}
        if len(colours) < len(NAMES):
            broken.append(f'{name}: does not say what {", ".join(n for n in NAMES if n not in t)} mean')
            continue
        floor = 4.5 if luminance(ground) < 0.4 else 3.0
        faint = [n for n, c in colours.items() if contrast(c, ground) < floor]
        if faint:
            broken.append(f'{name}: under {floor}:1 against the ground: {", ".join(faint)}')
        labs = {n: {k: lab(seen(linear(c), k)) for k in CVD} for n, c in {**colours, 'accent': accent}.items() if c}
        kin = min(colours, key=lambda n: de2000(labs[n]['normal'], labs['accent']['normal'])) if accent else None
        pairs = [(min(de2000(labs[a][k], labs[b][k]) for k in CVD), a, b) for a, b in itertools.combinations(labs, 2)
                 if not (kin == 'yellow' and {a, b} == {'yellow', 'accent'})]
        d, a, b = min(pairs)
        print(f'{name}: closest pair {d:.1f} ({a} / {b}), least contrast {min(contrast(c, ground) for c in colours.values()):.1f}')
        if d < APART:
            broken.append(f'{name}: {a} and {b} are {d:.1f} apart for some eyes, under {APART}')
    return broken


if __name__ == '__main__':
    if len(sys.argv) > 1 and sys.argv[1].endswith('.theme'):
        broken = [b for path in sys.argv[1:] for b in check_theme(path)]
        print('\n'.join('FAIL ' + b for b in broken) if broken else 'looks: every colour stands apart')
        sys.exit(1 if broken else 0)
    elif len(sys.argv) > 2:
        report('given', sys.argv[1], sys.argv[2:])
    else:
        for name, (ground, colours) in PALETTES.items():
            report(name, ground, colours.split())
