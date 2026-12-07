#include "bidi.hpp"

#include <algorithm>
#include <numeric>
#ifdef _WIN32
#include "icu_win.hpp" // the same library as Windows carries it (icu.dll), found at run time
#else
#include <unicode/uchar.h> // the system's Unicode data (libicucore on a Mac): what each character is, its mirror image
#endif

namespace rm {

std::vector<int> codepoints(const std::string &s) {
  std::vector<int> out;
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = (unsigned char)s[i];
    const int len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
    if (len == 0 || i + len > s.size()) { out.push_back('?'); i++; continue; } // not UTF-8: one mark for the byte
    int cp = len == 1 ? c : c & (0xFF >> (len + 1));
    for (int k = 1; k < len; k++) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
    out.push_back(cp);
    i += len;
  }
  return out;
}

std::string utf8(const std::vector<int> &cps) {
  std::string out;
  for (int c : cps) {
    if (c < 0x80) out += (char)c;
    else if (c < 0x800) { out += (char)(0xC0 | (c >> 6)); out += (char)(0x80 | (c & 0x3F)); }
    else if (c < 0x10000) { out += (char)(0xE0 | (c >> 12)); out += (char)(0x80 | ((c >> 6) & 0x3F)); out += (char)(0x80 | (c & 0x3F)); }
    else { out += (char)(0xF0 | (c >> 18)); out += (char)(0x80 | ((c >> 12) & 0x3F)); out += (char)(0x80 | ((c >> 6) & 0x3F)); out += (char)(0x80 | (c & 0x3F)); }
  }
  return out;
}

