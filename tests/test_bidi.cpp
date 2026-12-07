// The order a line with Hebrew in it is seen in (rm/bidi): the Unicode Bidirectional Algorithm for what the stage
// writes. Held three ways: against lines whose right order can be said by hand, against the Mac's own text
// engine (Core Text) on lines made at random, whole and broken in two, and against the words of a subtitle.
//   make test
#include "doctest/doctest.h"
#include "../rm/bidi.hpp"
#ifdef __APPLE__
#include <CoreText/CoreText.h>
#endif
#include <algorithm>
#include <random>

using rm::Base;
using rm::seen;

// a word turned round, letter by letter: what a Hebrew word looks like to a program that draws left to right
static std::string rev(const std::string &s) {
  std::vector<int> c = rm::codepoints(s);
  std::reverse(c.begin(), c.end());
  return rm::utf8(c);
}

TEST_CASE("a line with no Hebrew in it is left as it is written") {
  for (const char *s : {"", "a", "system (closed)", "x² + y² = r², for 3.5 < x ≤ 12", "θ = 45°, ΔE → 0  ", "Привет, мир (2024)"}) {
    CHECK_FALSE(rm::rightToLeft(s));
    CHECK(seen(std::string(s)) == s);
  }
}

TEST_CASE("a Hebrew word in an English line is turned round where it stands, brackets and all") {
  CHECK(rm::rightToLeft("system (מערכת)"));
  CHECK(seen(std::string("system (מערכת)")) == "system (" + rev("מערכת") + ")");
  CHECK(seen(std::string("closed system (מערכת סגורה)")) == "closed system (" + rev("מערכת סגורה") + ")");
  CHECK(seen(std::string("P, pressure (לחץ) [kPa]")) == "P, pressure (" + rev("לחץ") + ") [kPa]");
  // the comma after a Hebrew phrase belongs to the English sentence: it is seen after the whole phrase
  CHECK(seen(std::string("A closed system, מערכת סגורה, trades energy.")) == "A closed system, " + rev("מערכת סגורה") + ", trades energy.");
}

TEST_CASE("a Hebrew line runs right to left, with its numbers and its English the right way round inside it") {
  CHECK(seen(std::string("מערכת סגורה")) == rev("מערכת סגורה"));
  CHECK(seen(std::string("זה מצב.")) == "." + rev("זה מצב"));              // the full stop ends the line: at its left
  CHECK(seen(std::string("בשנת 2024")) == "2024 " + rev("בשנת"));          // a number is never turned round
  CHECK(seen(std::string("לחץ 100 kPa")) == "kPa 100 " + rev("לחץ"));      // read from the right: לחץ, 100, kPa
  CHECK(seen(std::string("מחיר: 3.5$")) == "3.5$ :" + rev("מחיר"));
  CHECK(seen(std::string("מצב (state) חדש")) == rev("חדש") + " (state) " + rev("מצב")); // brackets still open and close
  CHECK(seen(std::string("מערכת (סגורה)")) == "(" + rev("סגורה") + ") " + rev("מערכת"));
}

TEST_CASE("a line's direction is its first letter's unless it is told") {
  CHECK_FALSE(rm::startsRightToLeft("system (מערכת)"));
  CHECK(rm::startsRightToLeft("(1) מערכת closed"));
  CHECK_FALSE(rm::startsRightToLeft("12 + 3 = ?"));
  // the same words, told to be an English line and a Hebrew one
  CHECK(seen(std::string("מצב!"), Base::Ltr) == rev("מצב") + "!");
  CHECK(seen(std::string("מצב!"), Base::Rtl) == "!" + rev("מצב"));
}

TEST_CASE("a tab keeps the line's own direction, and so do the blanks before it") {
  // rule L1: without it the two Hebrew words and what is between them would be one stretch, turned round whole
  CHECK(seen(std::string("אב \tגד"), Base::Ltr) == rev("אב") + " \t" + rev("גד"));
  CHECK(seen(std::string("ab \tcd"), Base::Rtl) == "cd\t ab");
}

TEST_CASE("a text of several lines is put in order line by line") {
  CHECK(seen(std::string("system\nמערכת\nclosed (סגורה)")) == "system\n" + rev("מערכת") + "\nclosed (" + rev("סגורה") + ")");
}

TEST_CASE("a letter's points stay on their letter") {
  const std::string bet = "ב", qamats = "ָ", dagesh = "ּ", alef = "א";
  CHECK(seen(bet + qamats) == bet + qamats);                                       // drawn: the letter, then its point over it
  CHECK(seen(bet + dagesh + qamats + alef) == alef + bet + dagesh + qamats);       // alef is the second letter: seen at the left
}

TEST_CASE("each seen character knows its place in the line as written") {
  const rm::Seen v = rm::seen(rm::codepoints("ab אב"));
  CHECK(v.from == std::vector<int>{0, 1, 2, 4, 3});
  CHECK(rm::utf8(v.cps) == "ab " + rev("אב"));
}

