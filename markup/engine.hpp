// The engine owns the dictionary: model words in, visual channels out.
//
//   thing        -> a mark with a stable identity (never deleted, only morphed)
//   magnitude    -> size (bar length / dot area from a shared zero)
//   category     -> color (same category, same color; unrelated things never share one)
//   order        -> position (declaration order left-to-right, or the schema's axis)
//   part-of      -> enclosure (group box)
//   connection   -> line / arrow
//   equals/similar -> dashed link with = / ≈
//   name, value  -> short text label
//   change       -> motion over time (morph)
//   voice subject-> focus (everything else dimmed)
#pragma once
#include "../rm/raymanim.hpp"
#include "script.hpp"
#include "tex.hpp"
#include "place/check.hpp"
#include "place/construct.hpp"
#include "place/flow.hpp"
#include "place/labels.hpp"
#include "place/net.hpp"
#include "place/spring.hpp"
#include "viz/viz.hpp"
#include "viz/space.hpp"
#include <array>
#include <cstdlib>
#include <functional>
#include "tts.hpp"
#include <memory>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace mk {

// The window is the video frame (rm::W x rm::H: title, stage, sliders) with a caption band under it. The
// subtitles, the typing bar and the dictionary line live in the band, so the picture never gives them room.
constexpr int kCaptionBand = 110;
constexpr int kWindowH = rm::H + kCaptionBand;

inline bool isAxes(const std::string &schema) { return schema == "axes" || schema == "plane"; }
// a 3D world, z up (space.cpp): projected through one mapping, drawn as 2D strokes and triangles by depth
inline bool isSpace(const std::string &schema) { return schema == "space"; }
// schemas where position is data (a plot)
inline bool isDataSchema(const std::string &s) { return isAxes(s) || isSpace(s) || s == "numberline" || s == "timeline"; }
// kinds only a space has (the others there are the 2D ones given a z: dot, vector, line, arrow, path, polygon, grid)
inline bool isSpaceKind(const std::string &k) { return k == "surface" || k == "sphere" || k == "plane"; }
// placement words: never colours, magnitudes or box rows. Only on= / in= / over= still place (touching on
// purpose); the rest are retired (position comes from structure) and only linted.
inline bool isPlacementKey(const std::string &k) {
  return k == "region" || k == "below" || k == "above" || k == "left-of" || k == "right-of" || k == "near" ||
         k == "align" || k == "on" || k == "in" || k == "over";
}

// kinds drawn in world units on axes / plane
inline bool isWorldKind(const std::string &k) {
  return k == "circle" || k == "rect" || k == "polygon" || k == "angle" || k == "vector" || k == "grid";
}
// fields over the plane: drawn under everything else on axes/plane, no body, no place to find
inline bool isFieldKind(const std::string &k) { return k == "field" || k == "slope" || k == "heat" || k == "contour"; }
// curves: strokes across the axes (a function's graph, or an ODE solution through a point)
inline bool isCurveKind(const std::string &k) { return k == "path" || k == "solution"; }
// text-like blocks that stack in the top band unless placed
inline bool isBlockKind(const std::string &k) {
  return k == "tex" || k == "card" || k == "code" || k == "array" || k == "table" || k == "area";
}
// annotations: marks about other things (of=…): annotate.cpp
inline bool isAnnotationKind(const std::string &k) {
  return k == "brace" || k == "enclose" || k == "underline" || k == "cross" || k == "check";
}
// "a[3]" -> "a" (and k = 3); "a" -> "a" (k = -1)
inline std::string baseId(const std::string &ref, int *cell = nullptr) {
  size_t b = ref.find('[');
  if (cell) *cell = b == std::string::npos ? -1 : std::atoi(ref.c_str() + b + 1);
  return b == std::string::npos ? ref : ref.substr(0, b);
}

struct Obj {
  std::string id, kind, category;
  Props props;
  int order = 0;
  float appear = 0;   // 0..1 entrance (Create-style)
  float there = 0;    // seconds since it was fully in (what has just arrived needs no pointing at: arriving was the pointing)
  float enterIn = 0;  // seconds until its entrance starts (things arriving together enter one after another)
  float cameAt = 0;   // the stage's clock when it was let in (things let in at one moment arrived together)
  float lit = 1;      // focus brightness, eased
  // brought between two sentences, a thing the next one points at arrives on that word (pace.cpp)
  enum class Wait : char { No, Undecided, Word } wait = Wait::No; // Undecided: its sentence has not come in yet
  size_t waitStep = SIZE_MAX; // the sentence whose word it waits for
  float waitSince = 0;
  float pulse = 0;    // indicate: 0..1..0
  std::string pulseRef; // what the pulse points at (the thing, or one cell: a[3])
  bool pulseQuiet = false; // a name said in passing: marked quietly, the pointer does not go
  // a category (string) property mid-morph: prop -> (old text, progress 0..1)
  std::map<std::string, std::pair<std::string, float>> strBlend;
  std::map<std::string, std::pair<Value, float>> fnBlend; // a function morphing: the one it leaves, and how far
};

std::string jsonStr(const std::string &s);   // a string as JSON writes it, quotes and all (events: engine.cpp)

// a number or a symbol standing in a formula, as a pointer names it ("#12", "~x1"), with its glyphs (annotate.cpp)
struct TexToken { std::string key; std::vector<int> glyphs; };
std::vector<TexToken> texTokens(const TexLayout &L);
char glyphChar(const std::string &key);     // the digit or letter a glyph draws, 0 for anything else
// the glyphs of `to` that `from` doesn't have (the k-th glyph of a character pairs with the k-th in the other)
std::set<size_t> texNewGlyphs(const TexLayout &from, const TexLayout &to);

// text over a busy 3D picture: a dark outline, then the text (space.cpp)
void textOutlined(const std::string &s, Vector2 at, float size, Color c, float ax, float ay);

bool isRay(const Obj &o); // a line from= one thing through= another (relate.cpp)
bool isCompassLine(const Obj &o);                                  // a circle built on points: an outline, no disc

struct Mark : Obj {
  std::string view;          // the named view it belongs to ("" with a single schema)
  std::string series;        // "plot:<view>" for uncategorised data on a plot: the ink it shares, fixed when made
  std::string texPrev;       // formulas: what it was before its last change, and when that change settled
  float texSettledAt = -1e9f; //   (what the change brought in stays lit for a moment)
  // a formula the voice reads aloud is written by the voice (pace.cpp): what arrives waits for the word that says it
  struct Pace {
    bool wanted = false;        // a sentence may read what just arrived; decided once it is typeset (planned)
    bool planned = false;
    bool isNew = false;         // the whole formula arrived, not a change to one already standing
    bool rest = false;          // it was to rest before the next sentence: it rests after the one that writes it
    bool done = false;          // all of it has arrived (the rest has been asked for)
    size_t step = SIZE_MAX;     // the sentence that reads it (SIZE_MAX: its beat is still on the way)
    size_t fromWord = 0;        //   from this word on (it arrived on a cue)
    std::string from;           // a change: the formula it was
    float since = 0;            // when it was asked for
    float endedAt = -1;         // when its sentence ended with glyphs still waiting (the next sentence may read on)
    TexPtr layout;              // the formula the plan is for
    std::vector<size_t> stepOf; // per glyph: its sentence
    std::vector<int> word;      // per glyph: the word it arrives on (-1 not held back, kAtEnd when the sentence is over)
    std::vector<float> at;      // per glyph: when it arrived (< 0 not yet)
    std::vector<char> named;    // per glyph: the voice names it, so it arrives lit
    static constexpr int kAtEnd = 1 << 30;
  } pace;
  Vector2 pos{0, 0}, tpos{0, 0};
  bool placed = false;    // has had a first layout (so it doesn't fly in from 0,0)
  bool anchorBottom = false; // pos is bottom-centre (free layout) instead of centre
  bool positioned = false;   // the schema gave it a place this frame
  float barScale = 0;        // px per unit for bars (free layout)
  bool direct = false;       // position is data (axes, number line): no layout easing
  float labelLift = 0;       // raises a name label that would collide with a neighbour's
  int labelQuad = 0;         // axes: which corner of its dot the name sits at (0 NE, 1 NW, 2 SE, 3 SW)
  bool culled = false;       // outside the camera's view this frame: not drawn, no labels
  Rectangle spaceBox{0, 0, 0, 0}; // in a space: where it is on screen this frame (projected)
};

// a piece of text placed outside (or beside) the thing it belongs to: a name, a value, a category.
// Layout decides where it goes; drawing only renders it; the checker sees exactly this box.
struct TextLabel {
  enum Ink : uint8_t { Fg, Muted, Mark } ink = Fg;  // foreground, quiet, or the thing's own color
  std::string text, role;                            // role: "name", "value", "category", "label"
  Vector2 at{0, 0};
  float size = 18, ax = 0.5f, ay = 0.5f;            // anchor: 0 = left/top, 1 = right/bottom
  std::string blendKey;                              // a category that cross-fades while it morphs
  bool leader = false;                               // a thin line back to the thing
  Vector2 leaderFrom{0, 0}, leaderTo{0, 0};
  float leaderWidth = 1, leaderAlpha = 0.5f;
};

// how a link is drawn: an arc over baseline bars, or a straight / bent line between edges
struct LinkGeom {
  bool ok = false, overBars = false;
  Vector2 pa{0, 0}, pb{0, 0};
  float bend = 0;                                    // bulge for arcs (0: straight)
  float labelT0 = 0, labelT1 = 1;                    // the stretch of line its label may sit on
  std::string label;
  Vector2 mid{0, 0};                                 // where the label goes
  std::vector<Vector2> line;                         // the drawn path, sampled (for checks)
};

struct Link : Obj {
  std::string a, b;
  bool directed = true;
};

struct Group : Obj {
  std::vector<std::string> members;
};

