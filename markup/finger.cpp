// The pointer: the teacher's finger. One dot with a short tail that belongs to the voice.
//
// It sets off for a thing a moment before the word that points at it and is there on the word. It draws the thing
// once (a loop round it; a line, an arrow or a curve is run along instead) and then rests on it, still, while the
// voice is on that thing: until the next pointing, or a moment after the sentence it was sent in has ended. A
// thing that moves carries it along, and one thing that changes on a word takes it, as a hand goes where the
// chalk is. A whole thing that has only just arrived is not pointed at: arriving on its word was the pointing.
// (Until 2026-12-06 it kept moving on the thing for as long as it stayed, and went to new arrivals too: the
// user's friends found it distracting, and measured it was moving 99.6% of the time it was on the stage.)
//
// Before, every pointing was a box that came up round the thing and was gone in a second. That draws the eye and
// then lets it go while the voice is still on the thing (the user, 2026-11-28: "it leaves the eyes open";
// reports/Pointing audit 2026-11-28.md). The script writes nothing for this: what `[id]`, `{expr}`, `indicate`, a
// `send` landing and pointing ahead used to ring, the pointer now goes to.
//
// It goes only where the voice plainly is. The first build let any guess take it and kept it for a whole spoken
// block: on the user's first lesson it circled the middle of a grid while the voice named two of its cells, and sat
// on a formula for eighteen seconds because its letter had been said in passing ("completely off"). So: a guess
// takes it only into a thing that is new with the sentence or is being read aloud (inPassing); a grid is pointed
// at by its cells or gone round whole, never looped in the middle (fingerPath, cellsChanged); and it lets go when
// its sentence is over. Being there more often is the script's to do, by pointing.
//
// It is not part of the picture: no ink for the checker, nothing in the readback, and an instant engine has none.
#include "engine.hpp"
#include <algorithm>
#include <cmath>
#include <functional>

namespace mk {
using namespace rm;
namespace {
const float kLead = 0.32f;   // it leaves this long before its word
const float kLand = 0.22f;   // a thing that waits for a pointed word starts in this long before it
const float kFresh = 1.2f;   // a whole thing in for less than this has just arrived: it is not pointed at
const float kTail = 0.34f;   // how many seconds of its own way it trails
const float kAfter = 1.0f;   // it stays this long after the sentence it was sent in has ended
const float kAlone = 2.5f;   // sent to a thing with no voice speaking, it stays this long
const float kGone = 0.3f;    // its thing has left the stage for this long: so does it

float dist(Vector2 a, Vector2 b) { return std::hypot(b.x - a.x, b.y - a.y); }
Vector2 mix(Vector2 a, Vector2 b, float k) { return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k}; }
Rectangle unite(Rectangle a, Rectangle b) {
  float x = std::min(a.x, b.x), y = std::min(a.y, b.y);
  return {x, y, std::max(a.x + a.width, b.x + b.width) - x, std::max(a.y + a.height, b.y + b.height) - y};
}
// A loop of this width and height round a point, with round corners: a circle round something small, a pill round
// a word, the outline of a card or a grid kept clear of it all the way (an ellipse cuts a big box's corners).
std::vector<Vector2> roundLoop(Vector2 c, float w, float h) {
  float r = std::min({w / 2, h / 2, 24.f}); // with 8 px of room, a corner rounder than 27 would cut the box's own
  std::vector<Vector2> out;
  const Vector2 corner[4] = {{c.x + w / 2 - r, c.y - h / 2 + r}, {c.x + w / 2 - r, c.y + h / 2 - r},
                             {c.x - w / 2 + r, c.y + h / 2 - r}, {c.x - w / 2 + r, c.y - h / 2 + r}}; // clockwise from the top right
  for (int q = 0; q < 4; q++)
    for (int i = 0; i <= 8; i++) {
      float t = -PI / 2 + ((float)q + (float)i / 8) * PI / 2;
      out.push_back({corner[q].x + r * std::cos(t), corner[q].y + r * std::sin(t)});
    }
  return out;
}
float lengthOf(const std::vector<Vector2> &p) {
  float len = 0;
  for (size_t i = 1; i < p.size(); i++) len += dist(p[i - 1], p[i]);
  return len;
}
// the point a share u (0..1) of the way along a line
Vector2 pointAlong(const std::vector<Vector2> &p, float u) {
  float want = std::clamp(u, 0.f, 1.f) * lengthOf(p);
  for (size_t i = 1; i < p.size(); i++) {
    float seg = dist(p[i - 1], p[i]);
    if (want <= seg || i + 1 == p.size()) return mix(p[i - 1], p[i], seg > 0 ? std::min(1.f, want / seg) : 0);
    want -= seg;
  }
  return p.empty() ? Vector2{0, 0} : p.back();
}
// where on its path a pointer that has gone `laps` round stands: a loop goes round and round, a line there and back
Vector2 onPath(const std::vector<Vector2> &path, bool loop, float laps) {
  if (loop) {
    std::vector<Vector2> closed = path;
    closed.push_back(path.front());
    return pointAlong(closed, laps - std::floor(laps));
  }
  float there = std::fmod(laps, 2.f);
  return pointAlong(path, there <= 1 ? there : 2 - there);
}
} // namespace

