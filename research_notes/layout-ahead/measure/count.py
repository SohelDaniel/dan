#!/usr/bin/env python3
"""How often things collide, and how often the layout moves a thing the script did not touch.

Reads the files a measuring build of the engine writes (measure.patch beside this file; collect.sh runs it):
one file a lesson, a line for everything that changed in each tenth of a second.

  S  t  score  overlaps          a sample
  M  message…                    what the checker says now (when that changed)
  I  kind  id  what  x y w h     a body (kind 0), a group (3) or a view's frame (6) is here now
  X  kind  id  what              it is gone
  L  key  line                   a line of the scene's readback is new or changed ("mark p", "param k", "camera")
  Y  key                         that line is gone

What is counted, and how each word is meant:

  an arrival     a body comes onto the stage, or a link's line is written; arrivals within 0.3 s are one moment
  a collision    a run of samples in which the checker counts an overlap. "Two bodies" when a message names two
                 things themselves (a formula on the plot, a line through a formula); "a name" when every message
                 is about a name, a pointer's label, a value or the axis numbers
  a move without need
                 a body travels 8 px or more (or changes size by 3%) while the scene's own description of it,
                 and of everything its line names, stays as it was: the layout moved it, not the script
  a shuffle      such moves close together in time
  a jump         a move made in one step (a tenth of a second), not eased

  python3 count.py DIR [--events N]      DIR holds group-name.m files; groups are told apart by the name's start
"""
import os, re, sys, statistics as st
from collections import defaultdict

STEP = 0.1            # seconds between samples
NEW = 0.3             # a thing that has just arrived is not a bystander yet (its box does not change as it comes in)
OWN = 1.0             # after its own line, or a line it names, changed: it may still be easing to its new place
VIEW = 3.0            # after a camera, schema or scene line changed, everything may be moving on purpose
FAR, SIZE = 8.0, 0.03 # what counts as moved: px of travel, or a change of size
SHORT = 1.0           # a collision shorter than this is gone before it can be read
WORD = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
NAMES = ('name of', 'label of', 'pointer', 'value of', 'category of', 'axis numbers', 'key hints')


def kind_of(msg):
    """What a checker's message is about; None when it is no overlap (a note on crowding, a name far from its thing)."""
    if 'things on stage at once' in msg or 'px from' in msg: return None
    if 'off the screen' in msg: return 'off the screen'
    return 'a name' if any(w in msg for w in NAMES) else 'two bodies'