struct Active {
  enum Kind { NUM, STR, WAIT, PAUSE, CLEAR, PULSE, CAM, FLIGHT, ORBIT } kind = NUM; // ORBIT: a space view's camera (id: the view)
  std::string id, prop;
  std::string dest, via;    // FLIGHT: where the copy goes, and the link it travels along
  double from = 0, to = 0;
  Value finalVal;           // what the prop becomes when done (keeps expressions)
  float t = 0, dur = 1;
  float delay = 0;          // waits this long before it starts (one of a staggered set), neither moving nor drawn
  rm::RateFunc ease = rm::rate::smooth;
  bool blocking = true;
  bool pointed = false;     // PULSE: the pointer has been sent to it
  bool quiet = false;       // PULSE: a name said in passing: a quiet mark, and the pointer stays where it is
  std::string log;          // for readback "since:"
};

// The pointer: the one place the voice is pointing at (finger.cpp). Not part of the picture.
struct Finger {
  std::string ref;          // what it is on, or on its way to ("": it is away)
  std::string want;         // what it was sent to before that thing had a place (it has just arrived)
  float wanted = 0;         // ...and for how long
  Vector2 pos{0, 0}, from{0, 0};
  float show = 0;           // 0 away .. 1 there
  float fly = 1, flyDur = 0.3f; // how far it has come on its way to the thing (1: it is there)
  float on = 0;             // seconds it has been on the thing
  float laps = 0;           // how often it has gone round the thing (or along it, there and back)
  float lap0 = 0;           // ...and where on that way it reached the thing
  float lost = 0;           // seconds its thing has been gone
  bool leaving = false;
  int untilSay = -1;        // the Say it was sent in, and the last word of the sentence it was sent in:
  size_t untilWord = 0;     // a moment after that word it lets go
  float stay = 0;           // seconds it has left on the thing
  int ledSay = -1;          // the word it last set off early for
  size_t ledWord = 0;
  std::deque<std::pair<Vector2, float>> tail; // where it has just been, and when
};

// The learner's hand on the picture (touch.cpp). A pointer resting on a thing names it; a click pins it, so that
// the next question is about it. Like the pointer it is the stage's own and not ink: nothing for the checker,
// nothing in the readback, none on an instant engine, none in a frame that is saved.
struct Touch {
  bool on = false;          // someone is at this stage (a live window)
  bool askable = false;     // a click asks about the thing ("#!touch on": a lesson is on the stage)
  bool seen = false, moved = false; // the pointer has moved since the window opened (a still one names nothing)
  Vector2 at{0, 0};         // the pointer, in the frame
  std::string over;         // what it is over ("": nothing)
  float dwell = 0;          // ...and for how long
  std::string shown;        // what the tag names (kept while it fades out)
  float show = 0;           // 0 away .. 1 there
  Vector2 anchor{0, 0};     // where on the thing the tag hangs (the stage's coordinates)
  std::string pin;          // what a click pinned ("": nothing)
  float gone = 0;           // seconds the pinned thing has had no place
  bool down = false;        // the button, a frame ago
  Vector2 downAt{0, 0};     // where it went down, on what, and for how long
  std::string downOn;
  float downFor = 0;
  bool dragged = false, downInside = false;
  bool pausedIt = false;    // the click paused the lesson, so letting go plays it again
  bool pauseDue = false;    // ...or will, when the phrase being said ends
  int pauseUid = 0;
  float pauseAt = 0;
};

// The learner's hand moves things (hand.cpp). A press that turns into a drag is one of three gestures, by where
// it began: on a thing drawn from a number the tutor offered a slider for, it moves that number; in a 3D view it
// turns the view; on a stage looked at closer it moves the view. None of it is the lesson's: the model, the
// scales and the checker's picture are as they were, and an instant engine has no hand.
struct Hand {
  enum What { NONE, NUMBER, TURN, PAN } doing = NONE;
  std::string thing, param; // NUMBER: what is held, and the number it is drawn from
  double value = 0;         // ...the number as the hand has it, before it is rounded to the slider's stops
  std::string view;         // TURN: the 3D view being turned ("": the stage's only one)
  Vector2 last{0, 0};       // where the hand was a frame ago, in the frame
  float sinceUp = 10;       // seconds since the last click on the empty stage (two in a row put the view back)
  Vector2 upAt{0, 0};
  // the two things nobody would guess, said quietly where they apply: a 3D view can be turned (while the pointer
  // rests in one, on nothing), and a view the hand has changed is put back by two clicks
  float inSpace = 0;        // seconds the pointer has rested in a 3D view, on nothing
  float say = 0;            // 0 away .. 1 there
  Vector2 sayAt{0, 0};      // the view's lower left corner, in the frame
  bool turned = false;      // ...and that view is not where the tutor's camera has it
};
// A closer look: the stage magnified about a point, up to kLookMost. Only how the stage is drawn: nothing in
// the scene has another size or place for it. `z`, `o` are what is drawn (frame = stage point * z + o), `zT`,
// `oT` where they are easing to when the view is put back or gives way.
struct Look {
  float z = 1, zT = 1;
  Vector2 o{0, 0}, oT{0, 0};
  float held = 10; // seconds since the hand last changed it
};

struct SayRun {
  bool active = false;
  int uid = 0;              // the Line's uid (events name the line by it)
  std::vector<SayWord> words;
  std::vector<std::string> trailing;
  std::vector<float> start, end;
  float t = 0, total = 0;
  size_t nextWord = 0;
  bool trailingFired = false;
  UttPtr utt;               // Inworld audio for this line (null: estimated timing)
  bool audioStarted = false;
  float waited = 0;         // seconds spent waiting for the first audio chunk
  float lingering = 0;      // subtitle stays a while after speaking
};

// Changes to the engine that are still being proven. Each is off until it has met the bar written for it
// (reports/), and each has a name, so that one lesson can be played with it and without:
//   ./tutor F --feature names      TUTOR_FEATURES=names ./tutor F      live: "#!feature names on|off"
struct Features {
  bool names = false; // names that stand clear (reports/Layout ahead preregistration.md, bar 1)
  bool ahead = false; // the stage looks ahead: room is there before a thing arrives (the same report, bar 2)
  bool terms = false; // a formula that changes moves term by term (reports/Algebra by term preregistration.md)

  static constexpr const char *kAll = "names, ahead, terms"; // every name there is
  bool *find(const std::string &name) { // null: no such feature
    return name == "names" ? &names : name == "ahead" ? &ahead : name == "terms" ? &terms : nullptr;
  }
  std::string on() const { // those that are on
    std::string said;
    for (auto &[name, is] : {std::pair<const char *, bool>{"names", names}, {"ahead", ahead}, {"terms", terms}})
      if (is) said += (said.empty() ? "" : ",") + std::string(name);
    return said;
  }
  // "a,b" switched on; the names in it that are none are handed back, in the order met
  std::vector<std::string> takeKnown(const std::string &list) {
    std::vector<std::string> unknown;
    for (size_t at = 0; at <= list.size();) {
      size_t end = std::min(list.find(',', at), list.size());
      std::string name = list.substr(at, end - at);
      at = end + 1;
      if (name.empty()) continue;
      if (bool *f = find(name)) *f = true;
      else unknown.push_back(name);
    }
    return unknown;
  }
  // the same for a list that must hold only names there are: false, and `unknown` is the first that is none
  bool take(const std::string &list, std::string &unknown) {
    std::vector<std::string> none = takeKnown(list);
    if (!none.empty()) unknown = none.front();
    return none.empty();
  }
};

struct EngineOptions {
  bool instant = false;     // headless: everything completes immediately
  bool voice = false;       // Inworld realtime TTS
  bool recording = false;   // video time drives the clock (audio is muxed afterwards)
  bool controls = true;     // the window's own signs of play: the keys in the corner, the progress line, "paused" (the app's bar under the stage says them instead)
  bool offline = false;     // frames are not real time (a recording, snapshots, a report): a formula's typesetting is waited for, not left a frame
  bool verbose = false;     // print each line, hook and voice start with times
  bool events = false;      // live: print "@ev ..." lines on stdout (say / word / end / idle / reset)
  bool quiet = false;       // don't print or save the readback when the script finishes (snapshots)
  bool newPlacer = true;    // labels placed by the placement module (--placer old: the fixed offsets)
  bool shadow = false;      // the instant copy a live engine keeps to read {expr} in Say ahead of play: no layout, no TeX, silent
  bool planner = false;     // the instant copy a stage keeps to know the picture a stretch of its script ends in (ahead.cpp): laid out only when asked, and waits for no formula its stage would not wait for
  float wpm = 170;          // estimated timing when there is no voice
  float speed = 1;          // how fast the lesson is played, as a video's speed: the stage's clock and the voice's recordings (pitch kept)
  Features features;        // what is switched on of the changes still being proven
  TtsConfig tts;
};

class Engine : public EvalCtx {
public:
  explicit Engine(EngineOptions opt = {});
  ~Engine() override;