// Where a reference is pointed at. "X" said of "X = 1" is the letter; "A" said of "A = (a matrix)" is the matrix:
// what a formula says a letter is stands for the letter only when it is more than a value beside it.
std::string Engine::pointRef(const std::string &ref) {
  size_t eq = ref.find("[=");
  if (eq == std::string::npos) return ref;
  std::string letter = ref.substr(0, eq) + "[~" + ref.substr(eq + 2, ref.find(']', eq) - eq - 2) + "@0]";
  Rectangle is, name;
  return refBox(ref, is) && refBox(letter, name) && is.width < 3 * name.width && is.height < 1.8f * name.height ? letter : ref;
}

// A thing that is a stroke, as it is drawn now: a line, an arrow or a curve by its own line, a drawn shape or a
// shaded area by its outline (a loop). False for anything that is its box. The pointer keeps to it, and a hover finds the thing by it.
bool Engine::strokeOf(Mark &m, std::vector<Vector2> &path, bool &loop) {
  path.clear();
  loop = false;
  if (!m.positioned) return false;
  std::string k = effectiveKind(m), schema = schemaOf(m);
  DataScope scope(*this, dataViewOf(m));
  Vector2 a, b;
  bool slope;
  if (isSpace(schema) && (k == "vector" || k == "line" || k == "arrow" || k == "path")) path = spaceStroke(m);
  else if (isAxes(schema) && isCurveKind(k)) path = curvePoints(m);
  else if (isAxes(schema) && (k == "line" || k == "arrow") && lineEnds(m, a, b, slope)) path = {a, b};
  else if (isAxes(schema) && k == "vector" && vectorEnds(m, a, b)) path = {a, b};
  else if (isAxes(schema) && (k == "polygon" || k == "circle" || k == "rect")) {
    path = shapeOutline(m);
    loop = path.size() >= 3;
  } else if (Vector2 middle; isAxes(schema) && k == "region" && regionShape(m, path, middle)) {
    loop = path.size() >= 3; // a shaded area is gone round, as a drawn shape is
  }
  if (path.size() >= 2 && lengthOf(path) > 24) return true;
  path.clear();
  loop = false;
  return false;
}

