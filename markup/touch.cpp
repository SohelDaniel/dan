// The learner's hand on the picture. Until now the stage could only be watched: to ask about a thing the learner
// had to describe it in words ("the orange arrow on the left"), and a quarter of what they type is "I didn't get
// that" about one thing. Now the pointer resting on a thing names it, in the stage's own words (the name drawn on
// it and what kind of thing it is: nothing the script does not say), and shows what the script ties to it (of=,
// at=, on=/in=/over=, a link's ends, a formula's part written in its name). A click pins it: the lesson stops at
// the end of the phrase being said, the stage says which thing (`@ev touch {…}`), and the next question is about
// that thing. A click on the empty stage lets go and the lesson goes on.
//
// It is the stage's own, like the pointer, and not ink: nothing for the checker, nothing in the readback, none on
// an instant engine or in a frame that is saved. It dims nothing (`focus` is the tutor's) and it fades in and out.
// What can be touched is found by what a thing is: a stroke by its line, a drawn shape by its outline and inside,
// anything else by its box, a cell of an array and a named part of a formula each by their own.
#include "engine.hpp"
#include <algorithm>
#include <cmath>

namespace mk {
using namespace rm;
namespace {
const float kReach = 12;     // px on the screen: how near the pointer has to be to a stroke or a dot
const float kSmall = 36;     // a box no longer than this is as easy to hit as that reach round it
const float kDwell = 0.25f;  // seconds the pointer rests on a thing before it is named (a pass over it names nothing)
const float kIn = 0.12f, kOut = 0.2f; // the tag fades in and out
const float kSlip = 5;       // px the pointer may slip during a click
const float kClick = 0.6f;   // seconds a click may last (longer is a hold, which asks nothing)
const float kPhrase = 2.5f;  // the lesson stops at the phrase's end if that is within this, else at the word's
const float kGone = 0.6f;    // a pinned thing with no place for this long is let go
const float kTwice = 0.45f;  // two clicks this close together are a double click

float toSegment(Vector2 p, Vector2 a, Vector2 b, Vector2 *at = nullptr) {
  Vector2 d = b - a;
  float len2 = d.x * d.x + d.y * d.y;
  float k = len2 > 0 ? std::clamp(((p.x - a.x) * d.x + (p.y - a.y) * d.y) / len2, 0.f, 1.f) : 0;
  Vector2 q = a + d * k;
  if (at) *at = q;
  return std::hypot(p.x - q.x, p.y - q.y);
}
// how far a point is from a line through these points, and where on the line that is
float toPath(Vector2 p, const std::vector<Vector2> &path, bool loop, Vector2 *at = nullptr) {
  float best = 1e9f;
  size_t n = path.size();
  for (size_t i = 0; i + 1 < n || (loop && i < n); i++) {
    Vector2 q;
    float d = toSegment(p, path[i], path[(i + 1) % n], &q);
    if (d < best) { best = d; if (at) *at = q; }
  }
  return best;
}
float toBox(Vector2 p, Rectangle b) {
  return std::hypot(std::max({b.x - p.x, 0.f, p.x - (b.x + b.width)}), std::max({b.y - p.y, 0.f, p.y - (b.y + b.height)}));
}
bool insideLoop(Vector2 p, const std::vector<Vector2> &path) {
  bool in = false;
  for (size_t i = 0, j = path.size() - 1; i < path.size(); j = i++)
    if ((path[i].y > p.y) != (path[j].y > p.y) && p.x < (path[j].x - path[i].x) * (p.y - path[i].y) / (path[j].y - path[i].y) + path[i].x) in = !in;
  return in;
}
Rectangle boundsOf(const std::vector<Vector2> &path) {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  for (auto &q : path) { x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y); }
  return {x0, y0, x1 - x0, y1 - y0};
}
// a box as large as this is found only where nothing smaller is: 0 for a dot, 1 for a quarter of the stage
float sizeCost(Rectangle b) { return std::min(1.f, std::sqrt(std::max(0.f, b.width * b.height)) / 300); }
bool endsPhrase(const std::string &word) { return !word.empty() && std::string(",;:.?!").find(word.back()) != std::string::npos; }
std::string capital(std::string s) {
  if (!s.empty()) s[0] = (char)std::toupper((unsigned char)s[0]);
  return s;
}
std::string partOf(const std::string &ref) { // "f[win]" -> "win"
  size_t b = ref.find('[');
  return b == std::string::npos || ref.back() != ']' ? "" : ref.substr(b + 1, ref.size() - b - 2);
}
} // namespace