  bool load(const std::string &path);       // reads + parses + prescans
  bool loadText(const std::string &text);
  // live use: continue the running script without restarting the stage (streamed turns)
  bool appendText(const std::string &text);
  // start synthesising a Say line before its beat arrives (the server sends it as soon as it is written)
  // returns the context it asked with (the sentences before), which the line's beat will ask with too
  std::vector<std::string> prefetchVoice(const std::string &sayLine);
  void setVoice(bool on, const std::string &voiceId, float rate); // a running stage changes its voice (the app has one stage for good)
  void setSpeed(float speed);               // 0.5 .. 2, from this moment: the speed button under the stage
  bool setFeature(const std::string &name, bool on); // from the next frame; false when there is no feature of that name
  const Features &features() const { return opt_.features; }
  bool featureLine(const std::string &l);   // "#!feature NAME on|off": true when it was one
  void voiceProgress(int &total, int &ready, int &failed); // every line's voice: on disk (ready) or failed
  std::vector<std::string> spokenLines();   // every Say as it will be spoken, {expr} read off the stage
  std::string pulsing(const std::string &id); // what of this thing pulses right now ("a[2]", "a"), "" if nothing
  bool pulseBox(const std::string &id, Rectangle &out); // what the pulse on this thing rings right now (a part of a formula too)
  std::string pointerOn() const { return finger_.leaving ? "" : finger_.ref; } // what the pointer is on, or on its way to
  bool pointerThere() const { return !finger_.ref.empty() && finger_.fly >= 1; } // it has arrived
  Vector2 pointerAt() const { return finger_.pos; }
  bool fingerPath(const std::string &ref, std::vector<Vector2> &path, bool &loop); // the way it keeps to on a thing
  bool refBox(const std::string &ref, Rectangle &out);   // a thing, cell, span or formula part ("f[part]"), as drawn now
  static std::string spokenSymbol(const std::string &word); // "x₁," -> x1, "S" -> s: a letter with its subscript, or ""
  float texShown(const std::string &ref);   // how much of a formula (or a part, "f[part]") the voice has written yet: 0..1
  bool heldForWord(const std::string &id);  // it waits for the word that points at it (or hangs on something that does)
  struct SaidMath { size_t word; std::string key; char sign; }; // a number or symbol said: its word, its name as a formula's token, a "plus"/"minus" just before it
  std::vector<SaidMath> spokenMath(const Line &say, size_t fromWord);
  // numbers and names said aloud: how many, how many on stage at their word, pointed by the script, pointed ahead
  std::string pointingReport() const;
  // numbers said aloud with the words they span ("seven hundred eighty-four", "zero point one four"); pure, for tests too
  struct SpokenNum { size_t first = 0, last = 0; double v = 0; bool percent = false; std::string spoken; };
  static std::vector<SpokenNum> readNumbers(const std::vector<std::string> &toks);
  static void sayTokens(const std::vector<std::string> &words, std::vector<std::string> &toks, std::vector<size_t> &owner);
  bool speaking() const { return say_.active && say_.utt != nullptr; }
  // stop what is playing: the rest of the script so far runs instantly (state stays consistent), voice stops
  void interrupt();
  void emit(const std::string &ev);         // "@ev <ev>" on stdout when events are on
  // The board beside the stage (board.cpp): every state a formula has held and the sentence it came in. Kept
  // only when asked for; it draws nothing and a run with it plays as one without.
  void keepBoard() { board_.on = true; }
  std::string boardJson();
  void logTime(const std::string &ev);      // appends "<clock> ev" to timeline (not when instant)
  void reset();                             // back to t=0
  void update(float dt);
  void draw();
  void skip();                              // finish what is running now
  void togglePause();
  bool paused() const { return paused_; }
  bool waiting() const { return waitingPause_; }
  bool finished() const;
  void runToEnd();                          // headless simulation
  void setShowDictionary(bool b) { showDict_ = b; }
  bool showDictionary() const { return showDict_; }
  void resume();                            // releases a `pause` line
  // seeking, for long prepared lectures: parts are `scene` lines, sentences are Say lines
  void seekStep(size_t step);               // the stage as it is just before this step, then play on from there
  std::vector<size_t> partSteps() const;    // the step of each `scene` line, in order
  int currentPart() const;                  // 1-based: the last part started (0 before the first)
  std::string partTitle(int n) const;       // its scene's name ("Part 2: why")
  void seekPart(int n);                     // to the start of part n: the part before it fades out, as when played
  void backSentence();                      // to the start of this sentence, or the one before in its first 2 s
  std::string sayingNow();                  // the sentence being said ("" between sentences)
  size_t resumeStep() const { return say_.active ? sayStep_ : cursor_; } // where to pick up after a detour: this sentence
  size_t stepAtLine(int lineNo) const;      // the first step on or after a line of the script
  // a player's controls (the bar under the stage in the app): where the lesson is, counted in spoken lines
  struct Place { int says = 0, at = -1; bool paused = false, waiting = false, ended = false; };
  Place place() const;                      // says: the script's spoken lines; at: the one playing or last begun (-1: none yet)
  void seekSay(int n);                      // to the start of the n-th spoken line (from 0), then on from there
  bool playerLine(const std::string &l);    // "#!play", "#!pause", "#!back", "#!forward", "#!say N", "#!speed S": true when it was one
  float sayingFor() const { return say_.active ? say_.t : 0; } // seconds into it
  std::string stressOn() const { return stress_.on ? stress_.id : ""; } // the thing whose moment this is ("" outside one)
  float litOf(const std::string &id) { Obj *o = find(id); return o ? o->lit : 0; } // how lit a thing is, 0..1 (tests)
  float wordStart(size_t w) const { return w < say_.start.size() ? say_.start[w] : -1; } // when the sentence being said reaches its w-th word (tests)
  float arrived(const std::string &id) { Obj *o = find(id); return o ? o->appear : 0; }   // how far in a thing is, 0..1 (tests)

  std::string readback(bool withComments = true);
  std::array<double, 6> spaceBoxNow() const { // a space's box as it is drawn now: its low x y z, its high x y z
    return {spc_.proj.lo[0], spc_.proj.lo[1], spc_.proj.lo[2], spc_.proj.hi[0], spc_.proj.hi[1], spc_.proj.hi[2]};
  }
  Color colorFor(const std::string &id) { Mark *m = mark(id); return m ? colorOf(*m) : BLANK; } // for tests
  std::string markerNameOf(const std::string &id) { Mark *m = mark(id); return m ? markerName(*m) : ""; } // for tests
  // a scene's question on the empty stage (render.cpp): its lines and their size; and how far the views' own
  // furniture (axes, grids, names) has come in, which waits for the question to leave
  static std::vector<std::string> headlineLines(const std::string &title, float &size);
  float furnitureIn() const;
  bool nameLifted(const std::string &id) { Mark *m = mark(id); return m && m->labelLift > 0; } // tests: its name stands off, on a leader
  // layout: everything drawn, as the placement checker sees it; and its verdict (placement.cpp)
  place::Picture picture();
  // a mark's outside text, positioned (placement.cpp). legacy: the fixed offsets, ignoring the placer
  std::vector<TextLabel> markLabels(const Mark &m, bool legacy = false);
  Rectangle labelBox(const TextLabel &t);
  std::vector<TextLabel> markLabelsAt(const Mark &m); // the fixed offsets (what the old layout did)
  LinkGeom linkGeometry(const Link &l, bool legacy = false);
  LinkGeom linkGeometryAt(const Link &l);
  std::string linkLabel(const Link &l);   // the text on a link: its label (with its value), else its properties
  std::vector<Rectangle> furniture();   // tick numbers and axis titles (placement.cpp)
  std::vector<Rectangle> furnitureHere(); // the current data view's
  int regionOf(const Mark &m, int depth = 0); // the band (1) or its view (2, 3, ...): the part of the stage it belongs to
  void addFrames(place::Picture &p);      // each view's frame: its plot, ticks, title and the line between views
  const Value *attachment(const Mark &m) const; // on= / in= / over=: touching a thing on purpose
  // the new placer (--placer new): every movable label placed together, each frame, with hysteresis
  // where the placer put a label (box, side) and where it is drawn now. The springs act on the label's
  // offset from what it names: when the thing moves the label moves with it at once; when the label
  // changes side, it glides there.
  struct LabelSlot {
    Rectangle box{0, 0, 0, 0};
    int side = -1;
    bool far = false;     // on one of the placer's far rings
    bool shown = true;
    Vector2 anchor{0, 0};
    place::Spring x, y;   // offset from anchor
    Vector2 at() const { return {anchor.x + x.x, anchor.y + y.x}; }
  };
  void placeAllLabels(float dt);
  struct LabelPass; // one frame's placement (placement.cpp)
  void labelPass(LabelPass &lp);
  void labelObstacles(LabelPass &lp);
  void markLabelRequests(LabelPass &lp);
  void labelSpots(const Mark &m, const std::string &k, const std::vector<Vector2> &stroke, Rectangle box, bool inside, place::LabelReq &r);
  void linkLabelRequests(LabelPass &lp);
  void keepLabels(const LabelPass &lp, const std::vector<place::LabelOut> &out, float dt);
  bool movableLabel(const Mark &m, const TextLabel &l);
  std::map<std::string, std::vector<LabelSlot>> labelSlots_;
  std::map<std::string, LabelSlot> linkSlots_;
  int labelFlips = 0;                   // labels that changed side between frames (stability metric)
  std::vector<std::string> flipLog;     // which, when (the first 40), for the layout report
  std::vector<std::string> timeline;    // "t say|end|tex id": when sentences start and end and formulas settle (pacing); "texread id" a formula the voice writes, "onword id" a thing held for its word
  // curve and line geometry shared by drawing and labels
  std::vector<Vector2> curvePoints(const Mark &m);
  bool curveEnd(const Mark &m, Vector2 &p);  // where a curve visibly ends: its last point inside its plot
  size_t visibleEnd(const std::vector<Vector2> &pts); // index of that point in pts (pts.size() if none is inside)
  bool regionShape(const Mark &m, std::vector<Vector2> &outline, Vector2 &middle); // a shaded area as drawn: round it, and where its name stands
  bool lineEnds(const Mark &m, Vector2 &a, Vector2 &b, bool &hasSlope);
  bool vectorEnds(const Mark &m, Vector2 &from, Vector2 &to);
  // Why a name is stood on: every overlap the checker finds with a name on one side, and what the label placer
  // knew of that name (placement.cpp says what each word means). It only looks.
  struct NameOverlap {
    std::string a, b;     // the two inks, as the checker calls them
    std::string why;      // fixed | gliding | blind | near | far | wide | nowhere
    std::string detail;   // for a fixed name: which (its role, its thing's kind, the schema)
    bool ghost = false;   // one of the two is a hidden thing's ghost
  };
  std::vector<NameOverlap> nameOverlaps();
  // `ghostly`, one for each message: it is about a hidden thing's ghost, whose name and stroke are still ink
  place::Report layoutCheck(std::vector<std::string> *messages = nullptr, std::vector<char> *ghostly = nullptr);
  const std::vector<std::string> &parseErrors() const { return script_.errors; }
  std::vector<std::string> lintMessages() const { return {lint_.begin(), lint_.end()}; }
  double curveAt(const std::string &id, double x) { Mark *m = mark(id); return m ? pathAt(*m, x) : NAN; } // tests
  std::string valueShown(const std::string &inner) { return valueText(inner); } // tests: a \val{…} as it is written now
  long valuesCounted() const { return valuesCounted_; } // tests: the values the counts read for the last picture laid out
  // tests: for a formula on its way to another, the glyph of the old one each glyph of the new one is (-1: new),
  // as the stage draws the change now; empty when it is not changing, or its formulas are not typeset yet
  std::vector<int> formulaPairing(const std::string &id);
  // tests: how many points of trails were worked out since the script was loaded; with checkTrails(true) every
  // point taken from memory is worked out too, and trailsWrong() counts those that came out different
  long trailPointsWorked() const { return trailWorked_; }
  void checkTrails(bool on) { trailCheck_ = on; }
  long trailsWrong() const { return trailWrong_; }
  float scaleNow() const { return zoom_; }               // the scale the stage is drawn at (1: as laid out): the trace, tests
  size_t stretchNow() const;                             // the step that opened the stretch of the script being played (a `scene` or `part` line; 0: the first)
  bool knowsAhead() const { return ahead_.known; }       // tests: the picture to come is known (the feature `ahead`)
  const std::string &path() const { return path_; }
  float time() const { return clock_; }
  // (start time, wav file) for every narrated line, so a recording can be given its soundtrack
  std::vector<std::pair<float, std::string>> audioLog() const;