// The way the pointer keeps to on a thing, as the thing is drawn now. A stroke (a link, a curve, a line, an arrow)
// is its own line and a drawn shape its own outline; anything else goes by its box. A box round a slanted arrow
// covered whatever stood beside it.
bool Engine::fingerPath(const std::string &ref, std::vector<Vector2> &path, bool &loop) {
  path.clear();
  loop = false;
  if (auto l = links_.find(ref); l != links_.end()) {
    path = linkGeometry(l->second).line;
    return path.size() >= 2;
  }
  if (Rectangle all; manyBox(ref, all)) { // a pile, a group: gone round as one
    path = roundLoop({all.x + all.width / 2, all.y + all.height / 2}, all.width + 16, all.height + 16);
    loop = true;
    return true;
  }
  Mark *m = mark(baseId(ref));
  if (!m || !m->positioned) return false;
  std::string k = effectiveKind(*m), schema = schemaOf(*m);
  bool whole = ref.find('[') == std::string::npos;
  if (whole && strokeOf(*m, path, loop)) return true;
  Rectangle box;
  int rows = 1;
  if (const Value *items = findProp(m->props, "items"); whole && k == "array" && items && items->type == Value::LIST && !items->list.empty()) {
    box = cellRect(*m, 0); // an array is its cells, not the name written over them
    for (int c = 1; c < (int)items->list.size(); c++) box = unite(box, cellRect(*m, c));
    rows = ((int)items->list.size() + arrayCols(*m) - 1) / std::max(1, arrayCols(*m));
  } else if (!refBox(pointRef(ref), box)) {
    return false;
  }
  // By its shape. A long line of writing (a formula, a row of cells) is run along underneath, as a finger goes
  // under it. Anything else that is its box (a cell, a card, a grid, a part of a formula) is gone round, whole:
  // a loop in the middle of a grid points at the cells that happen to stand there. Only a thing whose box is not
  // its shape (a plane or a surface in space, a field) gets a loop the size of a hand in its middle.
  if (rows == 1 && box.width > 220 && box.height < 80) {
    path = {{box.x, box.y + box.height + 6}, {box.x + box.width, box.y + box.height + 6}};
    return true;
  }
  if (box.height > 220 && box.width < 80) {
    path = {{box.x - 6, box.y}, {box.x - 6, box.y + box.height}};
    return true;
  }
  bool itsBox = !whole || isBlockKind(k) || !(isSpace(schema) || isAxes(schema));
  float w = std::max(24.f, box.width + 16), h = std::max(24.f, box.height + 16);
  if (!itsBox) { w = std::min(w, 180.f); h = std::min(h, 128.f); }
  path = roundLoop({box.x + box.width / 2, box.y + box.height / 2}, w, h);
  loop = true;
  return true;
}

// Several things under one name: a group and its parts, or all the things of one category (`mark s3 dot game …`:
// "game"). "These games", "this pile" had nothing to be pointed at by: a pile is many marks and no one of them.
bool Engine::isCategory(const std::string &name) {
  return !name.empty() && std::any_of(marks_.begin(), marks_.end(), [&](const auto &m) { return m.second.category == name; });
}
bool Engine::manyBox(const std::string &ref, Rectangle &out) {
  bool any = false;
  auto take = [&](const Mark &m) {
    if (!m.positioned || alphaOf(m) < 0.05f) return;
    out = any ? unite(out, bodyBounds(m)) : bodyBounds(m);
    any = true;
  };
  std::function<void(const std::string &, int)> parts = [&](const std::string &id, int depth) {
    auto g = groups_.find(id);
    if (g == groups_.end() || depth > 8) return;
    for (auto &member : g->second.members) {
      if (Mark *m = mark(member)) take(*m);
      else parts(member, depth + 1);
    }
  };
  if (groups_.count(ref)) parts(ref, 0);
  else if (!mark(ref) && !links_.count(ref))
    for (auto &[id, m] : marks_) if (m.category == ref) take(m);
  return any;
}

