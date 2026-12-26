// A trace of a script as it is played, for what happens between two looks of the layout report: a collision
// that lasts a quarter of a second, a thing the layout moves that the script did not touch
// (tools/transitions.mjs counts them). Ten times a second it writes what changed, a line each, tab-separated:
//
//   S  t  score  overlaps        a sample
//   M  message …                 what the checker says now (written when that changed); a message that begins
//                                with ~ is about a hidden thing's ghost
//   W  why  detail  a  b …       for each overlap with a name on one side: what the label placer knew of the
//                                name (Engine::nameOverlaps), and the two inks; why begins with ~ for a ghost
//   I  kind  id  what  x y w h   a body (0), a group (3) or a view's frame (6) is here now
//   X  kind  id  what            it is gone
//   L  key  line                 a line of the scene's readback is new or changed ("mark p", "param k", "camera")
//   Y  key                       that line is gone
//
// It only looks: a script plays the same with and without it.
#pragma once
#include "engine.hpp"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace mk {

class Trace {
public:
  static constexpr int kEvery = 6; // frames between two samples: a tenth of a second at 60 a second

  explicit Trace(const std::string &path);
  ~Trace();
  Trace(const Trace &) = delete;
  Trace &operator=(const Trace &) = delete;

  bool open() const { return f_ != nullptr; }
  // the stage as it is at t, with the checker's verdict on it (asked once, by the caller)
  void sample(Engine &eng, float t, const place::Report &verdict, const std::vector<std::string> &messages, const std::vector<char> &ghostly);

private:
  using Kept = std::map<std::string, std::string>;
  void changes(char came, char went, Kept &was, Kept &now); // writes what differs, then keeps `now`

  FILE *f_ = nullptr;
  Kept ink_, lines_; // as last written
  std::string said_, why_;
};

} // namespace mk
