#include "trace.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

namespace mk {

namespace {

// a field is one line with no tab in it, whatever a label holds
std::string field(std::string s) {
  for (char &c : s)
    if (c == '\t' || c == '\n' || c == '\r') c = ' ';
  return s;
}

// the same name twice (two cells of one row) gets a number, so each keeps a line of its own
std::string unused(const std::map<std::string, std::string> &taken, const std::string &key) {
  std::string one = key;
  for (int n = 1; taken.count(one); n++) one = key + "#" + std::to_string(n);
  return one;
}

// "mark p", "param k": a line that is about one thing is known by it; any other by its verb
std::string lineKey(const std::string &line) {
  std::istringstream words(line);
  std::string verb, id;
  words >> verb >> id;
  bool ofOneThing = verb == "mark" || verb == "link" || verb == "param" || verb == "group";
  return ofOneThing ? verb + " " + id : verb;
}

} // namespace

Trace::Trace(const std::string &path) : f_(std::fopen(path.c_str(), "w")) {}

Trace::~Trace() {
  if (f_) std::fclose(f_);
}

void Trace::changes(char came, char went, Kept &was, Kept &now) {
  for (auto &[key, value] : now) {
    auto it = was.find(key);
    if (it == was.end() || it->second != value) std::fprintf(f_, "%c\t%s\t%s\n", came, key.c_str(), value.c_str());
  }
  for (auto &[key, value] : was)
    if (!now.count(key)) std::fprintf(f_, "%c\t%s\n", went, key.c_str());
  was.swap(now);
}

void Trace::sample(Engine &eng, float t, const place::Report &verdict, const std::vector<std::string> &messages, const std::vector<char> &ghostly) {
  if (!f_) return;
  std::fprintf(f_, "S\t%.2f\t%.1f\t%d\n", t, verdict.score, verdict.overlaps);
  if (eng.stretchNow() != stretch_) {
    stretch_ = eng.stretchNow();
    std::fprintf(f_, "P\n");
  }
  if (std::fabs(eng.scaleNow() - scale_) >= 0.0005f) {
    scale_ = eng.scaleNow();
    std::fprintf(f_, "Z\t%.3f\n", scale_);
  }

  std::string said;
  for (size_t i = 0; i < messages.size(); i++) said += (i < ghostly.size() && ghostly[i] ? "\t~" : "\t") + field(messages[i]);
  if (said != said_) {
    std::fprintf(f_, "M%s\n", said.c_str());
    said_ = said;
  }

  std::string why;
  if (verdict.overlaps > 0)
    for (auto &o : eng.nameOverlaps()) why += (o.ghost ? "\t~" : "\t") + o.why + "\t" + field(o.detail) + "\t" + field(o.a) + "\t" + field(o.b);
  if (why != why_) {
    std::fprintf(f_, "W%s\n", why.c_str());
    why_ = why;
  }

  Kept ink;
  for (auto &k : eng.picture().ink) {
    if (k.kind != place::Ink::Body && k.kind != place::Ink::Group && k.kind != place::Ink::Frame && k.kind != place::Ink::Link) continue;
    char box[96];
    std::snprintf(box, sizeof box, "%.1f\t%.1f\t%.1f\t%.1f", k.box.x, k.box.y, k.box.w, k.box.h);
    ink[unused(ink, std::to_string((int)k.kind) + "\t" + field(k.id) + "\t" + field(k.what))] = box;
  }
  changes('I', 'X', ink_, ink);

  Kept lines;
  std::istringstream readback(eng.readback(false));
  for (std::string line; std::getline(readback, line);) {
    if (line.empty() || line[0] == '#') continue;
    lines[unused(lines, lineKey(line))] = field(line);
  }
  changes('L', 'Y', lines_, lines);
}

std::vector<Beat> asWritten(const std::string &script, float pace) {
  auto opensWith = [](const std::string &line, const char *word) {
    size_t at = line.find_first_not_of(" \t"), n = std::char_traits<char>::length(word);
    if (at == std::string::npos || line.size() < at + n) return false;
    for (size_t i = 0; i < n; i++)
      if (std::tolower((unsigned char)line[at + i]) != word[i]) return false;
    return true;
  };
  // what a sentence takes to say: three words a second and the breath after it
  auto saying = [](const std::string &line) {
    int words = 0;
    std::istringstream in(line);
    for (std::string w; in >> w;) words++;
    return 0.33f * (float)words + 0.55f;
  };
  std::vector<Beat> beats;
  std::vector<float> said; // for each beat, what its sentence takes to say
  Beat beat;
  beat.opens = true;
  bool spoken = false;
  float takes = 0;
  auto flush = [&] {
    if (beat.text.empty()) return;
    beats.push_back(beat);
    said.push_back(takes);
    beat = Beat{};
    spoken = false;
    takes = 0;
  };
  std::istringstream lines(script);
  for (std::string line; std::getline(lines, line);) {
    const bool say = opensWith(line, "say:") || opensWith(line, "say ");
    if (opensWith(line, "part ") && spoken) { // the next answer
      flush();
      beat.opens = true;
    } else if (say && spoken) flush();
    if (say) { spoken = true; takes = saying(line); }
    beat.text += line + "\n";
  }
  flush();
  // a beat leaves when the sentence after it has been written (an answer's last: when the answer has)
  float written = 0;
  for (size_t k = 0; k < beats.size(); k++) {
    if (beats[k].opens) { written = 0; continue; }
    const bool last = k + 1 == beats.size() || beats[k + 1].opens;
    written += last ? said[k] : said[k + 1];
    beats[k].after = written / std::max(pace, 0.1f);
  }
  return beats;
}

} // namespace mk