  // the learner's hand: the mouse at screen size, each frame (drags a slider of a `set=learner` param)
  void pointer(Vector2 p, bool down);
  // ...and on the picture itself (touch.cpp): a hover names a thing, a click asks about it
  void touch(Vector2 p, bool down, float dt); // each frame, with real seconds: it goes on while the lesson is paused
  void touchable(bool on) { touch_.on = on; } // someone is at this stage
  bool touchLine(const std::string &l);      // "#!touch on|off|clear|drop": true when it was one
  std::string thingAt(Vector2 p, float reach); // the thing at a place on the stage ("a", "a[2]", "f[part]", a link, a group), "" if none
  bool touchSpot(const std::string &ref, Vector2 &p); // a place in the frame that is on a thing (tests put the hand there)
  std::string touching() const { return touch_.show > 0.5f ? touch_.shown : ""; } // what the tag names
  std::string pinned() const { return touch_.pin; }
  std::vector<std::string> relatedTo(const std::string &ref); // what the script ties to a thing: of= at= on= in= over=, a link's ends, a formula's part
  // ...and moves things (hand.cpp). The wheel, a pinch and the key that makes a wheel zoom, each frame:
  void lookWith(Vector2 at, float pinch, Vector2 wheel, bool zoomKey);
  float looking() const { return look_.z; }                 // how much closer the stage is looked at (1: as it is)
  Vector2 frameAt(Vector2 stagePoint) const;                // a place on the stage -> where it is drawn in the frame
  Vector2 stageAt(Vector2 framePoint) const;                // ...and back
  std::string sliderOf(const std::string &ref);             // the learner's number a thing is drawn from ("": none)
  std::string handDoing() const { return hand_.doing == Hand::NUMBER ? "number" : hand_.doing == Hand::TURN ? "turn" : hand_.doing == Hand::PAN ? "pan" : ""; }
  bool turnedByHand();                                      // some 3D view is not where the tutor's camera has it
  std::string touchName(const std::string &ref); // the name it has on the stage ("": none is drawn)
  std::string touchWhat(const std::string &ref); // what it is, in a word or two

  // EvalCtx
  bool var(const std::string &name, double &out) override;
  bool member(const std::string &id, const std::string &prop, double &out) override;
  bool call(const std::string &name, const std::vector<ExprPtr> &args, double &out, int depth) override;

private:
  // ---- model
  Obj *find(const std::string &id);
  Mark *mark(const std::string &id);
  double num(const Obj &o, const std::string &key, bool *ok = nullptr, int depth = 0);
  double num(const Value &v, int depth = 0);
  std::string magProp(const Mark &m) const;
  std::string catProp(const Mark &m) const;
  std::string catValue(const Mark &m) const;
  std::string effectiveKind(const Mark &m) const;
  bool related(const std::string &a, const std::string &b);
  std::string groupOf(const std::string &id) const;
  std::string topGroup(const std::string &id) const; // the outermost group around it ("" if none)

  // ---- runtime
  void analyze(bool fresh);                 // prescan + static lint over the whole script
  void execStep(size_t idx);
  std::string viewWritten(const Step &s) const; // the view a step was written under, as the stage has it now
  bool viewToCome(const Step &s) const;         // a cued line whose view no line has made yet
  void execLine(const Line &ln);
  void updateProps(Obj &o, const Props &props);
  void doMark(const Line &ln);
  void doLink(const Line &ln);
  void doGroup(const Line &ln);
  void doMorph(const Line &ln);
  void doCamera(const Line &ln);
  void doSpaceCamera(const Line &ln);         // view=, orbit=, tilt=, spin, zoom= on= in a space (space.cpp)
  void settleActive(const std::string &id, const std::string &prop);
  void startSay(const Line &ln);
  void fireHook(const std::string &name);
  void closeSentence();
  void checkBinding(size_t sayIdx, size_t nextIdx); // binding.cpp: words vs picture, per sentence (--check)
  struct StageFacts {
    std::string text;                       // all readable text on stage
    std::map<std::string, int> kindCount;   // visible marks per kind and per category
    int links = 0, labelledLinks = 0;
    std::map<std::string, int> linkColors;
  };
  StageFacts stageFacts();
  // pointing ahead (binding.cpp): a number or a name said aloud that exactly one thing on stage shows gets a pointer
  // on its word, worked out by the instant run (the shadow, live) as each word is reached
  static bool pointable(const SpokenNum &n, const std::vector<std::string> &toks);
  // `near`: the thing the voice is already on; of several that show it, that one. `labels`: a digit inside a
  // label's words counts too (not for a small number said in passing: "below zero", "two left")
  std::string holderOfValue(double v, bool percent, const std::string &near = "", bool labels = true);
  std::string holderOfName(const std::string &letter, const std::string &near = "");
  std::string pointNear_;                   // what the last pointer was on (the script's or a guess)
  std::map<int, std::vector<std::pair<size_t, std::string>>> autoPoint_; // by Say uid: (word, target)
  // ...and those of them said in passing: the thing is neither new with the sentence nor being read aloud
  std::map<int, std::set<std::pair<size_t, std::string>>> autoQuiet_;
  std::set<std::string> fresh_;             // what has arrived or changed since the last sentence ended
  void noteFresh(const Line &ln);           // ...a thing, or the cells of an array a re-mark changed ("p[3]")
  struct PointStats { int spoken = 0, onStage = 0, pointed = 0, added = 0; } pointStats_;
  void applyPointers();                     // live: the shadow's pointers onto Says that haven't started
  StageFacts sayFacts_;                     // at the start of the current sentence                    // run this sentence's cued lines that never got their cue
  bool blocking() const;
  void tickActives(float dt);
  void tickSay(float dt);
  void caption(const std::string &rule);
  void warn(const std::string &msg);

  // ---- colors (Zero: unrelated things never share a color)
  Color colorOf(const Mark &m);
  Color colorForKey(const std::string &key);
  void claimColor(const Mark &m);
  std::string seriesKey(const Mark &m) const; // "plot:<view>" for uncategorised data on a plot, else ""
  std::string colorKey(const Mark &m, const std::string &category) const;

