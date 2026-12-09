#include "net.hpp"
#include <algorithm>
#include <cmath>
#include <queue>

namespace place {
namespace {

const float kGapAcross = 44; // room between two things joined side by side, and one above the other
const float kGapUp = 64;
const float kWiden = 1.6f;   // a picture too tall for its area may be drawn this much wider than tall
const float kLongest = 230;  // a few small things are drawn larger: links up to this long,
const float kFill = 0.72f;   // ...the picture up to this share of the area's height
const int kRounds = 1500;
const float kApart = 24;     // two things nearer than this leave no room to see the link between them
const double kLong = 2;      // a picture this many times longer one way than the other is laid along the stage

// who is joined to whom, each pair once, in the order the links were declared
std::vector<std::vector<int>> neighbours(int n, const std::vector<NetLink> &links) {
  std::vector<std::vector<int>> next(n);
  for (auto &l : links) {
    if (l.a == l.b || l.a < 0 || l.b < 0 || l.a >= n || l.b >= n) continue;
    if (std::find(next[l.a].begin(), next[l.a].end(), l.b) != next[l.a].end()) continue;
    next[l.a].push_back(l.b);
    next[l.b].push_back(l.a);
  }
  return next;
}

// the things in the order a walk along the links meets them, from the first declared: round a ring this is the
// ring's own order, so the circle the layout starts from has no link crossing another
std::vector<int> walk(const std::vector<std::vector<int>> &next) {
  int n = (int)next.size();
  std::vector<int> order;
  std::vector<char> seen(n, 0);
  for (int start = 0; start < n; start++) {
    if (seen[start]) continue;
    std::vector<int> stack{start};
    while (!stack.empty()) {
      int v = stack.back();
      stack.pop_back();
      if (seen[v]) continue;
      seen[v] = 1;
      order.push_back(v);
      for (auto it = next[v].rbegin(); it != next[v].rend(); ++it) if (!seen[*it]) stack.push_back(*it);
    }
  }
  return order;
}

// A chain: everything joined in one line with two loose ends. Its things from the end declared first, or nothing.
// (Stress would get there too, but a line unfolds from a circle very slowly.)
std::vector<int> chain(const std::vector<std::vector<int>> &next) {
  int n = (int)next.size(), start = -1, ends = 0;
  for (int i = 0; i < n; i++) {
    if (next[i].empty() || next[i].size() > 2) return {};
    if (next[i].size() == 1) { ends++; if (start < 0) start = i; }
  }
  if (ends != 2) return {};
  std::vector<int> order{start};
  for (int prev = -1, v = start; (int)order.size() < n;) {
    int to = next[v][0] != prev ? next[v][0] : next[v].size() > 1 ? next[v][1] : -1;
    if (to < 0) return {}; // the other end, before everything was passed: more than one piece
    prev = v;
    v = to;
    order.push_back(v);
  }
  return order;
}

// how many links apart every two things are (things with no way between them: one more than the furthest pair)
std::vector<std::vector<int>> linksApart(const std::vector<std::vector<int>> &next) {
  int n = (int)next.size(), furthest = 1;
  std::vector<std::vector<int>> d(n, std::vector<int>(n, -1));
  for (int s = 0; s < n; s++) {
    std::queue<int> q;
    q.push(s);
    d[s][s] = 0;
    while (!q.empty()) {
      int v = q.front();
      q.pop();
      for (int w : next[v]) if (d[s][w] < 0) { d[s][w] = d[s][v] + 1; furthest = std::max(furthest, d[s][w]); q.push(w); }
    }
  }
  for (auto &row : d) for (int &x : row) if (x < 0) x = furthest + 1;
  return d;
}

} // namespace

bool flowless(int things, const std::vector<NetLink> &links) {
  if (links.empty()) return false;
  bool arrows = false, plain = false;
  for (auto &l : links) (l.arrow ? arrows : plain) = true;
  if (!arrows) return true;
  if (plain) return false;
  // arrows only: one loop through everything they join (each thing left once and reached once, all in one piece)
  std::vector<int> out(things, 0), in(things, 0), to(things, -1);
  for (auto &l : links) {
    if (l.a == l.b) return false;
    out[l.a]++; in[l.b]++; to[l.a] = l.b;
  }
  int first = -1, joined = 0;
  for (int i = 0; i < things; i++) {
    if (!out[i] && !in[i]) continue;
    if (out[i] != 1 || in[i] != 1) return false;
    if (first < 0) first = i;
    joined++;
  }
  if (joined < 3) return false;
  int steps = 0;
  for (int v = to[first]; v != first && steps <= joined; v = to[v]) steps++;
  return steps + 1 == joined;
}

NetOut layoutNet(const NetInput &in) {
  NetOut out;
  const int n = (int)in.size.size();
  out.centre.assign(n, {in.area.x + in.area.w / 2, in.area.y + in.area.h / 2});
  if (n < 2) return out;
  auto next = neighbours(n, in.links);
  auto apart = linksApart(next);
  float widest = 0, tallest = 0;
  for (auto &s : in.size) { widest = std::max(widest, s.x); tallest = std::max(tallest, s.y); }
  const double link = std::max(widest + kGapAcross, tallest + kGapUp); // how long one link is drawn

  std::vector<double> x(n, 0), y(n, 0);
  const auto row = chain(next);
  for (size_t k = 0; k < row.size(); k++) x[row[k]] = k * link; // a chain is a row
  // anything else starts on a circle, the first thing declared at the top, the walk going clockwise...
  auto order = walk(next);
  const double radius = std::max(link, link * n / 6.283185307179586);
  for (int k = 0; row.empty() && k < n; k++) {
    double turn = 6.283185307179586 * k / n;
    x[order[k]] = radius * std::sin(turn);
    y[order[k]] = -radius * std::cos(turn);
  }
  // ...and settles by stress majorization: each thing goes to the average of where every other would have it stand
  for (int round = 0; row.empty() && round < kRounds; round++) {
    double moved = 0;
    for (int i = 0; i < n; i++) {
      double sx = 0, sy = 0, sw = 0;
      for (int j = 0; j < n; j++) {
        if (j == i) continue;
        double want = apart[i][j] * link, w = 1.0 / (double(apart[i][j]) * apart[i][j]);
        double dx = x[i] - x[j], dy = y[i] - y[j], now = std::hypot(dx, dy);
        if (now < 1e-9) { dx = 1; dy = 0; now = 1; } // two on one spot: apart sideways
        sx += w * (x[j] + want * dx / now);
        sy += w * (y[j] + want * dy / now);
        sw += w;
      }
      double nx = sx / sw, ny = sy / sw;
      moved = std::max(moved, std::hypot(nx - x[i], ny - y[i]));
      x[i] = nx;
      y[i] = ny;
    }
    if (moved < 0.005) break;
  }
  // a long picture (a chain, a chain with a few things hanging off it) lies along the stage, the first thing
  // declared at its left: the stage is wide, and a row is read from the left. A round one stays as it settled.
  {
    double mx = 0, my = 0, sxx = 0, syy = 0, sxy = 0;
    for (int i = 0; i < n; i++) { mx += x[i] / n; my += y[i] / n; }
    for (int i = 0; i < n; i++) { sxx += (x[i] - mx) * (x[i] - mx); syy += (y[i] - my) * (y[i] - my); sxy += (x[i] - mx) * (y[i] - my); }
    const double half = (sxx + syy) / 2, bend = std::hypot((sxx - syy) / 2, sxy), along = half + bend, across = half - bend;
    if (along > kLong * kLong * std::max(across, 1e-9)) {
      double turn = -0.5 * std::atan2(2 * sxy, sxx - syy), c = std::cos(turn), s = std::sin(turn);
      if ((x[0] - mx) * c - (y[0] - my) * s > 0) { c = -c; s = -s; } // the first declared on the left
      for (int i = 0; i < n; i++) {
        double dx = x[i] - mx, dy = y[i] - my;
        x[i] = mx + dx * c - dy * s;
        y[i] = my + dx * s + dy * c;
      }
    }
  }
  // into the area, centred. A picture too large is drawn smaller; a few small things are drawn larger, to be seen
  double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
  for (int i = 0; i < n; i++) {
    x0 = std::min(x0, x[i]); x1 = std::max(x1, x[i]);
    y0 = std::min(y0, y[i]); y1 = std::max(y1, y[i]);
  }
  const double roomX = std::max(1.0, double(in.area.w) - widest), roomY = std::max(1.0, double(in.area.h) - tallest);
  const double fitX = x1 > x0 ? roomX / (x1 - x0) : 1, fitY = y1 > y0 ? roomY / (y1 - y0) : 1;
  const double grow = std::max(1.0, std::min(kLongest / link, kFill * fitY));
  const double sy = std::min({grow, fitX, fitY});
  // The picture keeps its shape: a ring stays round. Only where, drawn that small, two things would stand too
  // near to see the link between them is it drawn wider than tall (boxes are wider than they are high, and the
  // stage has the width)
  auto touching = [&] {
    for (int i = 0; i < n; i++)
      for (int j = i + 1; j < n; j++)
        if (std::fabs(x[i] - x[j]) * sy < (in.size[i].x + in.size[j].x) / 2 + kApart && std::fabs(y[i] - y[j]) * sy < (in.size[i].y + in.size[j].y) / 2 + kApart) return true;
    return false;
  };
  const double sx = sy < 1 && touching() ? std::min({1.0, fitX, sy * kWiden}) : sy;
  out.overflow = sy < 1;
  const double cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
  for (int i = 0; i < n; i++)
    out.centre[i] = {float(in.area.x + in.area.w / 2 + (x[i] - cx) * sx), float(in.area.y + in.area.h / 2 + (y[i] - cy) * sy)};
  return out;
}

} // namespace place
