# How well-regarded teachers talk on video, counted, beside Dan

2026-12-09. `measure/talk-stats.py` (numbers only; no transcript is kept in the repository). Who was picked and
why, and what the literature says works: `sources.md` beside this file (an agent's reading notes).

## Who

Eighteen videos between 8 and 31 minutes, from the channels that recur in learners' own recommendations
(sources.md, section 1): 3Blue1Brown (6), StatQuest (4), Crash Course (3), Khan Academy, Abdul Bari, Ben Eater,
Computerphile, The Organic Chemistry Tutor (1 each). The lists rest on blog roundups and a few forum summaries:
no poll of learners stands behind them.

## Counted from the captions (the median over a channel's videos)

Pace and pauses from the word times of the automatic captions; sentences from the uploader's captions where they
are punctuated. A pause is a gap between words with the word's own 0.4 s taken off.

| | all 18 | 3Blue1Brown | StatQuest | Abdul Bari | Org. Chem. Tutor | Crash Course | Khan Academy |
|---|---|---|---|---|---|---|---|
| words a minute | 180 | 183 | 137 | 143 | 129 | 199 | 188 |
| words a minute while talking | 190 | 193 | 158 | 156 | 158 | 202 | 192 |
| pauses of 1 s or more, a minute | 1.3 | 1.3 | 5.8 | 2.6 | 4.7 | 0.2 | 0.8 |
| silent share of the time | 4.5% | 4.5% | 15.5% | 8.4% | 18.4% | 1.9% | 1.9% |
| median words a sentence | 15.5 | 24.5 | 14.5 | | | 15 | 10 |
| sentences over 30 words | 14% | 33% | 6% | | | 9% | 8% |
| questions, of sentences | 4.6% | 5.2% | 1.5% | | | 6.6% | 7.5% |
| sentences that read algebra aloud | 0.7% | 3.0% | 0.4% | | | 0% | 0.5% |
| "you / we" per 100 words | 3.7 | 3.5 | 5.0 | | | 2.9 | 5.2 |
| contractions per 100 words | 2.1 | 1.9 | 1.7 | | | 2.3 | 5.6 |

The same detector on the sound of three videos with no music under the voice agrees with the captions to within
a pause a minute.

Dan, counted the same way over 178 kept answers: 13 words a sentence, no sentence over 30 words, questions 6.7%,
algebra aloud 0.9% (the median answer; the heavy ones are a lesson's later parts), "you / we" 1.6 per 100 words,
contractions 2.0. From the sound of five recorded lessons: 0.9 to 3.5 pauses of a second or more a minute, 3 to
15% silent. Its voice speaks at about 185 words a minute.

## What the numbers say

- **There are two schools, and Dan talks like the fast one.** 3Blue1Brown, Crash Course and Khan talk at 185 to
  200 words a minute and almost never stop. StatQuest and the two teachers who write as they talk run at 130 to
  145 with a pause every ten to twenty seconds, and are silent a sixth of the time.
- **The slow school is the one that teaches formulas step by step.** StatQuest's subject is statistics formulas;
  its sentences are short, it stops after nearly every one, and it almost never reads algebra aloud: it says
  what the term is. Dan's pace is 3Blue1Brown's while much of what it is asked is StatQuest's kind of question.
- **Nobody reads algebra aloud.** Under 1% of sentences for all but 3Blue1Brown (3%).
- **Dan says "you" and "we" half as often** as any of them.
- Dan's sentences are already short, and its questions as frequent as theirs.

## What the literature credits (sources.md, sections 4 and 5; effect sizes as the summaries gave them)

Short parts (under six minutes held viewers best in a study of 6.9 million sessions), a concrete case before
the abstraction, each piece named before it is used, the thing drawn on the word that names it, the referent
pointed at, nothing extra on the screen, the picture built live, every step of an example worked with its
reason, the likely wrong idea named and refuted. Dan's engine and prompt already aim at each of these. What a
generated lesson cannot copy is listed there too: a teacher's face and hand, a year of polish on one video.

## What was not done

No frames were read: how long a formula stays on a teacher's screen, and whether each symbol is tied to the
picture, would need the videos at a readable size and a reader for each. The 144-line copies fetched are too
small to read a formula from.
