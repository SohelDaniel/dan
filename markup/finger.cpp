// The pointer: the teacher's finger. One dot with a short tail that belongs to the voice.
//
// It sets off for a thing a moment before the word that points at it and is there on the word. It draws the thing
// once or twice (a loop round it; a line, an arrow or a curve is run along instead), then keeps moving on it,
// slowly, for as long as the voice is on that thing: until the next pointing, or the end of a sentence that pointed
// at nothing. A thing that moves carries it along, and one thing that arrives or changes on a word takes it, as a
// hand goes where the chalk is.
//
// Before, every pointing was a box that came up round the thing and was gone in a second. That draws the eye and
// then lets it go while the voice is still on the thing (the user, 2026-11-28: "it leaves the eyes open";
// reports/Pointing audit 2026-11-28.md). The script writes nothing for this: what `[id]`, `{expr}`, `indicate`, a
// `send` landing and pointing ahead used to ring, the pointer now goes to.
//
// It is not part of the picture: no ink for the checker, nothing in the readback, and an instant engine has none.
#include "engine.hpp"
#include <algorithm>
#include <cmath>

namespace mk {
using namespace rm;
namespace {
const float kLead = 0.32f;   // it leaves this long before its word
const float kTail = 0.34f;   // how many seconds of its own way it trails
const float kLinger = 2.5f;  // with no voice at all, it goes after this long
const float kGone = 0.3f;    // its thing has left the stage for this long: so does it

float dist(Vector2 a, Vector2 b) { return std::hypot(b.x - a.x, b.y - a.y); }
Vector2 mix(Vector2 a, Vector2 b, float k) { return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k}; }
float lengthOf(const std::vector<Vector2> &p) {
  float len = 0;
  for (size_t i = 1; i < p.size(); i++) len += dist(p[i - 1], p[i]);
  return len;
}
// the point a share u (0..1) of the way along a line
Vector2 pointAlong(const std::vector<Vector2> &p, float u) {
  float want = std::clamp(u, 0.f, 1.f) * lengthOf(p);
  for (size_t i = 1; i < p.size(); i++) {
    float seg = dist(p[i - 1], p[i]);
    if (want <= seg || i + 1 == p.size()) return mix(p[i - 1], p[i], seg > 0 ? std::min(1.f, want / seg) : 0);
    want -= seg;
  }
  return p.empty() ? Vector2{0, 0} : p.back();
}
// where on its path a pointer that has gone `laps` round stands: a loop goes round and round, a line there and back
Vector2 onPath(const std::vector<Vector2> &path, bool loop, float laps) {
  if (loop) {
    std::vector<Vector2> closed = path;
    closed.push_back(path.front());
    return pointAlong(closed, laps - std::floor(laps));
  }
  float there = std::fmod(laps, 2.f);
  return pointAlong(path, there <= 1 ? there : 2 - there);
}
} // namespace