// Only what a learner can see is theirs to touch: a thing that has arrived, is not hidden, and is not waiting
// for its word. A hidden note keeps its place on the stage, so its box alone says nothing of whether it is there.
bool Engine::thereToTouch(const Obj &o) { return o.appear >= 0.6f && opacityOf(o) >= 0.3f && o.wait == Obj::Wait::No; }

// The thing at a place on the stage. Of all that are within reach the most particular wins: a dot over the curve
// it rides, a stroke over the card it crosses, a cell over its array, a part over its formula, a thing over its
// group. A crowd's dots (no names of their own) are found as their kind, all of them.
std::string Engine::thingAt(Vector2 p, float reach) {
  std::string best;
  float least = 1e9f;
  auto offer = [&](const std::string &ref, float cost) { if (cost < least) { least = cost; best = ref; } };
  auto there = [&](const Obj &o) { return thereToTouch(o); };
  auto stroke = [&](const std::string &ref, const std::vector<Vector2> &path, bool loop) {
    float d = toPath(p, path, loop);
    if (d <= reach) offer(ref, 0.05f + 0.6f * d / reach);
  };
  auto box = [&](const std::string &ref, Rectangle b, float more = 0) {
    float d = toBox(p, b), longer = std::max(b.width, b.height);
    if (longer <= kSmall) {
      float pad = std::max(4.f, reach - std::min(b.width, b.height) / 2);
      Vector2 c{b.x + b.width / 2, b.y + b.height / 2};
      if (d <= pad) offer(ref, more + 0.04f * std::hypot(p.x - c.x, p.y - c.y) / (pad + longer));
    } else if (d <= 3) {
      offer(ref, more + 0.12f + 0.6f * sizeCost(b));
    }
  };
  auto crowdDot = [&](const Mark &m) { // one of many: drawn with no name of its own
    const Value *l = findProp(m.props, "label");
    return effectiveKind(m) == "dot" && l && l->type == Value::STR && l->str.empty();
  };

  for (auto &[id, l] : links_) {
    if (!there(l)) continue;
    LinkGeom g = linkGeometry(l);
    if (g.ok && g.line.size() >= 2) stroke(id, g.line, false);
  }
  std::map<std::string, int> crowds;
  for (auto &id : order_) {
    Mark *m = mark(id);
    if (!m || !m->positioned || m->culled || !there(*m)) continue;
    std::string k = effectiveKind(*m);
    if (k == "param" || k == "grid" || k == "region" || isFieldKind(k) || isAnnotationKind(k)) continue;
    if (crowdDot(*m)) { if (!m->category.empty()) crowds[m->category]++; continue; }
    std::vector<Vector2> path;
    bool loop = false;
    if (strokeOf(*m, path, loop)) {
      stroke(id, path, loop);
      if (loop && insideLoop(p, path)) offer(id, 0.12f + 0.6f * sizeCost(boundsOf(path)));
      continue;
    }
    Rectangle b;
    if (!refBox(id, b)) continue;
    box(id, b);
    if (const Value *items = findProp(m->props, "items"); k == "array" && items && items->type == Value::LIST)
      for (int c = 0; c < (int)items->list.size(); c++) box(id + "[" + std::to_string(c) + "]", cellRect(*m, c));
    if (TexPtr L = k == "tex" ? texNow(*m) : nullptr; L && L->ok) {
      std::set<std::string> parts;
      for (auto &g : L->glyphs) parts.insert(g.color);
      for (auto &part : parts) { // a part the script named (\textcolor{win}{…}); a plain colour names nothing
        Color plain;
        Rectangle pb;
        if (part.empty() || colorByName(part, plain) || !texPartBox(*m, part, pb)) continue;
        box(id + "[" + part + "]", pb);
      }
    }
  }
  for (auto &[id, g] : groups_) {
    Rectangle b;
    if (there(g) && manyBox(id, b)) box(id, b, 0.1f);
  }
  for (auto &[category, n] : crowds) {
    Rectangle b;
    if (n >= 2 && manyBox(category, b)) box(category, b);
  }
  return best;
}