// The cells a re-mark of an array touched (their item or their colour is no longer what it was), as the smallest
// reference that names them: a cell, a column, a row, a run of cells. Spread about, or most of the array (a
// reshuffle), it is the whole array. "The one sits under position one", said as two cells turn teal, is that column.
std::string Engine::cellsChanged(const std::string &id, const std::vector<std::string> &items, const std::vector<std::string> &colors) {
  Mark *m = mark(id);
  if (!m) return id;
  auto now = [&](const char *key) {
    const Value *v = findProp(m->props, key);
    return v && v->type == Value::LIST ? v->list : std::vector<std::string>{};
  };
  auto at = [](const std::vector<std::string> &v, int c) { return c < (int)v.size() && v[c] != "-" ? v[c] : std::string(); };
  std::vector<std::string> nowItems = now("items"), nowColors = now("colors");
  int n = (int)nowItems.size(), cols = std::max(1, arrayCols(*m));
  std::vector<int> changed;
  for (int c = 0; c < n; c++)
    if (at(nowItems, c) != at(items, c) || at(nowColors, c) != at(colors, c)) changed.push_back(c);
  if (changed.empty() || (int)changed.size() * 2 > n) return id;
  bool grid = n > cols, oneCol = true, oneRow = true, run = true;
  for (size_t i = 1; i < changed.size(); i++) {
    oneCol = oneCol && changed[i] % cols == changed[0] % cols;
    oneRow = oneRow && changed[i] / cols == changed[0] / cols;
    run = run && changed[i] == changed[i - 1] + 1;
  }
  std::string row = std::to_string(changed[0] / cols), col = std::to_string(changed[0] % cols);
  if (changed.size() == 1) return grid ? id + "[" + row + "][" + col + "]" : id + "[" + std::to_string(changed[0]) + "]";
  if (grid && oneCol) return id + "[:][" + col + "]";
  if (oneRow && run) {
    std::string span = std::to_string(changed.front() % cols) + ":" + std::to_string(changed.back() % cols);
    return grid ? id + "[" + row + "][" + span + "]" : id + "[" + span + "]";
  }
  return id;
}

// A guess from a name or a number said aloud takes the pointer only when the voice is plainly on that thing: the
// thing is new with the sentence, or is being read aloud (decided as the guess is made, in the shadow), or the
// pointer was sent to that very thing earlier in this sentence. Otherwise it was said in passing.
bool Engine::inPassing(const std::string &target, size_t word) {
  if (!shadow_ || !say_.active) return false;
  auto quiet = shadow_->autoQuiet_.find(say_.uid);
  if (quiet == shadow_->autoQuiet_.end() || !quiet->second.count({word, target})) return false;
  // on that very thing: on its array as a whole, or on another of its cells, the voice is not on this one
  bool onIt = !finger_.leaving && finger_.untilSay == say_.uid && finger_.ref == target;
  return !onIt;
}

// A whole thing that has only just come in, by itself: its arrival singled it out, so the pointer need not. (A
// group or a kind: all of its things, and nothing else with them.) One of several things that came in together
// is not that, the voice still has to say which; nor is a part of a thing, a cell or a term: the thing arrived,
// not it.
bool Engine::justArrived(const std::string &ref) {
  if (ref.find('[') != std::string::npos) return false;
  std::vector<Obj *> things;
  std::function<void(const std::string &, int)> membersOf = [&](const std::string &id, int depth) {
    auto g = groups_.find(id);
    if (g == groups_.end() || depth > 8) return;
    for (auto &member : g->second.members) {
      if (Mark *m = mark(member)) things.push_back(m);
      else membersOf(member, depth + 1);
    }
  };
  if (groups_.count(ref)) membersOf(ref, 0);
  else if (Obj *o = find(ref)) things.push_back(o);
  else for (auto &[id, m] : marks_) if (m.category == ref) things.push_back(&m);
  if (things.empty()) return false;
  for (Obj *o : things) if (o->appear >= 1 && o->there >= kFresh) return false;
  auto hangsOn = [&](const Obj &a, const Obj &b) { // a label at it, a link from it, a rider on it: one thing to the eye
    if (auto l = links_.find(a.id); l != links_.end()) return baseId(l->second.a) == b.id || baseId(l->second.b) == b.id;
    for (const char *k : {"at", "on", "in", "over", "of"})
      if (const Value *v = findProp(a.props, k)) {
        if (v->type != Value::LIST) { if (baseId(v->str) == b.id) return true; continue; }
        for (auto &r : v->list) if (baseId(r) == b.id) return true;
      }
    return false;
  };
  for (auto &id : order_) {
    Obj *other = find(id);
    if (!other || other->kind == "param" || groups_.count(id) || std::count(things.begin(), things.end(), other)) continue;
    for (Obj *o : things)
      if (std::fabs(other->cameAt - o->cameAt) < 0.02f && !hangsOn(*other, *o) && !hangsOn(*o, *other)) return false;
  }
  return true;
}

