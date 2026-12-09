// Annotations: marks about other things, the signals explainers use most (3Blue1Brown's Brace,
// SurroundingRectangle, Underline, Cross):
//   mark n brace of=[x1,x2,x3] label="3 inputs"   a brace along them, its name at the tip
//   mark r enclose of=f[top]                       a box around the part of formula f written \textcolor{top}{…}
//   mark u underline of=a[1:3]                     a line under cells 1 to 3
//   mark c cross of=guess        mark k check of=answer
// A target is a thing, an array cell or span (a[k], a[i:j]) or a named part of a formula (f[id]); a
// list covers its targets together. The side comes from the target's shape (below something wide,
// right of something tall, flipped at the stage's edge), and the annotation follows its target.
#include "engine.hpp"
#include "place/geom.hpp"
#include <cmath>

namespace mk {
using namespace rm;

static Rectangle unite(Rectangle a, Rectangle b) {
  if (a.width <= 0) return b;
  float x0 = std::min(a.x, b.x), y0 = std::min(a.y, b.y);
  return {x0, y0, std::max(a.x + a.width, b.x + b.width) - x0, std::max(a.y + a.height, b.y + b.height) - y0};
}

// the plain character a glyph draws: a digit, a point, or a Latin letter in whatever style MathJax set it (0: neither)
char glyphChar(const std::string &key) {
  if (key.empty() || key == "rect") return 0;
  unsigned long c = std::strtoul(key.c_str(), nullptr, 16);
  if ((c >= '0' && c <= '9') || c == '.' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) return (char)c;
  if (c == 0x210E) return 'h'; // the italic h has a code point of its own
  static const std::pair<unsigned long, char> styles[] = {{0x1D400, 'A'}, {0x1D41A, 'a'}, {0x1D434, 'A'},
                                                           {0x1D44E, 'a'}, {0x1D468, 'A'}, {0x1D482, 'a'}};
  for (auto &[lo, base] : styles) if (c >= lo && c < lo + 26) return (char)(base + (c - lo));
  return 0;
}

// Where a number or a symbol stands in a formula: the glyphs of each place, in reading order.
//   "#12"  the digits of 12 on one line (full size if any are: a subscript 12 is not the number twelve)
//   "~x"   the letter x (either case);  "~x1"  x with its subscript 1
static std::vector<std::vector<int>> texPlaces(const TexLayout &L, const std::string &what) {
  std::vector<std::vector<int>> places;
  const int n = (int)L.glyphs.size();
  auto ch = [&](int i) { return glyphChar(L.glyphs[i].key); };
  auto digit = [&](int i) { char c = ch(i); return (c >= '0' && c <= '9') || c == '.'; };
  auto height = [&](int i) { int s = L.glyphs[i].shape; return s >= 0 && s < (int)L.shapes.size() ? L.shapes[s].box.height : 0.f; };
  if (what.size() < 2) return places;
  const std::string want = what.substr(1);
  if (what[0] == '#') {
    float tall = 0;
    for (int i = 0; i < n; i++) if (digit(i) && ch(i) != '.') tall = std::max(tall, height(i));
    std::vector<std::vector<int>> small;
    for (int i = 0; i < n;) {
      if (!digit(i)) { i++; continue; }
      std::vector<int> run{i};
      std::string s(1, ch(i));
      int j = i + 1; // the digits that follow on the same line
      for (; j < n && digit(j) && std::fabs(L.glyphs[j].at.y - L.glyphs[j - 1].at.y) < 40 && L.glyphs[j].at.x > L.glyphs[j - 1].at.x; j++) {
        run.push_back(j);
        s += ch(j);
      }
      if (s == want) (height(i) >= 0.85f * tall ? places : small).push_back(run);
      i = j;
    }
    return places.empty() ? small : places;
  }
  if (what[0] != '~' || !std::isalpha((unsigned char)want[0])) return places;
  const std::string sub = want.substr(1);
  for (int i = 0; i < n; i++) {
    if (std::tolower((unsigned char)ch(i)) != std::tolower((unsigned char)want[0])) continue;
    std::vector<int> run{i};
    std::string s; // its subscript: the lowered digits right after it
    for (int j = i + 1; j < n && j <= i + (int)sub.size() + 2; j++)
      if (digit(j) && L.glyphs[j].at.y > L.glyphs[i].at.y + 40 && s.size() < sub.size()) { run.push_back(j); s += ch(j); }
    if (s == sub) places.push_back(run);
  }
  return places;
}

// Every number and symbol standing in a formula, in the order it is written: what a voice reading it aloud names.
// A small digit is an index or a power, not a number said ("x₂ squared"), unless the formula has no full-size one.
std::vector<TexToken> texTokens(const TexLayout &L) {
  std::vector<TexToken> out;
  const int n = (int)L.glyphs.size();
  auto ch = [&](int i) { return glyphChar(L.glyphs[i].key); };
  auto digit = [&](int i) { char c = ch(i); return c >= '0' && c <= '9'; };
  auto height = [&](int i) { int s = L.glyphs[i].shape; return s >= 0 && s < (int)L.shapes.size() ? L.shapes[s].box.height : 0.f; };
  float tall = 0;
  for (int i = 0; i < n; i++) if (digit(i)) tall = std::max(tall, height(i));
  std::vector<char> index(n, 0); // a symbol's subscript: part of the symbol
  for (int i = 0; i < n;) {
    if (index[i]) { i++; continue; }
    if (digit(i)) {
      TexToken t{"#" + std::string(1, ch(i)), {i}};
      int j = i + 1; // the digits (and the point) that follow on the same line
      for (; j < n && (digit(j) || ch(j) == '.') && std::fabs(L.glyphs[j].at.y - L.glyphs[j - 1].at.y) < 40 && L.glyphs[j].at.x > L.glyphs[j - 1].at.x; j++) {
        t.key += ch(j);
        t.glyphs.push_back(j);
      }
      if (height(i) >= 0.85f * tall) out.push_back(t);
      i = j;
      continue;
    }
    if (std::isalpha((unsigned char)ch(i))) {
      TexToken t{"~" + std::string(1, (char)std::tolower((unsigned char)ch(i))), {i}};
      for (int j = i + 1; j < n && j <= i + 3 && t.key.size() < 4; j++) { // its subscript: the lowered digits right after it
        float down = L.glyphs[j].at.y - L.glyphs[i].at.y;
        if (digit(j) && down > 40) { t.key += ch(j); t.glyphs.push_back(j); index[j] = 1; }
        else if (down > -150) break; // past a power, which is written first; anything on the line ends the symbol ("a x₁": the 1 is x's)
      }
      out.push_back(t);
    }
    i++;
  }
  return out;
}

// the glyphs a part of a formula names: those written in \textcolor{part}{…}, or the place a spoken number or
// symbol stands ("#3@1" its second 3, "~x1@0" its first x₁, "=l" what L is said to be: pointing ahead)
std::vector<int> Engine::texPartGlyphs(const TexLayout &L, const std::string &part) {
  std::vector<int> out;
  if (part.size() == 2 && part[0] == '=') { // what the formula says a symbol is: the right-hand side of "L = …"
    const int n = (int)L.glyphs.size();
    auto code = [&](int i) { return std::strtoul(L.glyphs[i].key.c_str(), nullptr, 16); };
    for (int i = 0; i + 1 < n; i++) {
      if (std::tolower((unsigned char)glyphChar(L.glyphs[i].key)) != part[1] || code(i + 1) != '=') continue;
      if (i > 0 && std::isalpha((unsigned char)glyphChar(L.glyphs[i - 1].key))) continue; // the L of "D L =" is not being defined
      int depth = 0;
      for (int j = i + 2; j < n; j++) { // up to the next comma or equals sign outside brackets
        unsigned long c = code(j);
        if (depth == 0 && (c == ',' || c == '=')) break;
        if (c == '(' || c == '[' || c == 0x239B || c == 0x23A1) depth++;
        if (c == ')' || c == ']' || c == 0x23A0 || c == 0x23A6) depth--;
        out.push_back(j);
      }
      if (!out.empty()) return out;
    }
    auto places = texPlaces(L, std::string("~") + part[1]);
    return places.empty() ? out : places[0];
  }
  if (!part.empty() && (part[0] == '#' || part[0] == '~')) {
    size_t at = part.rfind('@');
    auto places = texPlaces(L, part.substr(0, at));
    if (places.empty()) return out;
    size_t k = at == std::string::npos ? 0 : (size_t)std::atoi(part.c_str() + at + 1);
    return places[k % places.size()];
  }
  for (int i = 0; i < (int)L.glyphs.size(); i++) if (L.glyphs[i].color == part) out.push_back(i);
  return out;
}

// the glyphs of formula m written in \textcolor{part}{…}, where the formula is going this frame. A part "#3@1" or
// "~x1@0" is the place a spoken number or symbol stands (pointing ahead): its second 3, its first x₁
bool Engine::texPartBox(const Mark &m, const std::string &part, Rectangle &out) {
  TexPtr L = texNow(m);
  if (!L || !L->ok) return false;
  float px = texSize(m) / 1000.f;
  Vector2 o = m.tpos - Vector2{L->w * px / 2, L->h * px / 2};
  out = {0, 0, 0, 0};
  auto add = [&](const TexGlyph &g) {
    if (g.shape < 0 || g.shape >= (int)L->shapes.size()) return;
    const Rectangle &b = L->shapes[g.shape].box;
    out = unite(out, {o.x + (g.at.x + b.x) * px, o.y + (g.at.y + b.y) * px, b.width * px, b.height * px});
  };
  for (int gi : texPartGlyphs(*L, part)) add(L->glyphs[gi]);
  return out.width > 0;
}

// the other places the symbol of a part "~x@k" stands in formula m (its twins), where the formula is going: at most
// three, or the hint would be noise
std::vector<Rectangle> Engine::texTwinBoxes(const Mark &m, const std::string &part) {
  std::vector<Rectangle> out;
  TexPtr L = texNow(m);
  size_t at = part.rfind('@');
  if (!L || !L->ok || part.empty() || part[0] != '~' || at == std::string::npos) return out;
  auto places = texPlaces(*L, part.substr(0, at));
  if (places.size() < 2 || places.size() > 4) return out;
  float px = texSize(m) / 1000.f;
  Vector2 o = m.tpos - Vector2{L->w * px / 2, L->h * px / 2};
  size_t k = (size_t)std::atoi(part.c_str() + at + 1) % places.size();
  auto waiting = [&](int gi) { return m.pace.planned && m.pace.layout == L && m.pace.word[gi] >= 0 && m.pace.at[gi] < 0; };
  for (size_t p = 0; p < places.size(); p++) {
    if (p == k || std::any_of(places[p].begin(), places[p].end(), waiting)) continue; // nor where the voice hasn't written yet
    Rectangle r{0, 0, 0, 0};
    for (int gi : places[p]) {
      const TexGlyph &g = L->glyphs[gi];
      if (g.shape < 0 || g.shape >= (int)L->shapes.size()) continue;
      const Rectangle &b = L->shapes[g.shape].box;
      r = unite(r, {o.x + (g.at.x + b.x) * px, o.y + (g.at.y + b.y) * px, b.width * px, b.height * px});
    }
    if (r.width > 0) out.push_back(r);
  }
  return out;
}

bool Engine::annotationTarget(const Mark &m, Rectangle &out) {
  const Value *of = findProp(m.props, "of");
  if (!of) return false;
  std::vector<std::string> refs = of->type == Value::LIST ? of->list : std::vector<std::string>{of->str};
  out = {0, 0, 0, 0};
  for (auto &ref : refs) {
    Mark *t = mark(baseId(ref));
    if (!t || !t->positioned) continue;
    Rectangle r;
    size_t b = ref.find('[');
    if (b != std::string::npos && effectiveKind(*t) == "tex") { // a named part of a formula
      if (!texPartBox(*t, ref.substr(b + 1, ref.find(']') - b - 1), r)) continue;
    } else {
      if (!anchorBox(ref, r)) continue;
      r.x += t->tpos.x - t->pos.x; // where it is going, so the annotation moves with it
      r.y += t->tpos.y - t->pos.y;
      const Value *items = findProp(t->props, "items");
      if (effectiveKind(*t) == "array" && items && items->type == Value::LIST && arrayCols(*t) >= (int)items->list.size())
        r.height += 18; // a row of cells: its index numbers belong to it
      // A brace, a line or a cross on a whole row of cells or a table is about the cells, not about a name that is
      // wider than they are (the block is as wide as its name: blockSize); a frame goes round both.
      std::string tk = effectiveKind(*t);
      if (b == std::string::npos && (tk == "array" || tk == "table") && effectiveKind(m) != "enclose") {
        float w = cellsSize(*t).x;
        r.x += (r.width - w) / 2;
        r.width = w;
      }
    }
    out = unite(out, r);
  }
  return out.width > 0;
}

// the formulas an annotation names a part of (a row, a term), where they are going this frame. Its box may sit
// on that part; its name sits on none of the formula, or it would read as the name of another part. False when
// it names whole things. (An array's cells are one strip: a note's name is off it at any corner already.)
bool Engine::annotationHost(const Mark &m, Rectangle &out) {
  const Value *of = findProp(m.props, "of");
  if (!of) return false;
  out = {0, 0, 0, 0};
  for (auto &ref : of->type == Value::LIST ? of->list : std::vector<std::string>{of->str}) {
    Mark *t = mark(baseId(ref));
    if (ref.find('[') == std::string::npos || !t || !t->positioned || effectiveKind(*t) != "tex") continue;
    Rectangle b = bodyBounds(*t);
    b.x += t->tpos.x - t->pos.x;
    b.y += t->tpos.y - t->pos.y;
    out = unite(out, b);
  }
  return out.width > 0;
}

// a named enclose of a row of the formula `block`: its name goes off the formula on the row's side, above for the
// upper rows and below for the lower ones, and the band keeps room there (roomAbove, annotationRoom)
int Engine::partLabelSide(const Mark &m, const Mark &block) {
  if (effectiveKind(m) != "enclose" || !findProp(m.props, "label") || effectiveKind(block) != "tex") return 0;
  const Value *of = findProp(m.props, "of");
  if (!of) return 0;
  for (auto &ref : of->type == Value::LIST ? of->list : std::vector<std::string>{of->str}) {
    size_t b = ref.find('[');
    Rectangle part;
    if (b == std::string::npos || baseId(ref) != block.id || !texPartBox(block, ref.substr(b + 1, ref.find(']') - b - 1), part)) continue;
    float mid = block.tpos.y, c = part.y + part.height / 2; // texPartBox is laid out around tpos too
    return c < mid - 2 ? -1 : c > mid + 2 ? 1 : 0;
  }
  return 0;
}

// variant: 0 is the preferred placement; 1, 2 the alternatives layoutAnnotations tries when it would land
// on an annotation placed before it (the other side for a brace, above or left for a check, another
// corner for a name). -1: the variant layout chose this frame.
Engine::Annotation Engine::annotation(const Mark &m, int variant) {
  if (variant < 0) { auto v = annVariant_.find(m.id); variant = v == annVariant_.end() ? 0 : v->second; }
  Annotation a;
  std::string k = effectiveKind(m);
  if (!annotationTarget(m, a.target)) return a;
  a.ok = true;
  const Rectangle T = a.target, S = stageRect();
  std::string name = findProp(m.props, "label") ? displayName(m) : "";
  Vector2 ls = name.empty() ? Vector2{0, 0} : measure(name, 19);
  const float gap = 8, depth = 14;
  if (k == "brace" || k == "underline") {
    // below something wide, right of something tall; the other way if that side leaves the stage or
    // more links cross it (a column of inputs gets its brace on the left, away from its arrows)
    bool wide = T.width >= T.height * 0.8f || k == "underline";
    float reach = (k == "brace" ? depth : 0) + gap + 6 + (wide ? ls.y : ls.x);
    auto band = [&](int side) {
      return side == 0 ? Rectangle{T.x, T.y + T.height, T.width, reach} : side == 2 ? Rectangle{T.x, T.y - reach, T.width, reach}
           : side == 1 ? Rectangle{T.x + T.width, T.y, reach, T.height} : Rectangle{T.x - reach, T.y, reach, T.height};
    };
    auto cost = [&](int side) {
      Rectangle r = band(side);
      float c = (r.x < S.x || r.y < S.y || r.x + r.width > S.x + S.width || r.y + r.height > S.y + S.height) ? 100 : 0;
      for (auto &[lid, l] : links_) {
        LinkGeom g = linkGeometryAt(l);
        for (size_t i = 1; i < g.line.size(); i++)
          if (CheckCollisionPointRec(g.line[i], r)) { c += 1; break; }
      }
      return c;
    };
    int first = wide ? 0 : 1, second = wide ? 2 : 3;
    a.side = cost(second) < cost(first) ? second : first;
    if (variant % 2 == 1) a.side = a.side == first ? second : first;
    Vector2 u = a.side < 2 ? (wide ? Vector2{1, 0} : Vector2{0, 1}) : (a.side == 2 ? Vector2{1, 0} : Vector2{0, 1});
    Vector2 n = a.side == 0 ? Vector2{0, 1} : a.side == 1 ? Vector2{1, 0} : a.side == 2 ? Vector2{0, -1} : Vector2{-1, 0};
    Vector2 from = a.side == 0 ? Vector2{T.x, T.y + T.height + gap}
                 : a.side == 1 ? Vector2{T.x + T.width + gap, T.y}
                 : a.side == 2 ? Vector2{T.x, T.y - gap} : Vector2{T.x - gap, T.y};
    float L = a.side % 2 == 0 ? T.width : T.height;
    Vector2 to = from + u * L;
    if (k == "underline") a.path = {from, to};
    else { // a curly brace: quarter turns at the ends, a point in the middle
      float q = std::min(depth, L / 4);
      Vector2 mid = (from + to) * 0.5f, h = n * (depth / 2);
      auto cubic = [&](Vector2 p0, Vector2 c1, Vector2 c2, Vector2 p1) {
        for (int i = (a.path.empty() ? 0 : 1); i <= 8; i++) {
          float t = i / 8.f, s = 1 - t;
          a.path.push_back(p0 * (s * s * s) + c1 * (3 * s * s * t) + c2 * (3 * s * t * t) + p1 * (t * t * t));
        }
      };
      cubic(from, from + h, from + h, from + u * q + h);
      cubic(from + u * q + h, mid - u * q + h, mid - u * q + h, mid - u * q + h);
      cubic(mid - u * q + h, mid + h, mid + h, mid + n * depth);
      cubic(mid + n * depth, mid + h, mid + h, mid + u * q + h);
      cubic(mid + u * q + h, to - u * q + h, to - u * q + h, to - u * q + h);
      cubic(to - u * q + h, to + h, to + h, to);
    }
    Vector2 tip = (from + to) * 0.5f + n * ((k == "brace" ? depth : 0) + 6);
    a.labelAt = tip;
    a.labelAnchor = a.side == 0 ? Vector2{0.5f, 0} : a.side == 1 ? Vector2{0, 0.5f} : a.side == 2 ? Vector2{0.5f, 1} : Vector2{1, 0.5f};
  } else if (k == "enclose") {
    a.box = {T.x - gap, T.y - gap, T.width + 2 * gap, T.height + 2 * gap};
    // its name goes on the first corner clear of other things: above right, below right, above left, below left;
    // naming a part of something, off that thing on the part's side if no corner is clear of it
    const Rectangle &B = a.box;
    std::vector<std::pair<Vector2, Vector2>> spots = {{{B.x + B.width, B.y - 4}, {1, 1}}, {{B.x + B.width, B.y + B.height + 4}, {1, 0}},
                                                      {{B.x, B.y - 4}, {0, 1}}, {{B.x, B.y + B.height + 4}, {0, 0}}};
    if (Rectangle host; annotationHost(m, host)) {
      float x = std::min(B.x + B.width, host.x + host.width);
      std::pair<Vector2, Vector2> above{{x, host.y - 4}, {1, 1}}, below{{x, host.y + host.height + 4}, {1, 0}};
      bool upper = T.y + T.height / 2 < host.y + host.height / 2;
      spots.push_back(upper ? above : below);
      spots.push_back(upper ? below : above);
    }
    const int n = (int)spots.size();
    a.labelAt = spots[variant % n].first;
    a.labelAnchor = spots[variant % n].second;
    for (int s = 0; s < n; s++) {
      auto &[at, anchor] = spots[(s + variant) % n];
      Rectangle lb{at.x - ls.x * anchor.x, at.y - ls.y * anchor.y, ls.x, ls.y};
      bool clear = true;
      for (auto &[oid, o] : marks_) {
        if (&o == &m || !o.positioned || isAnnotationKind(effectiveKind(o)) || ghost(o)) continue;
        Rectangle ob = bodyBounds(o);
        if (findProp(o.props, "label") && isBlockKind(effectiveKind(o))) { // a block: its name on the top edge, then its content
          Rectangle name{ob.x, ob.y, measure(displayName(o), 18).x + 6, 26};
          if (CheckCollisionRecs(lb, name)) { clear = false; break; }
          ob.y += 26;
          ob.height -= 26;
        }
        if (CheckCollisionRecs(lb, ob)) { clear = false; break; }
      }
      if (clear) { a.labelAt = at; a.labelAnchor = anchor; break; }
    }
  } else { // cross over it, check beside it (right, else above, else left); a name under it, else above
    const Rectangle checks[3] = {{T.x + T.width + gap, T.y + T.height / 2 - 18, 36, 36},
                                 {T.x + T.width / 2 - 18, T.y - gap - 36, 36, 36},
                                 {T.x - gap - 36, T.y + T.height / 2 - 18, 36, 36}};
    a.box = k == "cross" ? Rectangle{T.x, T.y, T.width, T.height} : checks[variant % 3];
    bool above = k == "cross" ? variant % 2 == 1 : variant % 3 == 1;
    a.labelAt = above ? Vector2{a.box.x + a.box.width / 2, a.box.y - 4} : Vector2{a.box.x + a.box.width / 2, a.box.y + a.box.height + 6};
    a.labelAnchor = {0.5f, above ? 1.f : 0.f};
  }
  a.label = name;
  Rectangle lb{a.labelAt.x - ls.x * a.labelAnchor.x, a.labelAt.y - ls.y * a.labelAnchor.y, ls.x, ls.y};
  if (!name.empty()) a.labelBox = lb;
  a.bounds = a.box.width > 0 ? a.box : Rectangle{0, 0, 0, 0};
  for (auto &p : a.path) a.bounds = unite(a.bounds, {p.x - 2, p.y - 2, 4, 4});
  if (!name.empty()) a.bounds = unite(a.bounds, lb);
  return a;
}

// the room a block in the band needs under it for its braces and underlines (they go below wide things), and
// for the names of its lower rows' encloses
float Engine::annotationRoom(const Mark &block) {
  float room = 0;
  for (auto &[id, m] : marks_) {
    std::string k = effectiveKind(m);
    if (alphaOf(m) > 0.01f && partLabelSide(m, block) == 1) room = std::max(room, 26.f);
    if ((k != "brace" && k != "underline") || alphaOf(m) <= 0.01f) continue;
    const Value *of = findProp(m.props, "of");
    if (!of) continue;
    for (auto &ref : of->type == Value::LIST ? of->list : std::vector<std::string>{of->str})
      if (baseId(ref) == block.id)
        room = std::max(room, (k == "brace" ? 14.f : 0.f) + 14 + (findProp(m.props, "label") ? 22.f : 0.f));
  }
  return room;
}

// placed after everything else, so it sits on where its targets went this frame
void Engine::layoutAnnotations() {
  // in order, each takes the first placement that keeps clear of the ones placed before it, keeping last
  // frame's while it stays clear (no flipping)
  std::vector<Rectangle> taken;
  for (auto &[gid, g] : groups_) { // a group's outline is ink too (its inside is free)
    Rectangle r = groupBounds(g);
    if (r.width <= 0) continue;
    taken.push_back({r.x - 2, r.y - 2, r.width + 4, 4});
    taken.push_back({r.x - 2, r.y + r.height - 2, r.width + 4, 4});
    taken.push_back({r.x - 2, r.y, 4, r.height});
    taken.push_back({r.x + r.width - 2, r.y, 4, r.height});
  }
  auto ink = [&](const Annotation &a, const std::string &k) { // what an annotation adds to the picture, its name first
    std::vector<Rectangle> r;
    if (a.labelBox.width > 0) r.push_back(a.labelBox);
    if (k == "check") r.push_back(a.box);
    if (!a.path.empty()) {
      Rectangle b{a.path[0].x, a.path[0].y, 0, 0};
      for (auto &q : a.path) b = {std::min(b.x, q.x), std::min(b.y, q.y), std::max(b.x + b.width, q.x) - std::min(b.x, q.x), std::max(b.y + b.height, q.y) - std::min(b.y, q.y)};
      r.push_back({b.x - 2, b.y - 2, b.width + 4, b.height + 4});
    }
    return r;
  };
  // what a placement would sit on: annotations placed before it, group outlines, other things, link lines
  std::vector<std::vector<Vector2>> lines;
  for (auto &[lid, l] : links_) lines.push_back(linkGeometryAt(l).line);
  auto hits = [&](const std::vector<Rectangle> &r, const Mark &self, const Annotation &a) {
    Rectangle T, host;
    annotationTarget(self, T);
    bool ofPart = annotationHost(self, host);
    int n = 0;
    for (size_t i = 0; i < r.size(); i++) {
      const Rectangle &x = r[i];
      bool name = i == 0 && a.labelBox.width > 0;
      for (auto &t : taken) n += CheckCollisionRecs(x, t);
      for (auto &[oid, o] : marks_) {
        if (&o == &self || !o.positioned || ghost(o) || isAnnotationKind(effectiveKind(o))) continue;
        Rectangle b = bodyBounds(o);
        // its own target is fine, except for a name on the rest of what it names a part of
        if (b.width > 0 && CheckCollisionRecs(x, b) && (!CheckCollisionRecs(b, T) || (name && ofPart))) n++;
      }
      // sitting on an arrow is worse than touching an outline; arrowheads reach past a line's last point
      place::Rect near{x.x - 8, x.y - 8, x.width + 16, x.height + 16};
      for (auto &ln : lines)
        for (size_t i = 1; i < ln.size(); i++)
          if (place::hits({{ln[i - 1].x, ln[i - 1].y}, {ln[i].x, ln[i].y}}, near)) { n += 2; break; }
    }
    return n;
  };
  for (auto &id : order_) {
    Mark *m = mark(id);
    std::string k = m ? effectiveKind(*m) : "";
    if (!m || !isAnnotationKind(k)) continue;
    auto cost = [&](int v) { Annotation a = annotation(*m, v); return hits(ink(a, k), *m, a); };
    int prev = annVariant_.count(id) ? annVariant_[id] : 0, chosen = prev, best = cost(prev);
    for (int v = 0; v < 3 && best > 0; v++) // the placement that sits on the least; last frame's on a tie
      if (int h = v == prev ? best : cost(v); h < best) { best = h; chosen = v; }
    annVariant_[id] = chosen;
    Annotation a = annotation(*m, chosen);
    if (!a.ok) continue;
    for (auto &r : ink(a, k)) taken.push_back(r);
    m->tpos = m->pos = {a.bounds.x + a.bounds.width / 2, a.bounds.y + a.bounds.height / 2};
    m->positioned = m->placed = m->direct = true;
  }
}

void Engine::drawAnnotation(const Mark &m) {
  Annotation a = annotation(m);
  float al = alphaOf(m);
  if (!a.ok || al <= 0.003f) return;
  std::string k = effectiveKind(m);
  Color c = k == "cross" ? col::bad : k == "check" ? col::good : col::accent;
  if (auto cv = findProp(m.props, "color"); cv && cv->type == Value::STR) colorByName(cv->str, c);
  float grow = std::clamp(m.appear * 1.4f, 0.f, 1.f); // drawn on, like a stroke
  c = fade(c, al);
  if (!a.path.empty()) {
    std::vector<Vector2> part(a.path.begin(), a.path.begin() + std::max<size_t>(2, (size_t)(grow * (a.path.size() - 1)) + 1));
    stroke(part, 3, c);
  } else if (k == "enclose") {
    roundedBox(a.box, 10, 3, c, fade(c, 0.06f * grow));
  } else if (k == "cross") {
    const Rectangle &b = a.box;
    DrawLineEx({b.x, b.y}, {b.x + b.width * std::min(1.f, grow * 2), b.y + b.height * std::min(1.f, grow * 2)}, 5, c);
    if (grow > 0.5f) DrawLineEx({b.x + b.width, b.y}, {b.x + b.width - b.width * (grow - 0.5f) * 2, b.y + b.height * (grow - 0.5f) * 2}, 5, c);
  } else { // check
    const Rectangle &b = a.box;
    stroke({{b.x + 4, b.y + b.height * 0.55f}, {b.x + b.width * 0.4f, b.y + b.height - 4}, {b.x + b.width - 2, b.y + 4}}, 5, c);
  }
  if (!a.label.empty() && grow > 0.6f)
    text(a.label, a.labelAt, 19, fade(c, std::min(1.f, (grow - 0.6f) * 2.5f)), a.labelAnchor.x, a.labelAnchor.y);
}

} // namespace mk
