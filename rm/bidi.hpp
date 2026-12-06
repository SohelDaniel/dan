// The order a line of writing is seen in.
//
// Hebrew runs right to left, also inside a line that runs left to right: "system (מערכת)" keeps its brackets and
// its English where they are and turns the Hebrew word round. Where each character goes is the Unicode
// Bidirectional Algorithm's to say (UAX #9: https://www.unicode.org/reports/tr9/). This is that algorithm for
// what the stage writes: its rules W1 to W7, N0 to N2, I1, I2 and L1 to L4, with the system's own Unicode data
// for what each character is. The explicit embeddings and isolates (X1 to X8) are not here: nothing the tutor
// writes has them, and such a mark is passed over.
//
// It puts characters in order and mirrors brackets; it does not join letters. That is all Hebrew and Cyrillic
// need. Arabic needs its letters joined too, which this does not do.
//
// No raylib: tests/test_bidi.cpp holds it against the Mac's own text engine on some hundred thousand lines.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace rm {

enum class Base { First, Ltr, Rtl }; // a line's own direction: from its first letter (UAX #9, P2 and P3), or told

// has a character that runs right to left: only such a line is ever put in another order
bool rightToLeft(const std::string &utf8);
// the direction a line takes from its first letter: true for right to left
bool startsRightToLeft(const std::string &utf8);

// A line as it is seen, left to right: its codepoints (a bracket in a right-to-left stretch is its mirror
// image), and for each the place it has in the line as written.
struct Seen {
  std::vector<int> cps;
  std::vector<int> from;
};
Seen seen(const std::vector<int> &line, Base base = Base::First);
// the same for UTF-8; a text of several lines is put in order line by line
std::string seen(const std::string &utf8, Base base = Base::First);
// A paragraph that was broken into lines: which way each character runs is settled over the whole paragraph, and
// then each line is put in order by itself (UAX #9, 3.4). A line is the characters [first, second) of the
// paragraph, and `from` counts from the paragraph's start.
std::vector<Seen> seenLines(const std::vector<int> &paragraph, const std::vector<std::pair<size_t, size_t>> &lines, Base base = Base::First);

// A sentence drawn word by word (the subtitle lights the word being said) and broken into lines of `perLine`
// words each: for each line the stretches to draw, left to right. A word is one stretch unless something of
// another direction comes between its parts ("סגורה," in an English sentence: its comma is seen after the whole
// Hebrew phrase). `word` is the word's place in `words`, -1 for the blank between two.
struct Piece {
  std::string text;
  int word;
};
std::vector<std::vector<Piece>> piecesSeen(const std::vector<std::string> &words, const std::vector<size_t> &perLine, Base base);

// a mark that sits on the letter before it (the bar of x̄, a Hebrew letter's point), or a sign that says
// something and is not drawn: it takes no room of its own
bool takesNoRoom(int codepoint);

std::vector<int> codepoints(const std::string &utf8);
std::string utf8(const std::vector<int> &cps);

} // namespace rm
