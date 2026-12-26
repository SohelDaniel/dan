// A trace of a script as it is played, for what happens between two looks of the layout report: a collision
// that lasts a quarter of a second, a thing the layout moves that the script did not touch
// (tools/transitions.mjs counts them). Ten times a second it writes what changed, a line each, tab-separated:
//
//   S  t  score  overlaps        a sample
//   Z  scale                     the scale the stage is drawn at now (written when it changed). A box below is
//                                as it is laid out: a picture that is drawn smaller shows in no box
//   M  message …                 what the checker says now (written when that changed); a message that begins
//                                with ~ is about a hidden thing's ghost
//   W  why  detail  a  b …       for each overlap with a name on one side: what the label placer knew of the
//                                name (Engine::nameOverlaps), and the two inks; why begins with ~ for a ghost
//   P                            another stretch of the script has begun: a `part` or a `scene` line was run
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
  float scale_ = -1;   // as last written
  size_t stretch_ = 0; // the stretch of the script the last sample was in
};

// A script as it arrives while a lesson is being given, for a report that plays it so (--written): not whole, a
// beat at a time. A beat is a sentence and the lines after it, sent when the next sentence has been written; the
// lines before an answer's first sentence go with that sentence (chat/beats.mjs). An answer begins at a `part`
// line, and is not written before the one before it has been played. A stage that looks ahead (the feature
// `ahead`) knows only what has arrived: played whole, a lesson says what a part played again will look like,
// played as written, what its first hearing did.
struct Beat {
  std::string text;   // its lines
  bool opens = false; // an answer's first beat: it arrives when everything before it has been played
  float after = 0;    // any other: so many seconds after its answer's first
};
// `pace`: how many times as fast as the voice speaks the tutor writes (measured: three to four)
std::vector<Beat> asWritten(const std::string &script, float pace);

} // namespace mk