// a sentence's lines as they are drawn: "[word:letters]" for each stretch, " | " between two lines
static std::string shown(const std::vector<std::string> &words, const std::vector<size_t> &perLine, Base base) {
  std::string s;
  const auto lines = rm::piecesSeen(words, perLine, base);
  for (size_t l = 0; l < lines.size(); l++) {
    if (l) s += " | ";
    for (auto &x : lines[l]) s += x.word < 0 ? " " : "[" + std::to_string(x.word) + ":" + x.text + "]";
  }
  return s;
}

TEST_CASE("a subtitle's words: each a stretch of its own, in the order they are seen") {
  // an English sentence: nothing moves
  CHECK(shown({"A", "closed", "system."}, {3}, Base::Ltr) == "[0:A] [1:closed] [2:system.]");
  // a Hebrew phrase inside it: its two words change places, and the second word's comma is seen after both
  CHECK(shown({"system,", "מערכת", "סגורה,", "trades"}, {4}, Base::Ltr) ==
        "[0:system,] [2:" + rev("סגורה") + "] [1:" + rev("מערכת") + "][2:,] [3:trades]");
  // a Hebrew sentence: the first word is at the right
  CHECK(shown({"זה", "מצב", "חדש."}, {3}, Base::Rtl) == "[2:." + rev("חדש") + "] [1:" + rev("מצב") + "] [0:" + rev("זה") + "]");
}

TEST_CASE("a subtitle broken into two lines: each line in its own order, by what the whole sentence says") {
  // the Hebrew phrase is cut by the line's end: each half stays on its line, where a reader finds it
  CHECK(shown({"system,", "מערכת", "סגורה,", "trades"}, {2, 2}, Base::Ltr) ==
        "[0:system,] [1:" + rev("מערכת") + "] | [2:" + rev("סגורה") + ",] [3:trades]");
  // a number inside a Hebrew phrase belongs to the phrase, also when it is the first thing on the second line:
  // read from the right it comes before the Hebrew word that follows it. Put in order by itself, the second line
  // would have the number at its left, as if it began an English line.
  CHECK(shown({"is", "מערכת", "5", "סגורה"}, {2, 2}, Base::Ltr) == "[0:is] [1:" + rev("מערכת") + "] | [3:" + rev("סגורה") + "] [2:5]");
  CHECK(shown({"5", "סגורה"}, {2}, Base::Ltr) == "[0:5] [1:" + rev("סגורה") + "]");
}

