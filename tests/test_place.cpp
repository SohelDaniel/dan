// Unit and property tests for the placement module (markup/place). No window, no raylib:
//   make test
#include "doctest/doctest.h"
#include "../markup/place/check.hpp"
#include "../markup/place/grid.hpp"
#include "../markup/place/rng.hpp"

using namespace place;

TEST_CASE("geometry: overlap, containment, segments") {
  Rect a{0, 0, 10, 10}, b{5, 5, 10, 10}, c{10, 0, 5, 5};
  CHECK(overlapArea(a, b) == doctest::Approx(25));
  CHECK(overlaps(a, b));
  CHECK_FALSE(overlaps(a, c)); // touching edges is not overlapping
  CHECK(contains({0, 0, 100, 100}, a));
  CHECK(hits({{-5, 5}, {20, 5}}, a));
  CHECK_FALSE(hits({{-5, -5}, {-1, 20}}, a));
}

TEST_CASE("rng: same seed, same sequence; fnv is stable") {
  Rng r1(42), r2(42), r3(43);
  for (int i = 0; i < 5; i++) CHECK(r1.next() == r2.next());
  CHECK(Rng(42).next() != r3.next());
  CHECK(fnv1a("tutor") == fnv1a("tutor"));
}

TEST_CASE("grid: queries find what touches, once") {
  Grid g({0, 0, 1280, 720});
  g.insert(0, Rect{10, 10, 40, 40});
  g.insert(1, Rect{600, 300, 80, 20});
  auto q = g.query({30, 30, 100, 100});
  CHECK(q == std::vector<int>{0});
  CHECK(g.query({0, 0, 1280, 720}).size() == 2);
}

static int body(Picture &p, const char *id, Rect r) { return p.add({Ink::Body, id, std::string("bar '") + id + "'", r}); }
static int label(Picture &p, int owner, Rect r) {
  Ink i{Ink::Label, p.ink[owner].id, "name of '" + p.ink[owner].id + "'", r};
  i.owner = owner;
  return p.add(i);
}

TEST_CASE("check: accidental overlaps are found, intended ones are not") {
  Picture p;
  int a = body(p, "alice", {100, 200, 60, 100});
  int b = body(p, "bob", {140, 200, 60, 100}); // overlaps alice
  label(p, a, {100, 305, 50, 20});             // under its own bar: fine
  auto r = check(p);
  REQUIRE(r.overlaps == 1);
  CHECK(r.diags[0].code == Diag::Overlap);
  CHECK(r.score < 100);
  CHECK(describe(p, r, r.diags[0]).find("bar 'alice' overlaps bar 'bob'") == 0);
  p.allow(a, b); // e.g. related things, or on=/in=
  CHECK(check(p).overlaps == 0);
}

TEST_CASE("check: a view's frame is the ground of its own things only") {
  Picture p;
  int dot = body(p, "d", {700, 400, 10, 10});
  p.ink[dot].region = 3;                       // its own data: fine
  int f = body(p, "f", {650, 280, 300, 60});
  p.ink[f].region = 1;                         // a formula of the band, spilled onto the plot
  Ink plot{Ink::Frame, "", "the plot 'geo'", {600, 300, 400, 250}};
  plot.region = 3;
  p.add(plot);
  auto r = check(p);
  REQUIRE(r.overlaps == 1);
  CHECK(describe(p, r, r.diags[0]) == "bar 'f' overlaps the plot 'geo'");
  p.ink[f].region = 0;                         // a region not said: no verdict
  CHECK(check(p).overlaps == 0);
}

TEST_CASE("check: a label on another thing, off the screen, far away, in a zone") {
  Picture p;
  int a = body(p, "a", {200, 200, 50, 50});
  int b = body(p, "b", {300, 200, 50, 50});
  int la = label(p, a, {300, 210, 40, 20}); // a's name sits on b
  p.ink[la].maxDist = 30;
  label(p, b, {1270, 200, 40, 20});          // off the right edge, and far from b
  p.add({Ink::Zone, "subtitle", "subtitle", {120, 592, 1040, 80}});
  body(p, "c", {600, 580, 40, 40});          // dips into the subtitle area
  auto r = check(p);
  int over = 0, off = 0, far = 0, zone = 0;
  for (auto &d : r.diags) {
    over += d.code == Diag::Overlap;
    off += d.code == Diag::OffCanvas;
    far += d.code == Diag::LabelFar;
    zone += d.code == Diag::InZone;
  }
  CHECK(over == 1);
  CHECK(off == 1);
  CHECK(far >= 1);
  CHECK(zone == 1);
}

TEST_CASE("check: links through things; a link's own ends and label are fine") {
  Picture p;
  int a = body(p, "a", {100, 300, 60, 60});
  int b = body(p, "b", {500, 300, 60, 60});
  body(p, "mid", {300, 300, 60, 60});
  Ink l{Ink::Link, "a->b", "link a->b", {130, 329, 400, 2}};
  l.line = {{130, 330}, {530, 330}};
  l.owner = a; l.other = b;
  int li = p.add(l);
  Ink ll{Ink::Label, "a->b", "label of link a->b", {310, 320, 40, 20}};
  ll.owner = li;
  p.add(ll); // the link's label sits on the link: fine (but on 'mid': not)
  auto r = check(p);
  int through = 0;
  for (auto &d : r.diags) through += d.code == Diag::LinkThrough;
  CHECK(through == 1);
}

