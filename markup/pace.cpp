// A formula read aloud is written by the voice.
//
// At a board the lecturer says a term as the chalk writes it, so nobody searches a finished formula for what the
// voice means. Here a formula used to stand whole before the sentence that read it. Now, when a formula arrives (a
// new one, or new terms of one that stands) and the sentence that follows reads it by its numbers and symbols,
// what arrived waits, and each term comes in on the word that says it, lit for a moment. A formula no sentence
// reads writes itself in as ever.
//
//   wantPace   the line that brings a formula asks: will a sentence read it?
//   planPace   answered once it is typeset: the numbers and symbols said are matched, in order, to the ones that
//              arrived; with two or more, each waits for its word and brings the signs and brackets around it
//   tickPace   the voice reaches a word and its glyphs arrive; when the sentence ends with some still waiting, the
//              next sentence reads on, or they are written in
//
// The same holds for every thing, not only formulas: boxes, arrows, curves, cells. Brought ahead of a sentence (a
// scene's opening picture too), the things that sentence points at (two or more of them) wait, and each arrives on
// its word (wantWord, decideWords). One new thing lands before its sentence, as it always did: held for a pointer
// on the last word it would arrive after the talk about it.
//
// It only decides when ink arrives, never where the eye is sent: a wrong guess shows a thing a little early or late.
#include "engine.hpp"
#include <algorithm>
#include <climits>
#include <cmath>
#include <regex>

