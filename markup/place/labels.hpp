// place: label placement, the way map renderers place city names. Each label gets candidate spots
// around the thing it names (8 sides at a few distances, or points along a curve); labels are placed
// most-important first, each at its cheapest spot. Cost = side preference + distance + overlap with
// things, other labels, lines and reserved zones. A label keeps its previous side unless another is
// clearly better (hysteresis), so labels don't flip back and forth as things move.
#pragma once
#include "geom.hpp"
#include <vector>

namespace place {

struct LabelReq {
  Rect anchor;                    // the thing it names
  Vec size;                       // the label's box
  int priority = 1;               // higher: placed first; 2+: never hidden
  std::vector<Side> sides;        // allowed sides, best first (empty: S, E, N, W, then diagonals)
  std::vector<Vec> along;         // extra candidate centres (e.g. points near a curve's end)
  std::vector<Vec> spots;         // candidate centres that come before any side, best first (inside the shape it names)
  int prevSide = -1;              // where it was last time (index into sides, -2 for an `along` spot, kSpot - k for spot k)
  bool prevFar = false;           // and whether that was on one of the far rings
  bool settled = false;           // the line across it has stood still for a moment: no passing thing to ride out
  float sticky = 0;               // extra worth of staying put: a thin line sweeping past beats a jump
  int owner = -1;                 // obstacle index of the thing it names (it may sit on it)
  int ownStroke = -1;             // stroke index of the line it names (a link's label may sit on its link)
  std::vector<Rect> foreign;      // areas it doesn't belong in (another group: there it would read as theirs)
};

struct LabelOut {
  static constexpr int kSpot = -3; // side of the request's first spot; the k-th is kSpot - k
  Rect box;
  int side = -1;                  // index into the request's sides (-2: along; kSpot - k: its k-th spot)
  bool far = false;               // on one of the far rings
  bool shown = true;
  bool clean = true;              // no overlap at all
};

// How the placer goes about it, where that is being changed (Features::names). All off is the placer as released.
struct LabelRules {
  // A name whose best near spot has any overlap looks at the far rings; as released, only one that covers a thing
  // does (a line through a name costs 120, under the 500 at which "nothing clean nearby" begins). It steps out
  // only for a line that has come to rest across it (`settled`), never for one that is passing: a sweep made
  // names hop out and back. A name with no place yet, and one already out there, look at once. And a line that
  // has come to rest is no longer ridden out: the name leaves it then, not six tenths of a second after it came.
  bool farWhenCrossed = false;
};

struct LabelWorld {
  LabelRules rules;
  Rect bounds{0, 0, 1280, 720};
  std::vector<Rect> obstacles;               // things (bodies, blocks)
  std::vector<std::vector<Vec>> strokes;     // curves, links, axes: labels shouldn't sit on them
  std::vector<Rect> zones;                   // reserved screen areas (title, subtitles)
};

// Why a label stands where it does, for whoever asks (a trace; never used to place): what its spot lies on, when
// its turn came, and whether a spot free of everything the placer knows existed among the spots and rings it
// tries first, the far rings, or a wider search than it makes.
struct LabelWhy {
  float over = 0;   // the overlap part of its spot's cost: 0 when it lies on nothing
  int turn = 0;     // its place in the order labels were placed in
  bool freeNear = false, freeFar = false, freeWide = false;
};

std::vector<LabelOut> placeLabels(const std::vector<LabelReq> &reqs, const LabelWorld &world, std::vector<LabelWhy> *why = nullptr);

} // namespace place