#include "../markup/place/qp.hpp"
#include "../markup/place/spring.hpp"

TEST_CASE("spring: reaches the goal, never overshoots, same result for one big or two small steps") {
  Spring s{0, 0};
  for (int i = 0; i < 120; i++) { s.step(100, 0.12f, 1.f / 60); CHECK(s.x <= 100.001f); }
  CHECK(s.x == doctest::Approx(100).epsilon(0.001));
  Spring a{0, 0}, b{0, 0};
  a.step(50, 0.1f, 1.f / 30);
  b.step(50, 0.1f, 1.f / 60);
  b.step(50, 0.1f, 1.f / 60);
  CHECK(a.x == doctest::Approx(b.x).epsilon(1e-3));
  Spring big{0, 0};
  big.step(10, 0.1f, 1.0f); // a one-second hitch: stable, lands on the goal
  CHECK(std::fabs(big.x - 10) < 0.01f);
}

TEST_CASE("solve1d: constraints hold with least movement") {
  // two at the same spot, must be 10 apart: they split the difference
  auto x = solve1d({5, 5}, {1, 1}, {{0, 1, 10}});
  CHECK(x[1] - x[0] == doctest::Approx(10));
  CHECK(x[0] == doctest::Approx(0));
  // a heavy one barely moves
  auto y = solve1d({5, 5}, {1e6, 1}, {{0, 1, 10}});
  CHECK(y[0] == doctest::Approx(5).epsilon(1e-4));
  CHECK(y[1] == doctest::Approx(15).epsilon(1e-4));
  // a chain stays ordered
  auto z = solve1d({0, 1, 2, 3}, {1, 1, 1, 1}, {{0, 1, 10}, {1, 2, 10}, {2, 3, 10}});
  for (int i = 0; i < 3; i++) CHECK(z[i + 1] - z[i] >= 10 - 1e-6);
}

#include "../markup/place/labels.hpp"

TEST_CASE("labels: a dense grid of points with long names: shown labels never overlap") {
  std::vector<LabelReq> reqs;
  LabelWorld w;
  for (int i = 0; i < 40; i++) {
    Rect dot{200.f + (i % 8) * 110, 150.f + (i / 8) * 80, 12, 12};
    w.obstacles.push_back(dot);
    LabelReq r;
    r.anchor = dot;
    r.size = {70 + (i % 3) * 20.f, 18};
    r.owner = i;
    r.priority = i % 4 == 0 ? 2 : 1;
    reqs.push_back(r);
  }
  auto out = placeLabels(reqs, w);
  int shown = 0, overl = 0;
  for (size_t i = 0; i < out.size(); i++) {
    if (!out[i].shown) { CHECK(reqs[i].priority < 2); continue; } // important ones are never dropped
    shown++;
    for (size_t j = i + 1; j < out.size(); j++)
      if (out[j].shown && overlaps(out[i].box, out[j].box)) overl++;
    for (size_t k = 0; k < w.obstacles.size(); k++)
      if (k != i && overlaps(out[i].box, w.obstacles[k])) overl++;
    // within reach of what it names
    const Rect &a = reqs[i].anchor, &b = out[i].box;
    float dx = std::max({a.x - b.right(), b.x - a.right(), 0.f}), dy = std::max({a.y - b.bottom(), b.y - a.bottom(), 0.f});
    CHECK(std::sqrt(dx * dx + dy * dy) <= 31);
  }
  CHECK(overl == 0);
  CHECK(shown >= 30);
}

TEST_CASE("labels: avoid a reserved zone and other things; keep a previous side when it's still good") {
  LabelWorld w;
  w.zones.push_back({0, 600, 1280, 120});      // subtitles
  Rect thing{600, 560, 40, 30};
  w.obstacles.push_back(thing);
  w.obstacles.push_back({600, 520, 120, 36});  // something right above
  LabelReq r;
  r.anchor = thing;
  r.size = {60, 18};
  r.owner = 0;
  auto out = placeLabels({r}, w);
  CHECK_FALSE(overlaps(out[0].box, w.zones[0]));
  CHECK_FALSE(overlaps(out[0].box, w.obstacles[1]));
  // hysteresis: a free scene, previous side W (index 3 of the default order) is kept over S (index 0)
  LabelWorld free;
  LabelReq q;
  q.anchor = {400, 300, 20, 20};
  q.size = {40, 16};
  q.prevSide = 3;
  CHECK(placeLabels({q}, free)[0].side == 0); // S is three preference steps better: worth switching…
  q.sides = {Side::S, Side::W};
  q.prevSide = 1;
  CHECK(placeLabels({q}, free)[0].side == 1); // …but with two near-equal choices, it stays put
}

// A small thing in a thicket of lines: every spot on the three near rings has a line through it, and the far
// rings are clear. Lines 15, 30 and 45 from the thing's middle, each 80 long.
static LabelWorld thicket(Vec at) {
  LabelWorld w;
  for (float d : {15.f, 30.f, 45.f})
    for (float sign : {-1.f, 1.f}) {
      w.strokes.push_back({{at.x - 40, at.y + sign * d}, {at.x + 40, at.y + sign * d}});
      w.strokes.push_back({{at.x + sign * d, at.y - 40}, {at.x + sign * d, at.y + 40}});
    }
  return w;
}
static bool crossed(const LabelWorld &w, const Rect &box) {
  for (auto &s : w.strokes)
    for (size_t k = 1; k < s.size(); k++)
      if (hits({s[k - 1], s[k]}, inflate(box, -2))) return true;
  return false;
}

