#!/usr/bin/env python3
# How the pointer moved over whole lessons, from the per-frame log of a measuring build of the engine.
#   git apply research_notes/learner-interface/measure/finger-log.patch   (in a scratch copy: tools/scratch-copy.sh), make,
#   TUTOR_FINGER_LOG=out.log ./tutor lesson.dan --record out.mp4 --voice-id … --speed …   (with the voice: muted runs have other timing)
#   python3 pointer-stats.py out.log …
# A log line: clock speaking sayUid x y show flying on ref
import sys, math, statistics as st

def pct(xs, p):
    xs = sorted(xs)
    return xs[min(len(xs) - 1, int(p / 100 * len(xs)))] if xs else float('nan')

def load(path):
    rows = []
    for l in open(path):
        a = l.split(None, 8)
        if len(a) < 9: continue
        rows.append((float(a[0]), int(a[1]), int(a[2]), float(a[3]), float(a[4]), float(a[5]), int(a[6]), float(a[7]), a[8].strip()))
    return rows

tot = dict(T=0, speak=0, vis=0, visSpeak=0, moving=0, still=0)
flights, quick, slow, dwell, gaps, revQuick, revSlow, hopsPerSay, between = [], [], [], [], [], [], [], [], []
points = 0
perLesson = []
for path in sys.argv[1:]:
    rows = load(path)
    L = dict(T=0, speak=0, vis=0, moving=0, points=0)
    prev = None
    cur = None          # the pointing going on: dict(ref, t0, arrive, pts)
    lastGone = None
    saysPointed = {}
    saysAll = set()
    for r in rows:
        t, speaking, uid, x, y, show, flying, on, ref = r
        if prev is None: prev = r; continue
        dt = t - prev[0]
        if dt <= 0 or dt > 0.5: prev = r; continue
        L['T'] += dt
        if speaking: L['speak'] += dt; saysAll.add(uid)
        visible = show > 0.5 and ref != '-'
        if visible:
            L['vis'] += dt
            if speaking: tot['visSpeak'] += dt
            v = math.hypot(x - prev[3], y - prev[4]) / dt
            if prev[8] == ref and prev[5] > 0.5:
                if v > 4: L['moving'] += dt
                else: tot['still'] += dt
                (flights if flying else (quick if on < 0.9 else slow)).append(v)
        # a new pointing: the reference changed to a thing
        if ref != '-' and ref != prev[8]:
            if cur: dwell.append(t - cur['t0'])
            if cur: between.append(t - cur['t0'])   # it left one thing for another without going away
            if lastGone is not None and prev[8] == '-': gaps.append(t - lastGone)
            cur = dict(ref=ref, t0=t, pts=[])
            L['points'] += 1
            if speaking: saysPointed[uid] = saysPointed.get(uid, 0) + 1
        if ref == '-' and prev[8] != '-':
            if cur: dwell.append(t - cur['t0'])
            cur = None; lastGone = t
        prev = r
    # revolutions a second on a thing: the angle swept round the middle of where it went
    seg, last = [], None
    def flush(seg):
        if len(seg) < 40: return
        cx = sum(p[1] for p in seg) / len(seg); cy = sum(p[2] for p in seg) / len(seg)
        if max(math.hypot(p[1] - cx, p[2] - cy) for p in seg) < 6: return
        for phase, out in ((lambda on: on < 0.9, revQuick), (lambda on: on >= 1.6, revSlow)):
            ps = [p for p in seg if phase(p[3])]
            if len(ps) < 20: continue
            swept = 0
            for a, b in zip(ps, ps[1:]):
                d = math.atan2(b[2] - cy, b[1] - cx) - math.atan2(a[2] - cy, a[1] - cx)
                while d > math.pi: d -= 2 * math.pi
                while d < -math.pi: d += 2 * math.pi
                swept += d
            dur = ps[-1][0] - ps[0][0]
            if dur > 0.2: out.append(abs(swept) / (2 * math.pi) / dur)
    for r in rows:
        t, speaking, uid, x, y, show, flying, on, ref = r
        if ref != '-' and show > 0.5 and not flying:
            if last is not None and (ref != last): flush(seg); seg = []
            seg.append((t, x, y, on)); last = ref
        else:
            flush(seg); seg = []; last = None
    flush(seg)
    for uid in saysAll: hopsPerSay.append(saysPointed.get(uid, 0))
    for k in ('T', 'speak', 'vis', 'moving'): tot[k] += L[k]
    points += L['points']
    perLesson.append((path.split('/')[-1][:15], L))

print('lessons', len(perLesson))
for name, L in perLesson:
    print('  %s  %4.0f s, speaking %4.0f s, dot on stage %4.0f s (%2.0f%% of the lesson), %3d pointings = %.1f a minute of speech' % (
        name, L['T'], L['speak'], L['vis'], 100 * L['vis'] / max(1, L['T']), L['points'], 60 * L['points'] / max(1, L['speak'])))
print('all: %.0f s, speaking %.0f s; dot on stage %.0f s = %.0f%% of the lesson; %.0f%% of speaking time has the dot' % (
    tot['T'], tot['speak'], tot['vis'], 100 * tot['vis'] / tot['T'], 100 * tot['visSpeak'] / tot['speak']))
print('while on stage: moving %.1f%% of the time, still %.1f%%' % (100 * tot['moving'] / max(1e-9, tot['moving'] + tot['still']), 100 * tot['still'] / max(1e-9, tot['moving'] + tot['still'])))
print('pointings %d = %.1f a minute of speech' % (points, 60 * points / tot['speak']))
for name, xs in (('flight speed px/s', flights), ('first 0.9 s on a thing px/s', quick), ('later on a thing px/s', slow)):
    if xs: print('%-28s median %4.0f  p10 %4.0f  p90 %4.0f   (n frames %d)' % (name, st.median(xs), pct(xs, 10), pct(xs, 90), len(xs)))
for name, xs in (('turns a second, at first', revQuick), ('turns a second, later', revSlow)):
    if xs: print('%-28s median %.2f  p10 %.2f  p90 %.2f   (n %d)' % (name, st.median(xs), pct(xs, 10), pct(xs, 90), len(xs)))
if dwell: print('time on one thing s          median %.1f  p10 %.1f  p90 %.1f  max %.1f  (n %d)' % (st.median(dwell), pct(dwell, 10), pct(dwell, 90), max(dwell), len(dwell)))
if between:
    k = lambda lim: 100 * sum(1 for b in between if b < lim) / len(between)
    print('jumps straight from one thing to the next: %d; after under 1 s on the first: %.0f%%, under 1.5 s: %.0f%%, under 2 s: %.0f%%' % (len(between), k(1), k(1.5), k(2)))
n = len(hopsPerSay)
if n:
    c = lambda f: 100 * sum(1 for h in hopsPerSay if f(h)) / n
    print('spoken blocks %d: no pointing %.0f%%, one %.0f%%, two %.0f%%, three or more %.0f%%, most %d' % (n, c(lambda h: h == 0), c(lambda h: h == 1), c(lambda h: h == 2), c(lambda h: h >= 3), max(hopsPerSay)))
