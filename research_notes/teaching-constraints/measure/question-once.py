"""The trial of the question said once (reports/Question once preregistration.md): the released prompt's two runs,
the first wording's two runs pooled, and each run of the second wording and the two pooled, held line by line
against the second wording's bar.  python3 question-once.py FOLDER [-v]

FOLDER holds the answers as tools/eval/run.mjs and twostage.mjs write them, judged by student.mjs and
sentences.mjs: effort/full-opus-high and two/long-then-long (released), once/F0b (released again),
once/L and once/L2 (the first wording), once2/M1 and once2/M2 (the second), with two/ beside each for part two."""
import json,os,re,sys,statistics as st
S=sys.argv[1]
SIX=['bayes','clt','entropy','fourier','hashtable','quadratic']; TEN=SIX+['attention','bigo','falling','pythagoras']
def says(t):
    return [re.sub(r'\[(?:[^\[\]\s]|\[[^\[\]\s]*\])*\](?=[\w{(])|\|[a-z]+\|','',m.group(1)) for m in re.finditer(r'^\s*say\s*:?\s*"(.*)"\s*$',t,re.I|re.M)]
def words(ss): return sum(len(re.findall(r"[A-Za-z0-9']+",x)) for x in ss)
STEPS=r'\b(two|three|four|five|six|seven|\d) (small |short |quick |little |more )?(steps|parts|pieces|moves)\b'
REST=r'\b(still|same) (the )?(same )?(question|puzzle|problem)\b'
ALG=None
def measure(firsts,seconds):
    r=dict(n1=0,dec=0,ok1=0,titleq=0,q2=0,map=0,steps=0,everything=0,endq=0,words=[],pts1=0,tot1=0,lost1=0,claims=0,notshown=0,
           n2=0,ok2=0,restate=0,exact=0,words2=[],pts2=0,tot2=0,lost2=0,open2=[],dec2=0)
    for d in firsts:
        for i in TEN:
            p=f'{d}/{i}'
            if not os.path.exists(p+'/meta.json'): continue
            sc=open(p+'/scene.txt').read(); rep=open(p+'/reply.txt').read(); m=json.load(open(p+'/meta.json')); ss=says(sc)
            r['n1']+=1; r['ok1']+=bool(m.get('ok')); r['dec']+='decodable: yes' in open(p+'/check.txt').read()
            t=re.search(r'^\s*title\s+"(.*)"',sc,re.M); r['titleq']+=bool(t and t.group(1).strip().endswith('?'))
            r['q2']+='?' in ' '.join(ss[:2]); r['map']+=bool(re.search(r'```map[\s\S]*?- \[[ >x]\]',rep))
            r['steps']+=bool(re.search(STEPS,' '.join(ss[:3]),re.I)); r['everything']+='verything from here' in ' '.join(ss)
            r['endq']+=bool(ss and ss[-1].strip().endswith('?')); r['words'].append(words(ss))
            if os.path.exists(p+'/student.json'):
                j=json.load(open(p+'/student.json')); r['pts1']+=sum(a.get('s') or 0 for a in j['answers']); r['tot1']+=2*len(j['answers']); r['lost1']+=len(j.get('lost') or [])
            if os.path.exists(p+'/sentences.json'):
                for cl in json.load(open(p+'/sentences.json')).get('sentences',[]):
                    if isinstance(cl,dict) and cl.get('shown') in ('yes','partly','no'): r['claims']+=1; r['notshown']+=cl['shown']=='no'
    for d in seconds:
        for i in SIX:
            p=f'{d}/{i}'
            if not os.path.exists(p+'/part2.txt'): continue
            ss=says(open(p+'/part2.txt').read()); m=json.load(open(p+'/meta.json')); r['n2']+=1; r['ok2']+=bool(m.get('ok'))
            r['dec2']+='decodable: yes' in open(p+'/check.txt').read()
            r['restate']+=bool(re.search(REST,ss[0],re.I)); r['exact']+=bool(re.search(r'still the same (question|puzzle)',' '.join(ss),re.I))
            r['words2'].append(words(ss)); r['open2'].append(f'{i}: {ss[0][:105]}')
            if os.path.exists(p+'/student.json'):
                j=json.load(open(p+'/student.json')); r['pts2']+=sum(a.get('s') or 0 for a in j['answers']); r['tot2']+=2*len(j['answers']); r['lost2']+=len(j.get('lost') or [])
    return r
arms=[('released',[S+'/effort/full-opus-high'],[S+'/two/long-then-long']),('released again',[S+'/once/F0b/full-opus-high'],[]),
      ('first wording',[S+'/once/L/full-opus-high',S+'/once/L2/full-opus-high'],[S+'/once/two/L',S+'/once/two/L2']),
      ('run 1',[S+'/once2/M1/full-opus-high'],[S+'/once2/two/M1']),('run 2',[S+'/once2/M2/full-opus-high'],[S+'/once2/two/M2']),
      ('both runs',[S+'/once2/M1/full-opus-high',S+'/once2/M2/full-opus-high'],[S+'/once2/two/M1',S+'/once2/two/M2'])]