TEST_CASE("labels: a name with a line through it looks further out, once it is the rule; as released it stays crossed") {
  Vec at{400, 300};
  LabelWorld w = thicket(at);
  LabelReq r;
  r.anchor = Rect::around(at, {8, 8});
  r.size = {60, 20};
  r.priority = 2;
  LabelOut released = placeLabels({r}, w)[0];
  CHECK(crossed(w, released.box)); // a crossed line costs 120: "clean" enough, so the far rings are never looked at
  CHECK(!released.far);
  w.rules.farWhenCrossed = true;
  LabelOut out = placeLabels({r}, w)[0]; // a name with no place yet takes the clear one at once
  CHECK(!crossed(w, out.box));
  CHECK(out.far);
  CHECK(out.clean);
  // where nothing is in the way, the rule changes nothing
  LabelWorld open;
  LabelOut before = placeLabels({r}, open)[0];
  open.rules.farWhenCrossed = true;
  LabelOut after = placeLabels({r}, open)[0];
  CHECK(before.box == after.box);
  CHECK(!after.far);
}

TEST_CASE("labels: a name steps out for a line that has come to rest across it, never for one passing; out there it stays") {
  Vec at{400, 300};
  LabelReq r;
  r.anchor = Rect::around(at, {8, 8});
  r.size = {60, 20};
  r.priority = 2;
  LabelWorld open;
  open.rules.farWhenCrossed = true;
  LabelOut stood = placeLabels({r}, open)[0]; // where it stands while nothing is about
  LabelWorld w = thicket(at);                 // then lines come across every near spot
  w.rules.farWhenCrossed = true;
  r.prevSide = stood.side;
  r.sticky = 130; // the lines have only just come, or are still moving: it keeps to the near spots, as before
  CHECK(!placeLabels({r}, w)[0].far);
  r.sticky = 0;
  CHECK(!placeLabels({r}, w)[0].far);
  r.settled = true; // they have stopped across it: now it looks further out
  LabelOut out = placeLabels({r}, w)[0];
  CHECK(out.far);
  CHECK(!crossed(w, out.box));
  for (int frame = 0; frame < 5; frame++) { // the next frames: it stays where it went (nothing crosses it there)
    r.prevSide = out.side;
    r.prevFar = out.far;
    r.sticky = 130;
    r.settled = false;
    LabelOut next = placeLabels({r}, w)[0];
    CHECK(next.box == out.box);
    CHECK(next.far);
  }
  LabelOut back = placeLabels({r}, open)[0]; // the lines gone: it comes back beside its thing
  CHECK(!back.far);
  CHECK(back.box == stood.box);
}

TEST_CASE("geometry: the part of a segment inside a box, which stays the same while the segment grows beyond it") {
  Rect box{100, 100, 60, 20};
  Seg in;
  CHECK(hits({{80, 110}, {200, 110}}, box, &in));
  CHECK(in.a == Vec{100, 110});
  CHECK(in.b == Vec{160, 110});
  Seg longer;
  CHECK(hits({{80, 110}, {400, 110}}, box, &longer)); // its far end moved on: the same part lies in the box
  CHECK(longer.a == in.a);
  CHECK(longer.b == in.b);
  CHECK(hits({{120, 90}, {140, 130}}, box, &in)); // a slanted one: in at the top edge, out at the bottom
  CHECK(in.a.y == doctest::Approx(100));
  CHECK(in.b.y == doctest::Approx(120));
  CHECK(in.a.x == doctest::Approx(125));
  CHECK(in.b.x == doctest::Approx(135));
  Seg kept{{1, 2}, {3, 4}};
  CHECK(!hits({{80, 90}, {200, 90}}, box, &kept)); // one that misses says nothing
  CHECK(kept.a == Vec{1, 2});
  CHECK(hits({{110, 105}, {120, 115}}, box, &in)); // one that lies inside whole is its own part
  CHECK(in.a == Vec{110, 105});
  CHECK(in.b == Vec{120, 115});
}

TEST_CASE("labels: a line that has come to rest across a name is not ridden out: the name leaves it at once") {
  LabelWorld w;
  w.rules.farWhenCrossed = true;
  LabelReq r;
  r.anchor = Rect::around({400, 300}, {8, 8});
  r.size = {60, 20};
  r.priority = 2;
  LabelOut stood = placeLabels({r}, w)[0];
  w.strokes.push_back({{stood.box.center().x, stood.box.y - 20}, {stood.box.center().x, stood.box.bottom() + 80}}); // through every ring of its side
  r.prevSide = stood.side;
  r.sticky = 130;
  CHECK(placeLabels({r}, w)[0].box == stood.box); // it has only just come, and may be passing
  r.settled = true;
  CHECK(!crossed(w, placeLabels({r}, w)[0].box)); // it has stopped there
  w.rules.farWhenCrossed = false;                 // as released: the six tenths are waited out whatever the line does
  CHECK(placeLabels({r}, w)[0].box == stood.box);
}