// A thing as a hover draws round it: its own stroke (a loop for a drawn shape), or its box.
bool Engine::touchOutline(const std::string &ref, std::vector<Vector2> &path, bool &loop, Rectangle &box) {
  path.clear();
  loop = false;
  if (auto l = links_.find(ref); l != links_.end()) {
    path = linkGeometry(l->second).line;
    return path.size() >= 2;
  }
  if (manyBox(ref, box)) return true;
  if (Mark *m = ref.find('[') == std::string::npos ? mark(ref) : nullptr; m && strokeOf(*m, path, loop)) return true;
  path.clear();
  return refBox(ref, box);
}

// A place in the frame that is on a thing: half-way along a stroke, the middle of a box.
bool Engine::touchSpot(const std::string &ref, Vector2 &p) {
  std::vector<Vector2> path;
  bool loop;
  Rectangle b;
  if (!touchOutline(ref, path, loop, b)) return false;
  Vector2 q{b.x + b.width / 2, b.y + b.height / 2};
  if (!path.empty()) {
    float total = 0, half = 0;
    for (size_t i = 1; i < path.size(); i++) total += std::hypot(path[i].x - path[i - 1].x, path[i].y - path[i - 1].y);
    q = path.back();
    for (size_t i = 1; i < path.size(); i++) {
      float seg = std::hypot(path[i].x - path[i - 1].x, path[i].y - path[i - 1].y);
      if (half + seg >= total / 2 && seg > 0) { q = path[i - 1] + (path[i] - path[i - 1]) * ((total / 2 - half) / seg); break; }
      half += seg;
    }
  }
  p = frameAt(q);
  return true;
}

// The name a thing has on the stage. Writing has none: it is what it says. A part of a formula is named for the
// thing it is written in the colour of.
std::string Engine::touchName(const std::string &ref) {
  if (auto l = links_.find(ref); l != links_.end()) return linkLabel(l->second);
  if (auto g = groups_.find(ref); g != groups_.end()) return displayName(g->second);
  Mark *m = mark(baseId(ref));
  if (!m) return ref; // a kind of thing: the script's own word for them
  std::string k = effectiveKind(*m), part = partOf(ref);
  if (k == "tex" && !part.empty()) {
    if (Mark *named = mark(part)) return displayName(*named);
    std::replace(part.begin(), part.end(), '_', ' ');
    return part;
  }
  if (k == "tex" || k == "label" || k == "code") return "";
  return displayName(*m);
}

// What a thing is, in a word or two: its kind as the script wrote it, said plainly.
std::string Engine::touchWhat(const std::string &ref) {
  auto nameOf = [&](const std::string &end) {
    std::string n = touchName(end);
    return n.empty() ? touchWhat(end) : n;
  };
  if (auto l = links_.find(ref); l != links_.end())
    return (l->second.directed ? "an arrow from " : "a line between ") + nameOf(l->second.a) + (l->second.directed ? " to " : " and ") + nameOf(l->second.b);
  if (auto g = groups_.find(ref); g != groups_.end()) return "a group of " + std::to_string(g->second.members.size());
  int cell = -1;
  Mark *m = mark(baseId(ref, &cell));
  if (!m) {
    int n = 0;
    for (auto &[id, o] : marks_) n += o.category == ref;
    return std::to_string(n) + " of them";
  }
  std::string k = effectiveKind(*m);
  if (k == "tex" && !partOf(ref).empty()) return "part of a formula";
  int cols = k == "array" ? std::max(1, arrayCols(*m)) : 1;
  const Value *items = findProp(m->props, "items");
  int cells = items && items->type == Value::LIST ? (int)items->list.size() : 0;
  if (k == "array" && ref.find('[') != std::string::npos)
    return cells > cols ? "row " + std::to_string(cell / cols + 1) + ", column " + std::to_string(cell % cols + 1) : "cell " + std::to_string(cell + 1);
  static const std::map<std::string, std::string> plain = {
    {"bar", "a bar"}, {"box", "a box"}, {"label", "a note"}, {"tex", "a formula"}, {"card", "a card"}, {"code", "code"},
    {"table", "a table"}, {"area", "an area diagram"}, {"vector", "a vector"}, {"line", "a line"}, {"arrow", "an arrow"},
    {"path", "a curve"}, {"solution", "a solution curve"}, {"circle", "a circle"}, {"rect", "a rectangle"},
    {"polygon", "a shape"}, {"angle", "an angle"}, {"surface", "a surface"}, {"sphere", "a sphere"}, {"plane", "a plane"}};
  if (k == "dot") return isDataSchema(schemaOf(*m)) ? "a point" : "a dot";
  if (k == "array") return cells > cols ? "a grid" : "a list";
  auto it = plain.find(k);
  return it != plain.end() ? it->second : "a " + k;
}