  // ---- layout (layout.cpp)
  std::string schemaNow() const;
  void layout(float dt);
  Rectangle layoutBand(const std::string &schema, bool alone, float dt); // blocks at the top; the rest of the stage
  bool inBand(const Mark &m) const;                               // a block the band places
  bool plotOnStage() const;                                       // the scene or a view is a plot
  float bandFit() const;                                          // the scale at which the band leaves a plot its room
  void layoutPointers();                                          // at= / on= / in= / over=
  void layoutFree(Rectangle area, const std::vector<std::string> &ids);
  void layoutGraph(Rectangle area, const std::vector<std::string> &ids, const std::string &view = "");
  void layoutNumberline(Rectangle area);
  void layoutAxes(Rectangle area);
  // ---- space (space.cpp)
  // a thing in space, in data units: what it draws, and what its name, the placer and the checker see of it
  struct SpaceShape {
    struct Stroke {
      std::vector<viz::V3> pts;
      Color c{};
      float width = 3, alpha = 1;
      float headSize = 14;  // pixels, at most 40% of the arrow as drawn (a short arrow is not all head)
      bool head = false, dashed = false, ink = true; // ink: a line the checker and the placer see (not mesh, not shadow)
    };
    struct Tri {
      viz::V3 a, b, c;
      Color col{};
      float alpha = 1;
    };
    std::vector<Stroke> strokes;
    std::vector<Tri> tris;
    std::vector<viz::V3> dots;
    bool ok = false;
  };
  SpaceShape spaceShape(const Mark &m);
  bool spacePoint(const Mark &m, viz::V3 &p); // where a thing is: a point, a tip, a centre
  void spaceRanges();
  void layoutSpace(Rectangle area, float dt);
  void drawSpace();                           // the current space view: furniture and things, back to front
  std::vector<Vector2> spaceStroke(const Mark &m); // its line on screen (vectors, lines, curves), for labels and the checker
  bool spaceName(const Mark &m, Vector2 &at, float &ax, float &ay); // where its name goes
  std::vector<std::pair<Rectangle, std::string>> spaceTicks(); // tick numbers and axis names, on screen
  int spaceCoincide(const Mark &a, const Mark &b); // -1: not both in a space; 1: they are at one point in 3D; 0: only in projection
  void layoutTimeline(Rectangle area);
  void zeroCheck();
  float footprint(const Mark &m);
  float dotRadius(const Mark &m);
  Vector2 boxSize(const Mark &m);
  // arrays: cols= makes a grid (rows of that many cells, row-major). A reference names cells:
  // a[3], a[1:3] (a span), and on a grid M[1][2], M[1][:] (a row), M[:][2] (a column)
  int arrayCols(const Mark &m);
  bool showsIndexRow(const Mark &m);        // a row of cells numbers them underneath (index=0 turns it off; grids don't)
  // a row of cells seated on= another's cells (a kernel on the input it slides along): the gap it keeps above them,
  // and the room a block needs above it for what is seated on it (its height, that gap, its own name)
  float seatGap(const Mark &seated, const Mark &target);
  float roomAbove(const Mark &target);
  // the targets of a staggered line: each cell of a span, in order ("a[0:2]" -> a[0] a[1] a[2]); one target otherwise
  std::vector<std::string> staggerTargets(const std::string &ref, float stagger);
  std::vector<int> cellsOf(const Mark &m, const std::string &ref);
  // what a box shows, used by both its size and its drawing: the name (wrapped), then one row per
  // property that is content (not position, style or structure)
  std::vector<std::string> boxNameLines(const Mark &m);
  std::vector<std::pair<std::string, std::string>> boxRows(const Mark &m);
  Rectangle bodyBounds(const Mark &m);
  bool lineMarker(const Mark &m) const;   // a label placed by its value on a number line: a ▲ under the line
  bool sample(const Mark &m) const;       // a dot in a histogram (a number line with bin=): one of a column
  std::string markerName(const Mark &m);  // a marker's name with where it stands: "mean 62"
  Rectangle fullBounds(const Mark &m);   // incl. name labels
  Rectangle groupBounds(const Group &g, int depth = 0, bool arcs = true); // arcs: around its return links too
  double pathAt(const Mark &path, double x, int depth = 0);
  bool paramAt(const Mark &path, double t, double &x, double &y, double *z = nullptr);
  bool isParametric(const Mark &m) const;
  // riders: a dot, a label or a vector `on=` a path, a line, a solution or a surface rides it. The author gives the
  // free coordinate (x; t on a parametric path; x and y on a surface); the coordinate the ride gives is read through
  // num() wherever a coordinate is read, and never stored (the readback keeps `on=f x=2`)
  const Mark *ridden(const Mark &m);                                                 // what it rides, or null
  bool rideCoord(const Mark &m, const std::string &key, double &out, int depth = 0); // the coordinate the ride gives
  bool lineAt(const Mark &line, double x, double &y);
  // things placed by relation (relate.cpp): from= through=, between= meet= foot=, a circle through=, and names in pts=
  bool relCoord(const Mark &m, const std::string &key, double &out); // the coordinate its relation gives (x y x1 y1 x2 y2 r)
  bool pointOf(const std::string &ref, double &x, double &y);        // where a thing is, in its world's numbers
  bool strokeIn(const Mark &m, place::Stroke &s);                    // a line, circle, curve or polygon as geometry
  bool builtPoint(const Mark &m, double &x, double &y);
  bool strokeOf(const std::string &ref, place::Stroke &s);           // ...by its name (a link: the line through its ends)
  std::vector<std::string> builtFrom(const Obj &o) const;            // the things its relations and its points name
  bool namedByLabelOnly(const Obj &o) const;                         // a stroke, and a shape built from named points
  std::string relationFault(const Mark &m);                          // what is wrong with its relation, in words
  struct Built { double x = 0, y = 0; bool has = false; };
  std::map<std::pair<const Mark *, char>, Built> built_;             // what relations gave, kept while one picture is laid out
  bool solutionAt(const Mark &s, double x, double &y);
  double surfaceAt(const Mark &s, double x, double y, int depth = 0);
  void clearStage();
  void computeRanges(float dt);

  // ---- drawing (render.cpp)
  void drawMark(const Mark &m);
  void drawLink(const Link &l);
  void drawGroup(const Group &g);
  void drawTex(const Mark &m);
  void drawLabels(const Mark &m);
  void drawWorld(const Mark &m);            // circle rect polygon angle vector
  void drawBlock(const Mark &m);            // card code array table
  void drawPulses();
  void drawFinger();
  Finger finger_;
  struct Written { // one formula of one scene, as the board keeps it
    int scene;
    std::string id, ink;                          // ink: the colour the whole formula is written in ("": the stage's ink)
    struct State { int say; bool cued; std::string tex; }; // cued: it came on a word of that sentence; tex "": it has left the stage
    std::vector<State> states;
    std::map<std::string, std::string> colours;   // a colour or thing a part is written in -> #rrggbb
  };
  struct Board { bool on = false; int scene = 0; long last = -1; std::vector<Written> cards; std::map<std::string, size_t> open; } board_;
  int sayOf(long step) const;
  void noteWritten(long step);
  void boardBefore(size_t idx);
  void pointTo(const std::string &ref, float within = 0, size_t atWord = SIZE_MAX); // send the pointer to a thing
  void leadFinger();                        // it sets off a moment before the next word that points
  bool inPassing(const std::string &target, size_t word); // a guess the voice is not plainly on: no pointer for it
  bool justArrived(const std::string &ref);               // a whole thing that has only just come in: no pointer for it either
  bool isCategory(const std::string &name);               // some thing on the stage is of this category
  bool manyBox(const std::string &ref, Rectangle &out);   // a group's parts, or a category's things: the box round them all
  std::string pointRef(const std::string &ref);           // where a reference is pointed at ("X" of "X = 1": the X)
  std::string cellsChanged(const std::string &id, const std::vector<std::string> &items, const std::vector<std::string> &colors);
  bool quietPoint_ = false;                 // the pointing being run is one said in passing
  void tickFinger(float dt);
  bool strokeOf(Mark &m, std::vector<Vector2> &path, bool &loop); // a line, arrow, curve or drawn shape as its own stroke
  Touch touch_;
  bool touchOutline(const std::string &ref, std::vector<Vector2> &path, bool &loop, Rectangle &box); // its stroke, or its box
  bool thereToTouch(const Obj &o);          // on the stage to be seen: arrived, not hidden, not waiting for its word
  void pinThing(const std::string &ref);
  void unpin(bool play);
  void drawTouch();                         // the outline of what is named, and of what the script ties to it (in the stage)
  void drawTouchTag();                      // the tag (over the stage, at the frame's own size)
  Vector2 blockSize(const Mark &m);
  Vector2 cellsSize(const Mark &m); // an array's or a table's cells by themselves: the block is as wide as its name at least
  Rectangle cellRect(const Mark &m, int k); // array cell k on screen
  bool anchorBox(const std::string &ref, Rectangle &out); // "id" or "id[k]" -> its box on screen
  bool worldExtent(const Mark &m, float &x0, float &x1, float &y0, float &y1);
  std::vector<double> listNums(const Mark &m, const std::string &key);
  float opacityOf(const Obj &o);
  void drawCaptionBand();
  void drawSubtitle();
  // ---- what the learner sets (controls.cpp)
  struct Control { std::string id, name; double value = 0, lo = 0, hi = 1; float width = 0; Rectangle track{}; };
  bool learnerSets(const Mark &m);
  std::vector<Control> controls();
  void drawControls();
  std::string dragging_;
  void drawHud();
  void drawInfo();
  float alphaOf(const Obj &o);
  bool ghost(const Obj &o);  // hidden (faded to a ghost): still drawn faintly, but it takes no room
  // A ghost is no ink for a name to keep off, and its own faint name gives way to everything (Features::names):
  // hidden things used to push the names of shown ones onto worse spots.
  bool standsAside(const Obj &o) { return opt_.features.names && ghost(o); }
  std::string valueText(const Mark &m, const std::string &key);
  bool shownWhole(const Mark *m, const std::string &key); // whether a value of this property is written as a whole number
  std::string displayName(const Obj &o);
  std::string written(const std::string &name); // a name as the stage writes it: its {values} worked out
  std::string inkName(const Mark &m);
  std::string labelText(const Mark &m);

  // ---- formulas (tex marks)
  std::string texSource(const std::string &raw);   // \val{expr} -> the value now
  // A formula on its way to another moves term by term when both formulas' terms are known as the change begins
  // (they are asked for when the line that changes it is run: wantTerms); a change that began glyph by glyph
  // stays so. True: `from` and `to` are the two formulas with their terms, for tex::pairing.
  struct TermChoice { std::string change; bool byTerm = false; };
  std::map<std::string, TermChoice> termChoice_; // by the formula's id: the change it is in, and how it moves
  bool changesByTerm(const Mark &m, TexPtr &from, TexPtr &to);
  void wantTerms(const std::string &from, const std::string &to);
  std::string valueText(const std::string &expr);  // a value as shown and spoken: integers stay integers
  const Value &valExpr(const std::string &inner);  // the expression inside a \val{…}, read once
  double arriving(const std::string &id, const std::string &prop, double v) const; // a number read as a whole number while it moves between two
  bool countValues(const std::vector<std::string> &props, int depth, std::vector<double> &vals); // what a count reads (a fit: pairs)
  bool readWhole(const std::string &id);           // the stage reads this thing as a whole number somewhere: a count
  bool overCounts(const Expr &e);                  // an expression over counts only, that makes whole numbers of them
  std::set<std::string> counts_;                   // the things so read, worked out once...
  bool countsKnown_ = false;                       // ...until a line changes what is written
  std::map<std::string, std::vector<double>> counted_; // a property's values as a count reads them (mean(roll); "x~y": a fit's pairs), kept while one picture is laid out
  bool oneLayout_ = false;                         // ...which is now
  long valuesCounted_ = 0;                         // how many values the counts read for that picture
  TexPtr texNow(const Mark &m);                     // current layout (last good one while typesetting)
  float texSize(const Mark &m);                     // font px
  std::map<std::string, TexPtr> lastTex_;
  std::map<std::string, Value> texExpr_;
  std::map<std::string, bool> nameExpr_; // what stands in a name's braces: an expression, or writing