TEST_CASE("labels: spots come before any side, in their order; when none is free the sides are next") {
  LabelWorld w;
  Rect shape{300, 200, 200, 120};
  w.strokes.push_back({{300, 200}, {500, 200}, {500, 320}, {300, 320}, {300, 200}}); // its outline
  LabelReq r;
  r.anchor = shape;
  r.size = {60, 20};
  r.priority = 2;
  r.sides = {Side::N, Side::S};
  r.spots = {{400, 260}, {350, 225}, {450, 295}}; // its middle, then two corners inside
  LabelOut out = placeLabels({r}, w)[0];
  CHECK(out.side == LabelOut::kSpot);
  CHECK(out.box == Rect::around({400, 260}, {60, 20}));
  w.obstacles.push_back(Rect::around({400, 260}, {30, 30})); // something sits in the middle
  out = placeLabels({r}, w)[0];
  CHECK(out.side == LabelOut::kSpot - 1);
  CHECK(out.box == Rect::around({350, 225}, {60, 20}));
  r.prevSide = LabelOut::kSpot - 2; // it stood on the third spot: with the second no better by much, it stays
  out = placeLabels({r}, w)[0];
  CHECK(out.side == LabelOut::kSpot - 2);
  r.prevSide = -1;
  w.obstacles.push_back({300, 200, 200, 120}); // the whole inside is taken: outside, above
  out = placeLabels({r}, w)[0];
  CHECK(out.side == 0);
  CHECK(out.box.bottom() <= shape.y);
}

// ---------------------------------------------------------------- bodies: relations, regions, stability

#include "../markup/place/flow.hpp"

// a flow input from names, edges ("a>b") and optional lanes; every box 100 x 50
static FlowInput flowOf(std::vector<std::string> ids, std::vector<std::string> edges, std::vector<int> lanes = {}) {
  FlowInput in;
  in.area = {40, 66, 1200, 494};
  in.id = ids;
  for (size_t i = 0; i < ids.size(); i++) {
    in.size.push_back({100, 50});
    in.lane.push_back(lanes.empty() ? -1 : lanes[i]);
    in.category.push_back(0);
  }
  auto at = [&](const std::string &s) { return (int)(std::find(ids.begin(), ids.end(), s) - ids.begin()); };
  for (auto &e : edges) in.edges.push_back({at(e.substr(0, e.find('>'))), at(e.substr(e.find('>') + 1)), 0});
  return in;
}
static Rect boxOf(const FlowInput &in, const FlowOut &o, int i) { return Rect::around(o.centre[i], in.size[i]); }
// every link drawn as it will be: from the source's right side through its waypoints to the target's left side
static std::vector<Vec> drawn(const FlowInput &in, const FlowOut &o, size_t e) {
  Rect a = boxOf(in, o, in.edges[e].a), b = boxOf(in, o, in.edges[e].b);
  std::vector<Vec> pts{{a.right(), a.center().y + o.route[e].portA}};
  pts.insert(pts.end(), o.route[e].via.begin(), o.route[e].via.end());
  pts.push_back({b.x, b.center().y + o.route[e].portB});
  return smoothRoute(pts);
}

TEST_CASE("flow: a chain reads left to right on one line") {
  auto in = flowOf({"a", "b", "c"}, {"a>b", "b>c"});
  FlowMemo memo;
  auto o = layoutFlow(in, memo);
  CHECK(o.rank == std::vector<int>{0, 1, 2});
  CHECK(o.centre[0].x < o.centre[1].x);
  CHECK(o.centre[1].x < o.centre[2].x);
  CHECK(o.centre[0].y == doctest::Approx(o.centre[1].y).epsilon(0.002));
  CHECK(o.centre[1].y == doctest::Approx(o.centre[2].y).epsilon(0.002));
  // centred on the stage
  float cx = (boxOf(in, o, 0).x + boxOf(in, o, 2).right()) / 2;
  CHECK(cx == doctest::Approx(40 + 600).epsilon(0.002));
  CHECK(o.centre[1].y == doctest::Approx(66 + 247).epsilon(0.002));
}

TEST_CASE("flow: a cycle (backprop's gradients) runs back as arcs; the forward pass decides the columns") {
  auto in = flowOf({"x", "w", "y", "L"}, {"x>y", "w>y", "y>L", "L>y", "y>w"});
  FlowMemo memo;
  auto o = layoutFlow(in, memo);
  CHECK(o.rank[0] == 0);
  CHECK(o.rank[2] == 1);
  CHECK(o.rank[3] == 2);
  CHECK(o.route[3].back);
  CHECK(o.route[4].back);
  CHECK(!o.route[0].back);
}

