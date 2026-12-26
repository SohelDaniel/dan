// The engine's side of the placement module: what is on stage, as "ink" the checker understands.
// Bodies and blocks are boxes, curves/lines/links/vectors are polylines, and every outside label is a box
// owned by its thing, so the checker sees exactly what is drawn.
#include "engine.hpp"
#include "place/labels.hpp"
#include "place/rng.hpp"
#include <cstdio>
#include <cstdlib>

namespace mk {

using namespace rm;

static place::Rect toRect(Rectangle r) { return {r.x, r.y, r.width, r.height}; }

std::string Engine::inkName(const Mark &m) {
  std::string k = effectiveKind(m);
  if (k == "tex") k = "formula";
  return k + " '" + m.id + "'";
}

// a translucent world shape as the eye reads it: its outline (things and names may sit inside it)
std::vector<Vector2> Engine::shapeOutline(const Mark &m) {
  DataScope dataScope(*this, dataViewOf(m));  // its own view's axes, ranges and camera
  std::string k = effectiveKind(m);
  std::vector<Vector2> pts;
  if (k == "polygon") {
    auto q = listNums(m, "pts");
    for (size_t i = 0; i + 1 < q.size(); i += 2) pts.push_back(axes_.toScreen((float)q[i], (float)q[i + 1]));
    if (!pts.empty()) pts.push_back(pts.front());
  } else if (k == "circle") {
    Vector2 ctr = axes_.toScreen((float)num(m, "x"), (float)num(m, "y"));
    double r = num(m, "r");
    float ppy = axes_.area.height / std::max(1e-6f, axes_.ymax - axes_.ymin);
    for (int i = 0; i <= 24; i++) {
      float t = 6.2831853f * i / 24;
      pts.push_back({ctr.x + std::cos(t) * (float)r * ppy, ctr.y + std::sin(t) * (float)r * ppy});
    }
  } else {
    Rectangle b = bodyBounds(m);
    pts = {{b.x, b.y}, {b.x + b.width, b.y}, {b.x + b.width, b.y + b.height}, {b.x, b.y + b.height}, {b.x, b.y}};
  }
  return pts;
}

// the frame's reserved areas (title, key hints, sliders), in layout coordinates; the subtitles are in the
// caption band under the frame, where nothing on the stage can reach them
std::vector<std::pair<std::string, Rectangle>> Engine::screenZones() {
  std::vector<std::pair<std::string, Rectangle>> z;
  if (!title_.empty()) z.push_back({"title", toStage({24, 10, measure(title_, 24).x + 4, 32})});
  z.push_back({"key hints", toStage({(float)W - 380, 4, 376, 24})});
  for (auto &c : controls()) z.push_back({"slider", toStage({c.track.x - measure(c.name, 16).x - 10, c.track.y - 12, c.width, 28})});
  return z;
}

// a note, a pointer or a seated thing belongs where what it is about is; a block with no place of its own to the
// band; anything else to its view
int Engine::regionOf(const Mark &m, int depth) {
  const bool note = isAnnotationKind(effectiveKind(m));
  for (std::string about : {"of", "at", "on", "in", "over"}) {
    if ((about == "of") != note || depth > 4) continue; // a note is about its of=; anything else about at=, on=, …
    const Value *v = findProp(m.props, about);
    std::string ref = !v ? "" : v->type == Value::STR ? v->str : v->type == Value::LIST && !v->list.empty() ? v->list[0] : "";
    if (Mark *t = ref.empty() ? nullptr : mark(baseId(ref)); t && t != &m) return regionOf(*t, depth + 1);
  }
  if (inBand(m)) return 1;
  for (size_t i = 0; i < views_.size(); i++) if (views_[i].id == m.view) return 2 + (int)i;
  return 2; // the only view, or marks from before the first one
}

// what each view draws for itself: a plot's area and tick numbers, its title, and the quiet line between views
void Engine::addFrames(place::Picture &p) {
  auto frame = [&](place::Ink::Kind kind, const std::string &what, Rectangle r, int region) {
    place::Ink ink{kind, kind == place::Ink::Furniture ? "axes" : "", what, toRect(r)};
    ink.region = region;
    p.add(ink);
  };
  auto plot = [&](const std::string &name, int region) {
    if (isSpace(schemaNow())) { // the box as drawn, and its numbers
      const viz::Space &S = spc_.proj;
      float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
      for (int c = 0; c < 8; c++) {
        viz::Projected q = S.project({c & 1 ? S.hi[0] : S.lo[0], c & 2 ? S.hi[1] : S.lo[1], c & 4 ? S.hi[2] : S.lo[2]});
        x0 = std::min(x0, (float)q.x); y0 = std::min(y0, (float)q.y); x1 = std::max(x1, (float)q.x); y1 = std::max(y1, (float)q.y);
      }
      frame(place::Ink::Frame, name, {x0, y0, x1 - x0, y1 - y0}, region);
      for (auto &[box, s] : spaceTicks()) frame(place::Ink::Furniture, "the axis numbers", box, region);
      return;
    }
    if (!isAxes(schemaNow())) return;
    frame(place::Ink::Frame, name, axes_.area, region);
    for (const Rectangle &f : furnitureHere()) frame(place::Ink::Furniture, "the axis numbers", f, region);
  };
  if (views_.empty()) { plot("the plot", 2); return; }
  for (size_t i = 0; i < views_.size(); i++) {
    const View &v = views_[i];
    int region = 2 + (int)i;
    if (dataCtx_.count(v.id) || v.id == curData_) {
      DataScope ds(*this, v.id);
      plot("the plot '" + v.id + "'", region);
    }
    if (auto l = findProp(v.props, "label"); l && l->type == Value::STR) {
      Vector2 sz = measure(l->str, 19);
      frame(place::Ink::Frame, "the title of view '" + v.id + "'", {v.area.x + 4, v.area.y + 2, sz.x, sz.y}, region);
    }
    if (i > 0) { // as draw() draws it: left of a view beside, above a view below
      const Rectangle &a = v.area;
      bool beside = a.x > views_[i - 1].area.x + 1;
      frame(place::Ink::Frame, "the line between views", beside ? Rectangle{a.x - 21, a.y, 2, a.height} : Rectangle{a.x, a.y - 21, a.width, 2}, region);
    }
  }
}

place::Picture Engine::picture() {
  place::Picture p;
  std::map<std::string, int> idx; // mark id -> ink
  auto pointerTarget = [&](const Mark &m) -> std::string {
    const Value *at = findProp(m.props, "at");
    return at && at->type == Value::STR && !isWorldKind(effectiveKind(m)) ? baseId(at->str) : "";
  };
  for (int pass = 0; pass < 2; pass++) // things first, then the pointer labels that name them
    for (auto &id : order_) {
      Mark *m = mark(id);
      if (!m || !m->positioned) continue;
      std::string k = effectiveKind(*m);
      if (k == "param" || k == "grid" || k == "path" || k == "region" || k == "line" || k == "arrow" || k == "vector") continue;
      if (isFieldKind(k) || k == "solution") continue;
      if (k == "polygon" || k == "angle" || k == "circle" || k == "rect") continue; // outlines, added below
      if (isAnnotationKind(k)) continue;                                            // stroke and name, added below
      if (isSpace(schemaOf(*m)) && k != "dot") continue;                              // lines added below; shapes are ground
      if ((alphaOf(*m) < 0.05f && m->appear >= 1) || m->appear <= 0 || ghost(*m) || unwritten(*m)) continue; // hidden, or not entered yet
      std::string target = pointerTarget(*m);
      if ((pass == 0) != target.empty()) continue;
      Rectangle b = bodyBounds(*m);
      // a thing with no size yet (a bar at zero, still growing) is still a thing: its labels belong to it
      if (b.width <= 0 || b.height <= 0) b = {m->pos.x, m->pos.y, 0.5f, 0.5f};
      place::Ink ink{target.empty() ? place::Ink::Body : place::Ink::Label, id, inkName(*m), toRect(b)};
      if (!target.empty()) {
        auto t = idx.find(target);
        ink.owner = t == idx.end() ? -1 : t->second;
        ink.what = "pointer '" + id + "'";
      }
      if (!focus_.empty() && baseId(focus_) == id) ink.priority = 2;
      idx[id] = p.add(ink);

    }
  auto lineInk = [&](const std::string &id, const std::string &what, const std::vector<Vector2> &pts, int owner, int other) {
    if (pts.size() < 2) return -1;
    place::Ink ink{place::Ink::Link, id, what, {}};
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (auto &q : pts) {
      ink.line.push_back({q.x, q.y});
      x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y);
    }
    ink.box = {x0, y0, std::max(1.f, x1 - x0), std::max(1.f, y1 - y0)};
    ink.owner = owner;
    ink.other = other;
    return p.add(ink);
  };
  for (auto &id : order_) // in space: vectors, lines and curves, as projected
    if (Mark *m = mark(id); m && m->positioned && alphaOf(*m) >= 0.05f && isSpace(schemaOf(*m)) && effectiveKind(*m) != "dot") {
      DataScope ds(*this, dataViewOf(*m));
      std::vector<Vector2> line = spaceStroke(*m);
      std::string k = effectiveKind(*m);
      if (k == "vector" || k == "line" || k == "arrow" || k == "path") idx[id] = lineInk(id, inkName(*m), line, -1, -1);
    }
  // curves, lines and vectors are strokes, not boxes: polylines (a vector may touch what it's attached to)
  for (auto &id : order_) {
    Mark *m = mark(id);
    if (!m || !m->positioned || alphaOf(*m) < 0.05f || !isAxes(schemaOf(*m))) continue;
    std::string k = effectiveKind(*m);
    if (isCurveKind(k)) {
      auto pts = curvePoints(*m);
      std::vector<Vector2> thin; // every 8th point is plenty for checking
      for (size_t i = 0; i < pts.size(); i += 8) thin.push_back(pts[i]);
      if (!pts.empty()) thin.push_back(pts.back());
      idx[id] = lineInk(id, "curve '" + id + "'", thin, -1, -1);
    } else if (k == "line" || k == "arrow") {
      Vector2 A, B;
      bool hs;
      if (lineEnds(*m, A, B, hs)) idx[id] = lineInk(id, k + " '" + id + "'", {A, B}, -1, -1);
    } else if (k == "polygon" || k == "circle" || k == "angle" || k == "rect") { // translucent shapes: only their outline
      std::vector<Vector2> pts;
      pts = shapeOutline(*m);
      idx[id] = lineInk(id, k + " '" + id + "'", pts, -1, -1);
    } else if (k == "vector") {
      Vector2 s0, e1;
      if (!vectorEnds(*m, s0, e1)) continue;
      int owner = -1;
      if (const Value *at = findProp(m->props, "at"); at && at->type == Value::STR)
        if (auto t = idx.find(baseId(at->str)); t != idx.end()) owner = t->second;
      idx[id] = lineInk(id, inkName(*m), {s0, e1}, owner, -1);
    }
  }
  // annotations: the stroke they draw (a brace, an underline, a box's outline, a cross) and their name, both
  // about their target, which they may touch
  for (auto &id : order_) {
    Mark *m = mark(id);
    if (!m || !m->positioned || !isAnnotationKind(effectiveKind(*m)) || alphaOf(*m) < 0.05f) continue;
    Annotation a = annotation(*m);
    if (!a.ok) continue;
    const Value *of = findProp(m->props, "of");
    std::vector<std::string> refs = of->type == Value::LIST ? of->list : std::vector<std::string>{of->str};
    auto t = idx.find(baseId(refs.empty() ? "" : refs[0]));
    int owner = t == idx.end() ? -1 : t->second;
    std::vector<Vector2> stroke = a.path;
    if (stroke.empty()) { const Rectangle &b = a.box; stroke = {{b.x, b.y}, {b.x + b.width, b.y}, {b.x + b.width, b.y + b.height}, {b.x, b.y + b.height}, {b.x, b.y}}; }
    std::string what = effectiveKind(*m) + " '" + id + "'";
    int si = lineInk(id, what, stroke, owner, -1);
    for (auto &ref : refs) if (auto r = idx.find(baseId(ref)); r != idx.end()) p.allow(si, r->second);
    if (a.labelBox.width > 0) { // its name may touch what it names, but not the rest of a formula it names a part of
      place::Ink ink{place::Ink::Label, id, "name of " + what, toRect(a.labelBox)};
      ink.owner = si;
      int li = p.add(ink);
      for (auto &ref : refs) {
        Mark *t = mark(baseId(ref));
        bool partOfFormula = ref != baseId(ref) && t && effectiveKind(*t) == "tex";
        if (auto r = idx.find(baseId(ref)); r != idx.end() && !partOfFormula) p.allow(li, r->second);
      }
    }
  }
  for (auto &id : order_) // trails: strokes owned by the thing that leaves them
    if (Mark *m = mark(id); m && m->positioned && findProp(m->props, "trail") && (isAxes(schemaOf(*m)) || isSpace(schemaOf(*m)))) {
      int owner = idx.count(id) ? idx[id] : -1;
      lineInk(id + "~trail", "the trail of '" + id + "'", trailLine(*m), owner, -1);
    }
  // labels: every mark's outside text, owned by the mark (so a name may sit on its own thing)
  for (auto &id : order_) {
    Mark *m = mark(id);
    if (!m || !m->positioned || alphaOf(*m) < 0.05f) continue;
    auto own = idx.find(id);
    for (const TextLabel &t : markLabels(*m)) {
      if (t.text.empty()) continue;
      place::Ink ink{place::Ink::Label, id, (t.role == "inside" ? std::string("name") : t.role) + " of '" + id + "'",
                     toRect(labelBox(t))};
      ink.owner = own == idx.end() ? -1 : own->second;
      ink.maxDist = t.leader ? 120.f : t.role == "category" ? 100.f : 60.f;
      p.add(ink);
    }
  }
  // links: the line as drawn, and its label
  for (auto &id : order_) {
    auto lt = links_.find(id);
    if (lt == links_.end() || alphaOf(lt->second) < 0.05f || ghost(lt->second)) continue;
    LinkGeom g = linkGeometry(lt->second);
    if (!g.ok) continue;
    auto a = idx.find(lt->second.a), b = idx.find(lt->second.b);
    int li = lineInk(id, "link " + lt->second.a + "->" + lt->second.b, g.line, a == idx.end() ? -1 : a->second,
                     b == idx.end() ? -1 : b->second);
    if (li < 0 || g.label.empty()) continue;
    Vector2 sz = measure(g.label, 18);
    place::Ink ink{place::Ink::Label, id, "label of link " + lt->second.a + "->" + lt->second.b,
                   {g.mid.x - sz.x / 2 - 6, g.mid.y - sz.y / 2 - 3, sz.x + 12, sz.y + 6}};
    ink.owner = li;
    p.add(ink);
  }
  // labels with no place of their own: the quiet stack in the corner (drawInfo)
  {
    auto [x, y] = infoOrigin();
    for (auto &id : order_) {
      Mark *m = mark(id);
      if (!m || effectiveKind(*m) != "label" || m->positioned || alphaOf(*m) <= 0.01f) continue;
      std::string t = labelText(*m), mp = magProp(*m);
      if (!mp.empty() && !findProp(m->props, "text")) t += " = " + valueText(*m, mp);
      Vector2 sz = measure(t, 21);
      idx[id] = p.add({place::Ink::Body, id, "label '" + id + "'", {x - 6, y - 3, sz.x + 12, sz.y + 6}});
      y += 30;
    }
  }
  for (auto &id : order_) {
    auto gt = groups_.find(id);
    if (gt == groups_.end()) continue;
    Rectangle r = groupBounds(gt->second);
    if (r.width <= 0) continue;
    place::Ink ink{place::Ink::Group, id, "group '" + id + "'", toRect(r)};
    for (auto &mbr : gt->second.members) if (auto it = idx.find(mbr); it != idx.end()) ink.members.push_back(it->second);
    p.add(ink);
  }
  // data-placed things (axes, numberline, timeline) sit on curves and lines by meaning, not by accident
  {
    std::vector<int> strokes, data;
    for (int i = 0; i < (int)p.ink.size(); i++) {
      const place::Ink &k = p.ink[i];
      bool trail = k.id.size() > 6 && k.id.compare(k.id.size() - 6, 6, "~trail") == 0; // a data thing's path is data too
      if (k.kind == place::Ink::Link && ((k.owner < 0 && k.other < 0) || trail)) strokes.push_back(i);
      if (k.kind == place::Ink::Body)
        if (Mark *m = mark(k.id); m && m->direct) data.push_back(i);
    }
    for (int s : strokes) for (int d : data) p.allow(s, d);
    // data-placed things may coincide: shapes in a geometry proof overlap by design, and dots that meet
    // on the axes mean "equal" (that is the semantic check's business, zeroCheck, not layout's)
    for (size_t i = 0; i < data.size(); i++)
      for (size_t j = i + 1; j < data.size(); j++) p.allow(data[i], data[j]);
  }
  // a bin's samples are one column: once it has closed up into a solid bar they overlap by design
  if (binStep_ < 2 * binR_) {
    std::map<long, std::vector<int>> column; // by where the bin stands on the line
    for (int i = 0; i < (int)p.ink.size(); i++)
      if (p.ink[i].kind == place::Ink::Body)
        if (Mark *m = mark(p.ink[i].id); m && sample(*m)) column[std::lround(m->tpos.x)].push_back(i);
    for (auto &[x, c] : column)
      for (size_t i = 0; i < c.size(); i++)
        for (size_t j = i + 1; j < c.size(); j++) p.allow(c[i], c[j]);
  }
  // on= / in= / over=: touching on purpose
  for (auto &[id, i] : idx) {
    Mark *m = mark(id);
    if (!m) continue;
    for (const char *k : {"on", "in", "over"})
      if (const Value *v = findProp(m->props, k); v && v->type == Value::STR)
        if (auto t = idx.find(baseId(v->str)); t != idx.end()) p.allow(i, t->second);
  }
  // built from other things (relate.cpp): a crossing lies on both strokes, a ray starts at its point, and a point
  // between two lies on the link that joins them
  for (auto &[id, i] : idx) {
    Mark *m = mark(id);
    if (!m) continue;
    const auto from = builtFrom(*m);
    if (from.empty()) continue;
    auto names = [&](const std::string &end) { return std::find(from.begin(), from.end(), baseId(end)) != from.end(); };
    for (auto &name : from)
      if (auto t = idx.find(name); t != idx.end()) p.allow(i, t->second);
    for (int j = 0; j < (int)p.ink.size(); j++)
      if (auto l = links_.find(p.ink[j].id); l != links_.end() && p.ink[j].kind == place::Ink::Link)
        if (names(l->first) || (names(l->second.a) && names(l->second.b))) p.allow(i, j);
  }
  addFrames(p);
  // each thing's part of the stage: its own, a name its owner's, a link its first end's
  for (auto &k : p.ink) {
    if (k.kind == place::Ink::Group || k.kind == place::Ink::Furniture || k.kind == place::Ink::Frame) continue;
    if (Mark *m = mark(k.id)) k.region = regionOf(*m);
    else if (auto l = links_.find(k.id); l != links_.end())
      if (Mark *a = mark(l->second.a)) k.region = regionOf(*a);
  }
  // reserved screen zones
  for (auto &[name, r] : screenZones()) p.add({place::Ink::Zone, name, name, toRect(r)});
  if (!seqRow_.empty()) // a conversation's lifelines are ink too
    for (auto &id : order_)
      if (Mark *m = mark(id); m && m->positioned && effectiveKind(*m) == "box" && schemaOf(*m) == "sequence") {
        Rectangle b = bodyBounds(*m);
        lineInk(id + "~life", "the lifeline of '" + id + "'", {{m->pos.x, b.y + b.height}, {m->pos.x, seqBottom_}}, idx.count(id) ? idx[id] : -1, -1);
      }
  p.canvas = toRect(toStage({0, 0, (float)W, (float)H}));
  p.stage = toRect(stageRect());
  return p;
}