#ifdef __APPLE__
// ---- the Mac's own text engine: the order Core Text lays a line's characters out in, left to right
// A paragraph's lines, each the characters [first, second) of it: Core Text settles the directions over the
// whole paragraph and puts each line in order by itself.
static std::vector<std::vector<int>> coreTextLines(const std::vector<int> &paragraph, const std::vector<std::pair<size_t, size_t>> &lines, Base base) {
  std::vector<UniChar> u(paragraph.begin(), paragraph.end()); // the test's alphabet has no character above U+FFFF
  CFStringRef str = CFStringCreateWithCharacters(nullptr, u.data(), (CFIndex)u.size());
  CTWritingDirection dir = base == Base::First ? kCTWritingDirectionNatural : base == Base::Rtl ? kCTWritingDirectionRightToLeft : kCTWritingDirectionLeftToRight;
  CTParagraphStyleSetting setting{kCTParagraphStyleSpecifierBaseWritingDirection, sizeof dir, &dir};
  CTParagraphStyleRef para = CTParagraphStyleCreate(&setting, 1);
  CTFontRef font = CTFontCreateWithName(CFSTR("Arial Unicode MS"), 16, nullptr);
  int none = 0;
  CFNumberRef noLigatures = CFNumberCreate(nullptr, kCFNumberIntType, &none); // one glyph a character: "fi" stays two
  const void *keys[] = {kCTParagraphStyleAttributeName, kCTFontAttributeName, kCTLigatureAttributeName};
  const void *vals[] = {para, font, noLigatures};
  CFDictionaryRef attrs = CFDictionaryCreate(nullptr, keys, vals, 3, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
  CFAttributedStringRef text = CFAttributedStringCreate(nullptr, str, attrs);
  CTTypesetterRef setter = CTTypesetterCreateWithAttributedString(text);
  std::vector<std::vector<int>> out;
  for (auto [a, b] : lines) {
    out.emplace_back();
    CTLineRef ctLine = CTTypesetterCreateLine(setter, CFRangeMake((CFIndex)a, (CFIndex)(b - a)));
    CFArrayRef runs = CTLineGetGlyphRuns(ctLine);
    for (CFIndex r = 0; r < CFArrayGetCount(runs); r++) {
      CTRunRef run = (CTRunRef)CFArrayGetValueAtIndex(runs, r);
      std::vector<CFIndex> at((size_t)CTRunGetGlyphCount(run));
      CTRunGetStringIndices(run, CFRangeMake(0, 0), at.data());
      for (CFIndex i : at) out.back().push_back((int)i);
    }
    CFRelease(ctLine);
  }
  for (CFTypeRef x : {(CFTypeRef)setter, (CFTypeRef)text, (CFTypeRef)attrs, (CFTypeRef)noLigatures, (CFTypeRef)font, (CFTypeRef)para, (CFTypeRef)str}) CFRelease(x);
  return out;
}

// ---- the order Core Text lays one line's characters out in, left to right
static std::vector<int> coreTextOrder(const std::vector<int> &line, Base base) {
  return coreTextLines(line, {{0, line.size()}}, base)[0];
}

TEST_CASE("Core Text itself is read right: it puts a line whose order is known by hand as the hand does") {
  CHECK(coreTextOrder(rm::codepoints("ab אב"), Base::First) == std::vector<int>{0, 1, 2, 4, 3});
  CHECK(coreTextOrder(rm::codepoints("אב!"), Base::Ltr) == std::vector<int>{1, 0, 2});
  CHECK(coreTextOrder(rm::codepoints("אב!"), Base::Rtl) == std::vector<int>{2, 1, 0});
}
#endif

// On a Mac every line is held against Core Text. On every system what came out is folded into one number, read
// on a Mac while Core Text agreed with all of it: another system's Unicode data, or its compiler, that puts one
// character of these 120,000 lines elsewhere gives another number.
TEST_CASE("on lines made at random it puts every character where the Mac's own text engine puts it") {
  // what the stage writes: Hebrew and Latin letters, digits, blanks, the punctuation of sentences and of numbers,
  // brackets of three kinds, and some of the symbols of mathematics
  std::vector<int> alphabet;
  for (int c = 0x5D0; c <= 0x5EA; c++) alphabet.push_back(c);
  for (int c = 'a'; c <= 'z'; c++) alphabet.push_back(c);
  for (int k = 0; k < 3; k++) { // digits, blanks and brackets often: they are where the rules are
    for (int c = '0'; c <= '9'; c++) alphabet.push_back(c);
    for (int c : {' ', ' ', ' ', '(', ')', '[', ']', '{', '}'}) alphabet.push_back(c);
  }
  for (int c : rm::codepoints(".,:;!?-+/\"'%$#=*<>&@_~|\\^×÷°±€→≤≥∞²₂«»“”…–")) alphabet.push_back(c);
  alphabet.push_back('\t'); // a separator inside the line: rule L1
  std::mt19937 rng(20261206);
  int lines = 0, wrong = 0, broken = 0, wrongBroken = 0;
  std::string first, firstBroken;
  uint64_t sum = 1469598103934665603ull; // FNV-1a over where each seen character came from and what it is drawn as
  auto fold = [&sum](const rm::Seen &line) {
    for (const std::vector<int> *part : {&line.from, &line.cps})
      for (int v : *part) { sum ^= (uint64_t)(uint32_t)v; sum *= 1099511628211ull; }
    sum ^= 0xFF; sum *= 1099511628211ull; // a line ends here
  };
  for (int i = 0; i < 40000; i++) {
    std::vector<int> line(1 + rng() % 24);
    // most lines are mostly one script, as real ones are; some are an even mix
    const int lean = (int)(rng() % 3);
    for (int &c : line) {
      c = alphabet[rng() % alphabet.size()];
      if (lean == 0 && c >= 'a' && c <= 'z' && rng() % 3) c = 0x5D0 + (int)(rng() % 27);
      if (lean == 1 && c >= 0x5D0 && c <= 0x5EA && rng() % 3) c = 'a' + (int)(rng() % 26);
    }
    // as a sentence broken where a subtitle is: at a blank, which is then in neither line
    std::vector<size_t> blanks;
    for (size_t k = 1; k + 1 < line.size(); k++) if (line[k] == ' ') blanks.push_back(k);
    std::vector<std::pair<size_t, size_t>> two;
    if (!blanks.empty()) {
      const size_t at = blanks[rng() % blanks.size()];
      two = {{0, at}, {at + 1, line.size()}};
    }
    for (Base base : {Base::First, Base::Ltr, Base::Rtl}) {
      const char *told = base == Base::First ? "nothing" : base == Base::Ltr ? "left to right" : "right to left";
      lines++;
      const rm::Seen whole = rm::seen(line, base);
      fold(whole);
#ifdef __APPLE__
      if (whole.from != coreTextOrder(line, base) && !wrong++) first = "\"" + rm::utf8(line) + "\" told " + told;
#endif
      if (two.empty()) continue;
      broken++;
      const std::vector<rm::Seen> ours = rm::seenLines(line, two, base);
      fold(ours[0]);
      fold(ours[1]);
#ifdef __APPLE__
      const std::vector<std::vector<int>> theirs = coreTextLines(line, two, base);
      if ((ours[0].from != theirs[0] || ours[1].from != theirs[1]) && !wrongBroken++)
        firstBroken = "\"" + rm::utf8(line) + "\" broken at " + std::to_string(two[0].second) + ", told " + told;
#else
      (void)told;
#endif
    }
  }
  INFO("every line's order and letters, folded: " << sum);
  CHECK(sum == 13064005284629700676ull);
  INFO("the first line that differs: " << first);
  CHECK(wrong == 0);
  CHECK(lines == 120000);
  INFO("the first broken line that differs: " << firstBroken);
  CHECK(wrongBroken == 0);
  CHECK(broken > 50000); // the lines that had a blank to be broken at
}