// The way the pointer keeps to on a thing, as the thing is drawn now. A stroke (a link, a curve, a line, an arrow)
// is its own line; anything else goes by its box. A box round a slanted arrow covered whatever stood beside it.
bool Engine::fingerPath(const std::string &ref, std::vector<Vector2> &path, bool &loop) {
  path.clear();
  loop = false;
  if (auto l = links_.find(ref); l != links_.end()) {
    path = linkGeometry(l->second).line;
    return path.size() >= 2;
  }
  Mark *m = mark(baseId(ref));
  if (!m || !m->positioned) return false;
  if (ref.find('[') == std::string::npos) {
    DataScope scope(*this, dataViewOf(*m));
    std::string k = effectiveKind(*m), schema = schemaOf(*m);
    Vector2 a, b;
    bool slope;
    if (isSpace(schema) && (k == "vector" || k == "line" || k == "arrow" || k == "path")) path = spaceStroke(*m);
    else if (isAxes(schema) && isCurveKind(k)) path = curvePoints(*m);
    else if (isAxes(schema) && (k == "line" || k == "arrow") && lineEnds(*m, a, b, slope)) path = {a, b};
    else if (isAxes(schema) && k == "vector" && vectorEnds(*m, a, b)) path = {a, b};
    if (path.size() >= 2 && lengthOf(path) > 24) return true;
    path.clear();
  }
  Rectangle box;
  if (!refBox(ref, box)) return false;
  // by its shape: a long line of writing (a formula, a row of cells) is run along underneath, as a finger goes
  // under it; something small is looped round; something big gets a loop in the middle of it, the size of a hand
  if (box.width > 220 && box.height < 80) {
    path = {{box.x, box.y + box.height + 6}, {box.x + box.width, box.y + box.height + 6}};
    return true;
  }
  if (box.height > 220 && box.width < 80) {
    path = {{box.x - 6, box.y}, {box.x - 6, box.y + box.height}};
    return true;
  }
  float big = std::max(box.width, box.height);
  float corner = std::clamp(2 + (big - 60) / 80, 2.f, 5.f); // 2: an ellipse; more: squarer
  float out = 1.25f - 0.2f * (corner - 2) / 3;              // an ellipse has to stand further out to clear the corners
  float rx = std::clamp(box.width / 2 * out + 7, 12.f, 90.f), ry = std::clamp(box.height / 2 * out + 7, 12.f, 64.f);
  Vector2 c{box.x + box.width / 2, box.y + box.height / 2};
  for (int i = 0; i < 64; i++) {
    float t = 2 * PI * (float)i / 64, cs = std::cos(t), sn = std::sin(t);
    path.push_back({c.x + rx * std::copysign(std::pow(std::fabs(cs), 2 / corner), cs),
                    c.y + ry * std::copysign(std::pow(std::fabs(sn), 2 / corner), sn)});
  }
  loop = true;
  return true;
}

// Send the pointer to a thing. `within`: the word that points is this many seconds away (it left early for it).
// A thing that has no place yet (it arrived this very frame) is gone to as soon as it has one.
void Engine::pointTo(const std::string &ref, float within) {
  if (opt_.instant) return;
  Finger &f = finger_;
  std::vector<Vector2> path;
  bool loop;
  if (!fingerPath(ref, path, loop)) {
    if (f.want != ref) { f.want = ref; f.wanted = 0; }
    return;
  }
  f.want.clear();
  f.pointed = true;
  f.leaving = false;
  f.lost = 0;
  if (f.ref == ref) { // already on it or on its way: said again, it is drawn again
    if (f.fly >= 1 && f.on > 0.8f) f.on = 0;
    return;
  }
  // it joins a loop where it meets it; a line it starts at its beginning (an arrow: from tail to tip)
  float u0 = 0;
  bool visible = f.show > 0.05f && !f.ref.empty();
  if (loop && visible) {
    size_t nearest = 0;
    for (size_t i = 1; i < path.size(); i++)
      if (dist(path[i], f.pos) < dist(path[nearest], f.pos)) nearest = i;
    u0 = (float)nearest / (float)path.size();
  }
  Vector2 entry = onPath(path, loop, u0);
  if (!visible) { // it comes in from just outside the thing
    Vector2 mid{0, 0};
    for (auto &p : path) { mid.x += p.x / (float)path.size(); mid.y += p.y / (float)path.size(); }
    float off = dist(mid, entry);
    Vector2 away = off > 1 ? Vector2{(entry.x - mid.x) / off, (entry.y - mid.y) / off} : Vector2{-0.8f, 0.6f};
    f.pos = {entry.x + away.x * 46, entry.y + away.y * 46};
    f.tail.clear();
  }
  f.ref = ref;
  f.from = f.pos;
  f.fly = 0;
  f.flyDur = within > 0 ? std::clamp(within, 0.14f, 0.5f) : std::clamp(dist(f.pos, entry) / 1600, 0.16f, 0.4f);
  f.laps = u0;
  f.on = 0;
}

// The pointer sets off for the next word that points a little before the word is said. Only the next one: a later
// word's turn comes when this one is done. Until the voice's word times are known there is nothing to lead.
void Engine::leadFinger() {
  if (opt_.instant || !say_.active) return;
  for (size_t w = say_.nextWord; w < say_.words.size(); w++)
    for (auto &h : say_.words[w].hooks) {
      if (h.rfind("@pt:", 0) != 0) continue;
      float in = say_.start[w] - say_.t;
      if (in <= kLead && !(finger_.ledSay == say_.uid && finger_.ledWord == w)) {
        finger_.ledSay = say_.uid;
        finger_.ledWord = w;
        pointTo(h.substr(4), std::max(in, 0.01f));
      }
      return;
    }
}

