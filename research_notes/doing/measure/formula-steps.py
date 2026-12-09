import re, sys, os, glob, statistics as st
roots = [os.path.expanduser(p) for p in sys.argv[1:]]
COLOURS = set("blue orange teal red purple pink green lime yellow brown white gray grey muted accent fg".split())
files = []
for r in roots:
    files += sorted(glob.glob(os.path.join(r, '*', 'turns', '*.dan'))) + sorted(glob.glob(os.path.join(r, '*', 'turns', '*.txt')))
tot = with_tex = named = tied = pointed_in = pointed_whole = ann = 0
steps_all = []; after_all = []; replaced = 0; grew = 0; newsyms = []
many = 0
for f in files:
    try: src = open(f, encoding='utf-8', errors='replace').read()
    except: continue
    lines = src.split('\n')
    tot += 1
    texids = set(); cats = set(); ids = set()
    for l in lines:
        m = re.match(r'\s*(?:with\s+)?mark\s+(\S+)\s+(\S+)(?:\s+([A-Za-z_][\w-]*))?(?=\s|$)', l)
        if m:
            i, k, c = m.group(1), m.group(2), m.group(3)
            if k == 'tex': texids.add(i)
            else:
                ids.add(i)
                if c and '=' not in c: cats.add(c)
    if not texids: continue
    with_tex += 1
    tcs = set(re.findall(r'\\textcolor\{([^}]+)\}', src))
    parts = {t for t in tcs if t not in COLOURS and not t.startswith('#')}
    if parts: named += 1
    if parts & (cats | ids): tied += 1
    says = [l for l in lines if re.match(r'\s*say[: ]', l, re.I)]
    pin = any(re.search(r'\[(%s)\[' % '|'.join(map(re.escape, texids)), s) for s in says)
    pwh = any(re.search(r'\[(%s)\]' % '|'.join(map(re.escape, texids)), s) for s in says)
    pointed_in += pin; pointed_whole += (pwh or pin)
    if re.search(r'of=(%s)\[' % '|'.join(map(re.escape, texids)), src): ann += 1
    # formula steps: a new tex mark, a re-mark of one, a morph of .tex
    steps = 0; seen = set(); first = None; sayn = 0; rep = 0
    for l in lines:
        if re.match(r'\s*say[: ]', l, re.I): sayn += 1
        m = re.match(r'\s*(?:with\s+)?mark\s+(\S+)\s+tex\b', l)
        m2 = re.match(r'\s*(?:@\S+\s+)?(?:with\s+)?morph\s+(\S+)\.tex\s*(->|\+=)', l)
        if m:
            steps += 1
            if m.group(1) in seen: rep += 1
            seen.add(m.group(1))
            if first is None: first = sayn
        elif m2:
            steps += 1
            if m2.group(2) == '->': rep += 1
            else: grew += 1
            if first is None: first = sayn
    steps_all.append(steps); replaced += rep
    after = sayn - (first or 0)
    after_all.append((steps, max(after, 1)))
    if steps >= 4: many += 1
print('answers', tot, '| with a formula', with_tex)
print('a formula with a named part', named, '| a part that shares its name with a thing or kind in the picture', tied)
print('a sentence points at a formula', pointed_whole, '| inside one', pointed_in, '| a note (brace, label) on a part', ann)
print('formula steps an answer: median', st.median(steps_all), 'mean %.1f' % st.mean(steps_all), 'max', max(steps_all), '| answers with 4 or more', many)
print('steps that replace what stood', replaced, 'of', sum(steps_all), '| that add to it', grew)
r = [a / s for s, a in after_all if s]
print('sentences per formula step once formulas begin: median %.1f' % st.median(r))