TEST_CASE("flow: random graphs: no boxes overlap and no link runs through a box") {
  for (uint64_t seed = 1; seed <= 40; seed++) {
    Rng rng(seed);
    int n = 5 + rng.below(14);
    std::vector<std::string> ids;
    for (int i = 0; i < n; i++) ids.push_back("n" + std::to_string(i));
    std::vector<std::string> edges;
    for (int k = 0; k < n + rng.below(n); k++) {
      int a = rng.below(n), b = rng.below(n);
      if (a < b) edges.push_back(ids[a] + ">" + ids[b]); // acyclic, so every link is routed
    }
    auto in = flowOf(ids, edges);
    for (auto &s : in.size) s = {60 + rng.unit() * 60, 36 + rng.unit() * 20};
    FlowMemo memo;
    auto o = layoutFlow(in, memo);
    if (o.overflow) continue; // too big for the stage: flagged, not judged
    for (int i = 0; i < n; i++)
      for (int j = i + 1; j < n; j++) CHECK_MESSAGE(!overlaps(boxOf(in, o, i), boxOf(in, o, j)), "seed " << seed);
    for (size_t e = 0; e < in.edges.size(); e++) {
      auto line = drawn(in, o, e);
      for (int i = 0; i < n; i++) {
        if (i == in.edges[e].a || i == in.edges[e].b) continue;
        for (size_t k = 1; k < line.size(); k++)
          CHECK_MESSAGE(!hits({line[k - 1], line[k]}, inflate(boxOf(in, o, i), -3)), "seed " << seed << " edge " << e);
      }
    }
  }
}

TEST_CASE("flow: lanes keep their members together and their stages line up") {
  // two pipelines and a shared source: the dense net on top, the transformer below
  auto in = flowOf({"img", "px", "hid", "out", "p1", "p2", "p3"}, {"img>px", "px>hid", "hid>out", "img>p1", "p1>p2", "p1>p3"},
                   {-1, 0, 0, 0, 1, 1, 1});
  FlowMemo memo;
  auto o = layoutFlow(in, memo);
  CHECK(o.centre[1].x == o.centre[4].x); // pixels and patch 1: the same stage
  CHECK(o.centre[2].x == o.centre[5].x);
  float bottomDense = 0, topTf = 1e9f;
  for (int i : {1, 2, 3}) bottomDense = std::max(bottomDense, boxOf(in, o, i).bottom());
  for (int i : {4, 5, 6}) topTf = std::min(topTf, boxOf(in, o, i).y);
  CHECK(topTf - bottomDense >= 68); // both lanes' boxes, the second one's name, and a margin
  // the fan from patch 1 leaves from distinct points, in the order of its targets
  CHECK(o.route[4].portA != o.route[5].portA);
  CHECK((o.route[4].portA < o.route[5].portA) == (o.centre[5].y < o.centre[6].y));
}

TEST_CASE("flow: streaming: a newcomer is inserted, the things on stage keep their order; same input, same output") {
  auto in = flowOf({"a", "b", "c", "d"}, {"a>b", "a>c", "a>d"});
  FlowMemo memo;
  auto o1 = layoutFlow(in, memo);
  auto in2 = flowOf({"a", "b", "c", "d", "e"}, {"a>b", "a>c", "a>d", "a>e"});
  auto o2 = layoutFlow(in2, memo);
  auto across = [](const FlowOut &o, int i) { return o.down ? o.centre[i].x : o.centre[i].y; }; // across the flow
  CHECK(across(o2, 1) < across(o2, 2));
  CHECK(across(o2, 2) < across(o2, 3));
  CHECK(across(o1, 1) < across(o1, 2));
  FlowMemo m1, m2;
  auto p1 = layoutFlow(in2, m1), p2 = layoutFlow(in2, m2);
  for (size_t i = 0; i < p1.centre.size(); i++) CHECK(p1.centre[i] == p2.centre[i]);
}

TEST_CASE("flow: model order: without links, one category keeps declaration order; categories form columns") {
  auto in = flowOf({"a", "b", "c"}, {});
  FlowMemo memo;
  auto o = layoutFlow(in, memo);
  CHECK(o.centre[0].x < o.centre[1].x);
  CHECK(o.centre[1].x < o.centre[2].x);
  in.category = {0, 1, 1};
  FlowMemo m2;
  auto o2 = layoutFlow(in, m2);
  CHECK(o2.rank == std::vector<int>{0, 1, 1});
  CHECK(o2.centre[1].y < o2.centre[2].y);
}

TEST_CASE("flow: a long label widens its gap; a source sits next to what it feeds") {
  auto in = flowOf({"a", "b", "c"}, {"a>b", "b>c"});
  in.area.w = 700; // tight, so little slack is shared out
  in.edges[0].labelW = 200;
  FlowMemo memo;
  auto o = layoutFlow(in, memo);
  float g0 = boxOf(in, o, 1).x - boxOf(in, o, 0).right(), g1 = boxOf(in, o, 2).x - boxOf(in, o, 1).right();
  CHECK(g0 >= 240 - 0.5f);
  CHECK(g0 > g1);
  auto bias = flowOf({"x", "h", "o", "b"}, {"x>h", "h>o", "b>o"});
  FlowMemo m2;
  CHECK(layoutFlow(bias, m2).rank[3] == 1);
}

TEST_CASE("check: two links on one track are flagged; links that cross or fan from one point are not") {
  auto link = [](std::vector<Vec> pts) {
    Ink k{Ink::Link, "l", "link"};
    k.line = pts;
    k.owner = 90; k.other = 91; // a relation's ends
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (auto &q : pts) { x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y); }
    k.box = {x0 - 1, y0 - 1, x1 - x0 + 2, y1 - y0 + 2};
    return k;
  };
  auto along = [](const Report &r) { int n = 0; for (auto &d : r.diags) n += d.code == Diag::LinksAlong; return n; };
  Picture same;
  same.add(link({{100, 300}, {400, 300}}));
  same.add(link({{100, 301}, {600, 301}}));
  CHECK(along(check(same)) == 1);
  Picture cross;
  cross.add(link({{100, 200}, {400, 400}}));
  cross.add(link({{100, 400}, {400, 200}}));
  CHECK(along(check(cross)) == 0);
  Picture fan;
  fan.add(link({{100, 300}, {400, 200}}));
  fan.add(link({{100, 300}, {400, 300}}));
  fan.add(link({{100, 300}, {400, 400}}));
  CHECK(along(check(fan)) == 0);
}