place::Report Engine::layoutCheck(std::vector<std::string> *messages, std::vector<char> *ghostly) {
  place::Picture p = picture();
  place::Report r = place::check(p);
  if (std::getenv("TUTOR_DUMP_PICTURE")) { // debugging the checker: every ink, its box and links
    for (size_t i = 0; i < p.ink.size(); i++) {
      auto &k = p.ink[i];
      std::fprintf(stderr, "ink %zu kind=%d %-28s box=%.0f,%.0f %.0fx%.0f owner=%d other=%d members=%zu\n", i, (int)k.kind,
                   k.what.c_str(), k.box.x, k.box.y, k.box.w, k.box.h, k.owner, k.other, k.members.size());
    }
  }
  if (messages) {
    auto hidden = [&](int i) { // a hidden thing's body is no ink; its name and its stroke still are
      if (i < 0 || p.ink[i].kind == place::Ink::Furniture || p.ink[i].kind == place::Ink::Zone || p.ink[i].kind == place::Ink::Frame) return false;
      std::string id = p.ink[i].id.substr(0, p.ink[i].id.find('~')); // "p~trail" is p's
      if (Mark *m = mark(id)) return ghost(*m);
      if (auto l = links_.find(id); l != links_.end()) return ghost(l->second);
      return false;
    };
    for (auto &d : r.diags) {
      messages->push_back(place::describe(p, r, d));
      if (ghostly) ghostly->push_back(hidden(d.a) || hidden(d.b));
    }
    // clutter: 3Blue1Brown's scenes end with 3 to 6 things on screen, and he cuts to a new one rather than
    // piling up (docs/3b1b-habits.md). A note for the author, not part of the score.
    int live = 0;
    for (auto &[id, m] : marks_) {
      std::string k = effectiveKind(m);
      if (m.positioned && !ghost(m) && k != "param" && k != "label" && !isAnnotationKind(k) && !sample(m)) live++; // a histogram is one picture
    }
    if (live > 8) {
      messages->push_back(std::to_string(live) + " things on stage at once; a scene reads best with 3 to 6: hide what's done, or start a new scene");
      if (ghostly) ghostly->push_back(false);
    }
  }
  return r;
}

} // namespace mk

