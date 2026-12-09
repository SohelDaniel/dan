// place: ruler-and-compass constructions, in the world's own units. Where two strokes cross, and the point of a
// stroke nearest a given point: what a script means by "where these meet" and "the foot of the perpendicular".
// Pure geometry in doubles (a learner may be told the numbers), no engine and no pixels.
#pragma once
#include <vector>

namespace place {

struct Pt { double x = 0, y = 0; };

// A stroke as geometry. A Line is the whole line through a and b (a construction extends a ruler's edge); a Circle
// has its centre in a; a Curve is a run of points, closed when it is a polygon's outline.
struct Stroke {
  enum Kind { Line, Circle, Curve } kind = Line;
  Pt a, b;
  double r = 0;
  std::vector<Pt> pts;
  bool closed = false;
};

// Where s and t cross, in order along s: from a toward b on a line, counter-clockwise from its rightmost point on
// a circle, from its first point on a curve. Touching counts once. Empty when they do not cross.
std::vector<Pt> crossings(const Stroke &s, const Stroke &t);

// The point of s nearest p (on a line: the foot of the perpendicular). False for a stroke with nothing in it.
bool nearestOn(const Stroke &s, Pt p, Pt &out);

} // namespace place