TEST_CASE("check: composition: a drawing crammed in a corner fills less and sits further off centre") {
  auto body = [](Rect r) { return Ink{Ink::Body, "b", "box", r}; };
  Picture corner, wide;
  corner.add(body({60, 80, 100, 50}));
  corner.add(body({200, 80, 100, 50}));
  wide.add(body({200, 250, 100, 50}));
  wide.add(body({980, 300, 100, 50}));
  Report c = check(corner), w = check(wide);
  CHECK(c.fill < w.fill);
  CHECK(c.offset > w.offset);
}

TEST_CASE("flow: a hierarchy reads top-down; a chain, or a thing with two parents, reads left to right") {
  FlowMemo m1, m2, m3;
  auto tree = layoutFlow(flowOf({"r", "a", "b", "a1", "a2"}, {"r>a", "r>b", "a>a1", "a>a2"}), m1);
  CHECK(tree.down);
  CHECK(tree.centre[0].y < tree.centre[1].y);   // the root on top
  CHECK(tree.centre[1].x < tree.centre[2].x);   // children side by side, in declaration order
  CHECK(tree.centre[1].y == tree.centre[2].y);
  CHECK(!layoutFlow(flowOf({"a", "b", "c"}, {"a>b", "b>c"}), m2).down);
  CHECK(!layoutFlow(flowOf({"x1", "x2", "h"}, {"x1>h", "x2>h"}), m3).down);
  FlowMemo m4; // two pipelines from one source: it forks once, but it is a flow
  CHECK(!layoutFlow(flowOf({"img", "px", "hid", "out", "p1", "p2"}, {"img>px", "px>hid", "hid>out", "img>p1", "p1>p2"}), m4).down);
}

// ---------------------------------------------------------------- constructions: where strokes cross, the nearest point
#include "../markup/place/construct.hpp"

static Stroke lineThrough(Pt a, Pt b) { Stroke s; s.kind = Stroke::Line; s.a = a; s.b = b; return s; }
static Stroke circleAt(Pt c, double r) { Stroke s; s.kind = Stroke::Circle; s.a = c; s.r = r; return s; }
static Stroke curveOf(std::vector<Pt> pts, bool closed = false) { Stroke s; s.kind = Stroke::Curve; s.pts = std::move(pts); s.closed = closed; return s; }
static bool at(Pt p, double x, double y) { return std::fabs(p.x - x) < 1e-9 && std::fabs(p.y - y) < 1e-9; }

TEST_CASE("construct: two lines cross once, wherever along them; parallel lines never") {
  auto x = crossings(lineThrough({0, 0}, {1, 1}), lineThrough({0, 4}, {1, 3})); // beyond both pairs of points
  REQUIRE(x.size() == 1);
  CHECK(at(x[0], 2, 2));
  CHECK(crossings(lineThrough({0, 0}, {1, 1}), lineThrough({0, 1}, {1, 2})).empty());
}

TEST_CASE("construct: a line cuts a circle twice, in order along the line; a tangent touches once; a far line never") {
  Stroke c = circleAt({0, 0}, 5);
  auto cut = crossings(lineThrough({-10, 3}, {10, 3}), c);
  REQUIRE(cut.size() == 2);
  CHECK(at(cut[0], -4, 3)); // nearer the line's first point
  CHECK(at(cut[1], 4, 3));
  auto back = crossings(lineThrough({10, 3}, {-10, 3}), c);
  REQUIRE(back.size() == 2);
  CHECK(at(back[0], 4, 3));
  auto touch = crossings(lineThrough({-1, 5}, {1, 5}), c);
  REQUIRE(touch.size() == 1);
  CHECK(at(touch[0], 0, 5));
  CHECK(crossings(lineThrough({-1, 6}, {1, 6}), c).empty());
  // asked from the circle's side: the same two points, counter-clockwise from its rightmost point
  auto round = crossings(c, lineThrough({-10, 3}, {10, 3}));
  REQUIRE(round.size() == 2);
  CHECK(at(round[0], 4, 3));
  CHECK(at(round[1], -4, 3));
}

TEST_CASE("construct: two circles cross twice, touch once, or stand apart or one inside the other") {
  auto two = crossings(circleAt({0, 0}, 5), circleAt({6, 0}, 5));
  REQUIRE(two.size() == 2);
  CHECK(at(two[0], 3, 4)); // counter-clockwise on the first: the upper one comes first
  CHECK(at(two[1], 3, -4));
  auto one = crossings(circleAt({0, 0}, 2), circleAt({5, 0}, 3));
  REQUIRE(one.size() == 1);
  CHECK(at(one[0], 2, 0));
  CHECK(crossings(circleAt({0, 0}, 1), circleAt({5, 0}, 1)).empty());
  CHECK(crossings(circleAt({0, 0}, 5), circleAt({1, 0}, 1)).empty());
}

