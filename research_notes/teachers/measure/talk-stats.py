#!/usr/bin/env python3
"""How a teacher talks, counted from a video's captions, and the same counts for Dan's own lessons.

  python3 -I talk-stats.py teachers DIR          DIR holds ID.info.json, ID.en.json3, ID.en-orig.json3 (yt-dlp) and videos.tsv
  python3 -I talk-stats.py dan SESSIONS...       folders of chats (each with turns/NNN.dan)

Pace and pauses come from the word times of the automatic captions; sentences from the uploader's own captions
where they are punctuated (else from the automatic ones where those are). Nothing of a transcript is printed:
numbers only. The counts of "you/we", contractions and algebra read aloud are tools/eval/talk.mjs's, so the two
sides are counted the same way.
"""
import json, os, re, sys, glob, statistics as st

ALGEBRA = re.compile(r"\b(equals|squared|cubed|transpose)\b|\b[a-zA-Z] (plus|minus|times|over) |(plus|minus|times|over) [a-zA-Z]\b(?! [a-z]{3})|\b[A-Z] [a-z]\b(?= (equals|is|plus|minus))")
PERSON = re.compile(r"\b(you|your|we|let's|our|us|my|me)\b", re.I)
CONTRACTION = re.compile(r"\b\w+'(s|re|ve|d|ll|t|m)\b")
SPLIT = re.compile(r"(?<=[.?!])\s+(?=[A-Z\"'])")
words = lambda s: re.findall(r"[A-Za-z0-9']+", s)

def talk(sentences):
    """the counts of talk.mjs over a list of sentences"""
    n = len(sentences); w = sum(len(words(s)) for s in sentences)
    if not n or not w: return {}
    lens = [len(words(s)) for s in sentences]
    return {"sentences": n, "words": w, "median words a sentence": st.median(lens), "long sentences % (over 30 words)": 100 * sum(l > 30 for l in lens) / n,
            "questions %": 100 * sum(s.rstrip('"\'').endswith("?") for s in sentences) / n,
            "algebra aloud %": 100 * sum(bool(ALGEBRA.search(s)) for s in sentences) / n,
            "you/we per 100 words": 100 * sum(len(PERSON.findall(s)) for s in sentences) / w,
            "contractions per 100 words": 100 * sum(len(CONTRACTION.findall(s)) for s in sentences) / w}

def captions(path):
    try: ev = json.load(open(path)).get("events", [])
    except Exception: return []
    out = []
    for e in ev:
        t0 = e.get("tStartMs", 0)
        for s in e.get("segs") or []:
            txt = s.get("utf8", "")
            if txt.strip(): out.append((t0 + s.get("tOffsetMs", 0), txt, "tOffsetMs" in s or len(e.get("segs")) == 1 and False))
    return out

def pace(path, duration):
    """words a minute, and the silences, from per-word times"""
    ev = json.load(open(path)).get("events", [])
    times = []
    for e in ev:
        segs = [s for s in (e.get("segs") or []) if s.get("utf8", "").strip() and not s["utf8"].strip().startswith("[")]
        if len(segs) < 2 and not any("tOffsetMs" in s for s in segs): # a line with one time for all of it: its words are spread over it
            if segs: times.append((e.get("tStartMs", 0) / 1000, len(words(segs[0]["utf8"])), True))
            continue
        for s in segs: times.append(((e.get("tStartMs", 0) + s.get("tOffsetMs", 0)) / 1000, len(words(s["utf8"])) or 1, False))
    times.sort()
    if len(times) < 50: return {}
    n = sum(c for _, c, _ in times); span = times[-1][0] - times[0][0]
    gaps = [b[0] - a[0] for a, b in zip(times, times[1:]) if not a[2]]
    quiet = [g - 0.4 for g in gaps if g >= 1.5] # a word takes about 0.4 s: the rest of a long gap is silence
    return {"minutes": duration / 60, "words a minute": 60 * n / span, "words a minute while talking": 60 * n / max(1, span - sum(quiet)),
            "pauses a minute (1 s+)": 60 * len(quiet) / span, "pauses a minute (2 s+)": 60 * sum(q >= 2 for q in quiet) / span,
            "silent % of the time": 100 * sum(quiet) / span, "longest run without a 1 s pause, s": longest_run(times, 1.5)}

def longest_run(times, gap):
    best = run = 0.0
    for a, b in zip(times, times[1:]):
        d = b[0] - a[0]
        if d >= gap: best = max(best, run); run = 0.0
        else: run += d
    return max(best, run)

def sentences_of(path):
    segs = captions(path)
    text = re.sub(r"\s+", " ", " ".join(t for _, t, _ in segs)).replace(" ", " ")
    text = re.sub(r"\[[^\]]*\]|>>", "", text)
    ss = [s.strip() for s in SPLIT.split(text) if s.strip()]
    return ss if len(ss) >= 20 and len(words(text)) / len(ss) < 45 else [] # unpunctuated captions are no sentences

def teachers(d):
    meta = {l.split("\t")[0]: l.rstrip("\n").split("\t") for l in open(os.path.join(d, "videos.tsv"))}
    rows = []
    for vid, (_, who, subject, topic) in meta.items():
        try: info = json.load(open(f"{d}/{vid}.info.json"))
        except Exception: continue
        row = {"who": who, "subject": subject, "topic": topic}
        row.update(pace(f"{d}/{vid}.en-orig.json3", info.get("duration", 0)))
        ss = sentences_of(f"{d}/{vid}.en.json3") or sentences_of(f"{d}/{vid}.en-orig.json3")
        row.update(talk(ss))
        rows.append(row)
    return rows

def dan(folders):
    rows = []
    for f in folders:
        for chat in sorted(glob.glob(os.path.join(os.path.expanduser(f), "*"))):
            for turn in sorted(glob.glob(os.path.join(chat, "turns", "*"))):
                says = []
                for l in open(turn, errors="replace"):
                    m = re.match(r"\s*say:?\s*\"?(.*?)\"?\s*$", l, re.I)
                    if m and not l.lstrip().lower().startswith("with"):
                        s = re.sub(r"\|[^|\s]*\|", "", m.group(1)); s = re.sub(r"\[[^\]\s]*\]", "", s); s = re.sub(r"\{[^}]*\}", "N", s)
                        says.append(s)
                ss = [x.strip() for s in says for x in SPLIT.split(s) if x.strip()]
                if len(ss) >= 4: rows.append({"who": "Dan", "subject": "", "topic": "", **talk(ss)})
    return rows

def show(groups):
    """a row a count, a column a group: the median over the group's videos or answers"""
    keys = [k for k in dict.fromkeys(k for rs in groups.values() for r in rs for k in r) if k not in ("who", "subject", "topic", "sentences", "words")]
    print("\t".join(["", *[f"{g} ({len(rs)})" for g, rs in groups.items()]]))
    for k in keys:
        cell = lambda rs: (lambda v: f"{st.median(v):.1f}" if v else "-")([r[k] for r in rs if k in r])
        print("\t".join([k, *[cell(rs) for rs in groups.values()]]))

if __name__ == "__main__":
    what, rest = sys.argv[1], sys.argv[2:]
    if what == "teachers":
        rows, groups = teachers(rest[0]), {}
        for r in rows: groups.setdefault(r["who"], []).append(r)
        show({"all": rows, **groups})
    else:
        show({"Dan": dan(rest)})
