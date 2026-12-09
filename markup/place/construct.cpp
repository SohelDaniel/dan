#include "construct.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace place {
namespace {

const double kTwoPi = 6.283185307179586;

Pt along(Pt a, Pt b, double t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }
double dist(Pt a, Pt b) { return std::hypot(a.x - b.x, a.y - b.y); }

// the line through a and b against the line through c and d: how far along each they cross (false: parallel)
bool lineLine(Pt a, Pt b, Pt c, Pt d, double &t, double &u) {
  double rx = b.x - a.x, ry = b.y - a.y, sx = d.x - c.x, sy = d.y - c.y;
  double den = rx * sy - ry * sx;
  if (std::fabs(den) <= 1e-12 * (std::hypot(rx, ry) * std::hypot(sx, sy) + 1e-300)) return false;
  t = ((c.x - a.x) * sy - (c.y - a.y) * sx) / den;
  u = ((c.x - a.x) * ry - (c.y - a.y) * rx) / den;
  return true;
}

// the line through a and b against a circle: how far along the line each crossing is, nearer a first
std::vector<double> lineCircle(Pt a, Pt b, Pt c, double r) {
  double dx = b.x - a.x, dy = b.y - a.y, fx = a.x - c.x, fy = a.y - c.y;
  double A = dx * dx + dy * dy, B = 2 * (fx * dx + fy * dy), C = fx * fx + fy * fy - r * r;
  if (A <= 0) return {};
  double disc = B * B - 4 * A * C, slack = 1e-9 * (B * B + 4 * A * r * r + 1e-300);
  if (disc < -slack) return {};
  if (disc <= slack) return {-B / (2 * A)}; // a tangent touches once
  double q = std::sqrt(disc);
  return {(-B - q) / (2 * A), (-B + q) / (2 * A)};
}

std::vector<Pt> circleCircle(Pt c0, double r0, Pt c1, double r1) {
  double d = dist(c0, c1);
  if (d <= 1e-12 || d > r0 + r1 + 1e-9 * d || d < std::fabs(r0 - r1) - 1e-9 * d) return {};
  double a = (d * d + r0 * r0 - r1 * r1) / (2 * d), h2 = r0 * r0 - a * a;
  Pt m = along(c0, c1, a / d);
  if (h2 <= 1e-12 * r0 * r0) return {m};
  double h = std::sqrt(h2), ux = (c1.y - c0.y) / d, uy = -(c1.x - c0.x) / d;
  return {{m.x + h * ux, m.y + h * uy}, {m.x - h * ux, m.y - h * uy}};
}

// a curve's pieces, the closing one included
template <class F> void eachPiece(const Stroke &s, F f) {
  size_t n = s.pts.size(), last = s.closed ? n : n - 1;
  for (size_t i = 0; n >= 2 && i < last; i++) f(i, s.pts[i], s.pts[(i + 1) % n]);
}

bool within(double t) { return t >= -1e-9 && t <= 1 + 1e-9; }

double turnOf(const Stroke &circle, Pt p) { // counter-clockwise from the rightmost point, 0..2π
  double a = std::atan2(p.y - circle.a.y, p.x - circle.a.x);
  return a < 0 ? a + kTwoPi : a;
}

// crossings with where each lies along s, unsorted
std::vector<std::pair<double, Pt>> found(const Stroke &s, const Stroke &t) {
  std::vector<std::pair<double, Pt>> out;
  if (s.kind == Stroke::Curve) {
    eachPiece(s, [&](size_t i, Pt a, Pt b) {
      if (t.kind == Stroke::Line) {
        double u, v;
        if (lineLine(a, b, t.a, t.b, u, v) && within(u)) out.push_back({i + u, along(a, b, u)});
      } else if (t.kind == Stroke::Circle) {
        for (double u : lineCircle(a, b, t.a, t.r)) if (within(u)) out.push_back({i + u, along(a, b, u)});
      } else {
        eachPiece(t, [&](size_t, Pt c, Pt d) {
          double u, v;
          if (lineLine(a, b, c, d, u, v) && within(u) && within(v)) out.push_back({i + u, along(a, b, u)});
        });
      }
    });
    return out;
  }
  if (t.kind == Stroke::Curve) { // found from the curve's side, then placed along s
    Stroke flip = t;
    for (auto &[where, p] : found(flip, s)) {
      double u = s.kind == Stroke::Circle ? turnOf(s, p)
                                          : ((p.x - s.a.x) * (s.b.x - s.a.x) + (p.y - s.a.y) * (s.b.y - s.a.y));
      out.push_back({u, p});
    }
    return out;
  }
  if (s.kind == Stroke::Line && t.kind == Stroke::Line) {
    double u, v;
    if (lineLine(s.a, s.b, t.a, t.b, u, v)) out.push_back({u, along(s.a, s.b, u)});
  } else if (s.kind == Stroke::Line) {
    for (double u : lineCircle(s.a, s.b, t.a, t.r)) out.push_back({u, along(s.a, s.b, u)});
  } else if (t.kind == Stroke::Line) {
    for (double u : lineCircle(t.a, t.b, s.a, s.r)) { Pt p = along(t.a, t.b, u); out.push_back({turnOf(s, p), p}); }
  } else {
    for (Pt p : circleCircle(s.a, s.r, t.a, t.r)) out.push_back({turnOf(s, p), p});
  }
  return out;
}

double sizeOf(const Stroke &s) {
  if (s.kind == Stroke::Circle) return s.r;
  if (s.kind == Stroke::Line) return dist(s.a, s.b);
  double far = 0;
  for (auto &p : s.pts) far = std::max(far, dist(p, s.pts.front()));
  return far;
}

} // namespace

std::vector<Pt> crossings(const Stroke &s, const Stroke &t) {
  auto hits = found(s, t);
  std::stable_sort(hits.begin(), hits.end(), [](auto &a, auto &b) { return a.first < b.first; });
  // two pieces of a curve share their joint: a crossing there is one crossing
  double same = 1e-7 * std::max(sizeOf(s), sizeOf(t)) + 1e-12;
  std::vector<Pt> out;
  for (auto &[where, p] : hits) {
    bool seen = false;
    for (auto &q : out) seen = seen || dist(p, q) <= same;
    if (!seen) out.push_back(p);
  }
  return out;
}

bool nearestOn(const Stroke &s, Pt p, Pt &out) {
  if (s.kind == Stroke::Line) {
    double dx = s.b.x - s.a.x, dy = s.b.y - s.a.y, len2 = dx * dx + dy * dy;
    if (len2 <= 0) return false;
    out = along(s.a, s.b, ((p.x - s.a.x) * dx + (p.y - s.a.y) * dy) / len2);
    return true;
  }
  if (s.kind == Stroke::Circle) {
    double d = dist(p, s.a);
    if (d <= 0 || s.r <= 0) return false;
    out = along(s.a, p, s.r / d);
    return true;
  }
  double least = -1;
  eachPiece(s, [&](size_t, Pt a, Pt b) {
    double dx = b.x - a.x, dy = b.y - a.y, len2 = dx * dx + dy * dy;
    double t = len2 > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / len2, 0.0, 1.0) : 0;
    Pt q = along(a, b, t);
    if (double d = dist(p, q); least < 0 || d < least) { least = d; out = q; }
  });
  return least >= 0;
}

} // namespace place
