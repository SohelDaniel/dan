# Directing the voice: what Inworld's text-to-speech takes, and what it did to four sentences

2026-12-06. The user: "read inworld documentation and see if there are more semantic stuff the ai can put in the
transcription for more human like speach". Research and one measurement; nothing built.

Sources: Inworld's own documentation at docs.inworld.ai, read through a fetching agent on 2026-12-06, each page
in full: the docs index (`llms.txt`), `tts/capabilities/steering`, `pause-controls`, `custom-pronunciation`,
`timestamps`, `generating-audio`, `verbatim`, `language-tags`, `long-text-input`, `tts/best-practices/
generating-speech`, `prompting-for-tts-2`, `tts/tts-models`, and the API reference of the streaming endpoint.
Not read: `pronunciation-dictionaries`, `multilingual`, `lipsync`. What is quoted is the agent's copy of the
page, not checked against the page a second time.

## 1. What the tutor sends today

One request a sentence to `voice:stream` (`markup/tts.cpp`): the bare sentence, the voice, `inworld-tts-2`, the
pace 0.95, word times, numbers and symbols read as words, denoising, and the two sentences before as context.
No direction, no emphasis, no delivery mode (so "balanced").

## 2. What can be written into the text (all on `inworld-tts-2`)

| what | how it is written | the docs' rules |
|---|---|---|
| a direction for the delivery | plain English in square brackets before the text: `[say excitedly with a high pitch and fast pace] I have great news.` | In force "until you change it"; `[reset]` ends it. Only within one request. A fuller direction (mood, pace, pitch) works better than a bare one. "Write a new tag only when the delivery should change": a tag on every sentence "can make delivery uneven". Never one that contradicts the words. English only. |
| a sound | `[laugh]`, `[sigh]`, `[breathe]`, `[chuckle]`, `[clear throat]`, `[cough]`, `[yawn]` and some forty more, placed where the sound belongs | One sound each, the delivery around it unchanged. Most reliable: laugh, breathe, clear throat, sigh, cough, yawn. |
| a pause | `<break time="300ms" />` (or `1s`) | At most 20 a request, 10 s each. |
| stress on a word | capitals (`We NEED a real vacation`, `AbsoLUTEly`) or single asterisks (`*word*`) | Double asterisks are read aloud. |
| how a word is pronounced | IPA between slashes, one word: `Welcome to /kriːt/` | Standard IPA only. |
| a code spelt out | `<verbatim>AHAA7771Z</verbatim>` | Needs normalisation on (it is). |

Plain punctuation, from the same pages: an exclamation mark is more emphatic, a full stop a pause, a comma a
short one; filler words ("uh") for casual speech and not for narration; sentences of varied length.

## 3. What can be set on the request

- `deliveryMode`: `STABLE`, `BALANCED` (the default), `CREATIVE` ("increased emotional range and variation").
  `temperature` is ignored on this model.
- `synthesisContext.reasoning: REASONING_ON`: Inworld's own model writes a direction for each request before it
  speaks, from the text and from `reasoningContext` (at most 600 characters about the scene), and hands the
  direction back. It "adds a short step before synthesis starts".
- Context (`previousRequests`): at most 5 items and 2,000 characters; ours is two sentences.

## 4. One measurement: the same four sentences, six ways

`measure/voice-study.mjs REPO OUTDIR REPORT.json`: four sentences of the worked example (`chat/examples/
lesson.dan`), asked as the engine asks, the tutor's voice and pace. One run. The recordings are in the user's
`~/Movies/Tutor/Voice study/`. **Nobody has listened to them**: what follows is counted, not heard.

| way | length | first sound after | note |
|---|---|---|---|
| 1 as today | 26.4 s | 0.3 to 0.8 s | |
| 2 one steady direction on every sentence ("warm, relaxed, conversational…") | 31.0 s | 0.3 to 0.4 s | 17% longer: "relaxed" is also slower |
| 3 a direction written for each sentence, two capitals, two pauses | 47.2 s | 0.3 to 0.6 s | 79% longer; the sentence told "slower, with quiet satisfaction" took 15.7 s where it takes 7.0 s |
| 4 capitals and two pauses, no direction | 29.0 s | 0.3 to 0.4 s | 10% longer, 0.65 s of it the pauses asked for |
| 5 `deliveryMode: CREATIVE` | 28.2 s | 0.3 to 0.4 s | 7% longer |
| 6 Inworld directs itself (`REASONING_ON`, the scene given once) | 39.8 s | 0.7 to 1.0 s | 51% longer, and each sentence starts about 0.6 s later. It wrote "Patient and encouraging, like a mentor simplifying a concept for a friend", then another for each sentence |

**The word times survive.** A direction comes back in the word list as one entry of no length where it was
written, a pause as one entry as long as the pause, and every spoken word keeps its own time. The engine's
matching of its words to Inworld's (`alignWords`) looks four entries ahead, so cues and the pointer would still
find their words; a build would drop those entries by name.

## 5. What stands in the way in Dan

`[x]` in a spoken line is already a pointer at a thing, so a direction cannot be written the way Inworld writes
it. A sentence's words are also its subtitle and what the "words against picture" checks read: whatever is added
for the voice has to be kept apart from both. A direction is part of what was asked, so it belongs in the
cache's key (every sentence said before would be asked for again once).

## 6. The view (the engineer's; the user's ear decides)

- Worth building first: **stress on the one word a sentence turns on** (`*word*` in a spoken line, sent as
  Inworld's own asterisks; the subtitle can show it). It is the smallest thing, it is meaning and not acting,
  and it cost the least time. A pause inside a sentence comes with it (Dan already waits between sentences).
- Worth one listen: **one fixed direction for the whole tutor**, written once in the engine, no markup (way 2
  with wording that does not slow it), and `CREATIVE` (way 5).
- **A direction on every sentence is what the docs warn against**, and here it nearly doubled the lesson. If
  the voice is to change at all, the place is the one sentence a part was built for: `stress x` already marks
  it, and the engine could ask for that sentence with a direction of its own choosing. No new word.
- Not for a lesson: sighs and laughs. Not as the default: Inworld directing itself (later first sound on every
  sentence, half again as long, and a direction nobody chose).
- A word the voice says wrong (a name, a term) can be fixed with IPA. Wanted only for words the user hears wrong.

Not known: how any of the six sounds. Whether stress helps a learner follow. Whether a direction given in one
request colours the next through the context (the docs say each request is directed by itself).
