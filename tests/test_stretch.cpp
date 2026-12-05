// The speed button's sound (markup/stretch): a recording played faster or slower with its pitch kept.
//   make test
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest/doctest.h"
#include "../markup/stretch.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

using mk::Stretch;
using Pcm = std::vector<int16_t>;

static const int kRate = 48000;

// something like a held vowel: a 120 Hz voice with ten overtones, swelling and fading four times a second
static Pcm vowel(double seconds, double f0 = 120) {
  Pcm v((size_t)(seconds * kRate));
  for (size_t i = 0; i < v.size(); i++) {
    double t = (double)i / kRate, x = 0;
    for (int h = 1; h <= 10; h++) x += std::sin(2 * M_PI * f0 * h * t + h) / h;
    v[i] = (int16_t)(6000 * x * (0.7 + 0.3 * std::sin(2 * M_PI * 4 * t)));
  }
  return v;
}

struct Played {
  Pcm out;
  bool forward = true; // the place never went back
  size_t pos = 0;
  bool ended = false;
};

// play a recording through, asking for `ask` samples at a time. arrives: how much of it has come by each
// call (the voice is played while it is still being sent); speedAt: the speed, by how much has been played
template <class Arrives, class SpeedAt>
static Played play(const Pcm &src, Arrives arrives, SpeedAt speedAt, size_t ask = 512) {
  Stretch s;
  Played p;
  Pcm block(ask);
  for (int call = 0; call < 100000 && !s.ended(); call++) {
    size_t size = std::min(src.size(), (size_t)arrives(call));
    size_t before = s.pos();
    size_t n = s.read(src.data(), size, size == src.size(), speedAt(p.out.size()), block.data(), ask);
    p.out.insert(p.out.end(), block.begin(), block.begin() + (long)n);
    if (s.pos() < before) p.forward = false;
  }
  p.pos = s.pos();
  p.ended = s.ended();
  return p;
}
static Played play(const Pcm &src, float speed) {
  return play(src, [&](int) { return src.size(); }, [=](size_t) { return speed; });
}

// the length of one cycle of the voice, in samples, in the middle of a sound
static int period(const Pcm &v) {
  size_t from = v.size() / 2;
  int best = 0;
  double top = -1;
  for (int lag = 200; lag <= 800; lag++) {
    double dot = 0, a = 1, b = 1;
    for (int i = 0; i < 4800; i++) {
      double x = v[from + i], y = v[from + i + lag];
      dot += x * y; a += x * x; b += y * y;
    }
    if (double c = dot / std::sqrt(a * b); c > top) { top = c; best = lag; }
  }
  return best;
}
static int jump(const Pcm &v) { // the largest step from one sample to the next: a click is a large one
  int m = 0;
  for (size_t i = 1; i < v.size(); i++) m = std::max(m, std::abs(v[i] - v[i - 1]));
  return m;
}
static double loud(const Pcm &v) {
  double e = 0;
  for (int16_t x : v) e += (double)x * x;
  return std::sqrt(e / (double)std::max<size_t>(1, v.size()));
}

TEST_CASE("at its own speed a recording is played as it is") {
  Pcm src = vowel(1.0);
  Played p = play(src, 1.f);
  CHECK(p.out == src);
  CHECK(p.ended);
  CHECK(p.pos == src.size());
}

TEST_CASE("faster or slower: shorter or longer by that much, the pitch kept, no click, as loud") {
  Pcm src = vowel(2.0);
  REQUIRE(period(src) == 400); // 120 Hz
  for (float speed : {0.75f, 1.25f, 1.5f, 1.75f, 2.f}) {
    CAPTURE(speed);
    Played p = play(src, speed);
    CHECK(p.ended);
    CHECK(p.forward);
    CHECK(p.pos == src.size());
    CHECK(std::abs((double)p.out.size() - (double)src.size() / speed) <= 4 * Stretch::kHop);
    CHECK(std::abs(period(p.out) - 400) <= 4); // a faster tape would give 400 / speed
    CHECK(jump(p.out) <= jump(src) * 1.3);
    CHECK(loud(p.out) == doctest::Approx(loud(src)).epsilon(0.1));
  }
}

TEST_CASE("the place is the recording's: half way through the sound is half way through the recording") {
  Pcm src = vowel(2.0);
  Stretch s;
  Pcm block(512);
  size_t out = 0;
  while (out < (size_t)(0.5 * kRate)) out += s.read(src.data(), src.size(), true, 2.f, block.data(), block.size());
  CHECK(std::abs((double)s.pos() - 2.0 * (double)out) <= 2 * Stretch::kHop); // 0.5 s heard at twice the speed: 1 s in
}

TEST_CASE("played while it is still arriving: nothing is played that has not come, and all of it is played") {
  Pcm src = vowel(2.0);
  Pcm held = src; // what has not arrived yet is noise in the buffer: playing any of it would show as a click
  auto arrives = [](int call) { return 3000 + 700 * call; }; // slower than twice the speed needs: it has to wait
  Stretch s;
  Pcm out, block(512);
  bool waited = false, forward = true;
  for (int call = 0; call < 100000 && !s.ended(); call++) {
    size_t size = std::min(src.size(), (size_t)arrives(call));
    for (size_t i = 0; i < held.size(); i++) held[i] = i < size ? src[i] : (int16_t)(i % 2 ? 30000 : -30000);
    size_t before = s.pos();
    size_t n = s.read(held.data(), size, size == src.size(), 2.f, block.data(), block.size());
    if (n < block.size() && size < src.size()) waited = true;
    if (s.pos() < before) forward = false;
    out.insert(out.end(), block.begin(), block.begin() + (long)n);
  }
  CHECK(waited);
  CHECK(forward);
  CHECK(s.ended());
  CHECK(s.pos() == src.size());
  CHECK(jump(out) <= jump(src) * 1.3);
  CHECK(std::abs((double)out.size() - (double)src.size() / 2) <= 6 * Stretch::kHop);
}

TEST_CASE("the speed changed while a sentence plays: no click, and back at 1 it is the recording again") {
  Pcm src = vowel(3.0);
  auto speedAt = [](size_t played) { return played < 24000 ? 1.f : played < 60000 ? 2.f : 1.f; };
  Played p = play(src, [&](int) { return src.size(); }, speedAt);
  CHECK(p.ended);
  CHECK(p.forward);
  CHECK(p.pos == src.size());
  CHECK(jump(p.out) <= jump(src) * 1.3);
  REQUIRE(p.out.size() > 9600);
  CHECK(std::equal(p.out.end() - 9600, p.out.end(), src.end() - 9600)); // the last fifth of a second, sample for sample
}

TEST_CASE("a sound shorter than a window, and silence, are played whole") {
  Pcm blip = vowel(0.004); // 192 samples
  Played p = play(blip, 2.f);
  CHECK(p.out == blip);
  CHECK(p.ended);
  CHECK(p.pos == blip.size());
  Pcm quiet(48000, 0);
  Played q = play(quiet, 1.5f);
  CHECK(q.ended);
  CHECK(loud(q.out) == 0);
  CHECK(std::abs((double)q.out.size() - 32000) <= 4 * Stretch::kHop);
  Played none = play(Pcm{}, 2.f);
  CHECK(none.ended);
  CHECK(none.out.empty());
}