TEST_CASE("construct: a curve is crossed where it is drawn, a crossing at a joint once, a polygon's closing side too") {
  Stroke vee = curveOf({{0, 2}, {2, 0}, {4, 2}});
  auto level = crossings(vee, lineThrough({0, 1}, {1, 1}));
  REQUIRE(level.size() == 2);
  CHECK(at(level[0], 1, 1)); // along the curve
  CHECK(at(level[1], 3, 1));
  auto tip = crossings(vee, lineThrough({0, 0}, {1, 0})); // through the joint of its two pieces
  REQUIRE(tip.size() == 1);
  CHECK(at(tip[0], 2, 0));
  CHECK(crossings(vee, lineThrough({0, 3}, {1, 3})).empty()); // above its ends: a curve is not a line
  Stroke square = curveOf({{0, 0}, {2, 0}, {2, 2}, {0, 2}}, true);
  auto through = crossings(lineThrough({-1, 1}, {0, 1}), square);
  REQUIRE(through.size() == 2);
  CHECK(at(through[0], 0, 1)); // the side that closes it
  CHECK(at(through[1], 2, 1));
  auto arcs = crossings(curveOf({{0, 0}, {4, 4}}), curveOf({{0, 4}, {4, 0}}));
  REQUIRE(arcs.size() == 1);
  CHECK(at(arcs[0], 2, 2));
  CHECK(crossings(curveOf({{0, 0}, {1, 1}}), curveOf({{0, 4}, {4, 0}})).empty()); // they would cross further on
}

TEST_CASE("construct: the nearest point of a line is the foot of the perpendicular; of a circle, the point facing it") {
  Pt foot;
  REQUIRE(nearestOn(lineThrough({0, 0}, {4, 0}), {7, 3}, foot)); // past the second point: a line goes on
  CHECK(at(foot, 7, 0));
  REQUIRE(nearestOn(circleAt({1, 1}, 2), {1, 9}, foot));
  CHECK(at(foot, 1, 3));
  REQUIRE(nearestOn(curveOf({{0, 0}, {4, 0}}), {7, 3}, foot)); // a curve ends where it ends
  CHECK(at(foot, 4, 0));
  CHECK_FALSE(nearestOn(circleAt({1, 1}, 2), {1, 1}, foot)); // from the centre every point is as near
}

// ---------------------------------------------------------------- net: links that give no direction to flow in
#include "../markup/place/net.hpp"

static NetInput netOf(int n, std::vector<NetLink> links) {
  NetInput in;
  in.area = {40, 66, 1200, 614};
  in.size.assign(n, {150, 56});
  in.links = std::move(links);
  return in;
}
static std::vector<NetLink> ringOf(int n, bool arrows) {
  std::vector<NetLink> l;
  for (int i = 0; i < n; i++) l.push_back({i, (i + 1) % n, arrows});
  return l;
}

TEST_CASE("net: which links give no direction to flow in") {
  CHECK(flowless(6, ringOf(6, false)));                               // bonds, wires: connected, no direction
  CHECK(flowless(3, {{0, 1, false}, {1, 2, false}}));                 // even in a row
  CHECK(flowless(4, ringOf(4, true)));                                // one loop of arrows: no first step
  CHECK_FALSE(flowless(3, {}));                                       // nothing joined
  CHECK_FALSE(flowless(3, {{0, 1, true}, {1, 2, true}}));             // a chain of arrows flows
  CHECK_FALSE(flowless(4, {{0, 1, true}, {1, 2, true}, {2, 3, true}, {3, 1, true}})); // a loop with a way in: a process that repeats
  CHECK_FALSE(flowless(3, {{0, 1, true}, {1, 2, false}}));            // an arrow among connections still says which way
  CHECK_FALSE(flowless(2, {{0, 1, true}, {1, 0, true}}));             // there and back is not a ring
  CHECK_FALSE(flowless(6, {{0, 1, true}, {1, 2, true}, {2, 0, true}, {3, 4, true}, {4, 5, true}, {5, 3, true}})); // two loops
}

TEST_CASE("net: a ring is drawn as a ring, in its own order, the first thing at the top") {
  for (bool arrows : {false, true}) {
    NetOut o = layoutNet(netOf(6, ringOf(6, arrows)));
    Vec c{0, 0};
    for (auto &p : o.centre) c = c + p * (1.f / 6);
    CHECK(c.x == doctest::Approx(640).epsilon(0.01));
    CHECK(c.y == doctest::Approx(373).epsilon(0.01));
    float r0 = std::hypot(o.centre[0].x - c.x, o.centre[0].y - c.y);
    double turned = 0;
    for (int i = 0; i < 6; i++) {
      Vec a = o.centre[i] - c, b = o.centre[(i + 1) % 6] - c;
      CHECK(std::hypot(a.x, a.y) == doctest::Approx(r0).epsilon(0.02)); // all as far from the middle
      turned += std::atan2(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y);
    }
    CHECK(turned == doctest::Approx(6.2832).epsilon(0.01)); // once round, clockwise on a screen (y runs down)
    CHECK(o.centre[0].y < c.y - r0 * 0.95f);                // the first declared at the top
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++) // no two boxes touch
        CHECK((std::fabs(o.centre[i].x - o.centre[j].x) >= 150 || std::fabs(o.centre[i].y - o.centre[j].y) >= 56));
  }
}