namespace mk {

static float easeOutL(float t) { t = std::clamp(t, 0.f, 1.f); return 1 - (1 - t) * (1 - t) * (1 - t); }
static float easeBackL(float t) { return rm::rate::ease_out_back(std::clamp(t, 0.f, 1.f)); }

// ---------------------------------------------------------------- axis furniture
// where the axes put text: the tick numbers under the x axis and left of the y axis, and the titles
// every data view's furniture (each with its own axes)
std::vector<Rectangle> Engine::furniture() {
  std::vector<Rectangle> out = furnitureHere();
  for (auto &[vid, c] : dataCtx_)
    if (vid != curData_) {
      DataScope ds(*this, vid);
      auto more = furnitureHere();
      out.insert(out.end(), more.begin(), more.end());
    }
  return out;
}

std::vector<Rectangle> Engine::furnitureHere() {
  std::vector<Rectangle> out;
  std::string s = schemaNow();
  if (isSpace(s)) { for (auto &[box, t] : spaceTicks()) out.push_back(box); return out; }
  if (!isAxes(s)) return out;
  if (s == "plane") {
    auto ax = findProp(schemaProps_, "axes");
    if (ax && ax->num == 0) return out;
  }
  float y0 = std::clamp(0.f, axes_.ymin, axes_.ymax), x0 = std::clamp(0.f, axes_.xmin, axes_.xmax);
  Vector2 xo = axes_.toScreen(axes_.xmin, y0), yo = axes_.toScreen(x0, axes_.ymin);
  out.push_back({axes_.area.x, xo.y + 8, axes_.area.width + 16, 22});  // x tick numbers (and the arrow)
  out.push_back({yo.x - 46, axes_.area.y - 8, 42, axes_.area.height + 16}); // y tick numbers
  if (auto xl = findProp(schemaProps_, "xlabel"); xl && xl->type == Value::STR) {
    Vector2 p = axes_.toScreen(axes_.xmax, y0), sz = measure(xl->str, 18);
    out.push_back({p.x - sz.x, p.y + 28, sz.x, sz.y});
  }
  if (auto yl = findProp(schemaProps_, "ylabel"); yl && yl->type == Value::STR) {
    Vector2 p = axes_.toScreen(x0, axes_.ymax), sz = measure(yl->str, 18);
    out.push_back({p.x + 14, p.y + 4, sz.x, sz.y});
  }
  return out;
}

// ---------------------------------------------------------------- curve / line geometry
// A curve that leaves its plot (e^x through the top) ends where it leaves, not at the end of its range (far above
// the plot): its name goes there, and so does a pointer aimed at it.
bool Engine::curveEnd(const Mark &m, Vector2 &p) {
  std::vector<Vector2> pts = curvePoints(m);
  DataScope dataScope(*this, dataViewOf(m)); // its own view's plot area
  size_t i = visibleEnd(pts);
  if (i == pts.size()) return false;
  p = pts[i];
  return true;
}

// A shaded area as it is drawn now, in its own view: along the axis, up, back along its curve; and its middle,
// half-way up under the curve, where its name stands. It has no box of its own: asked for one, it used to answer
// with the stage's corner, so a value written `at=` an area stood cut off there and a pointer sent to "this shaded
// area" left for the corner.
bool Engine::regionShape(const Mark &m, std::vector<Vector2> &outline, Vector2 &middle) {
  outline.clear();
  auto of = findProp(m.props, "of");
  Mark *p = of && of->type == Value::STR ? mark(of->str) : nullptr;
  if (!p) return false;
  DataScope dataScope(*this, dataViewOf(m));
  double f = num(m, "from"), t = num(m, "to");
  if (!std::isfinite(f)) f = axes_.xmin;
  if (!std::isfinite(t)) t = axes_.xmax;
  if (t < f) std::swap(f, t);
  double mid = (f + t) / 2, h = pathAt(*p, mid);
  if (!std::isfinite(h)) return false;
  middle = axes_.toScreen((float)mid, (float)(h / 2));
  double a = std::max(f, (double)axes_.xmin), b = std::min(t, (double)axes_.xmax);
  if (b <= a) return true; // out of view: a middle, no outline
  const int kAlong = 48;
  outline.push_back(axes_.toScreen((float)a, 0));
  for (int i = 0; i <= kAlong; i++) {
    double x = a + (b - a) * i / kAlong, y = pathAt(*p, x);
    if (std::isfinite(y)) outline.push_back(axes_.toScreen((float)x, (float)std::clamp(y, (double)axes_.ymin, (double)axes_.ymax)));
  }
  outline.push_back(axes_.toScreen((float)b, 0));
  return true;
}

// screen points of a curve, in the current view: the last one inside the plot
size_t Engine::visibleEnd(const std::vector<Vector2> &pts) {
  const Rectangle &a = axes_.area;
  for (size_t i = pts.size(); i-- > 0;)
    if (pts[i].x >= a.x - 1 && pts[i].x <= a.x + a.width + 1 && pts[i].y >= a.y - 1 && pts[i].y <= a.y + a.height + 1) return i;
  return pts.size();
}

std::vector<Vector2> Engine::curvePoints(const Mark &m) {
  DataScope dataScope(*this, dataViewOf(m));  // its own view's axes, ranges and camera
  if (effectiveKind(m) == "solution") return solutionPoints(m);
  std::vector<Vector2> pts;
  if (isParametric(m)) {
    float t0 = 0, t1 = 6.2831853f;
    if (auto rg = findProp(m.props, "range"); rg && rg->type == Value::LIST && rg->list.size() >= 2) {
      t0 = (float)std::atof(rg->list[0].c_str());
      t1 = (float)std::atof(rg->list[1].c_str());
    }
    for (int i = 0; i <= 400; i++) {
      double px, py;
      if (paramAt(m, t0 + (t1 - t0) * i / 400.0, px, py)) pts.push_back(axes_.toScreen((float)px, (float)py));
    }
    return pts;
  }
  float x0 = axes_.xmin, x1 = axes_.xmax;
  if (auto d = findProp(m.props, "domain"); d && d->type == Value::LIST && d->list.size() >= 2) {
    x0 = std::max(x0, (float)std::atof(d->list[0].c_str()));
    x1 = std::min(x1, (float)std::atof(d->list[1].c_str()));
  }
  return axes_.plot([&](double x) { return pathAt(m, x); }, x0, x1, 360);
}

bool Engine::lineEnds(const Mark &m, Vector2 &A, Vector2 &B, bool &hs) {
  DataScope dataScope(*this, dataViewOf(m));  // its own view's axes, ranges and camera
  bool h1, h2;
  double x1 = num(m, "x1", &h1), y1 = num(m, "y1"), x2 = num(m, "x2", &h2), y2 = num(m, "y2");
  double slope = num(m, "slope", &hs);
  bool extend = findProp(m.props, "extend") && num(m, "extend") != 0;
  if (hs) {
    double px = num(m, "x"), py = num(m, "y");
    x1 = axes_.xmin; y1 = py + slope * (x1 - px);
    x2 = axes_.xmax; y2 = py + slope * (x2 - px);
  } else if (!h1 || !h2) {
    return false;
  } else if (extend && std::fabs(x2 - x1) > 1e-9) {
    double sl = (y2 - y1) / (x2 - x1), ox = x1, oy = y1;
    x1 = axes_.xmin; y1 = oy + sl * (x1 - ox);
    x2 = axes_.xmax; y2 = oy + sl * (x2 - ox);
  } else if (isRay(m) && (x2 != x1 || y2 != y1)) { // on from the point it is drawn through, to the edge of the view
    double dx = x2 - x1, dy = y2 - y1, far = 1e18;
    if (dx != 0) far = std::min(far, ((dx > 0 ? axes_.xmax : axes_.xmin) - x1) / dx);
    if (dy != 0) far = std::min(far, ((dy > 0 ? axes_.ymax : axes_.ymin) - y1) / dy);
    far = std::max(far, 1.0); // never short of that point
    x2 = x1 + dx * far;
    y2 = y1 + dy * far;
  }
  if (!std::isfinite(y1) || !std::isfinite(y2)) return false;
  A = axes_.toScreen((float)x1, (float)y1);
  B = axes_.toScreen((float)x2, (float)y2);
  return true;
}

// ---------------------------------------------------------------- outside text of a mark
std::vector<TextLabel> Engine::markLabels(const Mark &m, bool legacy) {
  std::vector<TextLabel> out = markLabelsAt(m);
  if (legacy || !opt_.newPlacer) return out;
  // the placer moved some of them: same labels, in the same order, at the spots it found
  auto it = labelSlots_.find(m.id);
  if (it == labelSlots_.end() || it->second.size() != out.size()) return out;
  for (size_t i = 0; i < out.size(); i++) {
    const LabelSlot &s = it->second[i];
    if (s.side == -1 || !movableLabel(m, out[i])) continue;
    out[i].at = s.at(); // the glide toward s.box
    out[i].ax = 0;
    out[i].ay = 0;
    out[i].leader = false;
    if (!s.shown) out[i].text.clear();
  }
  return out;
}

std::vector<TextLabel> Engine::markLabelsAt(const Mark &m) {
  DataScope dataScope(*this, dataViewOf(m));  // its own view's axes, ranges and camera
  std::vector<TextLabel> out;
  std::string k = effectiveKind(m), s = schemaOf(m);
  if (!m.positioned || isAnnotationKind(k)) return out; // an annotation draws its own name
  std::string name = displayName(m), mp = magProp(m), cp = catProp(m), cv = catValue(m);
  auto add = [&](const std::string &t, Vector2 at, float size, float ax, float ay, TextLabel::Ink ink,
                 const char *role) -> TextLabel & {
    TextLabel l;
    l.text = t; l.at = at; l.size = size; l.ax = ax; l.ay = ay; l.ink = ink; l.role = role;
    out.push_back(l);
    return out.back();
  };
  auto category = [&](Vector2 at, float ax, float ay) {
    if (!cv.empty()) add(cv, at, 15, ax, ay, TextLabel::Muted, "category").blendKey = cp;
  };

  if (k == "bar" && m.anchorBottom) {
    Rectangle r = bodyBounds(m);
    if (!mp.empty() && num(m, mp) < 0) { // value at the bar's end below zero, name above zero
      add(valueText(m, mp), {m.pos.x, r.y + r.height + 6}, 22, 0.5f, 0, TextLabel::Fg, "value");
      add(name, {m.pos.x, m.pos.y - 8}, 20, 0.5f, 1, TextLabel::Fg, "name");
      category({m.pos.x, m.pos.y - 32}, 0.5f, 1);
      return out;
    }
    if (!mp.empty()) add(valueText(m, mp), {m.pos.x, r.y - 6}, 22, 0.5f, 1, TextLabel::Fg, "value");
    add(name, {m.pos.x, m.pos.y + 10}, 20, 0.5f, 0, TextLabel::Fg, "name");
    category({m.pos.x, m.pos.y + 34}, 0.5f, 0);
    return out;
  }
  if (k == "bar" && isAxes(s)) {
    Rectangle r = bodyBounds(m);
    std::string key = findProp(m.props, "y") ? "y" : mp;
    if (!key.empty() && r.width > 18) add(valueText(m, key), {r.x + r.width / 2, r.y - 4}, 15, 0.5f, 1, TextLabel::Fg, "value");
    return out;
  }
  if (k == "dot") {
    float r = dotRadius(m) * easeBackL(m.appear);
    Vector2 ctr = m.anchorBottom ? Vector2{m.pos.x, m.pos.y - dotRadius(m)} : m.pos;
    if (m.anchorBottom) {
      float y = m.pos.y + 10;
      add(name, {m.pos.x, y}, 20, 0.5f, 0, TextLabel::Fg, "name");
      y += 24;
      if (!mp.empty()) { add(valueText(m, mp), {m.pos.x, y}, 17, 0.5f, 0, TextLabel::Muted, "value"); y += 20; }
      category({m.pos.x, y}, 0.5f, 0);
    } else if (s == "numberline") {
      if (findProp(schemaProps_, "bin") && !findProp(m.props, "label")) return out; // a sample in a histogram: no name
      TextLabel &l = add(name, {ctr.x, ctr.y - r - 8 - m.labelLift}, 17, 0.5f, 1, TextLabel::Fg, "name");
      if (m.labelLift > 0) {
        l.leader = true;
        l.leaderFrom = {ctr.x, ctr.y - r - 2};
        l.leaderTo = {ctr.x, ctr.y - r - 6 - m.labelLift};
      }
    } else if (s == "timeline") { // in time order: alternate above / below, every other pair further out
      int rank = 0;
      for (auto &[oid, o] : marks_)
        if (&o != &m && o.positioned && inDataView(o) && effectiveKind(o) == "dot" && (o.tpos.x < m.tpos.x || (o.tpos.x == m.tpos.x && o.order < m.order))) rank++;
      int i = rank % 2;
      float reach = rank % 4 < 2 ? 64.f : 112.f;
      Vector2 lp{ctr.x, ctr.y + (i ? reach : -reach)};
      TextLabel &l = add(name, lp, 19, 0.5f, i ? 0.f : 1.f, TextLabel::Fg, "name");
      l.leader = true;
      l.leaderFrom = {ctr.x, ctr.y + (i ? r : -r)};
      l.leaderTo = {lp.x, lp.y - (i ? 6 : -6)};
      l.leaderWidth = 1.5f;
      l.leaderAlpha = 0.7f;
      category(lp + Vector2{0, i ? 22.f : -22.f}, 0.5f, i ? 0.f : 1.f);
    } else if (isAxes(s) || isSpace(s)) { // the corner layout found free of other labels and dots
      int q = m.labelQuad;
      add(name, {ctr.x + (q % 2 ? -10.f : 10.f), ctr.y + (q >= 2 ? 10.f : -10.f)}, 17, q % 2 ? 1.f : 0.f,
          q >= 2 ? 0.f : 1.f, TextLabel::Fg, "name");
    } else { // graph
      add(name, {ctr.x, ctr.y + r + 6}, 18, 0.5f, 0, TextLabel::Fg, "name");
    }
    return out;
  }
  if (k == "label" && s == "numberline" && !nlProp_.empty() && findProp(m.props, nlProp_)) { // ▲ mean 62
    add(markerName(m), {m.pos.x, nl_.a.y + 56 + m.labelLift}, 18, 0.5f, 0, TextLabel::Mark, "label"); // a row down beside a close neighbour
    return out;
  }
  if (isSpace(s)) { // a thing in space: its name upright at a projected point (space.cpp)
    Vector2 at;
    float ax, ay;
    if ((findProp(m.props, "label") || findProp(m.props, "name")) && m.appear > 0.6f && spaceName(m, at, ax, ay))
      add(name, at, 19, ax, ay, TextLabel::Mark, "name");
    return out;
  }
  if (!isAxes(s)) return out;
  if (isWorldKind(k)) { // names of shapes in the world
    bool named = findProp(m.props, "label") || findProp(m.props, "name");
    float e = easeOutL(m.appear);
    float ppy = axes_.area.height / std::max(1e-6f, axes_.ymax - axes_.ymin);
    auto S = [&](double x, double y) { return axes_.toScreen((float)x, (float)y); };
    if (k == "circle" && named) {
      Vector2 ctr = S(num(m, "x"), num(m, "y"));
      double r = num(m, "r");
      if (!std::isfinite(r) || r <= 0) r = 0.5;
      add(name, {ctr.x, ctr.y + (float)r * ppy + 8}, 18, 0.5f, 0, TextLabel::Fg, "name");
    } else if (k == "rect" && named) { // inside if it fits, else above
      double x = num(m, "x"), y = num(m, "y"), w = num(m, "w"), h = num(m, "h");
      if (!std::isfinite(w)) w = 1;
      if (!std::isfinite(h)) h = 1;
      Vector2 p0 = S(x - w / 2, y + h / 2), p1 = S(x + w / 2, y - h / 2);
      Rectangle r{p0.x, p0.y, p1.x - p0.x, p1.y - p0.y};
      float sc = 0.8f + 0.2f * e;
      Rectangle rr{r.x + r.width * (1 - sc) / 2, r.y + r.height * (1 - sc) / 2, r.width * sc, r.height * sc};
      if (measure(name, 18).x < rr.width - 8 && rr.height > 26)
        add(name, {rr.x + rr.width / 2, rr.y + rr.height * 0.42f}, 18, 0.5f, 0.5f, TextLabel::Fg, "name").role = "inside";
      else
        add(name, {rr.x + rr.width / 2, rr.y - 6}, 18, 0.5f, 1, TextLabel::Fg, "name");
    } else if (k == "polygon" && named) {
      auto p = listNums(m, "pts");
      Vector2 ctr{0, 0};
      int n = 0;
      for (size_t i = 0; i + 1 < p.size(); i += 2, n++) ctr += S(p[i], p[i + 1]);
      if (n >= 2) add(name, ctr * (1.f / n), 18, 0.5f, 0.5f, TextLabel::Fg, "name").role = "inside";
    } else if (k == "angle") { // its name, or its size in degrees, on the bisector
      auto p = listNums(m, "pts");
      if (p.size() >= 6) {
        Vector2 v = S(p[0], p[1]), A = S(p[2], p[3]), B = S(p[4], p[5]);
        float ta = std::atan2(A.y - v.y, A.x - v.x), tb = std::atan2(B.y - v.y, B.x - v.x);
        float d = tb - ta;
        while (d > 3.14159265f) d -= 6.2831853f;
        while (d < -3.14159265f) d += 6.2831853f;
        float deg = std::fabs(d) * 57.29578f, rad = 42, mid = ta + d / 2;
        add(named ? name : fmtNum(std::round(deg)) + "°", {v.x + std::cos(mid) * (rad + 22), v.y + std::sin(mid) * (rad + 22)},
            18, 0.5f, 0.5f, TextLabel::Mark, "name");
      }
    } else if (k == "vector" && named && e > 0.6f) { // past the tip
      Vector2 s0, e1;
      if (vectorEnds(m, s0, e1)) {
        Vector2 dir = norm(e1 - s0);
        add(name, e1 + Vector2{dir.y * 14 + dir.x * 10, -dir.x * 14 + dir.y * 10}, 19, 0.5f, 0.5f, TextLabel::Mark, "name");
      }
    }
    return out;
  }
  if (isFieldKind(k)) { // a field's name: a legend in the top-left corner of the axes, one line per field
    int idx = 0;
    for (auto &id : order_) {
      if (id == m.id) break;
      if (Mark *o = mark(id); o && isFieldKind(effectiveKind(*o)) && findProp(o->props, "label") && opacityOf(*o) > 0.3f) idx++;
    }
    if (findProp(m.props, "label") && opacityOf(m) > 0.3f) add(name, {axes_.area.x + 16, axes_.area.y + 34 + idx * 26.f}, 19, 0, 0, TextLabel::Mark, "name");
    return out;
  }
  if (isCurveKind(k) && m.appear > 0.95f) {
    Vector2 e;
    if (!curveEnd(m, e)) return out; // nothing of it is in view
    if (isParametric(m) || k == "solution") {
      add(name, e + Vector2{8, -8}, 19, 0, 1, TextLabel::Mark, "name");
    } else {
      e.y = std::clamp(e.y, axes_.area.y + 10, axes_.area.y + axes_.area.height - 10);
      add(name, e + Vector2{-6, -8}, 19, 1, 1, TextLabel::Mark, "name");
    }
    return out;
  }
  if (k == "region") {
    auto of = findProp(m.props, "of");
    Mark *p = of ? mark(of->str) : nullptr;
    if (!p) return out;
    double f = num(m, "from"), t = num(m, "to");
    if (!std::isfinite(f)) f = axes_.xmin;
    if (!std::isfinite(t)) t = axes_.xmax;
    double mid = (f + t) / 2;
    std::string label = name;
    if (!mp.empty()) label += " " + valueText(m, mp);
    if (std::fabs(t - f) > (axes_.xmax - axes_.xmin) * 0.06)
      add(label, axes_.toScreen((float)mid, (float)(pathAt(*p, mid) / 2)), 17, 0.5f, 0.5f, TextLabel::Fg, "name");
    return out;
  }
  if (k == "line" || k == "arrow") {
    Vector2 A, B;
    bool hs;
    if (!lineEnds(m, A, B, hs)) return out;
    Vector2 L = B; // near the visible end
    L.x = std::clamp(L.x, axes_.area.x + 40, axes_.area.x + axes_.area.width - 10);
    L.y = std::clamp(L.y, axes_.area.y + 20, axes_.area.y + axes_.area.height - 10);
    std::string label = name;
    // the slope, unless the name already gives it ("slope -2", "tangent: 1.5")
    bool says = name.find("slope") != std::string::npos || std::any_of(name.begin(), name.end(), [](char c) { return std::isdigit((unsigned char)c); });
    if (hs && !says) label += "  slope " + valueText(m, "slope");
    add(label, L + Vector2{-8, -8}, 17, 1, 1, TextLabel::Mark, "name");
  }
  return out;
}

// a vector's tail (at=<thing>, its side, or x y) and tip (dx dy, to=[x,y] or to=<thing>), on screen
bool Engine::vectorEnds(const Mark &m, Vector2 &s0, Vector2 &e1) {
  DataScope dataScope(*this, dataViewOf(m));  // its own view's axes, ranges and camera
  float ppx = axes_.area.width / std::max(1e-6f, axes_.xmax - axes_.xmin);
  float ppy = axes_.area.height / std::max(1e-6f, axes_.ymax - axes_.ymin);
  double sx = num(m, "x"), sy = num(m, "y");
  const Value *at = findProp(m.props, "at");
  Rectangle box;
  if (at && at->type == Value::STR && anchorBox(at->str, box)) {
    s0 = {box.x + box.width / 2, box.y + box.height / 2};
    if (const Value *sd = findProp(m.props, "side"); sd && sd->type == Value::STR) {
      if (sd->str == "left") s0.x = box.x;
      if (sd->str == "right") s0.x = box.x + box.width;
      if (sd->str == "top") s0.y = box.y;
      if (sd->str == "bottom") s0.y = box.y + box.height;
    }
  } else if (std::isfinite(sx) && std::isfinite(sy)) {
    s0 = axes_.toScreen((float)sx, (float)sy);
  } else {
    return false;
  }
  const Value *to = findProp(m.props, "to");
  if (to && to->type == Value::LIST && to->list.size() >= 2) {
    auto t = listNums(m, "to");
    e1 = axes_.toScreen((float)t[0], (float)t[1]);
  } else if (to && to->type == Value::STR && anchorBox(to->str, box)) {
    e1 = {box.x + box.width / 2, box.y + box.height / 2};
  } else {
    double dx = num(m, "dx"), dy = num(m, "dy");
    if (!std::isfinite(dx)) dx = 0;
    if (!std::isfinite(dy)) dy = 0;
    e1 = {s0.x + (float)dx * ppx, s0.y - (float)dy * ppy};
  }
  return true;
}

Rectangle Engine::labelBox(const TextLabel &t) {
  Vector2 sz = measure(t.text, t.size);
  return {t.at.x - sz.x * t.ax, t.at.y - sz.y * t.ay, sz.x, sz.y};
}

// ---------------------------------------------------------------- link geometry
LinkGeom Engine::linkGeometry(const Link &l, bool legacy) {
  LinkGeom g = linkGeometryAt(l);
  if (!legacy && opt_.newPlacer && g.ok)
    if (auto it = linkSlots_.find(l.id); it != linkSlots_.end() && it->second.side != -1)
      g.mid = {it->second.at().x + it->second.box.width / 2, it->second.at().y + it->second.box.height / 2};
  return g;
}

std::string Engine::linkLabel(const Link &l) {
  std::string t;
  // label=…, else the properties
  if (auto v = findProp(l.props, "label"); v && v->type == Value::STR) {
    t = written(v->str);
    // a named value: label="w₁₁" w=0.5 reads "w₁₁ = 0.5", and the number follows a morph
    // (a label that already says "= …" is complete)
    if (t.find('=') == std::string::npos)
      for (auto &p : l.props)
        if (p.key != "label" && p.key != "color" && p.key != "bend" && p.key != "opacity" && p.val.isNumeric()) { t += " = " + fmtNum(num(p.val)); break; }
  } else
    for (auto &p : l.props) {
      if (p.key == "color" || p.key == "opacity" || p.key == "bend") continue; // style, not content
      if (!t.empty()) t += "  ";
      if (p.val.type == Value::STR) t += p.val.str;
      else t += p.key + " " + (p.val.isNumeric() ? fmtNum(num(p.val)) : p.val.markup());
    }
  if (l.kind == "similar") t = t.empty() ? "≈" : "≈ " + t;
  if (l.kind == "equals") t = t.empty() ? "=" : "= " + t;
  return t;
}

LinkGeom Engine::linkGeometryAt(const Link &l) {
  LinkGeom g;
  Rectangle ra, rb;
  Mark *ma = mark(l.a), *mb = mark(l.b);
  auto boundsOf = [&](const std::string &id, Mark *m, Rectangle &out) {
    if (m) { if (!m->positioned) return false; out = bodyBounds(*m); return true; }
    auto gr = groups_.find(id);
    if (gr == groups_.end()) return false;
    out = groupBounds(gr->second);
    return out.width > 0;
  };
  if (!boundsOf(l.a, ma, ra) || !boundsOf(l.b, mb, rb)) return g;
  g.ok = true;
  g.label = linkLabel(l);

  if (auto row = seqRow_.find(l.id); row != seqRow_.end() && ma && mb) { // a message: across, on its own row
    float y = row->second, xa = ma->pos.x, xb = mb->pos.x;
    if (l.a == l.b) { // to itself: out and back
      for (int i = 0; i <= 12; i++) {
        float t = i / 12.f;
        g.line.push_back({xa + std::sin(t * 3.14159f) * 34, y - 10 + t * 20});
      }
    } else {
      float d = xb > xa ? 1 : -1;
      g.line = {{xa + d * 4, y}, {xb - d * 6, y}};
    }
    g.pa = g.line.front();
    g.pb = g.line.back();
    g.mid = {(g.pa.x + g.pb.x) / 2 + (l.a == l.b ? 40 : 0), y - 14};
    g.labelT0 = 0.3f; g.labelT1 = 0.7f;
    return g;
  }
  if (l.a == l.b) { // to itself (a state that stays, a retry): a loop over its top edge
    float cx = ra.x + ra.width / 2, top = ra.y, s = std::min(ra.width * 0.25f, 22.f);
    Vector2 p0{cx + s, top}, c1{cx + s + 26, top - 58}, c2{cx - s - 26, top - 58}, p1{cx - s, top};
    for (int i = 0; i <= 24; i++) {
      float t = i / 24.f, u = 1 - t;
      g.line.push_back(p0 * (u * u * u) + c1 * (3 * u * u * t) + c2 * (3 * u * t * t) + p1 * (t * t * t));
    }
    g.pa = p0;
    g.pb = p1;
    g.mid = {cx, top - 58};
    return g;
  }
  g.overBars = ma && mb && ma->anchorBottom && mb->anchorBottom && effectiveKind(*ma) == "bar" && effectiveKind(*mb) == "bar";
  if (g.overBars) {
    // between things on a baseline: an arc over the top, both ends one height above the taller mark,
    // so the arc never cuts through value labels
    float y = std::min(std::min(ra.y, ma->pos.y), std::min(rb.y, mb->pos.y)) - 40;
    g.pa = {ra.x + ra.width / 2, y};
    g.pb = {rb.x + rb.width / 2, y};
    g.bend = (g.pb.x >= g.pa.x ? 1 : -1) * std::clamp(std::fabs(g.pb.x - g.pa.x) * 0.4f, 40.f, 120.f);
    g.mid = arcPoint(g.pa, g.pb, g.bend, 0.5f) - Vector2{0, 16};
  } else if (auto rt = linkRoute_.find(l.id); rt != linkRoute_.end() && !rt->second.back &&
                                                (rt->second.down ? rb.y > ra.y + ra.height : rb.x > ra.x + ra.width)) {
    // laid out by the flow: from the source's right side (a tree: its bottom), through the gaps, into the
    // target's left side (top)
    const LinkRoute &r = rt->second;
    std::vector<place::Vec> pts{r.down ? place::Vec{ra.x + ra.width / 2 + r.portA, ra.y + ra.height + 6}
                                       : place::Vec{ra.x + ra.width + 6, ra.y + ra.height / 2 + r.portA}};
    for (auto &v : r.via) pts.push_back({v.x, v.y});
    pts.push_back(r.down ? place::Vec{rb.x + rb.width / 2 + r.portB, rb.y - 6} : place::Vec{rb.x - 6, rb.y + rb.height / 2 + r.portB});
    for (auto &q : place::smoothRoute(pts, 12, r.down)) g.line.push_back({q.x, q.y});
    g.pa = g.line.front();
    g.pb = g.line.back();
    g.labelT1 = 1.f / (pts.size() - 1); // its label sits in the first gap, whose width was made for it
    g.mid = g.line[g.line.size() / (2 * (pts.size() - 1))];
    return g;
  } else {
    Vector2 ca{ra.x + ra.width / 2, ra.y + ra.height / 2}, cb{rb.x + rb.width / 2, rb.y + rb.height / 2};
    Vector2 pa = rectEdgePoint(ra, cb), pb = rectEdgePoint(rb, ca);
    if (ma && effectiveKind(*ma) == "dot") pa = ca + norm(cb - ca) * (ra.width / 2);
    if (mb && effectiveKind(*mb) == "dot") pb = cb + norm(ca - cb) * (rb.width / 2);
    Vector2 d = norm(pb - pa);
    g.pa = pa + d * 6.f;
    g.pb = pb - d * 6.f;
    // bend=… curves a link; a link with a partner running the other way bends on its own
    if (auto bv = findProp(l.props, "bend")) g.bend = (float)num(*bv);
    else
      for (auto &[oid, o] : links_)
        if (o.a == l.b && o.b == l.a && oid != l.id) { g.bend = 34; break; }
    // against the flow (a cycle): an arc clear of the row it spans
    if (auto rt = linkRoute_.find(l.id); rt != linkRoute_.end() && rt->second.back && !findProp(l.props, "bend")) {
      g.bend = std::max(std::max(40.f, g.bend), std::min(90.f, 0.3f * std::fabs(cb.x - ca.x))); // just clear of its row
      // bowed to whichever side crosses fewer other things (a return wire stays out of the next lane)
      auto crossings = [&](float bend) {
        int n = 0;
        for (auto &[oid, o] : marks_) {
          if (oid == l.a || oid == l.b || !o.positioned || effectiveKind(o) != "box") continue;
          Rectangle r = bodyBounds(o);
          for (int i = 1; i < 24; i++) if (CheckCollisionPointRec(arcPoint(g.pa, g.pb, bend, i / 24.f), r)) { n++; break; }
        }
        for (auto &[gid, gr] : groups_) {
          if (std::find(gr.members.begin(), gr.members.end(), l.a) != gr.members.end()) continue; // its own lane
          Rectangle r = groupBounds(gr, 0, false);
          for (int i = 1; i < 24; i++) if (CheckCollisionPointRec(arcPoint(g.pa, g.pb, bend, i / 24.f), r)) { n += 2; break; }
        }
        Rectangle S = stageRect();
        for (int i = 1; i < 24; i++) if (!CheckCollisionPointRec(arcPoint(g.pa, g.pb, bend, i / 24.f), S)) { n += 3; break; }
        return n;
      };
      if (crossings(-g.bend) < crossings(g.bend)) g.bend = -g.bend;
    }
    g.mid = std::fabs(g.bend) > 0.5f ? arcPoint(g.pa, g.pb, g.bend, 0.5f) : lerp(g.pa, g.pb, 0.5f);
  }
  if (std::fabs(g.bend) > 0.5f)
    for (int i = 0; i <= 24; i++) g.line.push_back(arcPoint(g.pa, g.pb, g.bend, i / 24.f));
  else
    g.line = {g.pa, g.pb};
  return g;
}

} // namespace mk

