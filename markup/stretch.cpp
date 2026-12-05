#include "stretch.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace mk {

Stretch::Stretch() : up_(kHop) {
  for (int i = 0; i < kHop; i++) up_[i] = 0.5f - 0.5f * std::cos(3.14159265f * ((float)i + 0.5f) / (float)kHop);
  buf_.reserve(4 * (size_t)kHop); // the audio thread never allocates: a piece is a hop, the last one under three
  reset();
}

void Stretch::reset() {
  buf_.clear();
  at_ = 0;
  step_ = 1;
  clock_ = want_ = 0;
  next_ = 0;
  plain_ = true;
  ended_ = false;
}

// Of the places a window may start (target + lo .. target + hi), the one whose first half is most like what
// followed the last window. Looked for coarsely (every fourth place, every fourth sample: speech is slow enough
// for that), then exactly round the best.
long Stretch::best(const int16_t *src, long target, long lo, long hi) const {
  const int16_t *a = src + next_;
  auto like = [&](long d, int every) {
    const int16_t *b = src + target + d;
    double dot = 0, energy = 1; // 1: silence is like nothing in particular, not like everything
    for (int i = 0; i < kHop; i += every) {
      dot += (double)a[i] * b[i];
      energy += (double)b[i] * b[i];
    }
    return dot / std::sqrt(energy);
  };
  long pick = std::clamp((long)next_ - target, lo, hi); // carrying straight on, when that is in reach
  double top = like(pick, 4);
  for (long d = lo; d <= hi; d += 4)
    if (double v = like(d, 4); v > top) { top = v; pick = d; }
  long fine = pick;
  top = like(pick, 1);
  for (long d = std::max(lo, pick - 3); d <= std::min(hi, pick + 3); d++)
    if (double v = like(d, 1); v > top) { top = v; fine = d; }
  return fine;
}

bool Stretch::hop(const int16_t *src, size_t size, bool done, float speed) {
  buf_.clear();
  at_ = 0;
  long target = std::lround(want_);
  long lo = std::max<long>(-kSearch, -target), hi = std::min<long>(kSearch, (long)size - kHop - target);
  if (next_ + kHop > size || hi < lo) {
    if (!done) return false; // more is coming: wait for it
    if (ended_) return false;
    // the end: what is left is played as it is (under three hops)
    ended_ = true;
    size_t left = size > next_ ? size - next_ : 0;
    left = std::min(left, buf_.capacity());
    buf_.assign(src + next_, src + next_ + left);
    step_ = left ? ((double)size - clock_) / (double)left : 1;
    next_ = size;
    if (!left) clock_ = (double)size;
    return left > 0;
  }
  long from = target + best(src, target, lo, hi);
  buf_.resize(kHop);
  for (int i = 0; i < kHop; i++)
    buf_[i] = (int16_t)std::lround((1 - up_[i]) * (float)src[next_ + i] + up_[i] * (float)src[from + i]);
  next_ = (size_t)from + kHop;
  step_ = speed;
  want_ += (double)speed * kHop;
  return true;
}

size_t Stretch::read(const int16_t *src, size_t size, bool done, float speed, int16_t *out, size_t n) {
  size_t got = 0;
  while (got < n) {
    if (at_ < buf_.size()) { // a piece made earlier
      size_t k = std::min(n - got, buf_.size() - at_);
      std::memcpy(out + got, buf_.data() + at_, k * sizeof(int16_t));
      at_ += k;
      got += k;
      clock_ = std::min((double)size, clock_ + step_ * (double)k);
      if (ended_ && at_ >= buf_.size()) clock_ = (double)size;
      continue;
    }
    if (ended_) break;
    if (plain_ && speed == 1.f) { // as recorded: no window, no search
      size_t k = std::min(n - got, size > next_ ? size - next_ : 0);
      if (k) std::memcpy(out + got, src + next_, k * sizeof(int16_t));
      next_ += k;
      got += k;
      clock_ = want_ = (double)next_;
      if (done && next_ >= size) ended_ = true;
      if (got < n) break;
      continue;
    }
    plain_ = false;
    if (!hop(src, size, done, speed)) break;
  }
  return got;
}

} // namespace mk