TEST_CASE("net: a ring declared in another order is still walked round, not tangled") {
  // a-c, c-e, e-b, b-d, d-a: five things joined in a ring that their declaration order does not follow
  NetOut o = layoutNet(netOf(5, {{0, 2, false}, {2, 4, false}, {4, 1, false}, {1, 3, false}, {3, 0, false}}));
  auto crosses = [&](int a, int b, int c, int d) {
    auto side = [&](Vec p, Vec q, Vec r) { return (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x); };
    Vec A = o.centre[a], B = o.centre[b], C = o.centre[c], D = o.centre[d];
    return side(A, B, C) * side(A, B, D) < 0 && side(C, D, A) * side(C, D, B) < 0;
  };
  std::vector<std::pair<int, int>> links = {{0, 2}, {2, 4}, {4, 1}, {1, 3}, {3, 0}};
  for (size_t i = 0; i < links.size(); i++)
    for (size_t j = i + 1; j < links.size(); j++)
      CHECK_FALSE(crosses(links[i].first, links[i].second, links[j].first, links[j].second));
}

TEST_CASE("net: what is joined stands nearer than what is not; a hub sits among its spokes; the same input, the same picture") {
  // a ring of six with a thing hanging off each (benzene: six carbons, six hydrogens)
  std::vector<NetLink> l = ringOf(6, false);
  for (int i = 0; i < 6; i++) l.push_back({i, 6 + i, false});
  NetInput in = netOf(12, l);
  in.size.assign(12, {44, 44});
  NetOut o = layoutNet(in), again = layoutNet(in);
  for (int i = 0; i < 12; i++) { CHECK(o.centre[i].x == again.centre[i].x); CHECK(o.centre[i].y == again.centre[i].y); }
  Vec c{0, 0};
  for (int i = 0; i < 6; i++) c = c + o.centre[i] * (1.f / 6);
  for (int i = 0; i < 6; i++) {
    Vec ring = o.centre[i] - c, leaf = o.centre[6 + i] - c;
    CHECK(std::hypot(leaf.x, leaf.y) > std::hypot(ring.x, ring.y) * 1.4f); // each hangs outward from its own carbon
    CHECK(ring.x * leaf.x + ring.y * leaf.y > 0);
  }
  for (auto &p : o.centre) { // inside the area, whole
    CHECK(p.x - 22 >= 40); CHECK(p.x + 22 <= 1240);
    CHECK(p.y - 22 >= 66); CHECK(p.y + 22 <= 680);
  }
  NetOut star = layoutNet(netOf(5, {{0, 1, false}, {0, 2, false}, {0, 3, false}, {0, 4, false}}));
  Vec mid{0, 0};
  for (int i = 1; i < 5; i++) mid = mid + star.centre[i] * 0.25f;
  CHECK(std::hypot(star.centre[0].x - mid.x, star.centre[0].y - mid.y) < 30);
}

TEST_CASE("net: a chain of connections lies along the stage, the first declared on the left") {
  NetOut o = layoutNet(netOf(5, {{0, 1, false}, {1, 2, false}, {2, 3, false}, {3, 4, false}}));
  for (int i = 0; i + 1 < 5; i++) {
    CHECK(o.centre[i + 1].x > o.centre[i].x + 150);                 // left to right, clear of each other
    CHECK(std::fabs(o.centre[i + 1].y - o.centre[i].y) < 2);        // level
  }
  // declared from its middle outward, it is still a row
  NetOut mid = layoutNet(netOf(3, {{0, 1, false}, {0, 2, false}}));
  CHECK(std::fabs(mid.centre[1].y - mid.centre[2].y) < 2);
  CHECK(std::fabs(mid.centre[0].y - mid.centre[1].y) < 2);
}

TEST_CASE("net: a ring drawn smaller to fit stays round") {
  std::vector<NetLink> l = ringOf(6, false);
  for (int i = 0; i < 6; i++) l.push_back({i, 6 + i, false});
  NetInput in = netOf(12, l);
  in.size.assign(12, {44, 44});
  in.area = {40, 200, 1200, 380}; // under a tall formula: less height than the picture asks for
  NetOut o = layoutNet(in);
  CHECK(o.overflow);
  Vec c{0, 0};
  for (int i = 0; i < 6; i++) c = c + o.centre[i] * (1.f / 6);
  float r0 = std::hypot(o.centre[0].x - c.x, o.centre[0].y - c.y);
  for (int i = 1; i < 6; i++) CHECK(std::hypot(o.centre[i].x - c.x, o.centre[i].y - c.y) == doctest::Approx(r0).epsilon(0.03));
  for (auto &p : o.centre) { CHECK(p.y - 22 >= 199); CHECK(p.y + 22 <= 581); }
}

TEST_CASE("net: more than fits is drawn closer, inside the area, and says so") {
  NetOut o = layoutNet(netOf(16, ringOf(16, false)));
  CHECK(o.overflow);
  for (auto &p : o.centre) {
    CHECK(p.x - 75 >= 39); CHECK(p.x + 75 <= 1241);
    CHECK(p.y - 28 >= 65); CHECK(p.y + 28 <= 681);
  }
}
