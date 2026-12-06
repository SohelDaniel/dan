import glob, re, collections
files = sorted(glob.glob('chat/sessions/*/turns/*.dan'))[-400:]
by = collections.defaultdict(collections.Counter); seen = set(); ids = collections.Counter()
words = re.compile(r'^(with\s+)?(@\S+\s+)?(mark|link)\s+(\S+)(.*)$')
for f in files:
    chat = f.split('/')[2]
    for line in open(f, errors='ignore'):
        m = words.match(line.strip())
        if not m: continue
        verb, id_, rest = m.group(3), m.group(4), m.group(5)
        if (chat, id_) in seen: continue
        seen.add((chat, id_))
        lab = re.search(r'\blabel="([^"]*)"', rest)
        kind = (rest.split() or ['?'])[0] if verb == 'mark' else 'link'
        if '=' in kind: kind = '(none)'
        crowd = kind == 'dot' and lab and not lab.group(1).strip()
        if crowd: by['crowd dots (label="")']['n'] += 1; continue
        how = 'label' if lab and lab.group(1).strip() else 'writing' if re.search(r'\b(tex|text|items|code)=', rest) else 'empty label' if lab else 'id only'
        by[kind][how] += 1
        if how in ('id only', 'empty label'): ids['short id' if len(id_) <= 2 else 'word id'] += 1
tot = collections.Counter()
for k, c in sorted(by.items(), key=lambda kv: -sum(kv[1].values())):
    print(f'{k:24s}', dict(c))
    if not k.startswith('crowd'): tot.update(c)
n = sum(tot.values()); print('all but the crowds:', n, {k: f'{v} ({100*v//n}%)' for k, v in tot.most_common()}); print('of those with no name of their own:', dict(ids))
