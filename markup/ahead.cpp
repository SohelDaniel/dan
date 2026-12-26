// The picture to come: what a stage knows of the stretch of its script it is playing, before it has played it.
//
// A thing that arrives used to find no room. The band of formulas grew when a formula came, and the plot under
// it slid away a third of a second late; a row of boxes closed up round a newcomer that was already standing on
// its place; a graph was laid out again with every link. Counted over the lessons kept (reports/Layout ahead
// preregistration.md): 1.3 collisions a minute that last under a second, nine in ten of them as something
// arrives, and three arrivals in ten push what is there.
//
// But a stage knows what is coming. A part played again is loaded whole, and live the tutor writes some sentences
// ahead of the voice. So a second, instant copy of the stage (the planner) is played to the end of the stretch
// the stage is in and laid out there, with every thing as large as it gets on the way. From that the stage takes
//   - the scale and the band's height the stretch ends at, from the stretch's first content, and
//   - for each thing that is placed by what else is there (a block in the band, a box in a row, a node of a
//     graph, a party to a conversation), the place it ends in: it arrives there, and stands there.
// Nothing is then moved for a newcomer, and the picture does not change size in the middle of a scene (axiom 2,
// which fixes scales by a prescan, reaching room). Things placed by their numbers (on axes, a number line, in
// space) are where their numbers say, as before.
//
// A stretch ends at the next `scene` or `part` line. A part is one answer of the tutor's: the next is not written
// when this one is played, so a lesson's parts replayed as one script know no more than the app did.
//
// What is known is a floor, never a ceiling: the stage still fits whatever is on it (fitStage), so a picture
// the planner did not foresee (a learner's slider, a line that arrives with no warning) is laid out as it always
// was. With the feature off none of this runs.
#include "engine.hpp"
#include <algorithm>
#include <cmath>