  // ---- voice
  void prepareVoice();
  void stopVoice();
  Tts &voice();                             // the voice, made when first needed, at the speed the lesson is played

  EngineOptions opt_;
  std::string path_;
  Script script_;
  size_t cursor_ = 0;
  size_t stopAt_ = SIZE_MAX;               // seeking: steps run up to here and no further
  std::vector<bool> hookFired_;
  std::set<size_t> waitsForView_; // cued lines whose word came before their view: made when the step loop reaches them
  std::map<std::string, Mark> marks_;
  std::map<std::string, Link> links_;
  std::map<std::string, Group> groups_;
  std::vector<std::string> order_; // all ids in declaration order
  std::vector<Active> actives_;
  SayRun say_;
  std::string focus_;
  // `stress x`: the one moment of a part. The rest steps back (less far than for focus), what happens to x runs
  // slowly, and when its sentence is over the stage holds still for a beat before anything follows; then
  // everything returns. Once a part: a second is a `focus` (and a lint).
  struct Stress { std::string id; bool on = false, holding = false; float held = 0, waited = 0; } stress_;
  bool stressUsed_ = false; // in the part being played
  void tickStress(float dt);
  void endStress();
  bool stressSlows(const std::string &id); // a change to this thing is part of the moment: the thing itself, or a value it is written in terms of
  bool movesWith(const std::string &a, const std::string &b); // one param moves both
  // ---- the learner's hand moves things (hand.cpp)
  Hand hand_;
  Look look_;
  bool handDrag(Vector2 p, bool down, bool wasDown); // true while a gesture has the press
  void handNumber(Vector2 by);                    // the held thing follows the hand (its move in the frame): its number changes
  bool placedBy(const Mark &m, Vector2 near, Vector2 &at); // where its own numbers put a thing on the stage (x, y on a plot; a curve at the hand; a point in space)
  struct SpaceView;
  SpaceView *spaceUnder(Vector2 sp, std::string *view = nullptr); // the 3D view at a place on the stage
  void tickLook(float dt);
  void lookBack();                                // the view eases back to the whole stage
  void keepLook();                                // ...and never shows what lies outside the picture
  void drawHandHints();                           // "Drag to turn", "2x, double-click for the whole stage"
  Rectangle lookSees() const;                     // the part of the stage in view, in the stage's coordinates
  void sliderRange(const Mark &m, double &lo, double &hi, double &step);
  static constexpr float kLookMost = 3.f;         // how close the stage may be looked at
  static constexpr float kTurnPerPx = 0.0065f;    // radians a 3D view turns for a pixel the hand moves (half a turn across the stage)
  bool leansOn(const std::string &id, const std::string &on, int depth = 0); // thing `id` is written in terms of `on` ({expr}, on=, of=, at=), directly or through another
  std::string schema_ = "auto", autoSchema_ = "free", title_;
  float headline_ = 1; // 0: a new scene's name, large in the centre of an empty stage; 1: in the corner
  bool stageEmpty();
  std::vector<std::string> autoSchemas_; // one per scene
  size_t sceneIdx_ = 0;
  float stageFade_ = 1;                   // scene transitions
  Props schemaProps_;
  std::vector<std::string> since_;
  std::set<std::string> lint_;
  std::string caption_;
  float captionT_ = 0;
  bool paused_ = false, showDict_ = true, waitingPause_ = false;
  float clock_ = 0;
  // the rest after a formula step: a sentence that changed a formula is followed by kRest seconds with nothing
  // moving before the next one starts (3Blue1Brown's wait after a transform; research_notes/Pacing/)
  static constexpr float kRest = 1.0f;
  // the moment (`stress`): how long the stage holds still after it, how slowly it runs, and the longest it may keep the lesson
  static constexpr float kStressBeat = 1.2f, kStressSlow = 0.5f, kStressMax = 8.0f, kStressDim = 0.4f; // … and how far the rest steps back
  static constexpr float kStressLong = 3.5f; // a change is slowed to at most this long: one already longer is slow enough to watch
  // the pace of a change of `dur` seconds inside the moment: half speed, but never stretched past kStressLong
  static float stressPace(float dur) { return dur > 0 ? dur / std::min(dur / kStressSlow, std::max(dur, kStressLong)) : kStressSlow; }
  // What arrives lands on its word (2026-12-06; research_notes/motion-taste): an entrance is a quarter of a second
  // and begins before the word, so the thing stands there when it is said, where a 1 s fade begun on the word was
  // half in when the word was over. A stroke is drawn in a little longer: a line seen being drawn says it is one.
  static constexpr float kEnter = 0.25f;   // an entrance
  static constexpr float kDraw = 0.45f;    // ...of a link, a line, an arrow, a curve, a drawn shape
  static constexpr float kCueLead = 0.2f;  // a cue's lines start this long before their word
  static constexpr float kStagger = 0.07f; // things arriving together enter this long one after another
  float quiet_ = 0;            // seconds with nothing moving and no voice (an explicit wait counts)
  bool restDue_ = false;       // a formula changed since the last sentence started
  // the picture lands before the next sentence: when a line changed the picture during a sentence (or right
  // after it), the next one waits until the stage has been still for kSettle (3Blue1Brown's median gap between
  // sentences is 0.62 s; research_notes/Pacing/), for at most kSettleMax (an entrance and its beat). A change
  // that landed while the voice was still speaking holds nothing
  static constexpr float kSettle = 0.6f, kSettleMax = 1.6f;
  float still_ = 0;            // seconds since anything last arrived or moved (the voice, pulses and waits aside)
  float settleHeld_ = 0;       // how long the next sentence has been held for the picture
  bool settleDue_ = false;     // a line changed the picture since the last sentence started
  bool anySay_ = false;        // a sentence has been spoken in this scene (set-up formulas before the first need no rest)
  bool readbackPrinted_ = false;
  bool idleSent_ = false;
  std::string placeTold_;                   // the last "@ev place" sent: said again only when it changes
  void tellPlace();

  // prescan: stable scales across a scene (Structure preservation); one per scene, the current one active
  std::map<std::string, double> maxAbs_;
  std::map<std::string, double> minVal_, maxVal_;
  std::map<std::string, bool> propIsInt_;
  struct Prescan {
    std::map<std::string, double> maxAbs, minVal, maxVal;
    std::map<std::string, bool> isInt;
    void extent(const std::string &k, double v); // k takes the value v
    void widen(const Prescan &o);                // and everything o saw
  };
  std::vector<Prescan> scenePrescan_; // every literal the script writes, per scene
  std::vector<Prescan> evalScan_;     // every value an instant run of it reached ({expr} included), per scene: this
                                      // engine's own run when it is instant, else its shadow's
  static constexpr const char *kSpaceReach[3] = {"space.x", "space.y", "space.z"}; // in a Prescan: what a space's points and lines reach
  bool sampleValues();                // instant: read the values on stage into evalScan_ (true if an extent grew)
  void usePrescan();                  // make the current scene's extents (literal and run) the active ones
  void applyPending();                // live: a later part's extents join at a sentence start, with a lint if a scale moved
  bool scaledBy(const std::string &k); // a thing on stage takes its size or place from this property's extent
  bool scanPending_ = false;          // a later part arrived; its extents wait for the next sentence
  bool sceneSpoken_ = false;          // a sentence has started since the stage was last empty (before that, extents apply at once)
  int scanGen_ = 0;                   // bumped when the active extents change: inferred ranges re-derive (eased)
  std::set<std::string> grewLinted_;  // properties already told their scale moved (per scene)
  std::set<std::string> spaceOut_;    // things already told they left the space box, by axis (per scene)

  // colors
  std::map<std::string, int> colorSlot_;
  int nextSlot_ = 0;

  // ranges for schemas, eased
  float binR_ = 10;         // number line with bin=: the dot size that lets its tallest column fit
  float binStep_ = 28;      // and how far one sample stands above the one under it: less than a dot once a column closes up
  float nlMin_ = 0, nlMax_ = 10, axX0_ = -1, axX1_ = 5, axY0_ = -1, axY1_ = 10, tlMin_ = 0, tlMax_ = 10;
  bool rangesInit_ = false;
  float nlTarget_[2] = {0, 10}, axTarget_[4] = {-1, 5, -1, 10}, tlTarget_[2] = {0, 10}; // eased towards
  std::string nlProp_;
  rm::Axes axes_;
  rm::NumberLine nl_;
  std::map<std::string, float> barScale_; // eased px/unit per property
  std::set<std::string> barEased_;        // the scales eased this frame (each once)
  std::map<std::string, float> dotScale_; // eased px per root unit per property, for dot areas (as barScale_)
  std::set<std::string> dotEased_;
  std::map<std::string, std::string> graphSig_; // per view ("" for the scene's one graph)
  std::map<std::string, Vector2> graphPos_;
  // views: named schemas sharing the stage (schema net graph / schema loss axes …), in declaration order.
  // Each view that holds data (axes, plane, number line, timeline) has its own ranges and axes (DataCtx).
  struct View { std::string id, schema; Props props; Rectangle area{0, 0, 0, 0}; };
  std::vector<View> views_;
  std::string curView_;                    // new marks join it
  std::string schemaOf(const Mark &m) const; // the schema that lays this mark out
  bool inDataView(const Mark &m) const;      // laid out by the scene's data schema (always, with no views)
  void layoutViews(Rectangle area, const std::vector<std::string> &body);
  Rectangle viewInner(const View &v) const;  // a view's share without its name's line
  // sequence (a conversation): parties across the top, each link a message on its own row, in order
  void layoutSequence(Rectangle area, const std::vector<std::string> &ids);
  std::map<std::string, float> seqRow_;   // message (link id) -> its row's y
  float seqBottom_ = 0;                   // where the lifelines end
  std::map<std::string, place::FlowMemo> flowMemo_; // per view: each thing's column and place last time (newcomers are inserted)
  struct LinkRoute {
    std::vector<Vector2> via, viaT;       // waypoints through the gaps: drawn (eased) and target
    float portA = 0, portB = 0;           // where it leaves and enters, along the sides
    bool back = false;                    // against the flow: an arc
    bool down = false;                    // a tree: leaves the bottom, enters the top
  };
  std::map<std::string, LinkRoute> linkRoute_; // links laid out by the flow (graph schema)

