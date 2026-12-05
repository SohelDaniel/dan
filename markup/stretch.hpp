// A recording played faster or slower with its pitch kept: the speed button under the stage.
//
// One recording is kept of each sentence, at the pace the voice was asked for. Another speed is made here, as
// the sound goes out: short windows of the recording are laid over each other closer together (faster) or
// further apart (slower), each one moved a little to where it lines up with the sound before it, so a vowel
// keeps its pitch and nothing clicks (WSOLA). The numbers are the ones Chrome plays a video at another speed
// with: windows of 20 ms, half overlapped, each looked for within 15 ms of where it should be.
//
// No raylib and no threads here: the voice (tts.cpp) calls `read` from its audio callback.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mk {

class Stretch {
public:
  static constexpr int kHop = 480;     // 10 ms at 48 kHz: half a window
  static constexpr int kSearch = 720;  // a window is looked for this far either side of its place (15 ms)

  Stretch();
  void reset(); // another recording, from its start

  // The next `n` samples to play, from a recording of `size` samples so far (`done`: no more are coming), at
  // `speed` times its own pace. Returns how many were written: fewer when the recording has no more to give
  // yet (the rest is the caller's silence, and the place waits), or is over.
  size_t read(const int16_t *src, size_t size, bool done, float speed, int16_t *out, size_t n);

  // Where in the recording the sound handed out so far has got to, in its samples: the voice's clock.
  size_t pos() const { return (size_t)clock_; }
  bool ended() const { return ended_ && at_ >= buf_.size(); }

private:
  bool hop(const int16_t *src, size_t size, bool done, float speed); // the next piece into buf_; false: nothing to give
  long best(const int16_t *src, long target, long lo, long hi) const; // where the next window lines up best

  std::vector<float> up_;   // a window's rising half; the falling half is 1 - up_
  std::vector<int16_t> buf_; // a piece made and not yet handed out
  size_t at_ = 0;           // how much of buf_ has been handed out
  double step_ = 1;         // the recording's samples to one of buf_'s
  double clock_ = 0;        // pos()
  double want_ = 0;         // where the next window should come from
  size_t next_ = 0;         // the sample that follows the last window: what the next one has to line up with
  bool plain_ = true;       // nothing has been stretched yet: at speed 1 the recording is copied as it is
  bool ended_ = false;
};

} // namespace mk
