#include "labels.hpp"
#include "grid.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace place {

static Rect candidate(const Rect &a, Vec sz, Side s, float d) {
  float dg = d * 0.7f; // diagonals sit a little closer
  switch (s) {
  case Side::N: return {a.center().x - sz.x / 2, a.y - d - sz.y, sz.x, sz.y};
  case Side::S: return {a.center().x - sz.x / 2, a.bottom() + d, sz.x, sz.y};
  case Side::E: return {a.right() + d, a.center().y - sz.y / 2, sz.x, sz.y};
  case Side::W: return {a.x - d - sz.x, a.center().y - sz.y / 2, sz.x, sz.y};
  case Side::NE: return {a.right() + dg, a.y - dg - sz.y, sz.x, sz.y};
  case Side::NW: return {a.x - dg - sz.x, a.y - dg - sz.y, sz.x, sz.y};
  case Side::SE: return {a.right() + dg, a.bottom() + dg, sz.x, sz.y};
  case Side::SW: return {a.x - dg - sz.x, a.bottom() + dg, sz.x, sz.y};
  case Side::C: return Rect::around(a.center(), sz);
  }
  return {};
}

std::vector<LabelOut> placeLabels(const std::vector<LabelReq> &reqs, const LabelWorld &w, std::vector<LabelWhy> *why) {
  static const std::vector<Side> kDefault = {Side::S, Side::E, Side::N, Side::W, Side::SE, Side::NE, Side::SW, Side::NW};
  static const float kRings[] = {4, 14, 30};
  static const float kFar[] = {44, 62}; // crowded spots: important labels may step further out
  std::vector<LabelOut> out(reqs.size());
  if (why) why->assign(reqs.size(), LabelWhy{});
  int turn = 0;
  // obstacles and strokes go in a grid once; placed labels are added as we go
  Grid grid(inflate(w.bounds, 200));
  std::vector<Rect> boxes = w.obstacles;
  for (int i = 0; i < (int)w.obstacles.size(); i++) grid.insert(i, w.obstacles[i]);
  int strokeBase = (int)boxes.size();
  std::vector<Seg> segs;
  std::vector<int> segStroke; // which stroke each segment is part of
  for (auto &s : w.strokes)
    for (size_t k = 1; k < s.size(); k++) {
      segs.push_back({s[k - 1], s[k]});
      segStroke.push_back(int(&s - w.strokes.data()));
      grid.insert(strokeBase + (int)segs.size() - 1, segs.back());
    }
  int labelBase = strokeBase + (int)segs.size() + 1000000; // placed labels get ids from here
  std::vector<Rect> placed;

  // what a spot costs: its rank among the request's choices and its distance, and what it lies on (`over`)
  auto cost = [&](const LabelReq &r, const Rect &box, int rank, float dist, bool same, float &over) {
    float base = rank * 2.0f + dist * 0.15f, c = base;
    if (!contains(w.bounds, box, 0.5f)) c += 10000;
    for (auto &z : w.zones) c += overlapArea(z, box) > 1 ? 4000 : 0;
    for (auto &f : r.foreign) c += overlapArea(f, box) > 1 ? 1500 : 0;
    float boxArea = std::max(1.f, box.w * box.h);
    std::vector<int> crossed; // a stroke costs once, however finely it's sampled
    for (int id : grid.query(box)) {
      if (id < strokeBase) {
        if (id == r.owner) continue; // a label may sit on its own thing
        // covering a thing hides it: far worse than crossing a thin line
        c += 3000 * std::min(1.f, overlapArea(box, boxes[id]) / boxArea) + (overlaps(box, boxes[id]) ? 1500 : 0);
      } else if (id < labelBase) {
        int s = segStroke[id - strokeBase];
        if (s == r.ownStroke || std::find(crossed.begin(), crossed.end(), s) != crossed.end()) continue;
        if (hits(segs[id - strokeBase], inflate(box, -2))) { c += 120; crossed.push_back(s); }
      } else {
        const Rect &o = inflate(placed[id - labelBase], 3); // labels keep a little air between them
        if (overlaps(box, o)) c += 2500 + 3000 * std::min(1.f, overlapArea(box, o) / boxArea);
      }
    }
    over = c - base;
    // hysteresis: a step of preference (and a line that is crossing, until it has come to rest), never an overlap
    if (same) c -= 3 + 0.2f * c + (w.rules.farWhenCrossed && r.settled ? 0 : r.sticky);
    return c;
  };

  std::vector<int> order(reqs.size());
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return reqs[a].priority > reqs[b].priority; });
  for (int i : order) {
    const LabelReq &r = reqs[i];
    const auto &sides = r.sides.empty() ? kDefault : r.sides;
    float best = 1e30f, bestOver = 0;
    LabelOut pick;
    auto consider = [&](const Rect &box, int rank, float dist, int side, bool far) {
      // where it stood: the same side, and (once a name looks further on any overlap) the same reach
      bool same = side == r.prevSide && (far == r.prevFar || !w.rules.farWhenCrossed);
      float over;
      float c = cost(r, box, rank, dist, same, over);
      if (c < best) { best = c; bestOver = over; pick.box = box; pick.side = side; pick.far = far; }
    };
    for (size_t k = 0; k < r.spots.size(); k++) consider(Rect::around(r.spots[k], r.size), (int)k, 0, LabelOut::kSpot - (int)k, false);
    int first = (int)r.spots.size(); // the sides come after the spots, in their own order
    for (float d : kRings)
      for (int si = 0; si < (int)sides.size(); si++) consider(candidate(r.anchor, r.size, sides[si], d), first + si, d, si, false);
    // nothing clean nearby: try further out before settling for an overlap
    bool further = best >= 500 || (w.rules.farWhenCrossed && bestOver > 0 && (r.settled || r.prevFar || r.prevSide == -1));
    if (further && r.priority >= 2)
      for (float d : kFar)
        for (int si = 0; si < (int)sides.size(); si++) consider(candidate(r.anchor, r.size, sides[si], d), first + si + 4, d, si, true);
    for (size_t k = 0; k < r.along.size(); k++) // along a line: when the ends are taken
      consider(Rect::around(r.along[k], r.size), first + (int)k + 6, 6, -2, false);
    if (why) { // before this label joins the placed ones: what was free for it, alone
      auto free = [&](const Rect &box) { float over; cost(r, box, 0, 0, false, over); return over < 1; };
      LabelWhy &y = (*why)[i];
      y.over = bestOver;
      y.turn = turn++;
      for (auto &c : r.spots) y.freeNear = y.freeNear || free(Rect::around(c, r.size));
      for (auto &c : r.along) y.freeNear = y.freeNear || free(Rect::around(c, r.size));
      for (Side s : sides) {
        for (float d : kRings) y.freeNear = y.freeNear || free(candidate(r.anchor, r.size, s, d));
        for (float d : kFar) y.freeFar = y.freeFar || free(candidate(r.anchor, r.size, s, d));
        for (float d : {80.f, 100.f, 130.f}) y.freeWide = y.freeWide || free(candidate(r.anchor, r.size, s, d));
      }
    }
    bool clean = best < 500;
    pick.shown = clean || r.priority >= 2;
    pick.clean = clean;
    out[i] = pick;
    if (out[i].shown) {
      placed.push_back(pick.box);
      grid.insert(labelBase + (int)placed.size() - 1, pick.box);
    }
  }
  return out;
}

} // namespace place