  // voice
  std::unique_ptr<Tts> tts_;
  std::map<int, UttPtr> lineUtt_;          // by Line::uid
  // {expr} in Say: each word as spoken, read off the stage when the word is reached (after the lines cued on it,
  // a morph at its end value). Worked out by an instant run: this engine's own, or the shadow's when live
  std::map<int, std::vector<std::string>> spoken_; // by Line::uid
  std::unique_ptr<Engine> shadow_;
  void startShadow(const std::string &text, int numbered);

  // ---- the picture to come (ahead.cpp; the feature `ahead`) ------------------------------------------------
  // A stage knows more of its script than it has played: a part played again is loaded whole, and live the tutor
  // writes some sentences ahead of the voice. So the room a stretch of the script will need is taken from its
  // first content, and a thing placed by what else is there (a block in the band, a box in a row, a node of a
  // graph) stands from the start where it will stand at the stretch's end: nothing is pushed when the next arrives.
  // A stretch ends at the next `scene` or `part` line: a part is one answer, and the next is not written yet when
  // this one is played.
  struct Ahead {
    bool known = false;                     // false: nothing is known of what comes (or a formula of it has no size yet)
    bool again = false;                     // ... and it was played before a formula had a size: play it again
    float zoom = 1;                         // the scale the stretch ends at
    float band = 0;                         // the tallest its band of formulas gets
    std::map<std::string, Vector2> place;   // where each thing that is placed by what else is there will stand
    std::map<std::string, Rectangle> view;  // each view's share of the stage
    Rectangle first{0, 0, 0, 0};            // where things with no view of their own are laid out, once there are views
    std::map<std::string, LinkRoute> route; // a graph's links that are led round things: the way each will take
    std::set<std::string> straight;         // and its links that run straight
  };
  Ahead ahead_;                             // of the stretch being played
  std::vector<std::string> told_;           // the script as it was given: the text loaded, then each text appended
  int toldFrom_ = 0;                        // where the numbers of its lines start
  std::unique_ptr<Engine> planner_;         // an instant copy of this stage, played once to the end of that stretch
  size_t plannedFrom_ = 0, plannedOf_ = 0;  // the step its stretch begins at, and how many of the texts it was given
  bool aheadStale_ = true;                  // its picture has not been taken yet (a formula of it is still being set)
  bool aheadHeld_ = false;                  // more arrived while a sentence was being said: it joins when that one is over
  void lookAhead();                         // keeps ahead_ current; asked once a frame, before anything is laid out
  void standAhead();                        // puts what is placed by what else is there where it will end
  bool endsStretch(const Step &s) const;    // a `scene` or `part` line
  size_t stretchEnd(size_t after) const;    // the first such step after `after`, or the script's end
  std::vector<std::string> bodies();        // the things a row or a graph gives a place, in the order declared
  // the planner's side
  // What the layout measures of a thing, each at the most it was so far in its scene (its reach): a body's size, the
  // room its name takes in a row, a block's room for the notes over and under it, a note's room beside a graph, and
  // for a link the room its writing takes between two neighbours of a row, and in a graph
  struct Reach { float wide = 0, tall = 0, foot = 0, above = 0, below = 0, beside = 0, gap = 0, label = 0; };
  std::map<std::string, Reach> reach_;      // by the thing's id
  std::set<std::string> unsized_;           // formulas met before the typesetter had answered: noted with no size
  bool planning_ = false;                   // the picture to come is being laid out: each thing as large as it gets
  std::set<std::string> amongOthers_;       // ... and these it placed by what else is there (a band, a row, a graph, a conversation)
  void planTo(size_t end);                  // plays on, at once, up to that step
  void asSentenceFinds();                   // the planner, at each sentence: the room noted, the stage laid out as it stands
  void layoutUntilItStands(int most);       // ... until the scale and the band's height no longer move each other
  void noteReach();                         // the room everything takes now, kept where it is the most
  void noteReach(const std::string &changed); // ... and one thing, as soon as a line has changed it
  void noteThing(const std::string &id);
  float atReach(float Reach::*room, const std::string &id, float now) const; // while planning: never under its reach
  Vector2 atItsReach(const Mark &m, Vector2 now) const;                      // ... a body's size
  float rowRoom(const Link &l);             // the room a link's writing takes between two neighbours of a row
  float besideRoom(const Mark &note);       // the room a named brace takes beside a graph
  Ahead pictureToCome();                    // lays out where it stands, every thing at its reach
  std::string cellText(const std::string &inner);
  std::string spokenProp(const std::string &inner);
  std::string spokenWord(const std::string &w);
  std::vector<std::string> spokenWords(const Line &ln);
  std::string spokenText(const Line &ln);
  void queueVoice(size_t fromStep, bool report);
  // the voice's context: the sentences spoken just before a line. A Say prefetched by the server (#!voice) arrives
  // before the beat that comes ahead of it, so lines prefetched but not yet in the script count too, in order
public:
  std::vector<std::string> saysBefore(size_t step, size_t n); // test-visible: the context a scripted Say asks with
private:
  std::deque<std::string> prefetched_;     // Say texts asked for ahead of their beat, oldest first
  // hooks belong to the sentence they are spoken in
  size_t sayStep_ = 0;                     // step index of the current/last Say
  std::map<size_t, std::set<std::string>> firedBySay_;
  std::vector<std::pair<float, UttPtr>> audioLog_;
  void alignWords();
  std::string rangeSig_;