namespace {

// UAX #9's classes, table 4. The explicit marks (embeddings, overrides, isolates) are read as BN: passed over.
enum Cls : unsigned char { L, R, AL, EN, ES, ET, AN, CS, NSM, BN, B, S, WS, ON };

Cls classOf(int c) {
  switch (u_charDirection((UChar32)c)) {
    case U_LEFT_TO_RIGHT: return L;
    case U_RIGHT_TO_LEFT: return R;
    case U_RIGHT_TO_LEFT_ARABIC: return AL;
    case U_EUROPEAN_NUMBER: return EN;
    case U_EUROPEAN_NUMBER_SEPARATOR: return ES;
    case U_EUROPEAN_NUMBER_TERMINATOR: return ET;
    case U_ARABIC_NUMBER: return AN;
    case U_COMMON_NUMBER_SEPARATOR: return CS;
    case U_DIR_NON_SPACING_MARK: return NSM;
    case U_BLOCK_SEPARATOR: return B;
    case U_SEGMENT_SEPARATOR: return S;
    case U_WHITE_SPACE_NEUTRAL: return WS;
    case U_OTHER_NEUTRAL: return ON;
    default: return BN;
  }
}

// a number counts as right to left when its neighbours are looked at (N0, N1)
Cls strongOf(Cls c) { return c == L ? L : c == R || c == EN || c == AN ? R : ON; }
bool neutral(Cls c) { return c == B || c == S || c == WS || c == ON; }

// the two angle brackets that are each other's twins (UAX #9, BD16)
int twin(int c) { return c == 0x2329 ? 0x3008 : c == 0x232A ? 0x3009 : c; }

int levelOf(const std::vector<Cls> &orig, Base base) {
  if (base != Base::First) return base == Base::Rtl;
  for (Cls c : orig) { // P2, P3: the first letter says
    if (c == L) return 0;
    if (c == R || c == AL) return 1;
  }
  return 0;
}

// The level of each character of a paragraph, before it is broken into lines: even runs left to right, odd right
// to left.
std::vector<int> levels(const std::vector<int> &cps, const std::vector<Cls> &orig, int base) {
  const size_t n = cps.size();
  std::vector<size_t> at; // the characters that take part (X9: the rest are passed over)
  for (size_t i = 0; i < n; i++) if (orig[i] != BN) at.push_back(i);
  const size_t m = at.size();
  std::vector<Cls> t(m);
  for (size_t k = 0; k < m; k++) t[k] = orig[at[k]];
  const Cls dir = base ? R : L; // with no embeddings the line is one run: what stands before and after it is its own direction

  // W1 to W7: marks, numbers and what stands between numbers
  for (size_t k = 0; k < m; k++) if (t[k] == NSM) t[k] = k ? t[k - 1] : dir;
  Cls strong = dir;
  for (size_t k = 0; k < m; k++) {
    if (t[k] == L || t[k] == R || t[k] == AL) strong = t[k];
    else if (t[k] == EN && strong == AL) t[k] = AN;
  }
  for (size_t k = 0; k < m; k++) if (t[k] == AL) t[k] = R;
  for (size_t k = 1; k + 1 < m; k++) {
    if (t[k] == ES && t[k - 1] == EN && t[k + 1] == EN) t[k] = EN;
    else if (t[k] == CS && t[k - 1] == t[k + 1] && (t[k - 1] == EN || t[k - 1] == AN)) t[k] = t[k - 1];
  }
  for (size_t k = 0; k < m;) {
    if (t[k] != ET) { k++; continue; }
    size_t e = k;
    while (e < m && t[e] == ET) e++;
    if ((k && t[k - 1] == EN) || (e < m && t[e] == EN)) std::fill(t.begin() + k, t.begin() + e, EN);
    k = e;
  }
  for (size_t k = 0; k < m; k++) if (t[k] == ES || t[k] == ET || t[k] == CS) t[k] = ON;
  strong = dir;
  for (size_t k = 0; k < m; k++) {
    if (t[k] == L || t[k] == R) strong = t[k];
    else if (t[k] == EN && strong == L) t[k] = L;
  }

  // N0: a pair of brackets takes one direction, so what is bracketed keeps its brackets round it
  struct Open { int closing; size_t at; };
  std::vector<Open> open;
  std::vector<std::pair<size_t, size_t>> pairs;
  for (size_t k = 0; k < m; k++) {
    if (orig[at[k]] != ON) continue;
    const int c = cps[at[k]], kind = u_getIntPropertyValue((UChar32)c, UCHAR_BIDI_PAIRED_BRACKET_TYPE);
    if (kind == U_BPT_OPEN) {
      if (open.size() == 63) break; // BD16: no room, and no pair is looked for further on
      open.push_back({twin((int)u_getBidiPairedBracket((UChar32)c)), k});
    } else if (kind == U_BPT_CLOSE) {
      for (size_t s = open.size(); s-- > 0;) {
        if (open[s].closing != twin(c)) continue;
        pairs.push_back({open[s].at, k});
        open.resize(s);
        break;
      }
    }
  }
  std::sort(pairs.begin(), pairs.end());
  for (auto [o, c] : pairs) {
    bool same = false, other = false;
    for (size_t k = o + 1; k < c && !same; k++) {
      const Cls s = strongOf(t[k]);
      same = s == dir;
      other = other || (s != ON && s != dir);
    }
    Cls to = ON;
    if (same) to = dir;
    else if (other) { // what stands before the pair decides
      Cls before = dir;
      for (size_t k = o; k-- > 0;) {
        if (strongOf(t[k]) == ON) continue;
        before = strongOf(t[k]);
        break;
      }
      to = before;
    }
    if (to == ON) continue; // nothing with a direction inside: left to N1 and N2
    for (size_t b : {o, c}) {
      t[b] = to;
      for (size_t k = b + 1; k < m && orig[at[k]] == NSM; k++) t[k] = to; // a mark on a bracket goes with it
    }
  }

  // N1, N2: blanks and punctuation take the direction both neighbours have, else the line's own
  for (size_t k = 0; k < m;) {
    if (!neutral(t[k])) { k++; continue; }
    size_t e = k;
    while (e < m && neutral(t[e])) e++;
    const Cls before = k ? strongOf(t[k - 1]) : dir, after = e < m ? strongOf(t[e]) : dir;
    std::fill(t.begin() + k, t.begin() + e, before == after ? before : dir);
    k = e;
  }

  // I1, I2
  std::vector<int> lv(n, base);
  for (size_t k = 0; k < m; k++) {
    const Cls c = t[k];
    const int up = base % 2 == 0 ? (c == R ? 1 : c == AN || c == EN ? 2 : 0) : (c == L || c == EN || c == AN ? 1 : 0);
    lv[at[k]] = base + up;
  }
  for (size_t i = 0; i < n; i++) if (orig[i] == BN) lv[i] = i ? lv[i - 1] : base; // what is passed over goes with what stands before it

  return lv;
}

// L1, for the line [a, b) of a paragraph: separators, and the blanks before one or at the line's end, lie in the
// paragraph's own direction
void restLine(std::vector<int> &lv, const std::vector<Cls> &orig, size_t a, size_t b, int base) {
  bool trailing = true;
  for (size_t i = b; i-- > a;) {
    const Cls c = orig[i];
    if (c == S || c == B) { lv[i] = base; trailing = true; }
    else if (trailing && (c == WS || c == BN)) lv[i] = base;
    else trailing = false;
  }
}

// L2 to L4, for the line [a, b) of a paragraph whose levels are known: the line as it is seen. `from` counts from
// the paragraph's start.
Seen inOrder(const std::vector<int> &cps, const std::vector<Cls> &orig, const std::vector<int> &lv, size_t a, size_t b) {
  // L2: from the highest level down to the lowest odd one, each stretch at that level or above is turned round
  std::vector<int> order(b - a);
  std::iota(order.begin(), order.end(), (int)a);
  const size_t n = order.size();
  int hi = 0, lo = 1 << 30;
  for (int i : order) { hi = std::max(hi, lv[i]); if (lv[i] % 2) lo = std::min(lo, lv[i]); }
  for (int level = hi; level >= lo; level--) {
    for (size_t i = 0; i < n;) {
      if (lv[order[i]] < level) { i++; continue; }
      size_t e = i;
      while (e < n && lv[order[e]] >= level) e++;
      std::reverse(order.begin() + i, order.begin() + e);
      i = e;
    }
  }
  // L3: turned round, a letter's marks stand before it; whoever draws a letter and then its marks wants them after
  for (size_t i = 0; i < n; i++) {
    if (orig[order[i]] != NSM || lv[order[i]] % 2 == 0) continue;
    size_t e = i;
    while (e < n && orig[order[e]] == NSM && lv[order[e]] % 2) e++;
    if (e < n && lv[order[e]] % 2) std::reverse(order.begin() + i, order.begin() + e + 1);
    i = e;
  }
  Seen out;
  out.from = order;
  out.cps.reserve(n);
  for (int i : order) out.cps.push_back(lv[i] % 2 ? (int)u_charMirror((UChar32)cps[i]) : cps[i]); // L4
  return out;
}

} // namespace