namespace mk {
using namespace rm;

static const size_t kReach = 8;        // how far ahead in the formula a said thing may be (the voice skips a little)
static const size_t kApart = 4;        // words between two things read: further apart it is talk, not reading
static const float kUndecided = 4.f;   // seconds a formula waits for its typesetting or its sentence before it just appears
static const float kNextBeat = 1.2f;   // seconds the unread rest waits for the next sentence's beat to come in
static const int kLead = 6;            // words the voice may speak over an empty stage before the first thing it names arrives
static const float kBeatLost = 20.f;   // seconds before a thing waiting for an announced sentence gives up on it

std::set<size_t> texNewGlyphs(const TexLayout &from, const TexLayout &to) {
  std::map<std::string, size_t> have, seen;
  for (auto &g : from.glyphs) have[g.key]++;
  std::set<size_t> out;
  for (size_t i = 0; i < to.glyphs.size(); i++)
    if (seen[to.glyphs[i].key]++ >= have[to.glyphs[i].key]) out.insert(i);
  return out;
}

// the symbol word i of a sentence says ("x", "x1"), or "": "a" and "I" are words unless arithmetic stands next to
// them ("a times x"), a symbol follows ("a x₁ plus b x₂"), or it is a capital A inside a sentence ("stretching x by A")
std::string Engine::saidSymbol(const std::vector<std::string> &words, const std::vector<std::string> &toks,
                               const std::vector<size_t> &owner, size_t i) {
  std::string sym = spokenSymbol(words[i]);
  if (sym != "a" && sym != "i") return sym;
  static const std::set<std::string> arith = {"times", "plus", "minus", "over", "squared", "cubed", "equals"};
  for (size_t t = 0; t < toks.size(); t++)
    if (owner[t] == i && ((t > 0 && arith.count(toks[t - 1])) || (t + 1 < toks.size() && arith.count(toks[t + 1])))) return sym;
  if (sym == "a" && i + 1 < words.size()) // "a x₁ plus b x₂": before a symbol it is one too
    if (std::string next = spokenSymbol(words[i + 1]); !next.empty() && next != "a" && next != "i") return sym;
  size_t first = words[i].find_first_not_of("([\"'");
  const std::string before = i > 0 ? words[i - 1] : std::string(".");
  bool capitalInside = sym == "a" && first != std::string::npos && words[i][first] == 'A' && !before.empty() &&
                       std::string(".?!:").find(before.back()) == std::string::npos;
  return capitalInside ? sym : "";
}

// A number or a symbol said next to another, or next to "times", "plus", …, is algebra being read. Said alone
// ("above zero", "a row of L") it names a thing, and which of several places it stands in is anyone's guess.
std::vector<char> Engine::readsAlgebra(const std::vector<std::string> &words, const std::vector<std::string> &toks,
                                       const std::vector<size_t> &owner, const std::vector<SpokenNum> &nums) {
  static const std::set<std::string> arith = {"times", "plus", "minus", "over", "squared", "cubed", "equals"};
  std::vector<char> math(toks.size(), 0), inNumber(toks.size(), 0), out(words.size(), 0);
  for (auto &n : nums)
    for (size_t t = n.first; t <= n.last && t < toks.size(); t++) math[t] = inNumber[t] = 1;
  for (size_t t = 0; t < toks.size(); t++)
    if (arith.count(toks[t]) || (!inNumber[t] && !saidSymbol(words, toks, owner, owner[t]).empty())) math[t] = 1;
  auto beside = [&](size_t first, size_t last) { return (first > 0 && math[first - 1]) || (last + 1 < toks.size() && math[last + 1]); };
  for (auto &n : nums)
    if (n.last < toks.size() && beside(n.first, n.last))
      for (size_t t = n.first; t <= n.last; t++) out[owner[t]] = 1;
  for (size_t t = 0; t < toks.size(); t++)
    if (math[t] && !inNumber[t] && !arith.count(toks[t]) && beside(t, t)) out[owner[t]] = 1;
  return out;
}

// a formula's source without its commands and braces: what it writes, roughly, entry by entry
static std::string texWritten(std::string t) {
  static const std::regex named(R"(\\(begin|end|textcolor|color)\s*\{[^}]*\})"), command(R"(\\[A-Za-z]+)"), gap(R"([\s&\\]+)"), brace(R"([{}])");
  t = std::regex_replace(t, named, " ");
  t = std::regex_replace(t, command, " ");
  t = std::regex_replace(t, brace, "");
  return std::regex_replace(t, gap, " ");
}

int Engine::placesInFormula(const std::string &holder, double v) {
  Mark *m = mark(holder);
  const Value *tx = m ? findProp(m->props, "tex") : nullptr;
  if (!tx || tx->type != Value::STR) return 0;
  static const std::regex number(R"(\d+(\.\d+)?)");
  std::string t = texWritten(texSource(tx->str));
  int n = 0;
  for (std::sregex_iterator r(t.begin(), t.end(), number), e; r != e; ++r)
    if (std::fabs(std::stod(r->str()) - std::fabs(v)) < 1e-9) n++;
  return n;
}

bool Engine::formulaDefines(const std::string &holder, const std::string &sym) {
  Mark *m = mark(holder);
  const Value *tx = m ? findProp(m->props, "tex") : nullptr;
  if (!tx || tx->type != Value::STR || sym.size() != 1) return false;
  std::string t = texWritten(texSource(tx->str)), want = std::string(1, (char)std::toupper((unsigned char)sym[0])) + "=";
  t.erase(std::remove(t.begin(), t.end(), ' '), t.end());
  for (size_t p = t.find(want); p != std::string::npos; p = t.find(want, p + 1))
    if (p == 0 || !std::isalpha((unsigned char)t[p - 1])) return true;
  return false;
}

// the numbers and symbols a sentence says from a word on, in order, named as a formula's tokens are ("#12", "~x1"),
// each with the sign said since the one before it ('+' for "plus", '-' for "minus", 0 for none)
std::vector<Engine::SaidMath> Engine::spokenMath(const Line &say, size_t fromWord) {
  std::vector<std::string> words = spokenWords(say), toks; // {expr} as it will be said
  std::vector<size_t> owner;
  sayTokens(words, toks, owner);
  auto nums = readNumbers(toks);
  std::vector<char> sign(words.size(), 0); // '=': the sum is over ("… is five"), so is a clause
  for (size_t t = 0; t < toks.size(); t++)
    if (toks[t] == "plus" || toks[t] == "minus") sign[owner[t]] = toks[t] == "plus" ? '+' : '-';
    else if (toks[t] == "is" || toks[t] == "equals" || toks[t] == "gives") sign[owner[t]] = '=';
  // Beside "times" or "plus" a number is a number: also "one", elsewhere too common a word to count, and one before
  // a verb in s ("two, makes four"), which pointing leaves alone as a likely plural. Here a miss only costs timing.
  static const std::set<std::string> arith = {"times", "plus", "minus", "over", "equals"};
  auto inArith = [&](size_t first, size_t last) { return (first > 0 && arith.count(toks[first - 1])) || (last + 1 < toks.size() && arith.count(toks[last + 1])); };
  std::vector<char> inNumber(toks.size(), 0);
  for (auto &n : nums)
    for (size_t t = n.first; t <= n.last && t < toks.size(); t++) inNumber[t] = 1;
  std::vector<SaidMath> out;
  char since = 0;
  for (size_t i = fromWord; i < words.size(); i++) {
    if (sign[i]) since = sign[i] == '=' ? 0 : sign[i];
    if (i > 0 && !words[i - 1].empty() && std::string(".:;?!").find(words[i - 1].back()) != std::string::npos) since = sign[i] == '=' ? 0 : sign[i];
    for (auto &n : nums)
      if (owner[n.first] == i && !n.percent && (pointable(n, toks) || inArith(n.first, n.last))) { out.push_back({i, "#" + fmtNum(std::fabs(n.v)), since}); since = 0; }
    for (size_t t = 0; t < toks.size(); t++)
      if (owner[t] == i && toks[t] == "one" && !inNumber[t] && inArith(t, t)) { out.push_back({i, "#1", since}); since = 0; }
    if (std::string sym = saidSymbol(words, toks, owner, i); !sym.empty()) { out.push_back({i, "~" + sym, since}); since = 0; }
  }
  return out;
}

// What a sentence reads of a formula L: the numbers and symbols it says matched, in order, to the ones written in
// `toks`, each within reach of the last. Reading is dense: a symbol said more than a few words from the next is
// talk that happens to name it ("the multiplier two … row one"), not the formula read aloud. And it follows the
// signs: "four plus one" is not the 4 and the 1 of one column, with no plus between them. (token, word) pairs.
static std::vector<std::pair<size_t, size_t>> readHits(const TexLayout &L, const std::vector<TexToken> &toks, const std::vector<Engine::SaidMath> &said) {
  auto dense = [](const std::vector<std::pair<size_t, size_t>> &at) {
    std::vector<std::pair<size_t, size_t>> out;
    for (size_t h = 0; h < at.size(); h++)
      if ((h > 0 && at[h].second - at[h - 1].second <= kApart) || (h + 1 < at.size() && at[h + 1].second - at[h].second <= kApart)) out.push_back(at[h]);
    return out;
  };
  auto signBetween = [&](const TexToken &a, const TexToken &b, char sign) {
    unsigned long want = sign == '+' ? '+' : 0x2212; // the minus sign
    for (int g = a.glyphs.back() + 1; g < b.glyphs[0]; g++)
      if (std::strtoul(L.glyphs[g].key.c_str(), nullptr, 16) == want) return true;
    return false;
  };
  std::vector<std::pair<size_t, size_t>> spoken, hits; // spoken: (index in said, word)
  for (size_t i = 0; i < said.size(); i++) spoken.push_back({i, said[i].word});
  size_t p = 0;
  for (auto &[i, w] : dense(spoken))
    for (size_t j = p; j < toks.size() && j < p + kReach; j++) {
      if (toks[j].key != said[i].key) continue;
      if (said[i].sign && !hits.empty() && !signBetween(toks[hits.back().first], toks[j], said[i].sign)) continue;
      hits.push_back({j, w});
      p = j + 1;
      break;
    }
  return dense(hits);
}

// the sentence a formula arriving now would be read by: the one speaking, else the next one (not past a new scene)
static size_t nextSay(const Script &script, size_t from, bool &cleared) {
  cleared = false;
  for (size_t i = from; i < script.steps.size(); i++) {
    const Step &s = script.steps[i];
    if (!s.hook.empty()) continue;
    if (s.main.verb == Verb::SCENE) { cleared = true; return SIZE_MAX; }
    if (s.main.verb == Verb::SAY) return i;
  }
  return SIZE_MAX;
}

void Engine::wantPace(Mark &m, const std::string &from, bool isNew) {
  m.pace = Mark::Pace{};
  if (opt_.instant || opt_.shadow) return;
  Mark::Pace &pc = m.pace;
  if (say_.active) { // brought by a cue: the rest of this sentence may read it
    pc.step = sayStep_;
    pc.fromWord = say_.nextWord;
  } else {
    bool cleared;
    pc.step = nextSay(script_, cursor_, cleared);
    if (cleared || (pc.step == SIZE_MAX && sayAhead_ == 0)) return; // no sentence is coming for it
  }
  pc.wanted = true;
  pc.isNew = isNew;
  pc.from = from;
  pc.since = clock_;
}

// a glyph that closes the term before it: a closing bracket, or something raised beside `base` (a power, a transpose)
static bool closesTerm(const TexLayout &L, int g, int base) {
  unsigned long c = std::strtoul(L.glyphs[g].key.c_str(), nullptr, 16);
  if (c == ')' || c == ']' || c == '}' || c == 0x27E9 || (c >= 0x239E && c <= 0x23A0) || (c >= 0x23A4 && c <= 0x23A6)) return true;
  float up = L.glyphs[base].at.y - L.glyphs[g].at.y, right = L.glyphs[g].at.x - L.glyphs[base].at.x;
  return up > 150 && up < 500 && right > 0 && right < 1200;
}

// The sentence at `step` reads on in formula m: what it says is matched, in order, to the numbers and symbols
// still waiting. Each one found arrives on its word, with what stands before it (a sign, an opening bracket) and
// what closes it; the rest waits for the end of the sentence. Returns how many it names (under two: nothing changes).
int Engine::readOn(Mark &m, size_t step, size_t fromWord) {
  Mark::Pace &pc = m.pace;
  const TexLayout &L = *pc.layout;
  auto waiting = [&](int g) { return pc.word[g] >= 0 && pc.at[g] < 0; };
  std::vector<TexToken> toks;
  for (auto &t : texTokens(L))
    if (waiting(t.glyphs[0])) toks.push_back(t); // its letter or first digit: an index may be a glyph the old formula lent
  auto hits = readHits(L, toks, spokenMath(script_.steps[step].main, fromWord));
  if (hits.size() < 2) return (int)hits.size();

  std::vector<int> wait;
  for (int g = 0; g < (int)pc.word.size(); g++) if (waiting(g)) wait.push_back(g);
  size_t gi = 0;
  auto bring = [&](int word) { pc.word[wait[gi]] = word; pc.stepOf[wait[gi]] = step; gi++; };
  for (auto &[tok, w] : hits) {
    const TexToken &t = toks[tok];
    int last = *std::max_element(t.glyphs.begin(), t.glyphs.end());
    while (gi < wait.size() && wait[gi] <= last) bring((int)w);
    for (int g : t.glyphs) pc.named[g] = 1;
    while (gi < wait.size() && closesTerm(L, wait[gi], t.glyphs[0])) bring((int)w);
  }
  while (gi < wait.size()) bring(Mark::Pace::kAtEnd);
  pc.step = step;
  pc.endedAt = -1;
  return (int)hits.size();
}

// Live, a formula is typeset within a frame or two and the stage can wait that long. A recording or a report runs
// its frames as fast as they render: seconds of the lesson would pass before the answer came, so there it is waited for.
TexPtr Engine::texReady(const std::string &src) {
  TexPtr L = tex::request(src);
  return L || !opt_.offline ? L : tex::typeset(src);
}

// A cue late in a sentence that brings a formula the sentence has been reading since earlier words ("a x₁ plus b
// |top|x₂", its line cued on the last word) fires where the reading starts: the voice then writes the terms, where
// it would have found them done. Only for a line that does nothing but change that formula, cued by a name of its own.
void Engine::cueWhereRead() {
  size_t next = sayStep_ + 1;
  while (next < script_.steps.size() && script_.steps[next].main.verb != Verb::SAY) next++;
  for (size_t i = sayStep_ + 1; i < next; i++) {
    const Step &st = script_.steps[i];
    const Line &ln = st.main;
    if (st.hook.empty() || hookFired_[i] || !st.withs.empty()) continue;
    const Value *to = ln.verb == Verb::MORPH && ln.prop == "tex" ? &ln.to : ln.verb == Verb::MARK ? findProp(ln.props, "tex") : nullptr;
    if (!to || to->type != Value::STR) continue;
    bool own = true; // its cue cues nothing else, and no other line of this sentence changes the formula before it
    auto changesIt = [&](const Line &o) { return o.id == ln.id && (o.verb == Verb::MARK || (o.verb == Verb::MORPH && o.prop == "tex")); };
    for (size_t j = sayStep_ + 1; j < next; j++) {
      if (j == i) continue;
      const Step &o = script_.steps[j];
      if (o.hook == st.hook || changesIt(o.main) || std::any_of(o.withs.begin(), o.withs.end(), changesIt)) own = false;
    }
    size_t cue = SIZE_MAX;
    for (size_t w = 0; w < say_.words.size() && cue == SIZE_MAX; w++)
      if (std::count(say_.words[w].hooks.begin(), say_.words[w].hooks.end(), st.hook)) cue = w;
    if (!own || cue == SIZE_MAX) continue;

    Mark *m = mark(ln.id);
    const Value *cur = m ? findProp(m->props, "tex") : nullptr;
    if (ln.verb == Verb::MORPH && !cur) continue;
    TexPtr L = texReady(texSource(to->str)), was = cur && cur->type == Value::STR ? texReady(texSource(cur->str)) : nullptr;
    if (!L || !L->ok || (cur && (!was || !was->ok))) continue;
    std::set<size_t> arriving;
    if (was) arriving = texNewGlyphs(*was, *L);
    std::vector<TexToken> toks;
    for (auto &t : texTokens(*L))
      if (!was || arriving.count((size_t)t.glyphs[0])) toks.push_back(t);
    auto hits = readHits(*L, toks, spokenMath(script_.steps[sayStep_].main, 0));
    if (hits.size() < 2 || hits[0].second >= cue) continue;
    auto &from = say_.words[cue].hooks;
    from.erase(std::remove(from.begin(), from.end(), st.hook), from.end());
    say_.words[hits[0].second].hooks.push_back(st.hook);
  }
}

bool Engine::planPace(Mark &m) {
  Mark::Pace &pc = m.pace;
  auto drop = [&] { // nobody reads it aloud: it writes itself in, as a formula always did
    if (pc.isNew) m.appear = 0;
    pc = Mark::Pace{};
    return true;
  };
  bool late = clock_ - pc.since > kUndecided;
  if (pc.step == SIZE_MAX) { // its sentence's beat was on the way: is it here?
    bool cleared;
    pc.step = nextSay(script_, cursor_, cleared);
    float waited = clock_ - pc.since;
    if (cleared || (pc.step == SIZE_MAX && (sayAhead_ == 0 || waited > kBeatLost))) return drop();
    if (pc.step == SIZE_MAX) return false;
  }
  const Value *v = findProp(m.props, "tex");
  if (!v || v->type != Value::STR) return drop();
  TexPtr L = texReady(texSource(v->str)), was = pc.isNew ? nullptr : texReady(texSource(pc.from));
  if (!L || (!pc.isNew && !was)) return late ? drop() : false; // still being typeset
  if (!L->ok || (was && !was->ok)) return drop();

  pc.layout = L;
  size_t n = L->glyphs.size();
  pc.stepOf.assign(n, pc.step);
  pc.word.assign(n, -1);
  pc.at.assign(n, -1);
  pc.named.assign(n, 0);
  if (pc.isNew) pc.word.assign(n, Mark::Pace::kAtEnd);
  else for (size_t g : texNewGlyphs(*was, *L)) pc.word[g] = Mark::Pace::kAtEnd;
  for (auto &t : texTokens(*L)) // an index comes with its letter, even one the old formula could have lent (the 2 of a y₂ that goes)
    if (pc.word[t.glyphs[0]] >= 0) for (int g : t.glyphs) pc.word[g] = Mark::Pace::kAtEnd;
  if (readOn(m, pc.step, pc.fromWord) < 2) return drop();
  if (pc.isNew) { // alone on the stage and read late in its sentence, it would leave the stage empty: it writes itself in
    int first = Mark::Pace::kAtEnd;
    for (int w : pc.word) if (w >= 0) first = std::min(first, w);
    decideWords();
    if (first - (int)pc.fromWord > kLead && nothingToSee()) return drop();
  }

  pc.planned = true;
  if (pc.isNew) { m.appear = 1; m.enterIn = 0; } // its place is kept; the ink comes with the voice
  if (pc.rest) restDue_ = false;                  // nothing to let land yet: it rests after it is written
  logTime("texread " + m.id);
  return true;
}

bool Engine::pacePending() {
  bool any = false;
  for (auto &[id, m] : marks_)
    if (m.pace.wanted && !m.pace.planned && !planPace(m)) any = true;
  return any;
}

void Engine::arriveAll(Mark &m) {
  Mark::Pace &pc = m.pace;
  if (!pc.planned) { pc = Mark::Pace{}; return; }
  for (size_t g = 0; g < pc.word.size(); g++)
    if (pc.word[g] >= 0 && pc.at[g] < 0) pc.at[g] = clock_;
}

void Engine::revealRef(const std::string &ref) {
  if (Obj *o = find(baseId(ref)); o && o->wait != Obj::Wait::No) arriveNow(*o);
  revealPart(ref);
}

void Engine::revealPart(const std::string &ref) {
  Mark *m = mark(baseId(ref));
  if (!m || !m->pace.wanted) return;
  Mark::Pace &pc = m->pace;
  size_t b = ref.find('[');
  if (!pc.planned || b == std::string::npos) { arriveAll(*m); return; }
  for (int g : texPartGlyphs(*pc.layout, ref.substr(b + 1, ref.find(']') - b - 1)))
    if (pc.word[g] >= 0 && pc.at[g] < 0) pc.at[g] = clock_;
}

// ================================================================ any thing arrives on the word that names it
// the word of a sentence that first points at a thing: [id] on it (the script's, or a pointer ahead for its name or
// number), or its value said ({id}); -1 when the sentence does not point at it
static int pointsAt(const Line &say, const std::string &id) {
  for (size_t i = 0; i < say.words.size(); i++) {
    const auto &w = say.words[i];
    for (auto &h : w.hooks)
      if (h == "@pt:" + id || h.rfind("@pt:" + id + "[", 0) == 0) return (int)i;
    if (!w.ref) continue;
    for (size_t p = w.text.find(id); p != std::string::npos; p = w.text.find(id, p + 1)) {
      auto word = [](char c) { return std::isalnum((unsigned char)c) || c == '_'; };
      bool left = p == 0 || !word(w.text[p - 1]), right = p + id.size() >= w.text.size() || !word(w.text[p + id.size()]);
      if (left && right) return (int)i;
    }
  }
  return -1;
}

// the stage as the next words find it: nothing on it but things waiting for theirs (a slider is not a picture).
// Waiting things then leave it empty until the first is named: a few words of that is a picture being built, more
// is a voice talking about nothing ("every layer does exactly this ... for A times x")
bool Engine::nothingToSee() {
  for (auto &[id, m] : marks_)
    if (!waitsForWord(m) && !unwritten(m) && effectiveKind(m) != "param") return false;
  return true;
}

// a new thing ahead of a sentence, a scene's opening picture too: that sentence may bring it in on a word (not a line
// fired by a cue: it has its word)
void Engine::wantWord(Obj &o) {
  if (opt_.instant || opt_.shadow || say_.active) return;
  o.wait = Obj::Wait::Undecided;
  o.waitSince = clock_;
}

void Engine::arriveNow(Obj &o) {
  o.wait = Obj::Wait::No;
  o.waitStep = SIZE_MAX;
  o.cameAt = clock_;
  if (anySay_) settleDue_ = true; // it lands before the next sentence begins
}

// itself, or what it hangs on: a link between waiting things, a label at one, a rider on one
bool Engine::waitsForWord(const Obj &o, int depth) {
  if (o.wait != Obj::Wait::No) return true;
  if (depth > 3) return false;
  auto on = [&](const std::string &ref) {
    Obj *t = ref.empty() ? nullptr : find(baseId(ref));
    return t && t != &o && waitsForWord(*t, depth + 1);
  };
  if (auto l = links_.find(o.id); l != links_.end()) return on(l->second.a) || on(l->second.b);
  for (auto &from : builtFrom(o)) if (on(from)) return true; // a segment waits with the point it ends on
  for (const char *k : {"at", "on", "in", "over", "of"})
    if (const Value *v = findProp(o.props, k)) {
      if (v->type != Value::LIST) { if (on(v->str)) return true; continue; }
      for (auto &r : v->list) if (on(r)) return true;
    }
  return false;
}

bool Engine::heldForWord(const std::string &id) {
  Obj *o = find(id);
  return o && waitsForWord(*o);
}

// The next sentence is known: of the things brought before it, those it points at wait for their word, when there
// are two or more (the sentence walks through them). The rest land now, one after another, as it starts.
void Engine::decideWords() {
  std::vector<Obj *> fresh;
  for (auto &id : order_)
    if (Obj *o = find(id); o && o->wait == Obj::Wait::Undecided) fresh.push_back(o);
  if (fresh.empty()) return;
  bool cleared;
  size_t step = nextSay(script_, cursor_, cleared);
  if (step == SIZE_MAX) { // no sentence yet: its beat is on the way, or none is coming
    for (Obj *o : fresh)
      if (cleared || sayAhead_ == 0 || clock_ - o->waitSince > kBeatLost) arriveNow(*o);
    return;
  }
  const Line &say = script_.steps[step].main;
  std::vector<Obj *> named;
  int first = INT_MAX;
  for (Obj *o : fresh)
    if (int w = pointsAt(say, o->id); w >= 0) { named.push_back(o); first = std::min(first, w); }
  if (named.size() < 2) named.clear();
  for (Obj *o : fresh) {
    if (!std::count(named.begin(), named.end(), o)) { arriveNow(*o); continue; }
    o->wait = Obj::Wait::Word;
    o->waitStep = step;
  }
  if (!named.empty() && first > kLead && nothingToSee()) { // the stage would stand empty too long: nothing waits
    for (Obj *o : named) arriveNow(*o);
    return;
  }
  for (Obj *o : named) {
    o->enterIn = 0; // on its word, not in a row with the others
    logTime("onword " + o->id);
  }
}

// a thing whose sentence is over without its word (the pointer never fired) arrives; the pointer itself brings it
// in through revealRef
void Engine::tickWords() {
  decideWords();
  for (auto &id : order_)
    if (Obj *o = find(id); o && o->wait == Obj::Wait::Word && cursor_ > o->waitStep && !(say_.active && sayStep_ == o->waitStep)) arriveNow(*o);
}

// a new formula the voice is to write, of which nothing is there yet: its place is kept, but it is not on the stage
bool Engine::unwritten(const Mark &m) {
  const Mark::Pace &pc = m.pace;
  if (!pc.wanted || !pc.isNew) return false;
  return !pc.planned || std::none_of(pc.at.begin(), pc.at.end(), [&](float at) { return at >= 0 && at <= clock_; });
}

float Engine::texShown(const std::string &ref) {
  Mark *m = mark(baseId(ref));
  if (!m) return 0;
  const Mark::Pace &pc = m->pace;
  if (!pc.wanted) return 1;
  if (!pc.planned) return pc.isNew ? 0 : 1;
  std::vector<int> gs;
  if (size_t b = ref.find('['); b != std::string::npos) gs = texPartGlyphs(*pc.layout, ref.substr(b + 1, ref.find(']') - b - 1));
  else for (int g = 0; g < (int)pc.word.size(); g++) gs.push_back(g);
  if (gs.empty()) return 0;
  int shown = 0;
  for (int g : gs) if (pc.word[g] < 0 || (pc.at[g] >= 0 && pc.at[g] <= clock_)) shown++;
  return (float)shown / gs.size();
}

void Engine::tickPace() {
  for (auto &[id, m] : marks_) {
    Mark::Pace &pc = m.pace;
    if (!pc.wanted || (!pc.planned && !planPace(m)) || !pc.planned) continue;
    const Value *v = findProp(m.props, "tex");
    if (!v || tex::request(texSource(v->str)) != pc.layout) { pc = Mark::Pace{}; continue; } // it changed under the plan: it shows as it is

    bool begun = cursor_ > pc.step, speaking = say_.active && sayStep_ == pc.step;
    std::vector<size_t> left; // still waiting once its sentence is over
    float last = pc.since;
    bool waiting = false;
    for (size_t g = 0; g < pc.word.size(); g++) {
      if (pc.word[g] < 0) continue;
      if (pc.at[g] >= 0) { last = std::max(last, pc.at[g]); continue; }
      if (speaking && pc.stepOf[g] == pc.step && pc.word[g] != Mark::Pace::kAtEnd && (size_t)pc.word[g] < say_.nextWord) pc.at[g] = last = clock_;
      else if (begun && !speaking) left.push_back(g);
      else waiting = true;
    }
    if (!left.empty()) {
      if (pc.endedAt < 0) pc.endedAt = clock_;
      // the next sentence may read on (not if the formula changes before it, or the stage is cleared)
      size_t nx = SIZE_MAX;
      bool blocked = false;
      for (size_t i = pc.step + 1; i < script_.steps.size() && nx == SIZE_MAX && !blocked; i++) {
        const Line &ln = script_.steps[i].main;
        blocked = ln.verb == Verb::SCENE || (ln.id == m.id && (ln.verb == Verb::MARK || (ln.verb == Verb::MORPH && ln.prop == "tex")));
        if (!blocked && script_.steps[i].hook.empty() && ln.verb == Verb::SAY) nx = i;
      }
      if (nx != SIZE_MAX && readOn(m, nx, 0) >= 2) continue;
      if (nx == SIZE_MAX && !blocked && sayAhead_ > 0 && clock_ - pc.endedAt < kNextBeat) continue; // its beat is on the way
      for (size_t k = 0; k < left.size(); k++) pc.at[left[k]] = clock_ + std::min(0.5f, 0.012f * (float)k); // written in, left to right
      last = clock_ + 0.5f;
    } else if (!waiting && !pc.done) {
      pc.done = true;
      restDue_ = true; // it has just been written: it rests before the next sentence, as a changed formula does
    }
    if (left.empty() && !waiting && clock_ > last + 2) pc = Mark::Pace{}; // all there, the glow gone: an ordinary formula again
  }
}

} // namespace mk