// What the script ties to a thing, both ways: what it is of=, at=, on=, in= or over=, and what is so of it; a
// link's two ends, and the links at a thing; a formula's part written in a thing's name or its kind's, and the
// thing a part is named for. Axiom 3 the learner can test: related things share ink, and here is what is related.
std::vector<std::string> Engine::relatedTo(const std::string &ref) {
  std::string id = baseId(ref), part = partOf(ref);
  std::vector<std::string> out;
  auto add = [&](const std::string &r) {
    if (r.empty() || r == ref || r == id || out.size() >= 8 || std::find(out.begin(), out.end(), r) != out.end()) return;
    if (Obj *o = find(baseId(r)); o && !thereToTouch(*o)) return; // tied to it and since hidden: nothing to outline
    out.push_back(r);
  };
  static const char *ties[] = {"of", "at", "on", "in", "over"};
  auto tied = [&](const Obj &o, auto &&each) {
    for (auto key : ties)
      if (const Value *v = findProp(o.props, key)) {
        if (v->type == Value::STR) each(v->str);
        if (v->type == Value::LIST) for (auto &s : v->list) each(s);
      }
  };
  Mark *m = mark(id);
  if (m && effectiveKind(*m) == "tex" && !part.empty()) { // a part: the thing, or the things, it is named for
    add(mark(part) || isCategory(part) ? part : "");
    return out;
  }
  if (auto l = links_.find(id); l != links_.end()) { add(l->second.a); add(l->second.b); }
  for (auto &[lid, l] : links_)
    if (baseId(l.a) == id || baseId(l.b) == id) { add(lid); add(baseId(l.a) == id ? l.b : l.a); }
  if (m) tied(*m, [&](const std::string &s) { add(s); });
  if (m) for (auto &from : builtFrom(*m)) add(from); // what it is built from, and what is built on it
  for (auto &[oid, o] : marks_) { auto f = builtFrom(o); if (std::find(f.begin(), f.end(), id) != f.end()) add(oid); }
  for (auto &[oid, o] : marks_) tied(o, [&](const std::string &s) { if (baseId(s) == id) add(oid); });
  for (auto &[oid, o] : marks_) {
    TexPtr L = effectiveKind(o) == "tex" && o.positioned ? texNow(o) : nullptr;
    if (!L || !L->ok) continue;
    for (auto &g : L->glyphs)
      if (!g.color.empty() && (g.color == id || (m && g.color == m->category))) { add(oid + "[" + g.color + "]"); break; }
  }
  return out;
}

void Engine::pinThing(const std::string &ref) {
  Touch &t = touch_;
  t.pin = ref;
  t.gone = 0;
  emit("touch {\"ref\":" + jsonStr(ref) + ",\"name\":" + jsonStr(touchName(ref)) + ",\"what\":" + jsonStr(touchWhat(ref)) + "}");
  if (paused_ || waitingPause_ || t.pauseDue) return; // it stands still already, or is about to
  if (!say_.active || say_.nextWord == 0 || say_.end.size() < say_.words.size()) { // nothing is being said: now
    togglePause();
    t.pausedIt = true;
    return;
  }
  // The voice finishes its phrase (up to the next comma or full stop), as a teacher does when a hand goes up;
  // when that is far off, it finishes the word.
  size_t word = say_.nextWord - 1, to = word;
  while (to + 1 < say_.words.size() && !endsPhrase(say_.words[to].text)) to++;
  if (say_.end[to] - say_.t > kPhrase) to = word;
  t.pauseDue = true;
  t.pauseUid = say_.uid;
  t.pauseAt = say_.end[to] + 0.08f;
}

// let go of the pinned thing; `play`: and on with the lesson, if it was the click that stopped it
void Engine::unpin(bool play) {
  Touch &t = touch_;
  if (t.pin.empty()) return;
  t.pin.clear();
  t.pauseDue = false;
  emit("touch {}");
  if (play && t.pausedIt && paused_) togglePause();
  t.pausedIt = false;
}