// Send the pointer to a thing. `within`: the word that points is this many seconds away (it left early for it).
// `atWord`: that word, when it is not the one being said. A thing that has no place yet is gone to as soon as it
// has one.
void Engine::pointTo(const std::string &ref, float within, size_t atWord) {
  if (opt_.instant) return;
  Finger &f = finger_;
  // What has just arrived is not pointed at: arriving on its word was the pointing, and a dot going round what
  // the eye is already on is noise. The pointer lets go of what it was on, as the eye has.
  if (justArrived(ref)) {
    if (!f.ref.empty()) f.leaving = true;
    f.want.clear();
    return;
  }
  std::vector<Vector2> path;
  bool loop;
  if (!fingerPath(ref, path, loop)) {
    if (f.want != ref) { f.want = ref; f.wanted = 0; }
    return;
  }
  f.want.clear();
  f.leaving = false;
  f.lost = 0;
  emit("point " + jsonStr(ref)); // where the voice is: the page lights what it keeps of that thing (the board)
  logTime("point " + ref);
  // How long it stays: to the end of the sentence the word stands in, and a moment more. A spoken block can hold
  // three sentences; held to the block's end, it sat on a thing for fifteen seconds of talk about something else.
  f.untilSay = -1;
  f.stay = kAlone;
  if (say_.active && !say_.words.empty()) {
    size_t w = std::min(atWord == SIZE_MAX ? say_.nextWord : atWord, say_.words.size() - 1);
    auto ends = [&](size_t i) { // "four." "one?" "there.)": the last word of a sentence
      const std::string &t = say_.words[i].text;
      size_t last = t.find_last_not_of("\"')]");
      return last != std::string::npos && (t[last] == '.' || t[last] == '?' || t[last] == '!');
    };
    while (w + 1 < say_.words.size() && !ends(w)) w++;
    f.untilSay = say_.uid;
    f.untilWord = w;
  }
  if (f.ref == ref) { // already on it or on its way: said again, it is drawn again
    if (f.fly >= 1 && f.on > 0.8f) f.on = 0;
    return;
  }
  // it joins a loop where it meets it; a line it starts at its beginning (an arrow: from tail to tip)
  float u0 = 0;
  bool visible = f.show > 0.05f && !f.ref.empty();
  if (loop && visible) {
    size_t nearest = 0;
    for (size_t i = 1; i < path.size(); i++)
      if (dist(path[i], f.pos) < dist(path[nearest], f.pos)) nearest = i;
    u0 = (float)nearest / (float)path.size();
  }
  Vector2 entry = onPath(path, loop, u0);
  if (!visible) { // it comes in from just outside the thing
    Vector2 mid{0, 0};
    for (auto &p : path) { mid.x += p.x / (float)path.size(); mid.y += p.y / (float)path.size(); }
    float off = dist(mid, entry);
    Vector2 away = off > 1 ? Vector2{(entry.x - mid.x) / off, (entry.y - mid.y) / off} : Vector2{-0.8f, 0.6f};
    f.pos = {entry.x + away.x * 46, entry.y + away.y * 46};
    f.tail.clear();
  }
  f.ref = ref;
  f.from = f.pos;
  f.fly = 0;
  f.flyDur = within > 0 ? std::clamp(within, 0.14f, 0.5f) : std::clamp(dist(f.pos, entry) / 1600, 0.16f, 0.4f);
  f.laps = u0;
  f.on = 0;
}

// The pointer sets off for the next word that points a little before the word is said. Only the next one: a later
// word's turn comes when this one is done. Until the voice's word times are known there is nothing to lead.
void Engine::leadFinger() {
  if (opt_.instant || !say_.active) return;
  for (size_t w = say_.nextWord; w < say_.words.size(); w++)
    for (auto &h : say_.words[w].hooks) {
      if (h.rfind("@pt:", 0) != 0) continue;
      float in = say_.start[w] - say_.t;
      if (in <= kLand) revealRef(h.substr(4)); // what waits for this word has landed when it is said
      if (in <= kLead && !(finger_.ledSay == say_.uid && finger_.ledWord == w) && !inPassing(h.substr(4), w)) {
        finger_.ledSay = say_.uid;
        finger_.ledWord = w;
        pointTo(h.substr(4), std::max(in, 0.01f), w);
      }
      return;
    }
}

