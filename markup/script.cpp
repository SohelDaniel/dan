#include "script.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <regex>
#include <set>
#include <sstream>

namespace mk {

static std::string trim(const std::string &s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace((unsigned char)s[a])) a++;
  while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
  return s.substr(a, b - a);
}
static std::string lower(std::string s) {
  for (auto &c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}
static bool startsWith(const std::string &s, const std::string &p) { return s.rfind(p, 0) == 0; }

static std::string stripQuotes(const std::string &s) {
  if (s.size() >= 2 && ((s.front() == '"' && s.back() == '"') || (s.front() == '\'' && s.back() == '\'')))
    return s.substr(1, s.size() - 2);
  // smart quotes (3 bytes each in UTF-8)
  if (startsWith(s, "\xE2\x80\x9C") && s.size() >= 6 && s.compare(s.size() - 3, 3, "\xE2\x80\x9D") == 0)
    return s.substr(3, s.size() - 6);
  return s;
}

static bool parseNumber(const std::string &s, double &out) {
  if (s.empty()) return false;
  char *end = nullptr;
  out = std::strtod(s.c_str(), &end);
  return end && *end == 0 && std::isfinite(out);
}

bool isMarkKind(const std::string &k) {
  static const char *kinds[] = {"dot",   "bar",  "box",  "line",    "arrow", "label", "path",  "region", "tex",
                                "circle", "rect", "polygon", "angle", "vector", "card", "code", "array", "table", "param", "grid",
                                "field", "slope", "heat", "contour", "solution", "brace", "enclose", "underline", "cross", "check", "area",
                                "surface", "sphere", "plane"};
  for (auto c : kinds) if (k == c) return true;
  return false;
}
bool isLinkKind(const std::string &k) {
  static const char *kinds[] = {"line", "arrow", "similar", "equals", "cause", "maps-to", "connected"};
  for (auto c : kinds) if (k == c) return true;
  return false;
}

// ------------------------------------------------------------------ Value
Value Value::parse(const std::string &tokIn, std::string *err) {
  std::string tok = trim(tokIn);
  Value v;
  if (tok.size() >= 2 && tok.front() == '{' && tok.back() == '}') {
    v.type = EXPR;
    v.str = trim(tok.substr(1, tok.size() - 2));
    std::string e;
    v.expr = parseExpr(v.str, e);
    if (!e.empty() && err) *err = "expression {" + v.str + "}: " + e;
    return v;
  }
  if (tok.size() >= 2 && tok.front() == '[' && tok.back() == ']') {
    v.type = LIST;
    std::string inner = tok.substr(1, tok.size() - 2), cur;
    int depth = 0;
    char quote = 0; // a comma inside quotes is text: "1,000"
    for (char c : inner) {
      if (quote) { if (c == quote) quote = 0; cur += c; continue; }
      if (c == '"' || c == '\'') quote = c;
      if (c == '{' || c == '(' || c == '[') depth++; // nested lists stay whole: by=[[1,0],[10,989]]
      if (c == '}' || c == ')' || c == ']') depth--;
      if (c == ',' && depth == 0) { if (!trim(cur).empty()) v.list.push_back(stripQuotes(trim(cur))); cur.clear(); }
      else cur += c;
    }
    if (!trim(cur).empty()) v.list.push_back(stripQuotes(trim(cur)));
    return v;
  }
  if (tok.size() >= 2 && (tok.front() == '"' || tok.front() == '\'')) return string(stripQuotes(tok));
  double d;
  if (parseNumber(tok, d)) return number(d);
  if (tok == "true" || tok == "yes") return number(1);
  if (tok == "false" || tok == "no") return number(0);
  return string(tok);
}

std::string Value::markup() const {
  switch (type) {
  case NUM: {
    std::ostringstream o;
    if (std::fabs(num - std::round(num)) < 1e-9) o << (long long)std::llround(num);
    else { o.precision(6); o << num; }
    return o.str();
  }
  case STR: {
    bool plain = !str.empty();
    for (char c : str)
      if (std::isspace((unsigned char)c) || c == '"' || c == '=' || c == '#' || c == '{' || c == '}' || c == '[' ||
          c == ']' || c == '\\')
        plain = false;
    double d;
    if (parseNumber(str, d)) plain = false;
    return plain ? str : "\"" + str + "\"";
  }
  case EXPR: return "{" + str + "}";
  case LIST: {
    std::string s = "[";
    for (size_t i = 0; i < list.size(); i++) { // quoted when it wouldn't read back whole: a comma in it, or a blank
      const std::string &it = list[i];
      bool nested = !it.empty() && it.front() == '[';
      bool blank = it.empty() || std::isspace((unsigned char)it.front()) || std::isspace((unsigned char)it.back());
      s += (i ? ", " : "") + (!nested && (blank || it.find(',') != std::string::npos) ? "\"" + it + "\"" : it);
    }
    return s + "]";
  }
  }
  return "";
}

const Value *findProp(const Props &p, const std::string &k) {
  for (auto &x : p) if (x.key == k) return &x.val;
  return nullptr;
}
Value *findProp(Props &p, const std::string &k) {
  for (auto &x : p) if (x.key == k) return &x.val;
  return nullptr;
}
void setProp(Props &p, const std::string &k, const Value &v) {
  if (auto x = findProp(p, k)) *x = v;
  else p.push_back({k, v});
}

// ------------------------------------------------------------------ tokenizer
std::vector<std::string> tokenize(const std::string &line, std::string &err) {
  std::vector<std::string> out;
  std::string cur;
  int depth = 0;
  bool inQ = false;
  for (size_t i = 0; i < line.size(); i++) {
    char c = line[i];
    if (inQ) { cur += c; if (c == '"') inQ = false; continue; }
    if (c == '"') { inQ = true; cur += c; continue; }
    if (c == '{' || c == '[' || c == '(') depth++;
    if (c == '}' || c == ']' || c == ')') depth--;
    if (depth == 0 && cur.empty() && c == '#') break; // trailing comment
    if (depth == 0 && std::isspace((unsigned char)c)) {
      if (!cur.empty()) out.push_back(cur), cur.clear();
      continue;
    }
    cur += c;
  }
  if (inQ) err = "unterminated quote";
  else if (depth != 0) err = "unbalanced brackets";
  if (!cur.empty()) out.push_back(cur);
  return out;
}

static bool isDuration(const std::string &t, float &out) {
  if (t.size() < 2) return false;
  double d;
  if (t.size() > 2 && t.compare(t.size() - 2, 2, "ms") == 0 && parseNumber(t.substr(0, t.size() - 2), d)) {
    out = (float)(d / 1000.0);
    return true;
  }
  if (t.back() == 's' && parseNumber(t.substr(0, t.size() - 1), d)) { out = (float)d; return true; }
  return false;
}
static bool isArrowTok(const std::string &t) { return t == "->" || t == "→" || t == "--" || t == "<->" || t == "—"; }
static bool splitKV(const std::string &t, std::string &k, std::string &v) {
  size_t eq = t.find('=');
  if (eq == std::string::npos || eq == 0) return false;
  // a '=' inside braces/quotes before any key chars doesn't count
  for (size_t i = 0; i < eq; i++)
    if (!(std::isalnum((unsigned char)t[i]) || t[i] == '_' || t[i] == '-' || t[i] == '.')) return false;
  k = t.substr(0, eq);
  v = t.substr(eq + 1);
  return true;
}

// Two properties with no space between them (`y=0.5label="a peak"`). After a number the second is read as its own
// and the writer is told; after anything else nobody can say where one ends, and the line is not read. Either way
// no value is left holding a quote, which a readback could not write (axiom 6).
static bool unglue(std::vector<std::string> &toks, std::vector<std::string> &notes, std::string &err) {
  for (size_t i = 0; i < toks.size(); i++) {
    std::string k, v;
    if (!splitKV(toks[i], k, v) || v.empty() || v.find('"') == std::string::npos) continue;
    if (v[0] == '"' || v[0] == '\'' || v[0] == '[' || v[0] == '{' || v[0] == '(') continue;
    size_t eq = v.find("=\""), key = eq;
    while (eq != std::string::npos && key > 0 && (std::isalpha((unsigned char)v[key - 1]) || v[key - 1] == '_')) key--;
    double d;
    if (eq == std::string::npos || key == eq || !parseNumber(v.substr(0, key), d)) {
      err = "'" + toks[i] + "': a quote in the middle of a value (is a space missing between two properties?)";
      return false;
    }
    notes.push_back("'" + toks[i] + "' is read as two properties: a space was missing after " + v.substr(0, key));
    toks.insert(toks.begin() + i + 1, v.substr(key));
    toks[i] = k + "=" + v.substr(0, key);
  }
  return true;
}

// cue names match case-insensitively: a sentence may start with |Level| for @level
static std::string cueName(std::string s) {
  for (auto &c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}

// ------------------------------------------------------------------ Say
static void parseSay(const std::string &body, Line &ln) {
  std::string text = stripQuotes(trim(body));
  // {expr} speaks a value off the stage: its spaces don't split words ({a + b} is one word)
  for (size_t i = 0, depth = 0; i < text.size(); i++) {
    if (text[i] == '{') depth++;
    else if (text[i] == '}' && depth) depth--;
    else if (text[i] == ' ' && depth) text[i] = '\x01';
  }
  std::istringstream in(text);
  std::string w;
  std::vector<std::string> pending; // silent markers waiting for the next word
  while (in >> w) {
    std::string clean;
    std::vector<std::string> hooks;
    size_t i = 0;
    while (i < w.size()) {
      if (w[i] == '[') { // [id], [a[3]], [M[1][0]], [M[:][2]], [f[part]]: point at that thing on this word
        size_t j = i + 1;
        while (j < w.size() && (std::isalnum((unsigned char)w[j]) || w[j] == '_')) j++;
        // a cell, a span, a part; and a cell of a grid has two of them. With only one read, [M[1][0]]one was left
        // in the sentence as words: shown in the subtitle, and spoken
        for (size_t k; j < w.size() && w[j] == '[' && (k = w.find(']', j)) != std::string::npos;) j = k + 1;
        if (j > i + 1 && j < w.size() && w[j] == ']' && std::isalpha((unsigned char)w[i + 1])) {
          hooks.push_back("@pt:" + w.substr(i + 1, j - i - 1));
          i = j + 1;
          continue;
        }
      }
      if (w[i] == '|') {
        size_t j = w.find('|', i + 1);
        if (j == std::string::npos) { clean += w.substr(i); break; }
        hooks.push_back(cueName(w.substr(i + 1, j - i - 1)));
        i = j + 1;
      } else {
        clean += w[i++];
      }
    }
    bool hasWord = std::any_of(clean.begin(), clean.end(), [](char c) { return std::isalnum((unsigned char)c) || (c & 0x80); });
    if (!hasWord) {
      // a bare marker like |go| or |go|. : silent, fires where it sits
      if (!clean.empty() && !ln.words.empty()) ln.words.back().text += clean;
      for (auto &h : hooks) pending.push_back(h);
      continue;
    }
    std::replace(clean.begin(), clean.end(), '\x01', ' ');
    SayWord sw;
    sw.text = clean;
    sw.hooks = pending;
    pending.clear();
    // thirty|go| : marker glued to a word fires when that word is spoken
    for (auto &h : hooks) sw.hooks.push_back(h);
    // {id} or {id.prop}: the value is spoken and its thing is pointed at on that word, as [id] does
    for (size_t a = clean.find('{'); a != std::string::npos; a = clean.find('{', a + 1)) {
      sw.ref = true;
      size_t b = clean.find('}', a);
      if (b == std::string::npos) break;
      std::string inner = trim(clean.substr(a + 1, b - a - 1));
      std::string id = inner.substr(0, inner.find('.'));
      bool plain = !id.empty() && std::isalpha((unsigned char)id[0]) &&
                   std::all_of(inner.begin(), inner.end(), [](char c) { return std::isalnum((unsigned char)c) || c == '_' || c == '.'; });
      static const std::regex cell(R"(^[A-Za-z_]\w*(\[\d+\])+$)"); // a cell points at that cell
      std::string target = plain ? id : std::regex_match(inner, cell) ? inner : "";
      if (!target.empty() && std::find(sw.hooks.begin(), sw.hooks.end(), "@pt:" + target) == sw.hooks.end())
        sw.hooks.push_back("@pt:" + target);
    }
    ln.words.push_back(sw);
  }
  ln.trailingHooks = pending;
}

// ------------------------------------------------------------------ lines
// ---- one reader per verb: each gets the line's tokens (the verb first) and fills the Line
using Toks = std::vector<std::string>;
struct Reading {
  const Toks &toks;
  const std::string &verb, &raw; // the verb (lower case, aliases resolved) and the whole line
  Line &ln;
  std::string &err;
  bool fail(const std::string &why) { err = why; return false; }
  // key=value tokens from `from` on, into props
  bool props(size_t from, Props &into) {
    for (size_t i = from; i < toks.size(); i++) {
      std::string k, v, verr;
      if (!splitKV(toks[i], k, v)) return fail("expected key=value, got '" + toks[i] + "'");
      setProp(into, k, Value::parse(v, &verr));
      if (!verr.empty()) return fail(verr);
    }
    return true;
  }
};

// "mark p path from=a to=b" (or a line, an arrow): drawn between two things, it is a relation between them, so it
// is a link, routed by the layout and read back as one. A path of its own is a curve (fn=, xt= yt=), and a line or
// arrow with coordinates is a world shape: those stay marks.
static void readConnectorAsLink(Line &ln) {
  auto name = [](const Value *v) { // a thing's id: one word (a link end can't hold a space and still read back)
    return v && v->type == Value::STR && !v->str.empty() &&
           std::none_of(v->str.begin(), v->str.end(), [](char c) { return std::isspace((unsigned char)c); });
  };
  const Value *from = findProp(ln.props, "from"), *to = findProp(ln.props, "to");
  if ((ln.kind != "path" && ln.kind != "line" && ln.kind != "arrow") || !name(from) || !name(to)) return;
  for (const char *k : {"fn", "xt", "yt", "zt", "x", "y", "x1", "y1", "x2", "y2", "slope", "pts"})
    if (findProp(ln.props, k)) return;
  ln.verb = Verb::LINK;
  ln.writtenAs = ln.kind;
  ln.a = from->str;
  ln.b = to->str;
  ln.directed = ln.kind != "line";
  ln.kind = ln.directed ? "arrow" : "line";
  ln.props.erase(std::remove_if(ln.props.begin(), ln.props.end(), [](const Prop &p) { return p.key == "from" || p.key == "to"; }),
                 ln.props.end());
}

static bool readMark(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::MARK;
  if (toks.size() < 2) return r.fail("mark needs an id");
  ln.id = toks[1];
  for (size_t i = 2; i < toks.size(); i++) { // key=value, a kind and a category, in any order
    std::string k, v;
    if (splitKV(toks[i], k, v)) {
      std::string verr;
      setProp(ln.props, k, Value::parse(v, &verr));
      if (!verr.empty()) return r.fail(verr);
    } else if (float d; isDuration(toks[i], d)) { // dropped, not a category: one slip spoils one word, not the line
      ln.notes.push_back("'" + toks[i] + "' is a duration, which a mark doesn't take (it enters on its own; to draw it "
                         "over time, morph a property): ignored");
    } else if (isMarkKind(lower(toks[i])) && ln.kind.empty()) {
      ln.kind = lower(toks[i]);
    } else if (ln.category.empty()) {
      if (isMarkKind(lower(toks[i]))) // "mark A rect area": the second kind word is read as the category
        ln.notes.push_back("'" + toks[i] + "' is a kind too; '" + ln.kind + "' is the kind, so '" + toks[i] + "' is the category");
      ln.category = stripQuotes(toks[i]);
    } else {
      return r.fail("unexpected '" + toks[i] + "' (one kind and one category per mark)");
    }
  }
  readConnectorAsLink(ln);
  return true;
}

static bool readLink(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::LINK;
  size_t ar = 0;
  for (size_t i = 1; i < toks.size(); i++) if (isArrowTok(toks[i])) { ar = i; break; }
  if (ar < 2 || ar + 1 >= toks.size()) return r.fail("link needs 'a -> b' (or 'a -- b')");
  ln.a = toks[ar - 1];
  ln.b = toks[ar + 1];
  ln.directed = toks[ar] == "->" || toks[ar] == "→";
  std::vector<std::string> head(toks.begin() + 1, toks.begin() + (long)ar - 1);
  for (auto &h : head) {
    if (ln.id.empty() && !(head.size() == 1 && isLinkKind(lower(h)))) ln.id = h;
    else if (ln.kind.empty() && isLinkKind(lower(h))) ln.kind = lower(h);
    else if (ln.writtenAs.empty() && lower(h) == "path") ln.writtenAs = "path"; // "mark p path a -> b": the plain link
    else return r.fail("unexpected '" + h + "' in link");
  }
  if (ln.kind == "cause" || ln.kind == "maps-to") ln.kind = "arrow";
  if (ln.kind == "connected") ln.kind = "line";
  if (ln.kind.empty()) ln.kind = ln.directed ? "arrow" : "line";
  if (ln.id.empty()) ln.id = ln.a + (ln.directed ? "->" : "--") + ln.b;
  return r.props(ar + 2, ln.props);
}

static bool readGroup(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::GROUP;
  if (toks.size() < 2) return r.fail("group needs an id");
  ln.id = toks[1];
  for (size_t i = 2; i < toks.size(); i++) {
    std::string k, v;
    if (splitKV(toks[i], k, v)) {
      Value val = Value::parse(v);
      if (k == "part-of" || k == "members" || k == "of" || k == "parts") ln.members = val.type == Value::LIST ? val.list : std::vector<std::string>{val.str};
      else setProp(ln.props, k, val);
    } else if (toks[i].front() == '[') {
      ln.members = Value::parse(toks[i]).list;
    } else {
      ln.members.push_back(toks[i]);
    }
  }
  if (ln.members.empty()) return r.fail("group needs part-of=[a,b,...]");
  return true;
}

static bool readMorph(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::MORPH;
  if (toks.size() < 3) return r.fail("morph needs id.prop and a target value");
  size_t dot = toks[1].find('.');
  if (dot == std::string::npos) return r.fail("morph target must be id.property");
  ln.id = toks[1].substr(0, dot);
  ln.prop = toks[1].substr(dot + 1);
  std::vector<std::string> vals;
  for (size_t i = 2; i < toks.size(); i++) {
    std::string k, v;
    float d;
    if (isArrowTok(toks[i])) continue;
    if (isDuration(toks[i], d)) { ln.dur = d; continue; }
    if (splitKV(toks[i], k, v) && toks[i].front() != '{' && toks[i].front() != '"') {
      if (k == "ease") ln.ease = v;
      else if (k == "dur" || k == "duration") { double x; if (parseNumber(v, x)) ln.dur = (float)x; }
      else return r.fail("unknown morph option '" + k + "'");
      continue;
    }
    vals.push_back(toks[i]);
  }
  std::string verr;
  if (vals.size() == 2) {
    ln.from = Value::parse(vals[0], &verr);
    ln.to = Value::parse(vals[1], &verr);
    ln.hasFrom = true;
  } else if (vals.size() == 1) {
    ln.to = Value::parse(vals[0], &verr);
  } else {
    return r.fail("morph wants '[from] -> to [duration]'");
  }
  return verr.empty() || r.fail(verr);
}

static bool readFocus(Reading &r) {
  Line &ln = r.ln;
  ln.verb = Verb::FOCUS;
  ln.id = r.toks.size() > 1 ? r.toks[1] : "none";
  size_t dot = ln.id.find('.');
  if (dot != std::string::npos) { ln.prop = ln.id.substr(dot + 1); ln.id = ln.id.substr(0, dot); }
  if (ln.id == "all" || ln.id == "nothing") ln.id = "none";
  return true;
}

// `stress x`: the one moment of a part, and the thing it happens to. How it is shown is the engine's.
static bool readStress(Reading &r) {
  r.ln.verb = Verb::STRESS;
  if (r.toks.size() < 2) return r.fail("stress needs the thing the moment happens to: stress <id>");
  r.ln.id = r.toks[1];
  return true;
}

// pointing: a pulse and a ring on a thing (or one cell: a[3]); transient, not part of the model
// indicate a[2] | indicate a[0:4] stagger=0.3s: the cells pulse one after another (counting along them)
static bool readIndicate(Reading &r) {
  r.ln.verb = Verb::INDICATE;
  if (r.toks.size() < 2) return r.fail(r.verb + " needs a thing");
  r.ln.id = r.toks[1];
  for (size_t i = 2; i < r.toks.size(); i++)
    if (r.toks[i].rfind("stagger=", 0) == 0 && !isDuration(r.toks[i].substr(8), r.ln.stagger))
      return r.fail("indicate: stagger takes a duration (stagger=0.3s)");
  return true;
}

// send a[2] -> f[x] [1s] [via=l1] [stagger=0.3s]: a copy of a thing (a cell, a formula part) travels to another and
// lands there (3Blue1Brown's TransformFromCopy); via= takes it along a link. With stagger=, each cell of a span
// goes in turn (to the same target, or cell by cell to a span as long). Like indicate, it isn't part of the model.
static bool readSend(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::SEND;
  if (toks.size() < 4 || toks[2] != "->") return r.fail("send needs a source and a target: send a[2] -> f[x]");
  ln.a = toks[1];
  ln.b = toks[3];
  ln.dur = 1.0f;
  for (size_t i = 4; i < toks.size(); i++) {
    float d;
    if (isDuration(toks[i], d)) ln.dur = d;
    else if (toks[i].rfind("via=", 0) == 0) ln.id = toks[i].substr(4);
    else if (toks[i].rfind("stagger=", 0) == 0 && isDuration(toks[i].substr(8), ln.stagger)) continue;
    else return r.fail("send: unexpected '" + toks[i] + "' (a duration like 1s, via=<link>, or stagger=0.3s)");
  }
  return true;
}

// hide / show: fade a thing to a ghost and back. It stays on stage (identity); this is a morph of opacity.
static bool readHideShow(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::MORPH;
  if (toks.size() < 2) return r.fail(verb + " needs a thing");
  ln.id = toks[1];
  ln.prop = "opacity";
  ln.to = Value::number(verb == "hide" ? kGhostOpacity : 1);
  ln.dur = 0.6f;
  for (size_t i = 2; i < toks.size(); i++) {
    float d;
    if (isDuration(toks[i], d)) ln.dur = d;
  }
  return true;
}

static bool readWait(Reading &r) {
  r.ln.verb = Verb::WAIT;
  r.ln.dur = 1;
  if (r.toks.size() > 1) {
    float d;
    double x;
    if (isDuration(r.toks[1], d)) r.ln.dur = d;
    else if (parseNumber(r.toks[1], x)) r.ln.dur = (float)x;
  }
  return true;
}

static bool readPause(Reading &r) { r.ln.verb = Verb::PAUSE; return true; }

// schema axes x=[0,5]          the scene's one schema
// schema net graph label="…"     a named view: the marks after it are shown together in their own part of
// schema net                     the stage (two views of one thing side by side); a bare name selects it again
static bool readSchema(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::SCHEMA;
  if (toks.size() < 2) return r.fail("schema needs a name");
  static const char *ok[] = {"free", "numberline", "axes", "plane", "space", "timeline", "graph", "sequence", "auto"};
  auto schemaName = [&](std::string k) {
    k = lower(k);
    if (k == "number-line") k = "numberline";
    return std::any_of(std::begin(ok), std::end(ok), [&](const char *s) { return k == s; }) ? k : std::string();
  };
  const std::string names = " (free, numberline, axes, plane, space, timeline, graph, sequence)";
  size_t rest = 2;
  if (std::string k = schemaName(toks[1]); !k.empty()) ln.kind = k;
  else if (toks[1].find('=') != std::string::npos) return r.fail("unknown schema '" + toks[1] + "'" + names);
  else { // a view
    ln.id = toks[1];
    if (toks.size() > 2 && !schemaName(toks[2]).empty()) { ln.kind = schemaName(toks[2]); rest = 3; }
    else if (toks.size() > 2 && toks[2].find('=') == std::string::npos)
      return r.fail("unknown schema '" + toks[2] + "' for view '" + ln.id + "'" + names);
  }
  return r.props(rest, ln.props);
}

// the camera (axes and plane): say what to look at, never where on screen
//   camera zoom=8 on=p | camera on=f x=1 zoom=20 | camera fit=a,b | camera follow=p | camera reset
static bool readCamera(Reading &r) {
  auto &[toks, verb, raw, ln, err] = r;
  ln.verb = Verb::CAMERA;
  ln.dur = -1; // automatic: from the length of the move
  for (size_t i = 1; i < toks.size(); i++) {
    std::string k, v;
    float d;
    if (isDuration(toks[i], d)) { ln.dur = d; continue; }
    if (splitKV(toks[i], k, v)) {
      if (k == "ease") { ln.ease = v; continue; }
      if (k == "dur" || k == "duration") { double x; if (parseNumber(v, x)) ln.dur = (float)x; continue; }
      static const char *keys[] = {"zoom", "on", "x", "y", "fit", "follow", "view", "orbit", "tilt", "spin"}; // the last four: space
      if (std::none_of(std::begin(keys), std::end(keys), [&](const char *s) { return k == s; }))
        return r.fail("unknown camera option '" + k + "' (zoom= on= x= y= fit= follow=, in space view= orbit= tilt= spin; or camera fit / camera reset)");
      Value val = Value::parse(v);
      if (k == "fit" && val.type != Value::LIST) { // fit=a,b
        val = Value{};
        val.type = Value::LIST;
        std::stringstream ss(v);
        for (std::string id; std::getline(ss, id, ',');) if (!trim(id).empty()) val.list.push_back(trim(id));
      }
      setProp(ln.props, k, val);
      continue;
    }
    std::string w = lower(toks[i]);
    if (w == "fit" || w == "reset" || w == "home") { ln.kind = w == "home" ? "reset" : w; continue; }
    if (w == "spin") { ln.kind = w; continue; } // space: a slow turn until spin=off
    return r.fail("camera: unexpected '" + toks[i] + "'");
  }
  if (ln.kind.empty() && ln.props.empty()) ln.kind = "reset";
  return true;
}

// the text a line gives after its verb: the quoted text if quoted (so a trailing # comment is dropped), else the
// rest of the line
static std::string textAfterVerb(const Reading &r) {
  auto &toks = r.toks;
  if (toks.size() > 1 && toks[1].front() == '"') return stripQuotes(toks[1]);
  std::string rest;
  for (size_t i = 1; i < toks.size(); i++) rest += (i > 1 ? " " : "") + toks[i];
  return toks.size() > 1 ? rest : trim(r.raw.substr(r.verb.size()));
}

static bool readSceneTitle(Reading &r) {
  r.ln.verb = r.verb == "scene" ? Verb::SCENE : Verb::TITLE;
  r.ln.id = textAfterVerb(r);
  return true;
}

// What a lesson says about itself, for whoever plays it (the bar under the stage, the library: chat/player.mjs).
// `part "…"` names the part that starts here; `tool "…"` names a thing the sentence before it leaned on that has
// a lesson of its own. Neither changes the stage.
static bool readAbout(Reading &r) {
  r.ln.verb = Verb::ABOUT;
  r.ln.kind = r.verb;
  r.ln.id = textAfterVerb(r);
  return r.ln.id.empty() ? r.fail(r.verb + " needs its name: " + r.verb + " \"…\"") : true;
}

static bool parseLine(const std::string &rawIn, int lineNo, Line &ln, std::string &err) {
  std::string raw = trim(rawIn);
  ln.lineNo = lineNo;
  ln.raw = raw;

  // modifiers: @name and with, in either order
  for (;;) {
    if (startsWith(raw, "@")) {
      size_t sp = raw.find_first_of(" \t");
      if (sp == std::string::npos) { err = "@hook needs a line after it"; return false; }
      ln.deferred = cueName(raw.substr(1, sp - 1));
      raw = trim(raw.substr(sp));
    } else if (startsWith(lower(raw), "with ")) {
      ln.with = true;
      raw = trim(raw.substr(5));
    } else {
      break;
    }
  }

  std::string lo = lower(raw);
  if (startsWith(lo, "say:") || startsWith(lo, "say ")) {
    ln.verb = Verb::SAY;
    parseSay(raw.substr(4), ln);
    if (ln.words.empty()) { err = "Say has no words"; return false; }
    return true;
  }

  auto toks = tokenize(raw, err);
  if (!err.empty()) return false;
  if (toks.empty()) { err = "empty line"; return false; }
  if (!unglue(toks, ln.notes, err)) return false;
  std::string verb = lower(toks[0]);
  // "mark w arrow a -> b ..." means a link (a relation between two things): read it as one
  if (verb == "mark" && std::any_of(toks.begin() + 1, toks.end(), [](const std::string &t) { return isArrowTok(t); })) verb = "link";
  if (verb == "re-mark" || verb == "remark") verb = "mark"; // a re-mark is just a mark of an existing id
  static const std::map<std::string, bool (*)(Reading &)> readers = {
      {"mark", readMark},   {"link", readLink},     {"group", readGroup},       {"morph", readMorph},
      {"focus", readFocus}, {"stress", readStress}, {"indicate", readIndicate}, {"point", readIndicate}, {"send", readSend},
      {"hide", readHideShow}, {"show", readHideShow}, {"wait", readWait},     {"pause", readPause},
      {"schema", readSchema}, {"camera", readCamera}, {"scene", readSceneTitle}, {"title", readSceneTitle},
      {"part", readAbout},  {"tool", readAbout},    {"answer", readAbout}};
  auto it = readers.find(verb);
  if (it == readers.end()) { err = "unknown verb '" + toks[0] + "'"; return false; }
  Reading r{toks, verb, raw, ln, err};
  return it->second(r);
}

// The word of a sentence a cue fires on: the one marked |score|, or, for a line tagged @score whose sentence never
// marks it, the word that names it ("score", "scores"; one word starting with the other, 3+ letters). Such a line
// would otherwise wait for the sentence to end: `glueCue` marks that word.
static bool marksCue(const Line &say, const std::string &cue) {
  auto has = [&](const std::vector<std::string> &hs) { return std::find(hs.begin(), hs.end(), cue) != hs.end(); };
  if (has(say.trailingHooks)) return true;
  for (auto &w : say.words) if (has(w.hooks)) return true;
  return false;
}
static SayWord *namesCue(Line &say, const std::string &cue) {
  for (auto &w : say.words) {
    std::string t;
    for (char c : w.text) if (std::isalpha((unsigned char)c)) t += (char)std::tolower((unsigned char)c);
    const std::string &shorter = t.size() < cue.size() ? t : cue, &longer = t.size() < cue.size() ? cue : t;
    if (t == cue || (shorter.size() >= 3 && longer.compare(0, shorter.size(), shorter) == 0)) return &w;
  }
  return nullptr;
}
static void glueCue(Line &say, const std::string &cue) {
  if (marksCue(say, cue)) return;
  if (SayWord *w = namesCue(say, cue)) w->hooks.push_back(cue);
}

// What a line writes: the thing it marks or changes ("a[3]" is a), the camera for a camera line; "" for a line
// that leaves nothing behind (a sentence, a pointing, a wait)
static std::string written(const Line &ln) {
  if (ln.verb == Verb::CAMERA) return "camera ";
  if (ln.verb != Verb::MARK && ln.verb != Verb::MORPH && ln.verb != Verb::GROUP && ln.verb != Verb::LINK) return "";
  return ln.id.substr(0, ln.id.find('['));
}
static void eachOf(const Step &s, const std::function<void(const Line &)> &fn) {
  fn(s.main);
  for (auto &w : s.withs) fn(w);
}

// ---------------------------------------------------------------- each
// `each k in 1..12: mark d{k} dot x={k} y={k^2}` stands for twelve lines: the line after the colon, once for every
// whole number of the range, with the name written into it as that number. `{k}` alone becomes the number (`d{k}`
// is d1 … d12, `x={k}` a plain 3); in a longer expression the name is replaced and the expression stays one
// (`y={k^2}` is `y={3^2}`), read by the stage like any other. Nothing after the parser ever sees an `each`: the
// stage, its readback and every lint are of the lines made, as when a python block's list is written out
// (chat/compute.mjs, which this follows: things made together are one kind of thing, and have no made-up names).
static const int kEachMost = 200; // lines one `each` makes, as a python list's

static bool wordChar(char c) { return std::isalnum((unsigned char)c) || c == '_'; }

// The text of one {…} with the name replaced by the number: whole names only, not a thing's property (a.k) nor a
// function (k(2)); `2k` is 2 times k; a negative number keeps to itself in brackets
static std::string withNumber(const std::string &inner, const std::string &name, long long v) {
  const std::string num = v < 0 ? "(" + std::to_string(v) + ")" : std::to_string(v);
  std::string out;
  for (size_t i = 0; i < inner.size();) {
    char c = inner[i];
    if (!std::isalpha((unsigned char)c) && c != '_') { out += c; i++; continue; }
    size_t j = i;
    while (j < inner.size() && wordChar(inner[j])) j++;
    std::string word = inner.substr(i, j - i);
    size_t after = inner.find_first_not_of(" \t", j);
    bool isCall = after != std::string::npos && inner[after] == '(';
    bool isProp = !out.empty() && out.back() == '.';
    if (word == name && !isCall && !isProp) {
      if (!out.empty() && (std::isdigit((unsigned char)out.back()) || out.back() == ')')) out += '*';
      out += num;
    } else {
      out += word;
    }
    i = j;
  }
  return out;
}

// One made line: every {…} of the template with the name written in. `inFormula`: the text is from inside a
// formula's own brackets
static std::string eachLine(const std::string &tmpl, const std::string &name, long long v, bool inFormula = false, int deep = 0) {
  std::string out;
  size_t quote = std::string::npos; // where the quoted value being read began
  for (size_t i = 0; i < tmpl.size(); i++) {
    char c = tmpl[i];
    if (c == '"') quote = quote == std::string::npos ? i : std::string::npos;
    if (c != '{') { out += c; continue; }
    size_t j = i + 1;
    for (int depth = 1; j < tmpl.size() && depth > 0; j++) depth += tmpl[j] == '{' ? 1 : tmpl[j] == '}' ? -1 : 0;
    if (j > tmpl.size() || tmpl[j - 1] != '}') { out += tmpl.substr(i); break; } // never closed: as written
    // a formula's own brackets stay (x_{12}, \\frac{12}{5}); anywhere else a number alone needs none
    bool formula = inFormula;
    if (!formula && quote != std::string::npos) {
      std::string before = lower(tmpl.substr(0, quote));
      while (!before.empty() && std::isspace((unsigned char)before.back())) before.pop_back();
      bool morphed = before.size() >= 2 && before.compare(before.size() - 2, 2, "->") == 0 && before.find(".tex") != std::string::npos;
      formula = (before.size() >= 4 && before.compare(before.size() - 4, 4, "tex=") == 0) || morphed ||
                tmpl.find('\\', quote) < tmpl.find('"', quote + 1);
    }
    // what stands inside it first: a name made from the number (`{h{k}.height - 160}` asks h3 for its height).
    // A formula's \val{…} holds such an expression, not more formula
    const bool value = i >= 4 && tmpl.compare(i - 4, 4, "\\val") == 0;
    std::string inner = tmpl.substr(i + 1, j - i - 2);
    // (as deep as anyone writes: thirty thousand brackets inside each other are left as they are, for the parser to refuse)
    if (inner.find('{') != std::string::npos && deep < 16) inner = eachLine(inner, name, v, formula && !value, deep + 1);
    bool alone = trim(inner) == name;
    // with the name written in, plain arithmetic is a number already: written out, so the stage has it as data
    // (`x={k/10}` is x=0.3, `label="2^{7 - k}"` reads 2^4); anything that still names a thing stays an expression
    std::string filled = alone ? std::to_string(v) : withNumber(inner, name, v);
    if (!alone && std::none_of(filled.begin(), filled.end(), [](unsigned char ch) { return std::isalpha(ch) || ch == '_' || ch == '<' || ch == '>' || ch == '=' || ch == '!'; })) {
      std::string err;
      ExprPtr e = parseExpr(filled, err);
      struct Nothing : EvalCtx {
        bool var(const std::string &, double &) override { return false; }
        bool member(const std::string &, const std::string &, double &) override { return false; }
        bool call(const std::string &, const std::vector<ExprPtr> &, double &, int) override { return false; }
      } nothing;
      double x = err.empty() ? eval(*e, nothing) : NAN;
      char text[40];
      if (std::isfinite(x) && std::snprintf(text, sizeof text, "%.12g", x) > 0) { filled = text; }
    }
    bool number = !filled.empty() && filled.find_first_not_of("0123456789.-e+") == std::string::npos && !std::isalpha((unsigned char)filled[0]);
    if (number && !formula && !value) out += filled;
    else out += "{" + filled + "}";
    i = j - 1;
  }
  return out;
}

// A mark made many times over is one kind of thing: with no category of its own it gets its id's stem (`d` of
// d{k}), and with no label an empty one, so the stage does not write d1, d2, … beside each. Not for writing or a
// slider: a formula in a kind's colour is no formula's ink, and a slider with an empty name has none.
static std::string asOneKind(const std::string &tmpl) {
  // rows of columns: decided here, from the id as it is written (g of g{r}_{c}), so every row is the same kind
  static const std::regex rows(R"(^(each\s+[A-Za-z_]\w*\s+in\s+[^:]+:\s*)(.+)$)", std::regex::icase);
  if (std::smatch m; std::regex_match(tmpl, m, rows)) return std::string(m[1]) + asOneKind(m[2]);
  std::vector<std::string> words; // a quoted value stays whole, and so does what stands in brackets (`{k + 1}`)
  for (size_t i = 0; i < tmpl.size();) {
    if (std::isspace((unsigned char)tmpl[i])) { i++; continue; }
    size_t j = i;
    bool quoted = false;
    for (int depth = 0; j < tmpl.size() && (quoted || depth > 0 || !std::isspace((unsigned char)tmpl[j])); j++) {
      char c = tmpl[j];
      if (c == '"') quoted = !quoted;
      else if (!quoted) depth += (c == '{' || c == '[' || c == '(') ? 1 : (c == '}' || c == ']' || c == ')') ? -1 : 0;
    }
    words.push_back(tmpl.substr(i, j - i));
    i = j;
  }
  size_t at = 0; // a cue or `with` stands before it
  while (at < words.size() && (words[at][0] == '@' || lower(words[at]) == "with")) at++;
  if (words.size() < at + 3 || lower(words[at]) != "mark") return tmpl;
  auto bare = [&](size_t i) { return words[i].find('=') == std::string::npos && words[i][0] != '"'; };
  size_t kind = 0; // the first bare word that is a kind; another bare word is a category
  for (size_t i = at + 2; i < words.size() && !kind; i++) if (bare(i) && isMarkKind(lower(words[i]))) kind = i;
  static const std::set<std::string> written = {"tex", "card", "code", "array", "table", "param"};
  if (!bare(at + 2) || (kind && written.count(lower(words[kind])))) return tmpl; // a re-mark, or writing
  bool hasCategory = false, hasLabel = false;
  for (size_t i = at + 2; i < words.size(); i++) {
    hasCategory = hasCategory || (bare(i) && i != kind);
    hasLabel = hasLabel || startsWith(words[i], "label=");
  }
  std::string stem;
  for (char c : words[at + 1]) { if (!wordChar(c)) break; stem += c; }
  if (stem.empty() || isMarkKind(lower(stem))) stem = "item"; // `dot{k}`: a kind's name is no category
  if (!hasLabel) words.push_back("label=\"\"");
  if (!hasCategory) words.insert(words.begin() + (long)kind + 1, stem); // (with no kind word, the bare word is the category)
  std::string out;
  for (auto &w : words) out += (out.empty() ? "" : " ") + w;
  return out;
}

// A line without its trailing comment, by the tokenizer's rule: a # that begins a word, outside quotes and brackets
static std::string uncommented(const std::string &line) {
  int depth = 0;
  bool quoted = false;
  for (size_t i = 0; i < line.size(); i++) {
    char c = line[i];
    if (c == '"') quoted = !quoted;
    else if (quoted) continue;
    else if (c == '{' || c == '[' || c == '(') depth++;
    else if (c == '}' || c == ']' || c == ')') depth--;
    else if (c == '#' && depth == 0 && (i == 0 || std::isspace((unsigned char)line[i - 1]))) return line.substr(0, i);
  }
  return line;
}

// The lines an `each` line stands for. False when the line is no `each` over a range of whole numbers (then it is
// read as it is written). `note`: what was left out, for whoever wrote it.
static bool eachLines(const std::string &written, std::vector<std::string> &out, std::string &note, int nested = 0) {
  static const std::regex form(R"(^((?:(?:@\S+|with)\s+){0,2})each\s+([A-Za-z_]\w*)\s+in\s+(-?\d{1,9})\s*\.\.\s*(-?\d{1,9})\s*:\s*(.+)$)",
                               std::regex::icase);
  static const std::regex meant(R"(^(?:(?:@\S+|with)\s+){0,2}each\s.*$)", std::regex::icase);
  const std::string line = trim(uncommented(written)); // a comment after it is no part of the lines it makes
  std::smatch m;
  if (!std::regex_match(line, m, form)) {
    if (!std::regex_match(line, meant)) return false;
    note = "each: written `each k in 1..40: line`, both ends whole numbers"; // 1..n, a missing colon: said, not "unknown verb"
    return true;
  }
  if (nested > 2) { note = "each: three deep at most"; return true; }
  const std::string prefix = m[1], name = m[2], body = trim(m[5]);
  const long long from = std::stoll(m[3]), to = std::stoll(m[4]), step = to >= from ? 1 : -1, count = (to - from) * step + 1;
  const std::string lo = lower(body);
  if (startsWith(lo, "say:") || startsWith(lo, "say ")) { note = "each: a sentence is said once; `each` makes things"; return true; }
  if (count > kEachMost) note = "each: " + std::string(m[3]) + ".." + std::string(m[4]) + " is " + std::to_string(count) + " lines, only the first " + std::to_string(kEachMost) + " are made";
  const std::string tmpl = asOneKind(body), full = "each: only the first " + std::to_string(2 * kEachMost) + " lines are made";
  for (long long k = 0, v = from; k < count && k < kEachMost; k++, v += step) {
    if ((int)out.size() >= 2 * kEachMost) { note = full; break; } // rows of columns filled it
    std::string made = eachLine(tmpl, name, v), inner;
    std::vector<std::string> rows;
    if (startsWith(lower(made), "each ") && eachLines(made, rows, inner, nested + 1)) { // rows of columns
      for (auto &r : rows) {
        if ((int)out.size() >= 2 * kEachMost) { note = full; break; }
        out.push_back(prefix + r);
      }
      if (note.empty()) note = inner;
      continue;
    }
    out.push_back(prefix + made);
  }
  return true;
}

bool Script::parse(const std::string &text) {
  steps.clear();
  errors.clear();
  lines_ = 0;
  view_.clear();
  return append(text);
}

bool Script::append(const std::string &text) {
  size_t errs = errors.size(), first = steps.size();
  std::istringstream in(text);
  std::string raw;
  int &lineNo = lines_;
  while (std::getline(in, raw)) {
    lineNo++;
    std::string t = trim(raw);
    if (t.empty() || startsWith(t, "#") || startsWith(t, "//") || startsWith(t, "```")) continue;
    std::vector<std::string> made; // an `each` line is the lines it stands for, all on its line number
    std::string note;
    if (!eachLines(t, made, note)) made = {t};
    if (made.empty() && !note.empty()) errors.push_back("line " + std::to_string(lineNo) + ": " + note + "   | " + t);
    for (const std::string &one : made) {
      Line ln;
      ln.uid = ++nextUid_;
      std::string err;
      if (!parseLine(one, lineNo, ln, err)) {
        errors.push_back("line " + std::to_string(lineNo) + ": " + err + "   | " + one);
        if (made.size() > 1) break; // every line of an `each` has the same fault: said once
        continue;
      }
      if (!note.empty()) { ln.notes.push_back(note); note.clear(); }
      if (ln.with) {
        if (steps.empty()) { errors.push_back("line " + std::to_string(lineNo) + ": 'with' has nothing before it"); continue; }
        const Step &joins = steps.back();
        if (!ln.deferred.empty() && ln.deferred != (joins.lostCue.empty() ? joins.hook : joins.lostCue)) {
          errors.push_back("line " + std::to_string(lineNo) + ": 'with' line has a different @hook than the line it joins");
        }
        steps.back().withs.push_back(ln);
        continue;
      }
      // What selects a view for the lines written after it. A cued `schema` line counts: the lines under it are
      // written for its view, whichever word each of them waits for
      if (ln.verb == Verb::SCENE) view_.clear();
      else if (ln.verb == Verb::SCHEMA && !ln.id.empty()) view_ = ln.id;
      else if (ln.verb == Verb::SCHEMA && !view_.empty()) view_ = "main";
      Step s;
      s.hook = ln.deferred;
      s.main = ln;
      s.view = view_;
      steps.push_back(s);
    }
  }
  // Each new cued line is tied to its sentence: the last Say before it. The lines after a sentence that have no
  // cue run when it ends, in the order written, and a cued one on its word: so a cued line that changes what an
  // un-cued line before it changes would run first and be undone (`mark s at=a[2]`, then `@flat mark s at=a[3]`:
  // the picture ended on a[2], and on something else again when the script arrived in pieces). Such a line keeps
  // its written place. Decided from the lines before it alone, so it is the same however the script arrives.
  size_t from = first;
  while (from > 0 && steps[from - 1].main.verb != Verb::SAY) from--;
  Line *say = from > 0 ? &steps[from - 1].main : nullptr;
  std::map<std::string, int> plain; // what the un-cued lines since that sentence wrote, and on which line
  for (size_t i = from; i < steps.size(); i++) {
    Step &s = steps[i];
    if (s.main.verb == Verb::SAY) { say = &s.main; plain.clear(); continue; }
    if (i >= first && say && !s.hook.empty()) {
      int earlier = 0;
      if (marksCue(*say, s.hook) || namesCue(*say, s.hook))
        eachOf(s, [&](const Line &ln) { if (auto p = plain.find(written(ln)); p != plain.end() && !earlier) earlier = p->second; });
      if (earlier) { s.lostCue = s.hook; s.after = earlier; s.hook.clear(); }
      else glueCue(*say, s.hook);
    }
    if (s.hook.empty()) eachOf(s, [&](const Line &ln) { if (std::string w = written(ln); !w.empty()) plain.emplace(w, ln.lineNo); });
  }
  return errors.size() == errs;
}

} // namespace mk