  // ---- camera (axes and plane): a view override on the schema's ranges, so everything that maps
  // data to pixels (marks, labels, the placer, the checker) sees the same view. Text and strokes stay
  // screen-size; curves are re-sampled for the visible range.
  struct CamView { double cx = 0, cy = 0, z = 1; }; // data centre, zoom relative to the schema's view
  struct Camera {
    bool on = false;          // a view override is in force
    CamView now, from, to;
    bool moving = false;      // a move is under way (or waiting to be resolved against the layout)
    bool resolved = false;    // 'to' has been worked out from the request
    float k = 1;              // eased progress of the move, 0..1
    bool release = false;     // the move goes back to the schema's view, then the override ends
    Line req;                 // the camera line being carried out
    std::string follow;       // keep this thing in view
    float vx = 0, vy = 0;     // follow spring velocities
    std::string spec;         // the camera line as written back by readback
  } cam_;
  // A view that holds data (axes, plane, number line, timeline) owns all the state above that maps data
  // to the screen. The current one lives in the members (so the code that reads axes_, nl_, cam_ … is
  // unchanged); the others wait in dataCtx_. DataScope makes a view's state current for a while.
  // a space view's camera: the projection (its ranges, area and orbit), a move in progress, the slow spin
  struct SpaceView {
    viz::Space proj;
    viz::Orbit from, to;
    float k = 1;                        // eased progress of the move, 0..1
    bool spin = false;
    float spinRate = 0;                 // radians per second, easing towards the spin's speed or 0
    bool rangesInit = false;
    std::string rangeSig;               // the ranges are worked out again when this changes (things added)
    double lo[3] = {-3, -3, -3}, hi[3] = {3, 3, 3}; // where the ranges are easing to
    std::vector<std::string> spec;      // the camera lines that brought it here, as readback writes them
    // the learner's turn of the view, on top of the tutor's camera: it is given back when the tutor next moves it
    double handTheta = 0, handPhi = 0;
    bool held = false, handBack = false;
    // how far from the vertical the scene reaches at each of a few heights, as a share of the box's corner radius:
    // what the fit keeps in view (spaceKeep). `reachTo` only grows within a scene; `reach` eases to it
    std::vector<double> reach, reachTo;
  } spc_;
  struct DataCtx {
    std::string schema = "auto", nlProp, rangeSig;
    Props props;
    float binR = 10, nlMin = 0, nlMax = 10, axX0 = -1, axX1 = 5, axY0 = -1, axY1 = 10, tlMin = 0, tlMax = 10;
    float nlTarget[2] = {0, 10}, axTarget[4] = {-1, 5, -1, 10}, tlTarget[2] = {0, 10};
    bool rangesInit = false;
    rm::Axes axes;
    rm::NumberLine nl;
    Camera cam;
    SpaceView spc;
  };
  std::map<std::string, DataCtx> dataCtx_; // by view id: every data view but the current one (its slot is idle)
  std::string curData_;                    // the data view whose state is in the members ("" without views)
  void swapData(DataCtx &c);               // the members <-> c
  void useData(const std::string &view);   // make that data view's state current ("" or not a data view: no change)
  std::string dataViewOf(const Mark &m) const; // the data view it belongs to ("" if none)
  struct DataScope {
    Engine &e;
    std::string was;
    DataScope(Engine &en, const std::string &view) : e(en), was(en.curData_) { e.useData(view); }
    ~DataScope() { e.useData(was); }
  };
  float lastDt_ = 0;
  float entranceDelay();          // for a thing created now: after the others created at this moment
  float staggerAt_ = -1;          // when the last thing was created
  int staggerN_ = 0;              // how many were created at that moment
  std::map<std::string, int> pointerSide_;
  std::vector<int> sceneBlocks_;   // per scene: how many blocks its script declares
  // fit: a scene that outgrows the stage is drawn smaller (never below 0.6, so text stays legible).
  // Layout, labels and the checker work in the enlarged layout stage; drawing scales it back.
  float zoom_ = 1, zoomT_ = 1;          // drawn and target scale; set by the scene's first content, then only shrinks
  float largestScale() const;
  bool zoomFresh_ = true;               // nothing measured yet in this scene
  float zoomSettle_ = 0.6f;             // seconds left in which the scale may still grow
  Rectangle stageRect() const;           // the stage in layout coordinates (the screen's at zoom 1)
  Rectangle toStage(Rectangle screen) const; // a screen rectangle (a reserved zone) in layout coordinates
  void fitStage(float dt);              // after layout: shrink if what's laid out outgrew the stage
  // annotations (annotate.cpp): where one goes is derived from what it is about
  struct Annotation {
    bool ok = false;
    Rectangle target{0, 0, 0, 0}, box{0, 0, 0, 0}, bounds{0, 0, 0, 0};
    std::vector<Vector2> path;          // brace / underline stroke
    std::string label;
    Vector2 labelAt{0, 0}, labelAnchor{0.5f, 0};
    Rectangle labelBox{0, 0, 0, 0};
    int side = 0;                        // 0 below, 1 right, 2 above, 3 left
  };
  Annotation annotation(const Mark &m, int variant = -1);
  std::map<std::string, int> annVariant_; // each annotation's chosen placement (kept while it stays clear)
  bool annotationTarget(const Mark &m, Rectangle &out);
  bool annotationHost(const Mark &m, Rectangle &out); // the formulas it names a part of (its name stays off the rest)
  int partLabelSide(const Mark &m, const Mark &block); // -1 above, 1 below: where its name goes off a formula it names a row of
  bool texPartBox(const Mark &m, const std::string &part, Rectangle &out);
  std::vector<int> texPartGlyphs(const TexLayout &L, const std::string &part); // the glyphs a part names
  // ---- a formula written by the voice (pace.cpp)
  void wantPace(Mark &m, const std::string &from, bool isNew);
  bool planPace(Mark &m);                   // false: its typesetting or its sentence has not come yet
  int readOn(Mark &m, size_t step, size_t fromWord); // a sentence reads what is still waiting: how many things it names
  bool pacePending();                       // a formula's arrival is undecided: the next sentence waits for it
  void cueWhereRead();                      // a late cue that brings what the sentence reads fires where the reading starts
  TexPtr texReady(const std::string &src);  // the layout if it is ready; off real time, waited for
  void tickPace();
  void arriveAll(Mark &m);
  void revealRef(const std::string &ref);   // something points at it or acts on it, so it is there
  void revealPart(const std::string &ref);  // ... a part of a formula the voice has not written yet
  // ---- any thing brought right before the sentence that names it arrives on its word (pace.cpp)
  void wantWord(Obj &o);
  void decideWords();                       // once the next sentence is known: which new things wait for their word
  void tickWords();
  void arriveNow(Obj &o);
  bool waitsForWord(const Obj &o, int depth = 0);
  bool nothingToSee();                      // nothing on the stage but things waiting for their word
  int sayAhead_ = 0;                        // sentences announced ahead of their beat (#!voice) that have not arrived
  bool unwritten(const Mark &m);            // a new formula the voice has not begun to write
  static std::string saidSymbol(const std::vector<std::string> &words, const std::vector<std::string> &toks,
                                const std::vector<size_t> &owner, size_t i);
  // which words of a sentence read algebra: a number or a symbol said next to another, or to "times", "plus", …
  static std::vector<char> readsAlgebra(const std::vector<std::string> &words, const std::vector<std::string> &toks,
                                        const std::vector<size_t> &owner, const std::vector<SpokenNum> &nums);
  int placesInFormula(const std::string &holder, double v);          // how often formula `holder` writes the number
  bool formulaDefines(const std::string &holder, const std::string &sym); // it writes "L = …"
  std::vector<Rectangle> texTwinBoxes(const Mark &m, const std::string &part); // where else a pointed-at symbol stands
  void layoutAnnotations();
  void drawFlights();
  void drawFurniture();
  std::vector<std::pair<std::string, Rectangle>> screenZones();
  // the area diagram (area.cpp): parts of a whole as proportional strips, each optionally split again
  Vector2 areaSize(const Mark &m);
  Rectangle areaCell(const Mark &m, int i, int j);
  bool areaRef(const Mark &m, const std::string &ref, Rectangle &out);
  void drawArea(const Mark &m, float alpha);
  std::vector<Vector2> shapeOutline(const Mark &m); // a rect, circle, polygon or angle as its outline
  float annotationRoom(const Mark &block);
  void drawAnnotation(const Mark &m);
  Vector2 infoOrigin();                  // where labels with no place of their own stack: below the band, or in the plot's corner
  float bandNeed_ = 0;              // the band's full height (bandH_ is capped above a plot, and eased)
  bool bandOutgrown_ = false;       // looking ahead: what is in the band takes more room than the plan knew of
  double z_ = 0;                    // a 3D field's layer: what z means in its expressions while it is sampled
  bool hasZ_ = false;
  float bandH_ = -1;                // the block band's height, eased (-1: not laid out yet)
  bool blockRows_ = false;         // this scene's blocks flow in rows (once chosen, kept: no mid-scene reshuffle)
  std::map<std::string, float> crossedSince_; // label key -> when a line started crossing it
  float stickyFor(const std::string &key); // pointer label id -> side it took (0 below, 1 right, 2 above, 3 left)
  struct Crossing { float shape = 0, since = 0; }; // how a line lies across a label, and since when it has lain so
  std::map<std::string, Crossing> crossedAs_;
  bool settledFor(const std::string &key); // the line across this label is no passing one: it has come to rest there
  bool camPoint(const std::string &id, const Props &req, double &x, double &y);
  bool camBox(const std::vector<std::string> &ids, double &x0, double &x1, double &y0, double &y1);
  void camApply(Rectangle area);  // called by layoutAxes once the schema's view is known

  // ---- fields (fields.cpp)
  std::function<double(double, double)> fn2(const Mark &m, const char *key, const char *a = "x", const char *b = "y");
  std::function<viz::V2(viz::V2)> vecField(const Mark &m);
  void drawFieldMark(Mark &m);
  void drawVecField(Mark &m, float a, Color c);
  void drawSlope(Mark &m, float a, Color c);
  void drawHeat(Mark &m, float a);
  void drawContour(Mark &m, float a, Color c);
  bool sampleGrid(const Mark &m, int step, std::vector<float> &vals, int &nx, int &ny);
  std::vector<Vector2> solutionPoints(const Mark &m);
  void clearFieldCaches();
  std::map<std::string, double> fieldScale_;                 // magnitude scale, locked per mark + source
  std::map<std::string, std::vector<double>> fieldLevels_;   // heat range / contour levels, locked likewise
  struct StreamCache { std::string sig; std::vector<std::vector<viz::V2>> lines; std::vector<std::vector<float>> mags; };
  std::map<std::string, StreamCache> streamCache_;
  std::map<std::string, Texture2D> heatTex_;

  // ---- history and trails (trails.cpp). Every numeric change is recorded as a segment (when, how long,
  // from, to, ease), so any mark's position at any past time can be evaluated exactly: trails are
  // recomputed from the motion, not accumulated per frame, so they are the same at any frame rate, in
  // snapshots, after a skip or after appended lines.
  struct HistSeg {
    double t0 = 0;
    float dur = 0;
    double from = 0, to = 0;
    rm::RateFunc ease = nullptr;
    Value final, before;      // the value it ends at; the value it had before (for times earlier than this)
    bool set = false;         // an instant change
  };
  std::map<std::string, std::vector<HistSeg>> hist_; // by "id.prop"
  std::map<std::string, double> bornAt_;
  double histT_ = NAN;        // when finite, num() reads properties as they were at this time
  // Where a trail's thing was at a past moment, kept: the past does not change, so a point is worked out once and
  // not at every frame (a thing placed by a method of a hundred steps, 1,500 points a trail: the stage played at
  // a third of its speed). Kept by the sample's time, for as long as nothing a past value is read from changes
  // outside the history (pastChanged): then every trail is worked out afresh, as it always was.
  struct TrailPoint { double x = 0, y = 0, z = 0; bool there = false; };
  struct TrailKept { unsigned long as = 0; std::unordered_map<unsigned long long, TrailPoint> at; };
  std::map<std::string, TrailKept> trailKept_;
  unsigned long pastAs_ = 1;  // counted on by pastChanged
  void pastChanged() { pastAs_++; }
  long trailWorked_ = 0, trailWrong_ = 0;
  bool trailCheck_ = false;
  float frameDt_ = 0;
  void recordActive(const Active &a, const Value &before);
  void recordSet(const std::string &id, const std::string &prop, const Value &before, const Value &after);
  bool histValue(const std::string &id, const std::string &prop, double t, double &out);
  std::vector<double> histBreaks(double t0, double t1);
  bool trailSpec(const Mark &m, double &window, bool &all);
  void drawTrail(Mark &m);
  std::vector<std::vector<rm::StripPt>> trailRuns(Mark &m);
  std::vector<Vector2> trailLine(Mark &m); // thinned, for the placer and the checker
};

} // namespace mk