// A sentence that pointed at nothing has moved on from the thing: the pointer goes with its last word.
void Engine::fingerSentenceEnd() {
  if (!finger_.pointed) finger_.leaving = true;
  finger_.pointed = false;
}

void Engine::tickFinger(float dt) {
  Finger &f = finger_;
  if (opt_.instant) return;
  if (!f.want.empty()) { // has it a place by now?
    std::string want = f.want;
    if ((f.wanted += dt) > 0.5f) f.want.clear();
    else pointTo(want);
  }
  if (f.ref.empty()) return;
  f.quiet = say_.active ? 0 : f.quiet + dt;
  if (f.quiet > kLinger) f.leaving = true;

  std::vector<Vector2> path;
  bool loop = false;
  Obj *o = find(baseId(f.ref));
  bool there = o && fingerPath(f.ref, path, loop);
  // a thing still coming in on its word is there; one that has faded out, or left, is not
  if (there && f.on > 1.2f && alphaOf(*o) < 0.05f) there = false;
  f.lost = there ? 0 : f.lost + dt;
  if (f.lost > kGone) f.leaving = true;

  if (there) {
    if (f.fly < 1) {
      f.fly = std::min(1.f, f.fly + dt / f.flyDur);
      Vector2 to = onPath(path, loop, f.laps);
      // an arc, like an arm's: the middle of the way lifted to the side that is up
      Vector2 side{to.y - f.from.y, f.from.x - to.x};
      if (side.y > 0) side = {-side.x, -side.y};
      float far = dist(f.from, to), lift = far > 1 ? std::min(far * 0.18f, 60.f) / far : 0;
      Vector2 mid = mix(f.from, to, 0.5f);
      mid = {mid.x + side.x * lift, mid.y + side.y * lift};
      float k = rate::smooth(f.fly);
      f.pos = mix(mix(f.from, mid, k), mix(mid, to, k), k);
    } else {
      // quick at first, so the thing is drawn once (twice when it is small), then slowly for as long as it stays
      float len = lengthOf(path);
      float quickLap = std::clamp(len / 520, 0.42f, 1.3f), quickLaps = loop && len < 260 ? 2.f : 1.f;
      float slowLap = std::max(loop ? 2.6f : 2.2f, len / 100);
      float slow = rate::smooth(std::clamp((f.on - quickLaps * quickLap) / 0.5f, 0.f, 1.f));
      f.laps += dt * ((1 - slow) / quickLap + slow / slowLap);
      f.on += dt;
      f.pos = onPath(path, loop, f.laps);
    }
  }
  f.show += ((f.leaving ? 0.f : 1.f) - f.show) * std::min(1.f, dt * (f.leaving ? 5.f : 12.f));
  f.tail.push_back({f.pos, clock_});
  while (!f.tail.empty() && clock_ - f.tail.front().second > kTail) f.tail.pop_front();
  if (f.leaving && f.show < 0.02f) f = Finger{};
}

void Engine::drawFinger() {
  const Finger &f = finger_;
  float a = f.show * stageFade_;
  if (f.ref.empty() || a <= 0.01f) return;
  for (size_t i = 1; i < f.tail.size(); i++) { // the tail thins and fades the older it is
    float k = 1 - (clock_ - f.tail[i].second) / kTail;
    DrawLineEx(f.tail[i - 1].first, f.tail[i].first, 1.2f + 3.2f * k, fade(col::yellow, (0.05f + 0.6f * k) * a));
  }
  DrawCircleV(f.pos, 12, fade(col::yellow, 0.16f * a));
  DrawCircleV(f.pos, 7, fade(col::yellow, 0.34f * a));
  DrawCircleV(f.pos, 4.2f, fade(Color{255, 242, 196, 255}, a));
}

} // namespace mk