bool takesNoRoom(int c) {
  const int8_t kind = u_charType((UChar32)c);
  return kind == U_NON_SPACING_MARK || kind == U_ENCLOSING_MARK || kind == U_FORMAT_CHAR;
}

bool rightToLeft(const std::string &s) {
  // nothing below U+0580 runs right to left, and nothing below it starts with a byte this high
  if (std::none_of(s.begin(), s.end(), [](char c) { return (unsigned char)c >= 0xD6; })) return false;
  for (int c : codepoints(s)) {
    const UCharDirection d = u_charDirection((UChar32)c);
    if (d == U_RIGHT_TO_LEFT || d == U_RIGHT_TO_LEFT_ARABIC || d == U_ARABIC_NUMBER) return true;
  }
  return false;
}

bool startsRightToLeft(const std::string &s) {
  for (int c : codepoints(s)) {
    const Cls k = classOf(c);
    if (k == L) return false;
    if (k == R || k == AL) return true;
  }
  return false;
}

std::vector<Seen> seenLines(const std::vector<int> &paragraph, const std::vector<std::pair<size_t, size_t>> &lines, Base base) {
  const size_t n = paragraph.size();
  std::vector<Cls> orig(n);
  for (size_t i = 0; i < n; i++) orig[i] = classOf(paragraph[i]);
  const int own = levelOf(orig, base);
  std::vector<int> lv = levels(paragraph, orig, own);
  std::vector<Seen> out;
  for (auto [a, b] : lines) {
    restLine(lv, orig, a, b, own);
    out.push_back(inOrder(paragraph, orig, lv, a, b));
  }
  return out;
}

Seen seen(const std::vector<int> &line, Base base) { return seenLines(line, {{0, line.size()}}, base)[0]; }

std::string seen(const std::string &s, Base base) {
  std::string out;
  for (size_t a = 0; a <= s.size();) { // each line by itself
    size_t b = s.find('\n', a);
    if (b == std::string::npos) b = s.size();
    out += utf8(seen(codepoints(s.substr(a, b - a)), base).cps);
    if (b < s.size()) out += '\n';
    a = b + 1;
  }
  return out;
}

std::vector<std::vector<Piece>> piecesSeen(const std::vector<std::string> &words, const std::vector<size_t> &perLine, Base base) {
  std::vector<int> all, word; // the sentence as one paragraph, and whose each character is
  std::vector<std::pair<size_t, size_t>> lines;
  size_t w = 0;
  for (size_t count : perLine) {
    if (w) { all.push_back(' '); word.push_back(-1); } // the blank a line was broken at is in neither line
    const size_t start = all.size();
    for (size_t k = 0; k < count && w < words.size(); k++, w++) {
      if (k) { all.push_back(' '); word.push_back(-1); }
      for (int c : codepoints(words[w])) { all.push_back(c); word.push_back((int)w); }
    }
    lines.push_back({start, all.size()});
  }
  std::vector<std::vector<Piece>> out;
  for (const Seen &v : seenLines(all, lines, base)) {
    out.emplace_back();
    std::vector<int> run;
    for (size_t i = 0; i < v.cps.size(); i++) {
      run.push_back(v.cps[i]);
      const int of = word[v.from[i]];
      if (i + 1 < v.cps.size() && word[v.from[i + 1]] == of) continue;
      out.back().push_back({utf8(run), of});
      run.clear();
    }
  }
  return out;
}

} // namespace rm
