// The learner's hand moves things. A press on the picture that turns into a drag is one of three gestures,
// settled by where it began:
//   - on a thing drawn from a number the tutor offered a slider for (`set=learner`): the number follows the
//     hand, so the thing does. Only there: a thing the script gives no slider for cannot be moved.
//   - in a 3D view: the view turns with the hand, on top of the tutor's camera, and is given back when the
//     tutor next moves that camera.
//   - on a stage looked at closer: the view moves. Closer is a pinch (or the wheel with Command held) about
//     the pointer, up to three times; two fingers move the view too; two clicks on the empty stage put it back.
//
// None of it is the lesson's. The number is the script's own param, changed the way its slider changes it (the
// stage says so: `@ev set k 2.5`). A turn and a closer look change only how the stage is drawn: every scale,
// every place and the checker's picture are as they were (axiom 2), nothing is in the readback, an instant
// engine has no hand, and both return in an eased move (axiom 4). The closer look gives way to the lesson: when
// the tutor points at something out of view, or something arrives there, the whole stage comes back.
#include "engine.hpp"
#include <algorithm>
#include <cmath>

namespace mk {
using namespace rm;

// ---------------------------------------------------------------- where the stage is drawn
// the stage is scaled round its centre when a scene outgrew it (zoom_), then looked at closer (look_)
Vector2 Engine::frameAt(Vector2 q) const {
  Rectangle S = stageRect();
  Vector2 c{S.x + S.width / 2, S.y + S.height / 2};
  return (c + (q - c) * zoom_) * look_.z + look_.o;
}
Vector2 Engine::stageAt(Vector2 p) const {
  Rectangle S = stageRect();
  Vector2 c{S.x + S.width / 2, S.y + S.height / 2};
  return c + ((p - look_.o) * (1 / look_.z) - c) * (1 / zoom_);
}
Rectangle Engine::lookSees() const {
  Vector2 a = stageAt({0, 0}), b = stageAt({(float)W, (float)H});
  return {a.x, a.y, b.x - a.x, b.y - a.y};
}

// ---------------------------------------------------------------- a number, held by the thing drawn from it
std::string Engine::sliderOf(const std::string &ref) {
  std::string id = baseId(ref);
  if (id.empty() || !find(id)) return "";
  for (auto &pid : order_)
    if (Mark *k = mark(pid); k && pid != id && learnerSets(*k) && alphaOf(*k) > 0.01f && leansOn(id, pid)) return pid;
  return "";
}

// Where a thing's own numbers put it on the stage: its point on a plot (a line's far end first, the end a
// number usually moves), a curve where it passes the hand (`near`), its point in space. Read from the
// properties, so it can be asked for a value the number does not have yet.
bool Engine::placedBy(const Mark &m, Vector2 near, Vector2 &at) {
  DataScope scope(*this, dataViewOf(m));
  std::string s = schemaOf(m);
  if (isAxes(s) && isCurveKind(effectiveKind(m))) { // a curve is held where the hand is: it rises and falls under it
    std::vector<Vector2> pts = curvePoints(m);
    if (pts.empty()) return false;
    at = pts[0];
    for (auto &q : pts)
      if (std::fabs(q.x - near.x) < std::fabs(at.x - near.x)) at = q;
    return true;
  }
  if (isSpace(s)) {
    viz::V3 p;
    if (!spacePoint(m, p)) return false;
    viz::Projected q = spc_.proj.project(p);
    at = {(float)q.x, (float)q.y};
    return true;
  }
  if (!isAxes(s)) return false;
  for (auto [kx, ky] : {std::pair{"x2", "y2"}, std::pair{"x", "y"}}) {
    bool hx, hy;
    double x = num(m, kx, &hx), y = num(m, ky, &hy);
    if (!hx && !hy) continue;
    at = axes_.toScreen((float)(hx ? x : 0), (float)(hy ? y : 0));
    return true;
  }
  return false;
}

// The held thing follows the hand. Which way it goes on the stage as the number grows is read from its own
// numbers a step apart, afresh each frame, so along a curved way the hand is still followed; a thing with no
// place of its own to read (a bar, a formula, a name) takes the hand's way across as the slider's way along.
void Engine::handNumber(Vector2 by) {
  Vector2 near = stageAt(hand_.last), moved = by * (1 / (zoom_ * look_.z)); // the hand's move in the stage's own lengths
  Mark *k = mark(hand_.param), *m = mark(baseId(hand_.thing));
  if (!k) return;
  double lo, hi, step;
  sliderRange(*k, lo, hi, step);
  double v = num(*k, "value"), span = hi - lo;
  Vector2 a, b, way{0, 0};
  if (m && placedBy(*m, near, a)) {
    setProp(k->props, "value", Value::number(v + step));
    if (placedBy(*m, near, b)) way = (b - a) * (float)(1 / step);
    setProp(k->props, "value", Value::number(v));
  }
  double len2 = (double)way.x * way.x + (double)way.y * way.y;
  bool follows = len2 * span * span > 60.0 * 60.0; // over the slider's range it crosses a thumb's width at least
  hand_.value = std::clamp(hand_.value + (follows ? (moved.x * way.x + moved.y * way.y) / len2 : by.x / 320.0 * span), lo, hi);
  for (size_t i = 0; i < actives_.size();) // the learner's hand wins over a morph in flight
    if (actives_[i].id == hand_.param) actives_.erase(actives_.begin() + (long)i);
    else i++;
  setProp(k->props, "value", Value::number(std::clamp(std::round(hand_.value / step) * step, lo, hi)));
  pastChanged(); // as a slider's knob does
}

// ---------------------------------------------------------------- a 3D view, turned
Engine::SpaceView *Engine::spaceUnder(Vector2 sp, std::string *view) {
  auto in = [&](const SpaceView &v) {
    return sp.x >= v.proj.ax && sp.x <= v.proj.ax + v.proj.aw && sp.y >= v.proj.ay && sp.y <= v.proj.ay + v.proj.ah;
  };
  if (isSpace(schemaNow()) && in(spc_)) {
    if (view) *view = curData_;
    return &spc_;
  }
  for (auto &[vid, c] : dataCtx_)
    if (vid != curData_ && isSpace(c.schema) && in(c.spc)) {
      if (view) *view = vid;
      return &c.spc;
    }
  return nullptr;
}

bool Engine::turnedByHand() {
  auto turned = [](const SpaceView &v) { return std::fabs(v.handTheta) > 1e-4 || std::fabs(v.handPhi) > 1e-4; };
  if (turned(spc_)) return true;
  for (auto &[vid, c] : dataCtx_)
    if (vid != curData_ && turned(c.spc)) return true;
  return false;
}

// ---------------------------------------------------------------- the press that became a drag
// `p` is the hand in the frame. True while a gesture has the press (it is then no click, and names nothing).
bool Engine::handDrag(Vector2 p, bool down, bool wasDown) {
  Hand &h = hand_;
  auto space = [&]() -> SpaceView * {
    if (h.view == curData_) return isSpace(schemaNow()) ? &spc_ : nullptr;
    auto it = dataCtx_.find(h.view);
    return it != dataCtx_.end() ? &it->second.spc : nullptr;
  };
  if (!down) {
    bool was = h.doing != Hand::NONE;
    if (h.doing == Hand::TURN)
      if (SpaceView *v = space()) v->held = false;
    h.doing = Hand::NONE; // (what the number was set to has been said: pointer() saw the release)
    h.thing.clear();
    h.param.clear();
    return was;
  }
  if (!wasDown) h.last = p;
  Vector2 by = p - h.last;
  h.last = p;
  const Touch &t = touch_;
  if (h.doing == Hand::NONE && t.dragged && t.downInside && dragging_.empty()) {
    Vector2 began = stageAt(t.downAt);
    if (std::string k = sliderOf(t.downOn); !k.empty()) {
      h.doing = Hand::NUMBER;
      h.thing = t.downOn;
      h.param = k;
      h.value = num(*mark(k), "value");
      dragging_ = k; // its slider shows it held, and letting go says what was set
    } else if (spaceUnder(began, &h.view)) {
      h.doing = Hand::TURN;
    } else if (look_.z > 1.001f) {
      h.doing = Hand::PAN;
    }
    by = p - t.downAt; // the way the hand has come since it went down, the slip before it was a drag included
  }
  switch (h.doing) {
  case Hand::NUMBER: handNumber(by); break;
  case Hand::TURN:
    if (SpaceView *v = space()) { // the picture goes with the hand: to the right turns it to the right, down tips it towards you
      v->handTheta -= by.x * kTurnPerPx;
      v->handPhi -= by.y * kTurnPerPx;
      v->held = true;
      v->handBack = false;
    }
    break;
  case Hand::PAN:
    look_.o = look_.o + by;
    look_.held = 0;
    break;
  case Hand::NONE: break;
  }
  return h.doing != Hand::NONE;
}

// ---------------------------------------------------------------- a closer look
// the view never shows what lies outside the picture: its edges stay on or beyond the frame's
void Engine::keepLook() {
  Look &l = look_;
  l.z = std::clamp(l.z, 1.f, kLookMost);
  if (l.z <= 1.001f) { l.z = 1; l.o = {0, 0}; return; }
  l.o.x = std::clamp(l.o.x, W * (1 - l.z), 0.f);
  l.o.y = std::clamp(l.o.y, H * (1 - l.z), 0.f);
}

// The wheel, a pinch, and the key that makes the wheel zoom, each frame. `at` is the pointer in the frame.
void Engine::lookWith(Vector2 at, float pinch, Vector2 wheel, bool zoomKey) {
  if (!touch_.on || opt_.instant || opt_.offline) return;
  if (at.x < 0 || at.x > W || at.y < 0 || at.y > H) return; // the pointer is not on the picture
  Look &l = look_;
  float want = l.z;
  if (pinch != 0) want *= 1 + pinch;
  if (zoomKey && wheel.y != 0) want *= std::exp(wheel.y * 0.08f);
  want = std::clamp(want, 1.f, kLookMost);
  if (std::fabs(want - l.z) > 1e-4f) { // about the pointer: what is under it stays under it
    l.o = at - (at - l.o) * (want / l.z);
    l.z = want;
    l.held = 0;
  } else if (!zoomKey && l.z > 1.001f && (wheel.x != 0 || wheel.y != 0)) { // two fingers move the view
    l.o = l.o + wheel * 14.f;
    l.held = 0;
  }
}

// What can be done here, said quietly: in a 3D view the pointer rests in, that it turns; on a stage looked at
// closer, how close and the way back. The stage's own, like its key hints: not ink, and not in a saved frame.
void Engine::drawHandHints() {
  if (!touch_.on || opt_.instant || opt_.offline) return;
  float k = 1 / std::clamp(frameScale(), 0.5f, 1.f), size = 14 * k;
  if (hand_.say > 0.01f)
    text(hand_.turned ? "Drag to turn  ·  double-click to put it back" : "Drag to turn", hand_.sayAt, size, fade(col::muted, 0.9f * hand_.say * stageFade_), 0, 1);
  if (look_.z > 1.02f) {
    char closer[64];
    std::snprintf(closer, sizeof closer, "%.1f×  ·  double-click for the whole stage", look_.z);
    textBg(closer, {W - 16.f, H - 14.f}, size, fade(col::fg, std::min(1.f, (look_.z - 1) / 0.2f)), fade(col::band, 0.9f), 1, 1);
  }
}

void Engine::lookBack() {
  look_.zT = 1;
  look_.oT = {0, 0};
  look_.held = 1; // (it is no longer the hand's: it eases)
}

void Engine::tickLook(float dt) {
  Look &l = look_;
  hand_.sinceUp += dt;
  { // the pointer resting in a 3D view, on nothing: that view can be turned
    const Touch &t = touch_;
    SpaceView *v = t.moved && t.over.empty() && dragging_.empty() && t.at.x >= 0 && t.at.x <= W && t.at.y >= 0 && t.at.y <= H ? spaceUnder(stageAt(t.at)) : nullptr;
    hand_.inSpace = v ? hand_.inSpace + dt : 0;
    bool there = hand_.inSpace > 0.4f || hand_.doing == Hand::TURN;
    hand_.say = std::clamp(hand_.say + (there ? dt / 0.2f : -dt / 0.3f), 0.f, 1.f);
    if (v) {
      hand_.sayAt = frameAt({(float)v->proj.ax + 6, (float)(v->proj.ay + v->proj.ah) - 6});
      hand_.turned = std::fabs(v->handTheta) > 1e-3 || std::fabs(v->handPhi) > 1e-3;
    }
  }
  if (l.held <= 0) { // the hand has it: it is where the hand put it, and stays there
    keepLook();
    l.zT = l.z;
    l.oT = l.o;
    l.held = 1e-4f;
    return;
  }
  l.held += dt;
  // The lesson comes first: when the tutor points at something that is out of view, or something arrives
  // there, the whole stage comes back. (Not in the middle of a gesture: half a second after the hand's last.)
  if (l.zT > 1.001f && l.held > 0.5f && hand_.doing == Hand::NONE) {
    Rectangle seen = lookSees(), b;
    auto out = [&](const Rectangle &r) {
      Vector2 c{r.x + r.width / 2, r.y + r.height / 2};
      return c.x < seen.x || c.x > seen.x + seen.width || c.y < seen.y || c.y > seen.y + seen.height;
    };
    bool away = !finger_.ref.empty() && !finger_.leaving && refBox(finger_.ref, b) && out(b);
    for (auto &id : order_) {
      if (away) break;
      Obj *o = find(id);
      away = o && o->appear > 0.02f && o->appear < 1 && !waitsForWord(*o) && refBox(id, b) && out(b);
    }
    if (away) lookBack();
  }
  if (l.z != l.zT || l.o.x != l.oT.x || l.o.y != l.oT.y) {
    l.z = smoothApproach(l.z, l.zT, dt, 7);
    l.o = smoothApproach(l.o, l.oT, dt, 7);
    if (std::fabs(l.z - l.zT) < 0.002f) { l.z = l.zT; l.o = l.oT; }
  }
}

} // namespace mk
