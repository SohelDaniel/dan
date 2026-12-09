// The board beside the stage: what the stage has written, kept (2026-12-09; the user: "all formulas and equations
// basically get pinned over there … The AI has no recollection of doing this").
//
// A formula that is replaced is gone from the stage, and a learner still reading it has to hold it in mind. The
// page keeps every state of every formula on a board of its own (chat/board.mjs lays the rows out). This is the
// engine's side: it says what was written and in which sentence. It draws nothing and changes nothing: a run with
// the board kept plays exactly as one without, and the board is a function of the script alone.
#include "engine.hpp"

#include <regex>

using namespace rm;

namespace mk {

static std::string hex(Color c) {
  char b[8];
  std::snprintf(b, sizeof b, "#%02x%02x%02x", c.r, c.g, c.b);
  return b;
}

// The spoken line a step belongs to, counted from 0 as the player counts them: a cued line is of the sentence it
// follows, any other line arrives with the sentence that comes next.
int Engine::sayOf(long step) const {
  if (step < 0) return 0;
  int before = 0;
  for (long i = 0; i < step && i < (long)script_.steps.size(); i++) before += script_.steps[(size_t)i].main.verb == Verb::SAY;
  const Step &s = script_.steps[(size_t)step];
  return s.hook.empty() || s.main.verb == Verb::SAY ? before : std::max(0, before - 1);
}

// Every formula on the stage as its source reads now. What differs from when it last looked was written by `step`.
void Engine::noteWritten(long step) {
  const int say = sayOf(step);
  const bool cued = step >= 0 && !script_.steps[(size_t)step].hook.empty() && script_.steps[(size_t)step].main.verb != Verb::SAY;
  std::set<std::string> there;
  for (auto &id : order_) {
    Mark *m = mark(id);
    const Value *v = m && effectiveKind(*m) == "tex" ? findProp(m->props, "tex") : nullptr;
    if (!v || v->type != Value::STR) continue;
    there.insert(id);
    std::string now = opacityOf(*m) >= 0.3f ? texSource(v->str) : ""; // hidden by the script: it is not on the stage
    auto at = board_.open.find(id);
    if (at == board_.open.end()) {
      if (now.empty()) continue;
      at = board_.open.emplace(id, board_.cards.size()).first;
      board_.cards.push_back({board_.scene, id, "", {}, {}});
    }
    Written &card = board_.cards[at->second];
    if (card.states.empty() || card.states.back().tex != now) card.states.push_back({say, cued, now});
    if (now.empty()) continue;
    // the colours it is written in: its own, when it has one, and each named part's (render.cpp, glyphColor)
    bool inked = catValue(*m).empty() && !findProp(m->props, "color") && !findProp(m->props, "of");
    card.ink = inked ? "" : hex(colorOf(*m));
    static const std::regex named(R"(\\textcolor\{([^}]+)\})");
    for (std::sregex_iterator it(now.begin(), now.end(), named), end; it != end; ++it) {
      const std::string name = (*it)[1];
      Color c = col::fg;
      if (Mark *ref = mark(name)) c = colorOf(*ref);
      else if (auto lk = links_.find(name); lk != links_.end()) {
        if (auto cv = findProp(lk->second.props, "color"); cv && cv->type == Value::STR) colorByName(cv->str, c);
      } else if (!colorByName(name, c)) continue; // a part named only to be pointed at: it has the formula's ink
      card.colours[name] = hex(c);
    }
  }
  // a formula that is no longer there at all (its scene is over): it has left the stage
  for (auto it = board_.open.begin(); it != board_.open.end();) {
    if (there.count(it->first)) { ++it; continue; }
    Written &card = board_.cards[it->second];
    if (!card.states.empty() && !card.states.back().tex.empty()) card.states.push_back({say, cued, ""});
    it = board_.open.erase(it);
  }
}

// Called as a step is about to run: what the steps before it did is on the stage now.
void Engine::boardBefore(size_t idx) {
  if (!board_.on) return;
  noteWritten(board_.last);
  board_.last = (long)idx;
  if (script_.steps[idx].main.verb != Verb::SCENE) return;
  // a new scene: ids start fresh, so what stood is closed here and a formula of the same name is another card
  const int say = sayOf((long)idx);
  for (auto &[id, at] : board_.open)
    if (Written &card = board_.cards[at]; !card.states.empty() && !card.states.back().tex.empty()) card.states.push_back({say, false, ""});
  board_.open.clear();
  board_.scene++;
}

// {"says": N, "cards": [{"scene": 0, "id": "f", "ink": "", "colours": {"u": "#2a3a8c"},
//                        "states": [{"say": 1, "cued": false, "tex": "…"}]}]}
// A state with no tex: the formula has left the stage. cued: it came on a word of that sentence, not as the
// sentence began. A say past the last sentence is the last sentence.
std::string Engine::boardJson() {
  if (board_.on) noteWritten(board_.last); // what the last line wrote; an engine nobody asked has kept nothing
  int says = 0;
  for (auto &s : script_.steps) says += s.main.verb == Verb::SAY;
  std::string out = "{\"says\": " + std::to_string(says) + ", \"cards\": [";
  bool first = true;
  for (auto &card : board_.cards) {
    out += std::string(first ? "" : ", ") + "{\"scene\": " + std::to_string(card.scene) + ", \"id\": " + jsonStr(card.id) +
           ", \"ink\": " + jsonStr(card.ink) + ", \"colours\": {";
    first = false;
    bool one = true;
    for (auto &[name, c] : card.colours) { out += std::string(one ? "" : ", ") + jsonStr(name) + ": " + jsonStr(c); one = false; }
    out += "}, \"states\": [";
    for (size_t i = 0; i < card.states.size(); i++)
      out += std::string(i ? ", " : "") + "{\"say\": " + std::to_string(std::clamp(card.states[i].say, 0, std::max(0, says - 1))) +
             ", \"cued\": " + (card.states[i].cued ? "true" : "false") + ", \"tex\": " + jsonStr(card.states[i].tex) + "}";
    out += "]}";
  }
  return out + "]}\n";
}

} // namespace mk
