// Things placed by relation. A script can say how a thing stands to things that are already there, in place of
// typing where it is:
//
//   link s line A -- B                   a segment between two named points is a link, as it always was
//   mark b line from=O through=P         a ray: from O through P, on to the edge of the view
//   mark M dot between=[A,B]             the point halfway between two (t=0.25: a quarter of the way from A to B)
//   mark P dot meet=[c1,c2] side=top     where two strokes cross (lines, links, circles, curves, a polygon's outline)
//   mark H dot foot=[P,s]                the point of a stroke nearest P (on a line: the foot of the perpendicular)
//   mark c circle at=O through=A         a circle centred on O (at=: wherever O is) that passes through A
//   mark t polygon pts=[A,B,C]           a name wherever a point is asked for (layout.cpp: listNums)
//
// The coordinates come from the things named, each time they are asked for, as a rider's come from its curve
// (Engine::num): move a point and what was built on it follows, eased with it. Nothing is stored and nothing new
// is drawn: a built ray is a line like any other to layout, the checker, the pointer and the readback, which
// writes the relation back as it was written.
#include "engine.hpp"
#include <algorithm>
#include <cmath>

namespace mk {
using namespace rm;
using place::Pt;
using place::Stroke;

namespace {

const int kChain = 24;   // relations built one on another: deeper than this, or in a circle, a thing has no place
const int kHops = 20000; // ...and one asking works out no more than this many
int gDeep = 0, gHops = 0;
struct Hop {
  bool can;
  Hop() {
    if (gDeep == 0) gHops = 0;
    can = ++gDeep <= kChain && ++gHops <= kHops;
  }
  ~Hop() { gDeep--; }
  Hop(const Hop &) = delete;
};

const int kSamples = 256; // points a curve is read at to find where it crosses another

bool isName(const std::string &s) { return !s.empty() && (std::isalpha((unsigned char)s[0]) || s[0] == '_'); }

const Value *named(const Obj &o, const char *key) { // a property that names one thing
  const Value *v = findProp(o.props, key);
  return v && v->type == Value::STR && isName(v->str) ? v : nullptr;
}
const Value *namedTwo(const Obj &o, const char *key) { // ...or two: between=[A,B]
  const Value *v = findProp(o.props, key);
  return v && v->type == Value::LIST && v->list.size() == 2 && isName(v->list[0]) && isName(v->list[1]) ? v : nullptr;
}
// a circle or a block seated at a named thing, with no place of its own written: it is where that thing is
bool isSeated(const Obj &o) { return (o.kind == "circle" || o.kind == "rect") && named(o, "at") && !findProp(o.props, "x"); }

} // namespace

// A circle built on points (its centre a named thing, or drawn through one) is a compass's line: its outline alone.
// A circle given by numbers is a disc.
bool isCompassLine(const Obj &o) { return o.kind == "circle" && (isSeated(o) || named(o, "through")); }

// A ray: a line from one named thing through another. Its two points are its numbers (x1 y1, x2 y2); where it is
// drawn it runs on from the second to the edge of its view (Engine::lineEnds).
bool isRay(const Obj &o) { return (o.kind == "line" || o.kind == "arrow") && named(o, "from") && named(o, "through"); }

// Where a thing is, in its world's own numbers: its x and y, which for a built point or a seated circle come from
// its relation.
bool Engine::pointOf(const std::string &ref, double &x, double &y) {
  Hop hop;
  const Mark *t = hop.can ? mark(baseId(ref)) : nullptr;
  if (!t) return false;
  bool hx, hy;
  x = num(*t, "x", &hx);
  y = num(*t, "y", &hy);
  return hx && hy && std::isfinite(x) && std::isfinite(y);
}

// A stroke by its name, as geometry: a line, a circle, a curve, a polygon's outline, or a link (the line through
// the two things it joins).
bool Engine::strokeOf(const std::string &ref, Stroke &s) {
  const std::string id = baseId(ref);
  if (const Mark *m = mark(id)) return strokeIn(*m, s);
  auto l = links_.find(id);
  if (l == links_.end()) return false;
  s.kind = Stroke::Line;
  return pointOf(l->second.a, s.a.x, s.a.y) && pointOf(l->second.b, s.b.x, s.b.y) && (s.a.x != s.b.x || s.a.y != s.b.y);
}

bool Engine::strokeIn(const Mark &m, Stroke &s) {
  Hop hop;
  if (!hop.can) return false;
  const std::string k = effectiveKind(m);
  if (k == "line" || k == "arrow") {
    bool hs, h1, h2;
    double slope = num(m, "slope", &hs);
    s.kind = Stroke::Line;
    if (hs) {
      s.a = {num(m, "x"), num(m, "y")};
      s.b = {s.a.x + 1, s.a.y + slope};
    } else {
      s.a = {num(m, "x1", &h1), num(m, "y1")};
      s.b = {num(m, "x2", &h2), num(m, "y2")};
      if (!h1 || !h2) return false;
    }
    return std::isfinite(s.a.x + s.a.y + s.b.x + s.b.y) && (s.a.x != s.b.x || s.a.y != s.b.y);
  }
  if (k == "circle") {
    s.kind = Stroke::Circle;
    s.r = num(m, "r");
    return pointOf(m.id, s.a.x, s.a.y) && std::isfinite(s.r) && s.r > 0;
  }
  s.kind = Stroke::Curve;
  if (k == "polygon") {
    auto p = listNums(m, "pts");
    for (size_t i = 0; i + 1 < p.size(); i += 2)
      if (std::isfinite(p[i] + p[i + 1])) s.pts.push_back({p[i], p[i + 1]});
    s.closed = true;
    return s.pts.size() >= 3;
  }
  if (k != "path") return false;
  DataScope own(*this, dataViewOf(m)); // a curve written as y of x runs across its own view
  double t0 = axes_.xmin, t1 = axes_.xmax;
  const bool parametric = isParametric(m);
  if (parametric) { t0 = 0; t1 = 6.283185307179586; }
  if (auto rg = findProp(m.props, parametric ? "range" : "domain"); rg && rg->type == Value::LIST && rg->list.size() >= 2) {
    double a = num(Value::parse(rg->list[0])), b = num(Value::parse(rg->list[1]));
    if (std::isfinite(a + b)) { t0 = parametric ? a : std::max(t0, a); t1 = parametric ? b : std::min(t1, b); }
  }
  for (int i = 0; i <= kSamples; i++) {
    double t = t0 + (t1 - t0) * i / kSamples, px = t, py;
    if (parametric ? !paramAt(m, t, px, py) : !std::isfinite(py = pathAt(m, t))) continue;
    if (std::isfinite(px + py)) s.pts.push_back({px, py});
  }
  return s.pts.size() >= 2;
}

// The point a thing's relation gives it (between=, meet=, nearest=), if it has one.
bool Engine::builtPoint(const Mark &m, double &x, double &y) {
  if (const Value *two = namedTwo(m, "between")) {
    double ax, ay, bx, by;
    if (!pointOf(two->list[0], ax, ay) || !pointOf(two->list[1], bx, by)) return false;
    bool given;
    double t = num(m, "t", &given);
    if (!given) t = 0.5;
    x = ax + (bx - ax) * t;
    y = ay + (by - ay) * t;
    return std::isfinite(x + y);
  }
  if (const Value *two = namedTwo(m, "meet")) {
    Stroke sa, sb;
    if (baseId(two->list[0]) == m.id || baseId(two->list[1]) == m.id || !strokeOf(two->list[0], sa) || !strokeOf(two->list[1], sb)) return false;
    auto at = place::crossings(sa, sb);
    if (at.empty()) return false;
    Pt pick = at.front(); // said by side= when they cross twice; else the first along the first of the two
    if (const Value *side = findProp(m.props, "side"); side && side->type == Value::STR)
      for (auto &p : at) {
        const std::string &w = side->str;
        if ((w == "top" && p.y > pick.y) || (w == "bottom" && p.y < pick.y) || (w == "left" && p.x < pick.x) || (w == "right" && p.x > pick.x)) pick = p;
      }
    x = pick.x;
    y = pick.y;
    return true;
  }
  if (const Value *two = namedTwo(m, "foot")) { // of a point, on a stroke
    Stroke stroke;
    Pt p, foot;
    if (baseId(two->list[1]) == m.id || !strokeOf(two->list[1], stroke) || !pointOf(two->list[0], p.x, p.y) || !place::nearestOn(stroke, p, foot)) return false;
    x = foot.x;
    y = foot.y;
    return true;
  }
  return false;
}

// The coordinate a relation gives a thing, whatever else was written for it. `key` is one of x y x1 y1 x2 y2 r.
bool Engine::relCoord(const Mark &m, const std::string &key, double &out) {
  if (key.empty() || key.size() > 2 || (key[0] != 'x' && key[0] != 'y' && key[0] != 'r')) return false;
  const char end = key.size() == 2 ? key[1] : 0;
  const bool radius = key == "r", point = !radius && !end;
  if (end && ((end != '1' && end != '2') || !isRay(m))) return false;
  if (radius && (m.kind != "circle" || !named(m, "through"))) return false;
  const bool seated = point && isSeated(m);
  if (point && !seated && !findProp(m.props, "between") && !findProp(m.props, "meet") && !findProp(m.props, "foot")) return false;

  // one picture is laid out from one state of the stage: what a relation gave is kept for its length
  const bool keep = oneLayout_ && !hasY && !hasZ_ && !std::isfinite(histT_);
  const std::pair<const Mark *, char> slot{&m, radius ? 'r' : end ? end : 'p'};
  auto give = [&](const Built &b) { out = radius || key[0] == 'x' ? b.x : b.y; return b.has; };
  if (keep)
    if (auto known = built_.find(slot); known != built_.end()) return give(known->second);

  Hop hop;
  Built b;
  if (hop.can) {
    if (seated) b.has = baseId(named(m, "at")->str) != m.id && pointOf(named(m, "at")->str, b.x, b.y);
    else if (point) b.has = builtPoint(m, b.x, b.y);
    else if (end == '1') b.has = pointOf(named(m, "from")->str, b.x, b.y);
    else if (end == '2') b.has = pointOf(named(m, "through")->str, b.x, b.y);
    else {
      double cx, cy, px, py;
      b.has = pointOf(m.id, cx, cy) && pointOf(named(m, "through")->str, px, py);
      b.x = b.has ? std::hypot(px - cx, py - cy) : 0;
    }
  }
  if (!b.has) b.x = b.y = NAN; // named and not found: the thing has no place, and says so (relationFault)
  b.has = true;
  if (keep && hop.can) built_[slot] = b;
  return give(b);
}

// The things a thing is built from: the names in its relations and in its points.
std::vector<std::string> Engine::builtFrom(const Obj &o) const {
  std::vector<std::string> out;
  auto add = [&](const std::string &ref) { if (isName(ref)) out.push_back(baseId(ref)); };
  const bool ray = isRay(o);
  for (auto &p : o.props) {
    const bool one = (p.key == "through" && (ray || o.kind == "circle")) || (p.key == "from" && ray) || (p.key == "at" && isSeated(o));
    const bool many = p.key == "between" || p.key == "meet" || p.key == "foot" || p.key == "pts";
    if (one && p.val.type == Value::STR) add(p.val.str);
    if (many && p.val.type == Value::LIST) for (auto &item : p.val.list) add(item);
  }
  return out;
}

// What takes a name only when the script gives it one. A stroke between places (a line, an arrow, a ray) is a
// helper far more often than a thing with a name: of the strokes real lessons left unlabelled, four in five had
// a handle for an id ("r1", "sA"), and each was written on the stage. A circle or a polygon drawn from named
// points is known by those points. Any other thing is still named by its id, as ever.
bool Engine::namedByLabelOnly(const Obj &o) const {
  if (o.kind == "line" || o.kind == "arrow") return links_.find(o.id) == links_.end();
  if (o.kind == "circle") return named(o, "through") != nullptr;
  return o.kind == "polygon" && !builtFrom(o).empty();
}

// What is wrong with a thing's relation, in words for whoever wrote it ("" when nothing is).
std::string Engine::relationFault(const Mark &m) {
  for (auto &name : builtFrom(m))
    if (!find(name)) return m.id + " is built from '" + name + "', which is not on the stage";
  if (const Value *side = findProp(m.props, "side"); side && findProp(m.props, "meet") &&
      side->str != "top" && side->str != "bottom" && side->str != "left" && side->str != "right")
    return m.id + " side=" + side->str + ": which crossing is said as top, bottom, left or right";
  struct Asked { const char *key, *with, *why; };
  static const Asked asked[] = {
      {"x", "meet", "the two do not cross"},
      {"x", "between", "one of the two has no place"},
      {"x", "foot", "its point or its stroke has no place"},
      {"x1", "from", "the point it starts from has no place"},
      {"x2", "through", "the point it is drawn through has no place"},
      {"r", "through", "its centre or the point it passes through has no place"},
  };
  for (auto &a : asked) {
    double v;
    if (findProp(m.props, a.with) && relCoord(m, a.key, v) && !std::isfinite(v))
      return m.id + " " + a.with + "=" + findProp(m.props, a.with)->markup() + " has no place: " + a.why;
  }
  return "";
}

} // namespace mk