namespace mk {
using namespace rm;

bool Engine::endsStretch(const Step &s) const {
  return s.main.verb == Verb::SCENE || (s.main.verb == Verb::ABOUT && s.main.kind == "part");
}

size_t Engine::stretchEnd(size_t after) const {
  for (size_t i = after + 1; i < script_.steps.size(); i++)
    if (endsStretch(script_.steps[i])) return i;
  return script_.steps.size();
}

// the stretch being played is the one the last step run belongs to: the step of the line that opened it
size_t Engine::stretchNow() const {
  size_t from = cursor_ ? cursor_ - 1 : 0;
  while (from > 0 && !endsStretch(script_.steps[from])) from--;
  return from;
}

// ================================================================ the stage's side
void Engine::lookAhead() {
  if (!opt_.features.ahead || !shadow_ || told_.empty()) { // off, or no stage: a check, a shadow, a planner
    planner_.reset();
    ahead_ = Ahead{};
    return;
  }
  // a scene is on its way out: what is fading keeps the places it had (its stretch is over, the next has not begun)
  for (auto &a : actives_)
    if (a.kind == Active::CLEAR) return;
  const size_t from = stretchNow();
  const bool same = planner_ && plannedFrom_ == from;
  // more of this stretch arrived while a sentence was being said: what stands does not shift under the voice for
  // something still to come. It joins when the sentence is over, as a scale does (applyPending)
  if (same && plannedOf_ != told_.size() && aheadHeld_ && say_.active && ahead_.known) return;
  aheadHeld_ = false;
  // A planner is played once, to the end of one stretch of the script as it stands: what it says depends on
  // nothing but that. So a lesson that arrives a beat at a time ends in the picture of the lesson loaded whole,
  // and a part played again looks as its first hearing ended. Another stretch, or more of the script, is another
  // planner's.
  if (!same || plannedOf_ != told_.size()) {
    EngineOptions o;
    o.instant = o.shadow = o.planner = o.quiet = true;
    o.offline = opt_.offline;
    o.features = opt_.features;
    planner_ = std::make_unique<Engine>(o);
    planner_->script_.numberFrom(toldFrom_);
    planner_->loadText(told_.front());
    for (size_t i = 1; i < told_.size(); i++) planner_->appendText(told_[i]);
    plannedFrom_ = from;
    plannedOf_ = told_.size();
    aheadStale_ = true;
    if (planner_->script_.steps.size() != script_.steps.size()) { // not the script the stage holds: nothing is known
      ahead_ = Ahead{};
      aheadStale_ = false;
      return;
    }
    planner_->planTo(stretchEnd(from));
  }
  if (!aheadStale_) return;
  Ahead a = planner_->pictureToCome();
  if (a.again) planner_.reset(); // its formulas have a size now: played again at the next frame
  if (!a.known) return;          // (or one is still with the typesetter: asked again at the next frame)
  ahead_ = std::move(a);
  aheadStale_ = false;
}

void Engine::standAhead() {
  if (!ahead_.known) return;
  for (auto &[id, at] : ahead_.place)
    if (Mark *m = mark(id); m && m->positioned) m->tpos = at;
  for (auto &[lid, way] : ahead_.route) {
    if (!links_.count(lid)) continue;
    LinkRoute &r = linkRoute_[lid]; // its bends stay where they are drawn: layout eases them to the way it will take
    r.viaT = way.viaT;
    r.portA = way.portA;
    r.portB = way.portB;
    r.back = way.back;
    r.down = way.down;
  }
  for (auto &lid : ahead_.straight) linkRoute_.erase(lid);
}

// ================================================================ the planner's side
void Engine::planTo(size_t end) {
  end = std::min(end, script_.steps.size());
  stopAt_ = end;
  for (int guard = 0; guard < 100000 && (cursor_ < end || blocking()); guard++) {
    waitingPause_ = false;
    update(0);
  }
  stopAt_ = SIZE_MAX;
  noteReach();
}

// The room things take now, kept where it is the most they have taken in this scene. A picture laid out for the
// stretch's last moment alone would be too tight in the middle of it: a formula's line is replaced by a longer one
// and shortened again, a note under a formula is shown for one sentence and hidden, a link is named and the name
// taken off. None of that may push a neighbour either. Noted as each sentence finds the stage, and for one thing
// as soon as a line has changed it (a note can come and go within one sentence).
// The planner, as each sentence finds the stage: the room things take is noted, and the stage is laid out as it
// stands. A scene settles some things once and keeps them: the scale its first content is drawn at (large, and
// then it only pulls back), whether its blocks flow in rows, how tall its band has been. Those go by what was on
// the stage when, so the planner lets them go the same way; laid out only at the stretch's end, four blocks that
// fit one row at the stage's own size stay one cramped row, where a scene that fills up ends in two rows drawn
// large.
void Engine::asSentenceFinds() {
  noteReach();
  layoutUntilItStands(6);
  if (!zoomFresh_) zoomSettle_ = 0; // a scene's first moments are over before its next sentence
}

// The scale and the band's height lean on each other (a taller band has the stage drawn smaller, a smaller
// stage has more room for the band): laid out until both stand.
void Engine::layoutUntilItStands(int most) {
  for (int round = 0; round < most; round++) {
    float zoom = zoomT_, band = bandNeed_;
    layout(1.f);
    if (round && std::fabs(zoomT_ - zoom) < 2e-3f && std::fabs(bandNeed_ - band) < 0.5f) break;
  }
}

void Engine::noteReach() {
  for (auto &[id, m] : marks_) noteThing(id);
  for (auto &[id, l] : links_) noteThing(id);
}

void Engine::noteReach(const std::string &changed) {
  std::string id = baseId(changed);
  noteThing(id);
  // a note takes its room on the block it is about, and a row of cells seated on another takes it over that one
  const Mark *m = mark(id);
  if (!m || !(isAnnotationKind(effectiveKind(*m)) || findProp(m->props, "on"))) return;
  for (auto &[bid, b] : marks_)
    if (inBand(b)) noteThing(bid);
}

void Engine::noteThing(const std::string &id) {
  auto most = [](float &kept, float now) { kept = std::max(kept, now); };
  if (auto l = links_.find(id); l != links_.end()) {
    Reach &r = reach_[id];
    most(r.gap, rowRoom(l->second));
    most(r.label, measure(linkLabel(l->second), 18).x);
    return;
  }
  Mark *m = mark(id);
  if (!m) return;
  std::string k = effectiveKind(*m);
  Reach &r = reach_[id];
  if (k == "tex")
    if (const Value *v = findProp(m->props, "tex"); v && v->type == Value::STR)
      if (std::string src = texSource(v->str); !texReady(src)) unsized_.insert(src);
  if (k == "brace" && alphaOf(*m) > 0.01f) most(r.beside, besideRoom(*m));
  if (!isBlockKind(k) && k != "box" && k != "dot" && k != "bar") return;
  most(r.foot, footprint(*m));
  if (inBand(*m)) {
    most(r.above, roomAbove(*m));
    most(r.below, annotationRoom(*m));
  }
  if (k == "dot" || k == "bar") return; // sized by a number on a scale the layout eases: its row keeps the room its name takes
  Rectangle b = bodyBounds(*m);
  most(r.wide, b.width);
  most(r.tall, b.height);
}

float Engine::atReach(float Reach::*room, const std::string &id, float now) const {
  if (!planning_) return now;
  auto r = reach_.find(id);
  return r == reach_.end() ? now : std::max(now, r->second.*room);
}

Vector2 Engine::atItsReach(const Mark &m, Vector2 now) const {
  return {atReach(&Reach::wide, m.id, now.x), atReach(&Reach::tall, m.id, now.y)};
}

Engine::Ahead Engine::pictureToCome() {
  Ahead a;
  // A formula met before the typesetter had answered was noted with no size, and so was whatever leans on how it
  // is set (which side of it a note of one of its rows goes). Nothing is known until all of them have a size; then
  // the stretch is played again from its start, and this time every one is noted as it is.
  for (auto &src : unsized_)
    if (!texReady(src)) return a;
  if (!unsized_.empty()) {
    a.again = true;
    return a;
  }

  // The stretch's last picture, every thing at its reach, from the scale and the choices the sentences left
  // (asSentenceFinds): the scale only pulls back now, until nothing runs off.
  planning_ = true;
  amongOthers_.clear();
  layoutUntilItStands(12);
  planning_ = false;

  a.zoom = zoomT_;
  a.band = bandNeed_;
  for (auto &id : amongOthers_)
    if (Mark *m = mark(id); m && m->positioned) a.place[id] = m->tpos;
  for (auto &v : views_) a.view[v.id] = v.area;
  if (!views_.empty()) a.first = viewInner(views_[0]);
  for (auto &[lid, l] : links_) {
    if (!a.place.count(l.a) || !a.place.count(l.b)) continue; // (a graph's links: both ends are placed by it)
    if (auto r = linkRoute_.find(lid); r != linkRoute_.end()) {
      LinkRoute &way = a.route[lid] = r->second;
      way.via.clear(); // where the planner drew it is nobody's business
    } else a.straight.insert(lid);
  }
  a.known = true;
  return a;
}

} // namespace mk