def lesson(path):
    t, ov, msgs = 0.0, 0, []
    prev, new, gone, lines = {}, {}, set(), []   # where each ink was; this sample's changes
    first, touched, names, born = {}, {}, {}, {} # per id: its line first stood, last changed, the ids it names, it came on stage
    view_at = -1e9
    runs, moves = {}, []                         # a body on its way: [t0, where it started, where it is, its largest step]
    arrivals, changes, frames, colls = [], [], [], []
    episode, samples, bad = None, 0, {'any': 0, 'two bodies': 0}
    space = False

    def owner(key): return key.split('\t')[1].split('[')[0]   # the mark a body's ink belongs to

    def last_touch(i, depth=0, seen=None):       # when the script last changed it, or anything its line names
        seen = seen or set()
        if i in seen or depth > 3: return -1e9
        seen.add(i)
        best = touched.get(i, -1e9)
        if depth == 0: best = max(best, born.get(i, first.get(i, -1e9)) + NEW - OWN)
        for j in names.get(i, ()): best = max(best, last_touch(j, depth + 1, seen))
        return best

    def close(key, now):
        r = runs.pop(key, None)
        if not r: return
        t0, (x0, y0, w0, h0), (cx, cy, w, h), step = r
        far = ((cx - x0) ** 2 + (cy - y0) ** 2) ** 0.5
        ratio = (w * h / (w0 * h0)) ** 0.5 if w0 * h0 > 0 and w * h > 0 else 1
        if far >= FAR or abs(ratio * ratio - 1) >= SIZE: moves.append((t0, now, owner(key), far, ratio, step))

    def sample():
        nonlocal prev, episode, samples, view_at
        samples += 1
        for key, text in lines:
            verb, _, i = key.partition(' ')
            if key.split('#')[0] in ('camera', 'schema', 'scene'): view_at = t
            if verb in ('mark', 'link', 'param', 'group') and i:
                i = i.split('#')[0]
                if i not in first:
                    first[i] = t
                    if verb == 'link': arrivals.append(t)
                else:
                    touched[i] = t; changes.append(t)
                names[i] = {w for w in WORD.findall(text) if w != i}
        now = dict(prev); now.update(new)
        for k in gone: now.pop(k, None)
        for key, (x, y, w, h) in now.items():
            was = prev.get(key)
            if was is None:
                if key[0] == '0' and born.get(owner(key)) != t: born[owner(key)] = t; arrivals.append(t)
                continue
            cx, cy, px, py = x + w / 2, y + h / 2, was[0] + was[2] / 2, was[1] + was[3] / 2
            step = ((cx - px) ** 2 + (cy - py) ** 2) ** 0.5
            moving = step > 0.5 or abs(w - was[2]) + abs(h - was[3]) > 0.5
            if key[0] == '6':
                if moving and t - view_at > VIEW: frames.append(t)
            elif key[0] == '0':
                free = t - view_at > VIEW and t - last_touch(owner(key)) > OWN
                if moving and free:
                    if key in runs: runs[key][2] = (cx, cy, w, h); runs[key][3] = max(runs[key][3], step)
                    else: runs[key] = [t - STEP, (px, py, was[2], was[3]), (cx, cy, w, h), step]
                elif key in runs and not free: runs.pop(key)     # the script took it over: not the layout's move
                else: close(key, t)
        for key in [k for k in runs if k not in now]: runs.pop(key)
        prev = now
        kinds = {k for k in map(kind_of, msgs) if k}
        if ov > 0 and kinds:
            bad['any'] += 1
            if 'two bodies' in kinds: bad['two bodies'] += 1
            if episode is None: episode = [t, t, set(), set()]
            episode[1] = t; episode[2] |= {m for m in msgs if kind_of(m)}; episode[3] |= kinds
        elif episode is not None:
            colls.append(episode); episode = None

    pending = False
    for raw in open(path, encoding='utf-8', errors='replace'):
        f = raw.rstrip('\n').split('\t')
        if f[0] == 'S':
            if pending: sample()
            t, ov = float(f[1]), int(f[3])
            new, gone, lines, pending = {}, set(), [], True
        elif f[0] == 'M': msgs = [m for m in f[1:] if m]
        elif f[0] == 'I': new['\t'.join(f[1:4])] = tuple(float(v) for v in f[4:8])
        elif f[0] == 'X': gone.add('\t'.join(f[1:4]))
        elif f[0] == 'L':
            lines.append((f[1], '\t'.join(f[2:])))
            space = space or f[1].startswith('schema') and ' space' in raw
    if pending: sample()
    if episode is not None: colls.append(episode)
    for key in list(runs): close(key, t)

    def jumped(m): return m[5] >= FAR and m[5] >= 0.6 * m[3]
    shuffles = []
    for m in sorted(moves):
        if shuffles and m[0] <= shuffles[-1]['t1'] + 0.3:
            s = shuffles[-1]
            s['t1'] = max(s['t1'], m[1]); s['who'].add(m[2]); s['far'] = max(s['far'], m[3]); s['sizes'].append(m[4]); s['jump'] = s['jump'] or jumped(m)
        else:
            shuffles.append({'t0': m[0], 't1': m[1], 'who': {m[2]}, 'far': m[3], 'sizes': [m[4]], 'jump': jumped(m)})
    def near(times, a, b): return any(a <= x <= b for x in times)
    for s in shuffles:
        s['why'] = 'an arrival' if near(arrivals, s['t0'] - 1.0, s['t0'] + 0.3) else 'a change' if near(changes, s['t0'] - 1.0, s['t0'] + 0.3) else 'nothing new'
        s['rescale'] = abs(st.median(s['sizes']) - 1) > 0.02
    moments = []                                 # arrivals within 0.3 s of each other are one moment
    for a in sorted(arrivals):
        if moments and a - moments[-1][1] <= 0.3: moments[-1][1] = a
        else: moments.append([a, a])
    pushed = sum(1 for a, b in moments if any(a - 0.3 <= s['t0'] <= b + 1.0 for s in shuffles))
    coll = [{'t0': a, 'dur': b - a + STEP, 'msgs': sorted(m), 'kind': 'two bodies' if 'two bodies' in k else 'off the screen' if k == {'off the screen'} else 'a name',
             'moving': near(arrivals, a - 1.0, a + 0.1) or near(changes, a - 1.0, a + 0.1) or any(s['t0'] - 0.2 <= a <= s['t1'] + 0.2 for s in shuffles)}
            for a, b, m, k in colls]
    return {'seconds': t, 'samples': samples, 'bad': bad, 'coll': coll, 'shuffles': shuffles, 'moments': len(moments), 'pushed': pushed,
            'frames': len(frames), 'space': space}