namespace mk {

// A label being crossed by a line for more than a moment stops being sticky: it was a passing line only if it passed.
float Engine::stickyFor(const std::string &key) {
  auto it = crossedSince_.find(key);
  return it == crossedSince_.end() || clock_ - it->second < 0.6f ? 130.f : 0.f;
}

// A line that sweeps past lies differently across a name from frame to frame; one that has stopped there does
// not (nor does one still being drawn further on, once it is through the name).
bool Engine::settledFor(const std::string &key) {
  if (!opt_.features.names) return false;
  auto it = crossedAs_.find(key);
  return it != crossedAs_.end() && clock_ - it->second.since >= 0.3f;
}

// Which labels the placer may move. Names beside dots on axes and graphs, curve and line names,
// vector names and the outside names of shapes: the ones fixed offsets put on top of each other.
// Bar names under their baseline, number-line and timeline labels keep their schema's place.
bool Engine::movableLabel(const Mark &m, const TextLabel &l) {
  std::string k = effectiveKind(m), s = schemaOf(m);
  // Names that used to stand where their kind puts them, whatever lay there (Features::names): a name inside a
  // shape (over the axis numbers through it), a shaded area's (under its own curve where the area is thin), a
  // dot's on a number line (under the next dot of its stack). They are the placer's now, their old spot first.
  bool more = opt_.features.names;
  if (l.role == "inside") return more && (k == "rect" || k == "polygon");
  if (k == "region") return more;
  if (k == "dot" && s == "numberline") return more && !m.anchorBottom;
  if (k == "dot") return !m.anchorBottom && (isAxes(s) || isSpace(s) || s == "graph");
  if (isSpace(s)) return k != "grid"; // in space: around where its name belongs (labelSpots)
  if (isCurveKind(k) || k == "line" || k == "arrow") return true;
  if (k == "vector" || k == "circle" || k == "rect") return true;
  return false;
}

// One frame of label placement: what's in the way, what wants a place, then where each label goes and how it
// glides there. The order things enter the world matters: requests name obstacles and strokes by index.
struct Engine::LabelPass {
  place::LabelWorld world;
  std::map<std::string, int> obstacle; // a thing's index among the obstacles: its own label may sit on it
  std::vector<place::LabelReq> reqs;
  struct Who { std::string id; size_t index; bool link; Vector2 anchor; }; // what each request is for
  std::vector<Who> who;
  std::string key(size_t i) const { return who[i].link ? "link:" + who[i].id : who[i].id + "#" + std::to_string(who[i].index); }
};

static place::Rect R(Rectangle r) { return {r.x, r.y, r.width, r.height}; }

// things are obstacles (a label may sit on its own thing); areas and group outlines are strokes
void Engine::labelObstacles(LabelPass &lp) {
  for (auto &id : order_) {
    Mark *m = mark(id);
    if (!m || !m->positioned || alphaOf(*m) < 0.05f || standsAside(*m)) continue;
    std::string k = effectiveKind(*m);
    if (isSpace(schemaOf(*m)) && k != "dot") { // in space: a surface or a plane is ground; a vector's or a curve's line is a stroke
      DataScope ds(*this, dataViewOf(*m));
      std::vector<place::Vec> line;
      for (auto &q : spaceStroke(*m)) line.push_back({q.x, q.y});
      if (line.size() > 1) lp.world.strokes.push_back(line);
      continue;
    }
    if (k == "path" || k == "region" || k == "line" || k == "arrow" || k == "param" || k == "grid" || k == "vector") continue;
    if (isFieldKind(k) || k == "solution") continue;
    if (k == "rect" || k == "circle" || k == "polygon" || k == "angle") { // an area: names may sit inside it, not on its edge
      std::vector<place::Vec> line;
      for (auto &q : shapeOutline(*m)) line.push_back({q.x, q.y});
      lp.world.strokes.push_back(line);
      continue;
    }
    Rectangle b = bodyBounds(*m);
    if (b.width <= 0 || b.height <= 0) continue;
    lp.obstacle[id] = (int)lp.world.obstacles.size();
    lp.world.obstacles.push_back(R(b));
  }
  for (auto &[gid, g] : groups_) { // a group's outline is a stroke: names sit inside or outside it, not on it
    Rectangle r = groupBounds(g);
    for (float d : {-4.f, 4.f}) // a little air either side of the drawn line
      if (r.width > 0) lp.world.strokes.push_back({{r.x - d, r.y - d}, {r.x + r.width + d, r.y - d}, {r.x + r.width + d, r.y + r.height + d}, {r.x - d, r.y + r.height + d}, {r.x - d, r.y - d}});
  }
}

// where a thing's label may go, by kind: beside a dot, near a curve's end, by a line's far end or middle
void Engine::labelSpots(const Mark &m, const std::string &k, const std::vector<Vector2> &stroke, Rectangle box, bool inside, place::LabelReq &r) {
  using S = place::Side;
  auto spot = [&](Rectangle a) { r.anchor = R(a); };
  if (isSpace(schemaOf(m)) && k != "dot") { // in space: around where its name belongs (a tip, an end, a shape's top), or along its line
    Vector2 at;
    float ax, ay;
    if (!spaceName(m, at, ax, ay)) at = {box.x + box.width / 2, box.y + box.height / 2};
    spot({at.x - 4, at.y - 4, 8, 8});
    r.sides = {S::NE, S::NW, S::SE, S::SW, S::E, S::W, S::N, S::S};
    for (float f : {0.75f, 0.5f, 0.25f})
      if (stroke.size() > 1) {
        Vector2 q = stroke[std::min(stroke.size() - 1, (size_t)(f * (stroke.size() - 1)))];
        r.along.push_back({q.x, q.y - box.height / 2 - 10});
        r.along.push_back({q.x, q.y + box.height / 2 + 10});
      }
    return;
  }
  if (k == "dot" && schemaOf(m) == "numberline") { // over its dot; beside it when the next dot of its stack is there
    spot(bodyBounds(m));
    r.sides = {S::N, S::E, S::W, S::NE, S::NW};
  } else if (k == "region") { // in the area, at half its height; where the area is too thin for that, just over its curve
    Vector2 c{box.x + box.width / 2, box.y + box.height / 2};
    float ground = axes_.toScreen(0, 0).y, top = 2 * c.y - ground, out = top <= ground ? -1.f : 1.f; // the curve, at the area's middle
    spot({c.x - 3, top - 3, 6, 6});
    r.spots = {{c.x, c.y}, {c.x, top + out * (box.height / 2 + 10)}};
    r.sides = out < 0 ? std::vector<S>{S::N, S::NE, S::NW, S::E, S::W} : std::vector<S>{S::S, S::SE, S::SW, S::E, S::W};
  } else if (k == "dot") {
    spot(bodyBounds(m));
    r.sides = isAxes(schemaOf(m)) || isSpace(schemaOf(m)) ? std::vector<S>{S::NE, S::NW, S::SE, S::SW, S::E, S::W, S::N, S::S}
                                  : std::vector<S>{S::S, S::N, S::E, S::W, S::SE, S::SW, S::NE, S::NW};
  } else if (isCurveKind(k) && !stroke.empty()) { // near where the curve visibly ends (inside the axes), above or below it
    size_t end = visibleEnd(stroke);
    if (end == stroke.size()) end = stroke.size() - 1; // nothing in view: its last point, clamped below
    Vector2 e = stroke[end];
    e.x = std::clamp(e.x, axes_.area.x, axes_.area.x + axes_.area.width);
    e.y = std::clamp(e.y, axes_.area.y + 10, axes_.area.y + axes_.area.height - 10);
    spot({e.x - 3, e.y - 3, 6, 6});
    r.sides = {S::NW, S::SW, S::N, S::S, S::W, S::NE, S::SE};
    for (float f : {0.92f, 0.82f, 0.7f}) { // or a little back along its visible part
      Vector2 q = stroke[(size_t)(f * end)];
      r.along.push_back({q.x, q.y - box.height / 2 - 10});
      r.along.push_back({q.x, q.y + box.height / 2 + 10});
    }
  } else if ((k == "line" || k == "arrow" || k == "vector") && stroke.size() == 2) { // by its far end, or its middle
    Vector2 e = stroke[1];
    bool tangent = false;
    if (k == "line" && findProp(m.props, "slope")) { // a line through a point (a tangent): its name stays near
      bool hx, hy;                                    // that point, a fixed way along it, so it rides the line
      double px = num(m, "x", &hx), py = num(m, "y", &hy);
      Vector2 d = stroke[1] - stroke[0];
      float dl = len(d);
      if (hx && hy && dl > 1) {
        if (d.x < 0) d = d * -1.f;
        e = axes_.toScreen((float)px, (float)py) + d * (120.f / dl);
        tangent = true;
      }
    }
    if (k != "vector" && !tangent) { // a line's far end can be off the axes: use where it leaves them
      e.x = std::clamp(e.x, axes_.area.x + 40, axes_.area.x + axes_.area.width - 10);
      e.y = std::clamp(e.y, axes_.area.y + 20, axes_.area.y + axes_.area.height - 10);
    }
    spot({e.x - 4, e.y - 4, 8, 8});
    r.sides = {S::NE, S::NW, S::SE, S::SW, S::E, S::W, S::N, S::S};
    if (k == "vector" && opt_.features.names) { // first, beside its tip, on either hand: the two spots that turn with
      Vector2 d = stroke[1] - stroke[0];        // the arrow (round a swinging arrow a compass side hops), and that a
      if (float dl = len(d); dl > 1) {          // longer arrow along the same line does not run through
        d = d * (1.f / dl);
        Vector2 n{d.y, -d.x};
        float reach = std::fabs(n.x) * box.width / 2 + std::fabs(n.y) * box.height / 2 + 6;
        for (float hand : {1.f, -1.f}) r.spots.push_back({e.x + d.x * 4 + n.x * hand * reach, e.y + d.y * 4 + n.y * hand * reach});
      }
    }
    Vector2 mid = lerp(stroke[0], stroke[1], 0.5f);
    r.along = {{mid.x, mid.y - box.height / 2 - 10}, {mid.x, mid.y + box.height / 2 + 10}};
    if (tangent) { // further along the line, either way, above or below it
      Vector2 d = stroke[1] - stroke[0];
      d = d * (1.f / std::max(1.f, len(d)));
      if (d.x < 0) d = d * -1.f;
      Vector2 c0 = e - d * 120.f;
      r.along.clear();
      for (float dist : {180.f, -150.f, 250.f, -220.f})
        for (float side : {-1.f, 1.f}) {
          Vector2 q = c0 + d * dist;
          r.along.push_back({q.x, q.y + side * (box.height / 2 + 12)});
        }
    }
  } else {
    Rectangle b = bodyBounds(m);
    spot(b);
    r.sides = {S::S, S::N, S::E, S::W};
    if (inside) { // a shape's name: inside it where that is clear (its middle, a half, a quarter), else outside
      r.sides = {S::N, S::S, S::E, S::W};
      r.spots = {{box.x + box.width / 2, box.y + box.height / 2}};
      bool half = k == "rect" && box.height < b.height / 2 - 8, quarter = half && box.width < b.width / 2 - 8;
      if (half) for (float fy : {0.25f, 0.75f}) r.spots.push_back({b.x + b.width / 2, b.y + b.height * fy});
      if (quarter)
        for (float fy : {0.25f, 0.75f})
          for (float fx : {0.25f, 0.75f}) r.spots.push_back({b.x + b.width * fx, b.y + b.height * fy});
    }
  }
}

// every movable name of every thing; fixed names are obstacles, and curves, lines and trails are strokes
void Engine::markLabelRequests(LabelPass &lp) {
  auto thin = [](const std::vector<Vector2> &pts) {
    std::vector<place::Vec> o;
    for (size_t i = 0; i < pts.size(); i += 8) o.push_back({pts[i].x, pts[i].y});
    if (!pts.empty()) o.push_back({pts.back().x, pts.back().y});
    return o;
  };
  for (auto &id : order_) {
    Mark *m = mark(id);
    if (!m || !m->positioned || alphaOf(*m) < 0.05f) continue;
    DataScope ds(*this, dataViewOf(*m)); // its own plot's axes
    std::string k = effectiveKind(*m);
    std::vector<Vector2> stroke;
    if (isAxes(schemaOf(*m))) {
      if (isCurveKind(k)) stroke = curvePoints(*m);
      else if (k == "line" || k == "arrow") { Vector2 A, B; bool hs; if (lineEnds(*m, A, B, hs)) stroke = {A, B}; }
      else if (k == "vector") { Vector2 a, b; if (vectorEnds(*m, a, b)) stroke = {a, b}; }
    }
    bool aside = standsAside(*m); // a ghost: nothing keeps off it, and its name is placed last
    if (!stroke.empty() && !aside) lp.world.strokes.push_back(thin(stroke));
    if (isSpace(schemaOf(*m)) && k != "dot") stroke = spaceStroke(*m); // for its name's spots (labelObstacles made it a stroke)
    if (!aside && findProp(m->props, "trail") && (isAxes(schemaOf(*m)) || isSpace(schemaOf(*m)))) { // labels keep off trails too
      std::vector<place::Vec> tl;
      for (auto &q : trailLine(*m)) tl.push_back({q.x, q.y});
      if (tl.size() > 1) lp.world.strokes.push_back(tl);
    }
    auto labels = markLabelsAt(*m);
    for (size_t i = 0; i < labels.size(); i++) {
      const TextLabel &l = labels[i];
      if (l.text.empty()) continue;
      Rectangle box = labelBox(l);
      if (!movableLabel(*m, l)) {
        if (!aside) lp.world.obstacles.push_back(R(box));
        continue;
      }
      place::LabelReq r;
      r.anchor = R(box);
      r.size = {box.width, box.height};
      r.priority = aside ? 0 : !focus_.empty() && baseId(focus_) == id ? 3 : 2; // a ghost's name: after all others, and only where it is clean
      labelSpots(*m, k, stroke, box, l.role == "inside", r);
      if (auto it = lp.obstacle.find(id); it != lp.obstacle.end()) r.owner = it->second;
      if (auto s = labelSlots_.find(id); s != labelSlots_.end() && i < s->second.size()) { r.prevSide = s->second[i].side; r.prevFar = s->second[i].far; }
      // a line sweeping past costs 120: the label rides it out instead of jumping, but only for a moment
      r.sticky = stickyFor(id + "#" + std::to_string(i));
      r.settled = settledFor(id + "#" + std::to_string(i));
      lp.reqs.push_back(r);
      lp.who.push_back({id, i, false, {r.anchor.x, r.anchor.y}});
    }
  }
}

// a link's label: on the link if there's room (a little along it), beside its middle if not; never inside a
// group that doesn't hold both its ends
void Engine::linkLabelRequests(LabelPass &lp) {
  for (auto &id : order_) {
    auto lt = links_.find(id);
    if (lt == links_.end() || alphaOf(lt->second) < 0.05f) continue;
    const Link &l = lt->second;
    LinkGeom g = linkGeometryAt(l);
    if (!g.ok) continue;
    bool aside = standsAside(l);
    if (!aside) {
      std::vector<place::Vec> line;
      for (auto &q : g.line) line.push_back({q.x, q.y});
      lp.world.strokes.push_back(line);
    }
    if (g.label.empty()) continue;
    place::LabelReq r;
    if (!aside) r.ownStroke = (int)lp.world.strokes.size() - 1;
    Vector2 sz = measure(g.label, 18);
    r.size = {sz.x + 12, sz.y + 6};
    for (auto &[gid, gr] : groups_) {
      auto in = [&](const std::string &e) { return std::find(gr.members.begin(), gr.members.end(), e) != gr.members.end(); };
      if (Rectangle b = groupBounds(gr); b.width > 0 && !(in(l.a) && in(l.b))) r.foreign.push_back(R(b));
    }
    auto at = [&](float t) {
      t = g.labelT0 + t * (g.labelT1 - g.labelT0);
      if (g.line.size() < 2) return Vector2{g.mid.x, g.mid.y};
      float f = t * (g.line.size() - 1);
      size_t i0 = std::min((size_t)f, g.line.size() - 2);
      return lerp(g.line[i0], g.line[i0 + 1], f - i0);
    };
    // many links into one thing: stagger their labels along the links, so they don't stack in one
    // column near the middle where the links converge
    int n = 0, k = 0;
    for (auto &oid : order_)
      if (auto o = links_.find(oid); o != links_.end() && o->second.b == l.b && alphaOf(o->second) >= 0.05f) {
        if (oid == id) k = n;
        n++;
      }
    float t0 = n >= 3 ? 0.22f + 0.5f * k / (n - 1) : 0.5f;
    if (linkRoute_.count(id)) { // a routed link stands apart from its siblings near its own end
      int outs = 0;
      for (auto &[oid, o] : links_) outs += o.a == l.a && alphaOf(o) >= 0.05f;
      t0 = outs > n ? 0.7f : n > 1 ? 0.3f : 0.5f;
    }
    Vector2 mid = at(t0);
    r.anchor = {mid.x - 2, mid.y - 2, 4, 4};
    for (float t : {t0, t0 - 0.08f, t0 + 0.08f, 0.5f, 0.35f, 0.65f}) {
      Vector2 q = at(std::clamp(t, 0.15f, 0.85f));
      r.along.push_back({q.x, q.y});
    }
    r.priority = aside ? 0 : 1;
    r.sides = {place::Side::C, place::Side::N, place::Side::S, place::Side::E, place::Side::W};
    if (auto s = linkSlots_.find(id); s != linkSlots_.end()) { r.prevSide = s->second.side; r.prevFar = s->second.far; }
    r.sticky = stickyFor("link:" + id);
    r.settled = settledFor("link:" + id);
    lp.reqs.push_back(r);
    lp.who.push_back({id, 0, true, mid});
  }
}

// where the labels went: which a line crosses now (and since when), and each one's glide to its new spot
void Engine::keepLabels(const LabelPass &lp, const std::vector<place::LabelOut> &out, float dt) {
  std::vector<place::Seg> segs;
  for (auto &st : lp.world.strokes) for (size_t k = 1; k < st.size(); k++) segs.push_back({st[k - 1], st[k]});
  for (size_t i = 0; i < out.size(); i++) { // stickiness only bridges a passing line
    bool crossed = false;
    float shape = 0; // where the crossing lines lie inside the label, seen from it
    const place::Rect &box = out[i].box;
    place::Seg in;
    if (out[i].shown)
      for (auto &sg : segs)
        if (place::hits(sg, place::inflate(box, -2), &in)) {
          crossed = true;
          shape += (in.a.x - box.x) + 3 * (in.a.y - box.y) + 7 * (in.b.x - box.x) + 13 * (in.b.y - box.y);
        }
    if (!crossed) { crossedSince_.erase(lp.key(i)); crossedAs_.erase(lp.key(i)); continue; }
    if (!crossedSince_.count(lp.key(i))) crossedSince_[lp.key(i)] = clock_;
    Crossing &as = crossedAs_[lp.key(i)];
    if (std::fabs(as.shape - shape) > 1) as = {shape, clock_};
  }
  // glide to the new spots (critically damped springs: a side change is a short move, not a jump)
  bool snap = opt_.instant || dt <= 0 || dt >= 0.5f;
  std::map<std::string, std::vector<LabelSlot>> slots;
  std::map<std::string, LabelSlot> lslots;
  for (size_t i = 0; i < out.size(); i++) {
    const auto &w = lp.who[i];
    LabelSlot s;
    s.box = {out[i].box.x, out[i].box.y, out[i].box.w, out[i].box.h};
    s.side = out[i].side;
    s.far = out[i].far;
    s.shown = out[i].shown;
    s.anchor = w.anchor;
    const LabelSlot *prev = nullptr;
    if (w.link) {
      if (auto it = linkSlots_.find(w.id); it != linkSlots_.end() && it->second.side != -1) prev = &it->second;
    } else if (auto it = labelSlots_.find(w.id); it != labelSlots_.end() && w.index < it->second.size() && it->second[w.index].side != -1) {
      prev = &it->second[w.index];
    }
    float ox = s.box.x - s.anchor.x, oy = s.box.y - s.anchor.y; // where it should sit, relative to its thing
    if (prev && !snap) {
      s.x = prev->x;
      s.y = prev->y;
      s.x.step(ox, 0.08f, dt);
      s.y.step(oy, 0.08f, dt);
    } else {
      s.x = {ox, 0};
      s.y = {oy, 0};
    }
    if (w.link) { lslots[w.id] = s; continue; }
    auto &v = slots[w.id];
    if (size_t n = markLabelsAt(*mark(w.id)).size(); v.size() < n) v.resize(n);
    v[w.index] = s;
    if (int was = lp.reqs[i].prevSide; was != -1 && was != out[i].side) {
      labelFlips++;
      if (flipLog.size() < 40) {
        char b[96];
        std::snprintf(b, sizeof b, "%.1fs %s#%zu %d->%d", clock_, w.id.c_str(), w.index, was, out[i].side);
        flipLog.push_back(b);
      }
    }
  }
  labelSlots_ = std::move(slots);
  linkSlots_ = std::move(lslots);
}

// everything the placer is given this frame: what is in the way, and every name that wants a place
void Engine::labelPass(LabelPass &lp) {
  // Where a name may stand. As released that ends 96 px above the stage's foot: the room the subtitles took
  // before they had a band of their own under the frame. A name down there (by a plot's x-axis) was "off the
  // stage" wherever it went. With Features::names it is the stage to its foot.
  lp.world.bounds = R(toStage({16, 44, 1248, 540}));
  if (opt_.features.names) lp.world.bounds.h = R(stageRect()).bottom() - lp.world.bounds.y;
  lp.world.rules.farWhenCrossed = opt_.features.names;
  labelObstacles(lp);
  markLabelRequests(lp);
  linkLabelRequests(lp);
  for (const Rectangle &f : furniture()) lp.world.obstacles.push_back(R(f)); // tick numbers and axis titles
  for (auto &[name, r] : screenZones()) lp.world.zones.push_back(R(r));     // title, subtitles, sliders
}

void Engine::placeAllLabels(float dt) {
  LabelPass lp;
  labelPass(lp);
  keepLabels(lp, place::placeLabels(lp.reqs, lp.world), dt);
}

// Why a name is stood on. The placer is asked again, as it was this frame, and each overlapped name is one of:
//   fixed    not the placer's to move (the detail says which: its role, its thing's kind, the schema)
//   gliding  the placer has chosen another spot and the name is on its way there
//   blind    the placer moved it, and does not have the thing it lies on in its world
//   near     the placer knew, and a spot free of all it knows stood among those it tries first (it is staying
//            on purpose: a line that has only just come across it)
//   far      such a spot stood only on the far rings
//   wide     only further out than it looks at all
//   nowhere  nothing was free for this name alone: others would have to move
// Of two names on each other, the one placed later is the one that chose to.
std::vector<Engine::NameOverlap> Engine::nameOverlaps() {
  std::vector<NameOverlap> found;
  place::Picture p = picture();
  place::Report rep = place::check(p);
  LabelPass lp;
  labelPass(lp);
  std::vector<place::LabelWhy> why;
  std::vector<place::LabelOut> out = place::placeLabels(lp.reqs, lp.world, &why);
  std::vector<place::Seg> segs;
  for (auto &st : lp.world.strokes) for (size_t k = 1; k < st.size(); k++) segs.push_back({st[k - 1], st[k]});

  struct Side { std::string why, detail; int turn = -1; };
  auto about = [&](const place::Ink &k, const place::Ink &o) -> Side {
    if (k.kind != place::Ink::Label) return {};
    if (k.what.rfind("pointer", 0) == 0) return {"fixed", "a pointer's label"};
    int req = -1;
    if (k.what.rfind("label of link", 0) == 0) {
      for (size_t i = 0; i < lp.who.size(); i++) if (lp.who[i].link && lp.who[i].id == k.id) req = (int)i;
      if (req < 0) return {"fixed", "a link's label"};
    } else {
      Mark *m = mark(k.id);
      if (!m) return {"fixed", "no thing"};
      std::string kind = effectiveKind(*m), schema = schemaOf(*m);
      if (isAnnotationKind(kind)) return {"fixed", "the name of a " + kind};
      auto ls = markLabels(*m);
      int j = -1;
      for (size_t i = 0; i < ls.size(); i++) {
        if (ls[i].text.empty()) continue;
        place::Rect b = toRect(labelBox(ls[i]));
        if (std::fabs(b.x - k.box.x) < 0.6f && std::fabs(b.y - k.box.y) < 0.6f && std::fabs(b.w - k.box.w) < 0.6f) j = (int)i;
      }
      if (j < 0) return {"fixed", "a name of a " + kind + " in " + schema};
      if (!movableLabel(*m, ls[j])) return {"fixed", "the " + ls[j].role + " of a " + kind + " in " + schema};
      for (size_t i = 0; i < lp.who.size(); i++) if (!lp.who[i].link && lp.who[i].id == k.id && (int)lp.who[i].index == j) req = (int)i;
      if (req < 0) return {"fixed", "a name of a " + kind + " in " + schema};
    }
    const place::Rect &to = out[req].box;
    if (std::fabs(to.x - k.box.x) + std::fabs(to.y - k.box.y) > 6) return {"gliding", "", why[req].turn};
    bool has = true; // another name and the axis numbers are obstacles or placed labels
    if (o.kind == place::Ink::Body) has = lp.obstacle.count(o.id) > 0;
    else if (o.kind == place::Ink::Link) {
      has = false;
      for (auto &sg : segs) if (place::hits(sg, place::inflate(to, -2))) { has = true; break; }
    }
    const place::LabelWhy &y = why[req];
    return {!has ? "blind" : y.freeNear ? "near" : y.freeFar ? "far" : y.freeWide ? "wide" : "nowhere", "", y.turn};
  };
  auto hidden = [&](const place::Ink &k) {
    if (k.kind == place::Ink::Furniture || k.kind == place::Ink::Zone || k.kind == place::Ink::Frame) return false;
    std::string id = k.id.substr(0, k.id.find('~'));
    if (Mark *m = mark(id)) return ghost(*m);
    if (auto l = links_.find(id); l != links_.end()) return ghost(l->second);
    return false;
  };
  for (auto &d : rep.diags) {
    if (d.code != place::Diag::Overlap || d.b < 0) continue;
    const place::Ink &a = p.ink[d.a], &b = p.ink[d.b];
    Side sa = about(a, b), sb = about(b, a);
    if (sa.why.empty() && sb.why.empty()) continue;
    // one cause for the pair: a name the placer moves before a fixed one, and of two it moves the later placed
    bool second = sa.why.empty() || (!sb.why.empty() && sb.why != "fixed" && (sa.why == "fixed" || sb.turn > sa.turn));
    const Side &s = second ? sb : sa;
    found.push_back({a.what, b.what, s.why, s.detail, hidden(a) || hidden(b)});
  }
  return found;
}

} // namespace mk