bool Engine::touchLine(const std::string &l) {
  if (l == "#!touch on") touch_.askable = true;
  else if (l == "#!touch off") { unpin(true); touch_.askable = false; }
  else if (l == "#!touch clear") unpin(true);  // the learner let go of it in the page
  else if (l == "#!touch drop") unpin(false);  // it has been asked about: what happens next is the asker's
  else return false;
  return true;
}

void Engine::touch(Vector2 p, bool down, float dt) {
  pointer(p, down);
  Touch &t = touch_;
  if (!t.on || opt_.instant || opt_.offline) return;
  if (!t.seen) t.seen = true;
  else if (std::hypot(p.x - t.at.x, p.y - t.at.y) > 0.5f) t.moved = true;
  t.at = p;
  bool wasDown = t.down;
  t.down = down;

  // the pointer in the stage's own coordinates (the stage is drawn scaled round its centre, and may be looked at closer)
  tickLook(dt);
  Vector2 sp = stageAt(p);
  float scale = std::max(0.2f, frameScale());
  bool inside = t.moved && dragging_.empty() && hand_.doing == Hand::NONE && p.x >= 0 && p.x <= W && p.y >= 0 && p.y <= H;
  for (auto &ctl : controls()) // a slider's own row is the slider's
    if (p.y > ctl.track.y - 26 && p.x > ctl.track.x - 30 && p.x < ctl.track.x + ctl.track.width + 30) inside = false;
  std::string over = inside ? thingAt(sp, kReach / (scale * zoom_ * look_.z)) : "";
  if (over != t.over) { t.over = over; t.dwell = 0; }
  else t.dwell += dt;

  // a click: down and up in one place, soon. On a thing it pins it (again: lets go); on nothing it lets go.
  if (down && !wasDown) { t.downAt = p; t.downOn = over; t.downFor = 0; t.dragged = false; t.downInside = inside; }
  if (down) {
    t.downFor += dt;
    if (std::hypot(p.x - t.downAt.x, p.y - t.downAt.y) > kSlip / scale) t.dragged = true;
  }
  bool clicked = !down && wasDown && t.downInside && !t.dragged && t.downFor < kClick;
  handDrag(p, down, wasDown); // a press that moved is a gesture (hand.cpp), and no click
  if (clicked && t.askable) {
    if (t.downOn.empty() || t.downOn == t.pin) unpin(true);
    else { pinThing(t.downOn); t.anchor = sp; }
  }
  if (clicked && t.downOn.empty()) { // two clicks on the empty stage: the view is the tutor's again
    if (hand_.sinceUp < kTwice && std::hypot(p.x - hand_.upAt.x, p.y - hand_.upAt.y) < 12) {
      lookBack();
      if (SpaceView *v = spaceUnder(sp)) v->handBack = true;
    }
    hand_.sinceUp = 0;
    hand_.upAt = p;
  }
  if (t.pauseDue) {
    if (paused_ || waitingPause_) t.pauseDue = false;
    else if (!say_.active || say_.uid != t.pauseUid || say_.t >= t.pauseAt) { togglePause(); t.pausedIt = true; t.pauseDue = false; }
  }
  if (!t.pin.empty()) { // the lesson went on without the thing: let go of it
    std::vector<Vector2> path;
    bool loop;
    Rectangle b;
    t.gone = touchOutline(t.pin, path, loop, b) ? 0 : t.gone + dt;
    if (t.gone > kGone) unpin(false);
  }

  // the tag names what is pinned, else what the pointer has rested on; one thing gives way to the next quickly
  std::string want = !t.pin.empty() ? t.pin : t.dwell >= kDwell ? t.over : "";
  if (want == t.shown && !want.empty()) {
    t.show = std::min(1.f, t.show + dt / kIn);
  } else {
    t.show = std::max(0.f, t.show - dt / (want.empty() ? kOut : kOut / 3));
    if (t.show <= 0) {
      t.shown = want;
      if (want != t.pin) t.anchor = sp;
    }
  }
}