def report(g, rs):
    mins = sum(r['seconds'] for r in rs) / 60
    samples = max(sum(r['samples'] for r in rs), 1)
    coll = [c for r in rs for c in r['coll']]
    print(f"\n== {g}: {len(rs)} lessons, {mins:.0f} minutes of stage time")
    print(f"  collisions: an overlap in {100 * sum(r['bad']['any'] for r in rs) / samples:.1f}% of moments (two bodies on each other in {100 * sum(r['bad']['two bodies'] for r in rs) / samples:.1f}%)")
    for kind in ('two bodies', 'a name', 'off the screen'):
        cs = [c for c in coll if c['kind'] == kind]
        short, long = [c for c in cs if c['dur'] < SHORT], [c for c in cs if c['dur'] >= SHORT]
        if not cs: continue
        print(f"    {kind}: {len(cs)} ({len(cs) / max(mins, 1e-9):.2f} a minute). Under {SHORT:g} s: {len(short)}, {sum(c['dur'] for c in short):.0f} s in all, "
              f"{sum(c['moving'] for c in short)} of them as something arrives, changes or is moved. Longer: {len(long)}, {sum(c['dur'] for c in long):.0f} s in all"
              + (f", median {st.median([c['dur'] for c in long]):.0f} s" if long else ''))
    print(f"    lessons with no collision: {sum(1 for r in rs if not r['coll'])} of {len(rs)}; with none of two bodies: {sum(1 for r in rs if not any(c['kind'] == 'two bodies' for c in r['coll']))}")
    flat = [r for r in rs if not r['space']]
    fmins = sum(r['seconds'] for r in flat) / 60
    sh = [s for r in flat for s in r['shuffles']]
    print(f"  moves without need ({len(flat)} lessons with no 3D view, {fmins:.0f} minutes): {len(sh)} shuffles, {len(sh) / max(fmins, 1e-9):.2f} a minute")
    if sh:
        why = defaultdict(int)
        for s in sh: why[s['why']] += 1
        print(f"    things moved in one: median {st.median([len(s['who']) for s in sh]):.0f}, most {max(len(s['who']) for s in sh)}; farthest travel: median {st.median([s['far'] for s in sh]):.0f} px, most {max(s['far'] for s in sh):.0f} px")
        print('    set off by: ' + ', '.join(f"{k} {n}" for k, n in sorted(why.items(), key=lambda kv: -kv[1])) + f"; the whole picture resized in {sum(s['rescale'] for s in sh)}; a jump in {sum(s['jump'] for s in sh)}")
    moments, pushed = sum(r['moments'] for r in flat), sum(r['pushed'] for r in flat)
    print(f"    moments something arrives: {moments}; it pushes what is already there in {pushed} ({100 * pushed / max(moments, 1):.0f}%)")
    print(f"    lessons with no such move: {sum(1 for r in flat if not r['shuffles'])} of {len(flat)}; a plot's frame moved or resized by the layout for {sum(r['frames'] for r in flat) * STEP:.0f} s")


def main():
    d = sys.argv[1]
    show = int(sys.argv[sys.argv.index('--events') + 1]) if '--events' in sys.argv else 0
    groups = defaultdict(list)
    for f in sorted(os.listdir(d)):
        if not f.endswith('.m') or not os.path.exists(os.path.join(d, f[:-2] + '.json')): continue   # still being played: no report yet
        r = lesson(os.path.join(d, f)); r['name'] = f[:-2]
        groups[f.split('-')[0]].append(r); groups['all'].append(r)
    for g in sorted(groups, key=lambda g: (g == 'all', g)): report(g, groups[g])
    if not show: return
    events = []
    for r in groups['all']:
        for s in (r['shuffles'] if not r['space'] else []):
            events.append((len(s['who']) * s['far'], 'shuffle', r['name'], s['t0'], s['t1'], f"{len(s['who'])} things ({', '.join(sorted(s['who'])[:5])}), {s['far']:.0f} px, {s['why']}"
                           + (', resized' if s['rescale'] else '') + (', a jump' if s['jump'] else '')))
        for c in r['coll']:
            events.append((c['dur'], 'collision of ' + c['kind'], r['name'], c['t0'], c['t0'] + c['dur'], '; '.join(c['msgs'])[:120]))
            if c['dur'] < SHORT and c['kind'] == 'two bodies': events.append((c['dur'], 'short collision of two bodies', r['name'], c['t0'], c['t0'] + c['dur'], '; '.join(c['msgs'])[:120]))
    for kind in ('shuffle', 'collision of two bodies', 'short collision of two bodies', 'collision of a name'):
        print(f"\n-- the {show} largest: {kind}")
        for e in sorted((e for e in events if e[1] == kind), reverse=True)[:show]: print(f"  {e[2]}  {e[3]:.1f} to {e[4]:.1f} s  {e[5]}")


if __name__ == '__main__': main()
