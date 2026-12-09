"""Counts by rule over the arms of the teaching-constraints test (reports/Teaching constraints preregistration.md):
plays, check clean, spoken words, a map of parts, a title that is a question, the count of steps announced, a
closing question, a formula before the third sentence; for second parts, whether the first sentence restates the
question. Run as: python3 count.py SCRATCH [-v], where SCRATCH holds the arms' folders as the test laid them out
(effort/full-opus-high, free/S0, free/FN, free/SN, free/SU, two/long-then-long, free/two/*, meaning/full-opus-high).
"""
import glob,json,os,re,sys,statistics as st
S=sys.argv[1]
SIX=['bayes','clt','entropy','fourier','hashtable','quadratic']; TEN=SIX+['attention','bigo','falling','pythagoras']
def says(t):
    out=[]
    for l in t.split('\n'):
        m=re.match(r'\s*say\s*:?\s*"(.*)"\s*$',l,re.I)
        if m: out.append(re.sub(r'\[(?:[^\[\]\s]|\[[^\[\]\s]*\])*\](?=[\w{(])|\|[a-z]+\|','',m.group(1)))
    return out
def words(ss): return sum(len(re.findall(r"[A-Za-z0-9']+",x)) for x in ss)
STEPS=r'\b(two|three|four|five|six|seven|\d) (small |short |quick |little |more )?(steps|parts|pieces|moves)\b'
REST=r'\b(still|same) (the )?(same )?(question|puzzle|problem)\b'
def first(d,ids):
    r=dict(n=0,ok=0,play=0,words=[],says=[],map=0,titleq=0,steps=0,endq=0,early_tex=0,everything=0,worst=[],answers=0)
    for i in ids:
        p=f'{d}/{i}'
        if not os.path.exists(p+'/scene.txt') or not os.path.exists(p+'/meta.json'): continue
        r['n']+=1; sc=open(p+'/scene.txt').read(); rep=open(p+'/reply.txt').read() if os.path.exists(p+'/reply.txt') else ''
        m=json.load(open(p+'/meta.json')); r['ok']+=bool(m.get('ok')); r['worst'].append(m.get('layoutWorst') or 0)
        chk=open(p+'/check.txt').read() if os.path.exists(p+'/check.txt') else ''; r['play']+= 'decodable: yes' in chk
        ss=says(sc); r['words'].append(words(ss)); r['says'].append(len(ss))
        r['map']+= bool(re.search(r'```map[\s\S]*?- \[[ >x]\]',rep))
        t=re.search(r'^\s*title\s+"(.*)"',sc,re.M); r['titleq']+= bool(t and t.group(1).strip().endswith('?'))
        r['steps']+= bool(re.search(STEPS,' '.join(ss[:2]),re.I)); r['everything']+= 'verything from here' in ' '.join(ss[:3])
        r['endq']+= bool(ss and ss[-1].strip().endswith('?')); r['answers']+= bool(re.search(r'^\s*answer\s+"',sc,re.M))
        k=0; early=False
        for l in sc.split('\n'):
            if re.match(r'\s*say',l,re.I): k+=1
            if k<3 and re.match(r'\s*(?:@\w+\s+)?(?:with\s+)?mark\s+\w+\s+tex\b',l): early=True
        r['early_tex']+=early
    return r
def second(d,ids):
    r=dict(n=0,ok=0,restate=0,exact=0,endq=0,words=[],firsts=[])
    for i in ids:
        p=f'{d}/{i}'
        if not os.path.exists(p+'/part2.txt') or not os.path.exists(p+'/meta.json'): continue
        r['n']+=1; ss=says(open(p+'/part2.txt').read()); m=json.load(open(p+'/meta.json')); r['ok']+=bool(m.get('ok'))
        if not ss: continue
        r['restate']+= bool(re.search(REST,ss[0],re.I)); r['exact']+= bool(re.search(r'still the same (question|puzzle)',ss[0],re.I))
        r['endq']+= ss[-1].strip().endswith('?'); r['words'].append(words(ss)); r['firsts'].append(ss[0][:80])
    return r
def show(name,r):
    n=r['n']
    if not n: print(name,'(nothing yet)'); return
    print(f"{name:34} n={n} | plays {r['play']} clean {r['ok']} | words med {st.median(r['words']):.0f} | says med {st.median(r['says']):.0f} | a map of parts {r['map']} | title a question {r['titleq']} | steps announced {r['steps']} ('Everything from here' {r['everything']}) | ends on a question {r['endq']} (answers {r['answers']}) | a formula before sentence 3: {r['early_tex']} | layout worst med {st.median(r['worst']):.0f}")
def show2(name,r):
    n=r['n']
    if not n: print(name,'(nothing yet)'); return
    print(f"{name:34} n={n} | both parts clean {r['ok']} | part 2 opens by restating the question {r['restate']} (exact words {r['exact']}) | part 2 ends on a question {r['endq']} | part 2 words med {st.median(r['words']) if r['words'] else 0:.0f}")
    if '-v' in sys.argv:
        for f in r['firsts']: print('      ·',f)
print('--- first parts, the ten'); show('F0 released, no note',first(S+'/effort/full-opus-high',TEN)); show('S0 stripped, no note',first(S+'/free/S0/full-opus-high',TEN))
print('--- first parts, the six'); show('F0 released, no note',first(S+'/effort/full-opus-high',SIX)); show('S0 stripped, no note',first(S+'/free/S0/full-opus-high',SIX)); show('FN released, contrary note',first(S+'/free/FN/full-opus-high',SIX)); show('SN stripped, contrary note',first(S+'/free/SN/full-opus-high',SIX))
print('--- second parts, the six'); show2('F0',second(S+'/two/long-then-long',SIX)); show2('S0',second(S+'/free/two/S0',SIX)); show2('FN',second(S+'/free/two/FN',SIX)); show2('SN',second(S+'/free/two/SN',SIX))
ME=['determinant','histdensity','pdf-a','pdf-b','pdf-c','pvalue','voltage','vtgraph']
print('--- a real note, eight questions'); show('FU released, real note',first(S+'/meaning/full-opus-high',ME)); show('SU stripped, real note',first(S+'/free/SU/full-opus-high',ME))