void Engine::drawTouch() {
  const Touch &t = touch_;
  float a = t.show * stageFade_;
  if (t.shown.empty() || a <= 0.01f) return;
  Color ink = t.shown == t.pin ? col::accent : col::ui;
  float k = 1 / std::clamp(frameScale() * zoom_ * look_.z, 0.5f, 1.f); // as heavy on a small pane as on a large one
  auto outline = [&](const std::string &ref, float weight) {
    std::vector<Vector2> path;
    bool loop;
    Rectangle b;
    if (!touchOutline(ref, path, loop, b)) return;
    if (!path.empty()) { // a stroke: a band of light along it, its own colour left alone; on a plot, inside the plot
      Mark *m = mark(ref);
      bool plot = m && isAxes(schemaOf(*m));
      DataScope scope(*this, m ? dataViewOf(*m) : std::string());
      if (plot) beginClip({axes_.area.x - 4, axes_.area.y - 4, axes_.area.width + 8, axes_.area.height + 8});
      stroke(path, (4 + 6 * weight) * k, fade(ink, 0.3f * weight * a), loop);
      if (plot) endClip();
      return;
    }
    Rectangle r{b.x - 6, b.y - 6, b.width + 12, b.height + 12};
    float round = std::min(1.f, 16 / std::max(1.f, std::min(r.width, r.height)));
    DrawRectangleRoundedLinesEx(r, round, 8, (1 + 1.5f * weight) * k, fade(ink, (0.35f + 0.6f * weight) * a));
  };
  for (auto &r : relatedTo(t.shown)) outline(r, 0.4f);
  outline(t.shown, 1);
}

// The tag: over the thing (under it when there is no room), at the frame's own size so it reads in a small pane.
void Engine::drawTouchTag() {
  const Touch &t = touch_;
  float a = t.show * stageFade_;
  if (t.shown.empty() || a <= 0.01f) return;
  std::vector<Vector2> path;
  bool loop;
  Rectangle box;
  if (!touchOutline(t.shown, path, loop, box)) return;
  auto inFrame = [&](Vector2 q) { return frameAt(q); };
  Vector2 over, under; // it hangs over a box's top edge; on a stroke, by the place the pointer found it
  if (!path.empty()) {
    Vector2 q = t.anchor;
    toPath(t.anchor, path, loop, &q);
    over = under = inFrame(q);
  } else {
    over = inFrame({box.x + box.width / 2, box.y - 6});
    under = inFrame({box.x + box.width / 2, box.y + box.height + 6});
  }
  bool pinned = t.shown == t.pin;
  float k = 1 / std::clamp(frameScale(), 0.5f, 1.f), size = 17 * k, small = 14 * k, pad = 11 * k;
  std::string name = touchName(t.shown), what = touchWhat(t.shown);
  std::string head = name.empty() ? capital(what) : name, tail = name.empty() ? "" : what;
  std::string held = pinned ? "" : sliderOf(t.shown); // a thing drawn from a number the learner may set can be moved
  Mark *number = held.empty() ? nullptr : mark(held);
  std::string hint = pinned ? "Now ask about it"
                     : number ? "Drag it to change " + displayName(*number) + (t.askable ? ", click to ask about it" : "")
                     : t.askable ? "Click to ask about it" : "";
  float headW = measure(head, size).x, tailW = tail.empty() ? 0 : measure(tail, small).x + 9 * k;
  float w = std::max(headW + tailW, hint.empty() ? 0 : measure(hint, small).x) + 2 * pad;
  float h = size + (hint.empty() ? 0 : small + 5 * k) + 2 * pad * 0.75f;
  float x = std::clamp(over.x - w / 2, 8.f, (float)W - 8 - w), y = over.y - 10 * k - h;
  if (y < 44) y = std::min(under.y + 10 * k, (float)H - 8 - h); // no room over it: under it
  Rectangle r{x, y, w, h};
  float round = std::min(1.f, 14 * k / h);
  DrawRectangleRounded(r, round, 8, fade(col::band, 0.97f * a));
  DrawRectangleRoundedLinesEx(r, round, 8, 1.5f * k, fade(pinned ? col::accent : col::ui, 0.85f * a));
  float ty = y + pad * 0.75f;
  text(head, {x + pad, ty}, size, fade(col::fg, a), 0, 0);
  if (!tail.empty()) text(tail, {x + pad + headW + 9 * k, ty + (size - small) * 0.7f}, small, fade(col::muted, a), 0, 0);
  if (!hint.empty()) text(hint, {x + pad, ty + size + 5 * k}, small, fade(pinned ? col::accent : col::muted, a), 0, 0);
}

} // namespace mk