R={n:measure(a,b) for n,a,b in arms}
def pc(a,b): return f'{100*a/b:.0f}%' if b else '-'
rows=[
 ('A  part two opens by saying the question again', lambda r:f"{r['restate']} of {r['n2']}", lambda r:r['n2'] and r['restate']/r['n2']<=1/6+1e-9, 'at most 1 in 6'),
 ('A  … in the removed sentence\'s words', lambda r:f"{r['exact']}", lambda r:r['exact']==0, 'none'),
 ('A  a count of steps announced', lambda r:f"{r['steps']} of {r['n1']}", lambda r:r['n1'] and r['steps']/r['n1']<=0.1+1e-9, 'at most 1 in 10'),
 ('   "Everything from here" (stays in this wording)', lambda r:f"{r['everything']} of {r['n1']}", None, ''),
 ('B  the title is a question', lambda r:f"{r['titleq']} of {r['n1']}", lambda r:r['n1'] and r['titleq']/r['n1']>=0.9-1e-9, 'at least 9 in 10'),
 ('B  the first two sentences hold a question', lambda r:f"{r['q2']} of {r['n1']}", lambda r:r['n1'] and r['q2']/r['n1']>=0.3-1e-9, 'at least 3 in 10'),
 ('C  decodable', lambda r:f"{r['dec']+r['dec2']} of {r['n1']+r['n2']}", lambda r:r['dec']==r['n1'] and r['dec2']==r['n2'], 'all'),
 ('C  first parts check clean', lambda r:f"{r['ok1']} of {r['n1']}", lambda r:r['n1'] and r['ok1']/r['n1']>=0.7-1e-9, 'at least 7 in 10'),
 ('C  both parts check clean', lambda r:f"{r['ok2']} of {r['n2']}", lambda r:r['n2'] and r['ok2']/r['n2']>=4/6-1e-9, 'at least 4 in 6'),
 ('D  exam, first parts', lambda r:f"{pc(r['pts1'],r['tot1'])} ({r['pts1']} of {r['tot1']})", lambda r:r['tot1'] and r['pts1']/r['tot1']>=0.47, 'at least 47%'),
 ('D  exam, two parts', lambda r:f"{pc(r['pts2'],r['tot2'])} ({r['pts2']} of {r['tot2']})", lambda r:r['tot2'] and r['pts2']/r['tot2']>=0.46, 'at least 46%'),
 ('D  lost moments, first parts', lambda r:f"{r['lost1']/r['n1']:.1f}" if r['n1'] else '-', lambda r:r['n1'] and r['lost1']/r['n1']<=2.2+1e-9, 'at most 2.2'),
 ('D  lost moments, two parts', lambda r:f"{r['lost2']/r['n2']:.1f}" if r['n2'] else '-', lambda r:r['n2'] and r['lost2']/r['n2']<=2.9+1e-9, 'at most 2.9'),
 ('D  claims the stage does not show', lambda r:f"{pc(r['notshown'],r['claims'])} ({r['notshown']} of {r['claims']})", lambda r:r['claims'] and r['notshown']/r['claims']<=0.09+1e-9, 'at most 9%'),
 ('D  spoken words, median of first parts', lambda r:f"{st.median(r['words']):.0f}" if r['words'] else '-', lambda r:r['words'] and st.median(r['words'])<=270, 'at most 270'),
 ('E  ends on a question', lambda r:f"{r['endq']} of {r['n1']}", lambda r:r['n1'] and r['endq']/r['n1']>=0.7-1e-9, 'at least 7 in 10'),
 ('E  a map of parts', lambda r:f"{r['map']} of {r['n1']}", lambda r:r['n1'] and r['map']/r['n1']>=0.3-1e-9, 'at least 3 in 10'),
 ('   part two, spoken words (median)', lambda r:f"{st.median(r['words2']):.0f}" if r['words2'] else '-', None, ''),
]
names=[n for n,_,_ in arms]
print(f"{'':50}"+''.join(f'{n:>20}' for n in names)+'   the bar')
for label,val,ok,bar in rows:
    line=f'{label:50}'
    for n in names:
        r=R[n]; v=val(r); mark='' if ok is None or n.startswith('released') or n=='first wording' or not (r['n1'] or r['n2']) else ('  ok' if ok(r) else '  MISS')
        line+=f'{v+mark:>20}'
    print(line+'   '+bar)
if '-v' in sys.argv:
    for n in ['run 1','run 2']:
        print('--',n,'second parts open:'); [print('   ·',x) for x in R[n]['open2']]