void Engine::tickFinger(float dt) {
  Finger &f = finger_;
  if (opt_.instant) return;
  if (!f.want.empty()) { // has it a place by now?
    std::string want = f.want;
    if ((f.wanted += dt) > 0.5f) f.want.clear();
    else pointTo(want);
  }
  if (f.ref.empty()) return;
  // while its sentence is being said, the voice's own clock says how long is left; after that, the frame's
  if (say_.active && say_.uid == f.untilSay && f.untilWord < say_.end.size()) f.stay = say_.end[f.untilWord] + kAfter - say_.t;
  else f.stay -= dt;
  if (f.stay <= 0) f.leaving = true;

  std::vector<Vector2> path;
  bool loop = false;
  Obj *o = find(baseId(f.ref)); // none for a category: its things are looked at one by one (manyBox)
  bool there = fingerPath(f.ref, path, loop);
  // a thing still coming in on its word is there; one that has faded out, or left, is not
  if (there && o && f.on > 1.2f && alphaOf(*o) < 0.05f) there = false;
  f.lost = there ? 0 : f.lost + dt;
  if (f.lost > kGone) f.leaving = true;

  if (there) {
    if (f.fly < 1) {
      f.fly = std::min(1.f, f.fly + dt / f.flyDur);
      Vector2 to = onPath(path, loop, f.laps);
      // an arc, like an arm's: the middle of the way lifted to the side that is up
      Vector2 side{to.y - f.from.y, f.from.x - to.x};
      if (side.y > 0) side = {-side.x, -side.y};
      float far = dist(f.from, to), lift = far > 1 ? std::min(far * 0.18f, 60.f) / far : 0;
      Vector2 mid = mix(f.from, to, 0.5f);
      mid = {mid.x + side.x * lift, mid.y + side.y * lift};
      float k = rate::smooth(f.fly);
      f.pos = mix(mix(f.from, mid, k), mix(mid, to, k), k);
    } else {
      // As a hand does it (the user's friends, 2026-12-05: "distracting"; a teacher's hand goes to a thing and is
      // still, the dot was moving 99.6% of the time it was there): once round the thing, or once along a stroke,
      // eased to a stop, and then it rests there for as long as it stays.
      float len = lengthOf(path), lap = std::clamp(len / 520, 0.42f, 1.3f) * 1.2f;
      if (f.on == 0) f.lap0 = f.laps;
      f.laps = f.lap0 + (loop ? 1.f : 0.5f) * rate::smooth(std::clamp(f.on / lap, 0.f, 1.f));
      f.on += dt;
      f.pos = onPath(path, loop, f.laps);
    }
  }
  f.show += ((f.leaving ? 0.f : 1.f) - f.show) * std::min(1.f, dt * (f.leaving ? 5.f : 12.f));
  f.tail.push_back({f.pos, clock_});
  while (!f.tail.empty() && clock_ - f.tail.front().second > kTail) f.tail.pop_front();
  if (f.leaving && f.show < 0.02f) f = Finger{};
}

void Engine::drawFinger() {
  const Finger &f = finger_;
  float a = f.show * stageFade_;
  if (f.ref.empty() || a <= 0.01f) return;
  for (size_t i = 1; i < f.tail.size(); i++) { // the tail thins and fades the older it is
    float k = 1 - (clock_ - f.tail[i].second) / kTail;
    DrawLineEx(f.tail[i - 1].first, f.tail[i].first, 1.2f + 3.2f * k, fade(col::accent, (0.05f + 0.6f * k) * a));
  }
  DrawCircleV(f.pos, 12, fade(col::accent, 0.16f * a));
  DrawCircleV(f.pos, 7, fade(col::accent, 0.34f * a));
  DrawCircleV(f.pos, 4.2f, fade(Color{255, 242, 196, 255}, a));
}

} // namespace mk
